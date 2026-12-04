"""Train the network that judges a whole masterboard position (DESIGN.md 6.5)
and write its weights as C++ tables for ai/standing_net.cpp.

    build/release/game_sim --players model+r,model+r,model+r --games 5000 --record-net train/data/att
    train/.venv/bin/python train/standing_net.py train/data/att [more prefixes...] [--layers N] [--check PREFIX]
        [--epochs N] [--save FILE] [--no-inc] [--stock]

--save also writes the weights to FILE, for `game_sim --net FILE` to set
against the built-in network (+n players); --no-inc leaves the built-in
tables (ai/standing_net_generated.inc) as they are. --stock also gives every
legion the share left of each of the caretaker's stacks (PREFIX.stock, recorded
by game_sim since the stacks were added; all full where it is missing).

Every legion is a token (its creatures, what it could muster where it
stands, the terrain, Titan power, height). The tokens attend to one another,
with a bias on each pair from how many of the six rolls would carry one onto
the other; they are then summed by player, and a last network turns a
player's sum, the others' sum and three numbers about the player into a
score. Softmax over the living players is each one's chance of winning.
Whole games are held out; --check reports the loss on another data set.
"""
import sys
from pathlib import Path

import numpy as np
import torch
from torch import nn

K, TERRAINS, PLAYERS = 24, 11, 6           # creatures, terrains, most players
F, G, HIDDEN, D, HEADS, FEED, EDGE = 2 * K + TERRAINS + 2, 3, 64, 48, 4, 96, 4
STACKS = np.array([18, 6, 18, 25, 10, 28, 18, 21, 18, 25, 18, 6, 10, 28, 21, 25, 28, 10, 6, 28, 12, 21, 6, 18], np.float32)  # kCreatures[].count
POS = np.dtype([("game", "<u4"), ("turn", "<u2"), ("winner", "u1"), ("players", "u1"), ("mover", "u1"),
                ("alive", "u1"), ("legions", "<u2"), ("score", "<u2", PLAYERS)])
LEG = np.dtype([("owner", "u1"), ("terrain", "u1"), ("titan", "u1"), ("counts", "u1", K), ("musters", "u1", K)])
dev = "cuda" if torch.cuda.is_available() else "cpu"


class Layer(nn.Module):
    def __init__(self):
        super().__init__()
        self.q, self.k, self.v = (nn.Linear(D, D, bias=False) for _ in range(3))
        self.o = nn.Linear(D, D)
        self.edge = nn.Parameter(torch.zeros(HEADS, EDGE))
        self.a, self.b = nn.Linear(D, FEED), nn.Linear(FEED, D)
        for last in (self.o, self.b):          # starts as no layer at all
            nn.init.zeros_(last.weight)
            nn.init.zeros_(last.bias)

    def forward(self, h, edges, mask):
        """h: (B, N, D); edges: (B, N, N, EDGE); mask: (B, N) true for real legions."""
        B, N, _ = h.shape
        split = lambda x: x.view(B, N, HEADS, D // HEADS).transpose(1, 2)        # (B, HEADS, N, dh)
        z = split(self.q(h)) @ split(self.k(h)).transpose(2, 3) / (D // HEADS) ** 0.5
        z = z + torch.einsum("bije,he->bhij", edges, self.edge)
        z = z.masked_fill(~mask[:, None, None, :], -1e9)
        mixed = (torch.softmax(z, 3) @ split(self.v(h))).transpose(1, 2).reshape(B, N, D)
        h = h + self.o(mixed)
        return h + self.b(torch.relu(self.a(h)))


class Net(nn.Module):
    def __init__(self, layers, f=F):
        super().__init__()
        self.f = f
        self.legion = nn.Sequential(nn.Linear(f, HIDDEN), nn.ReLU(), nn.Linear(HIDDEN, D), nn.ReLU())
        self.layers = nn.ModuleList(Layer() for _ in range(layers))
        self.player = nn.Sequential(nn.Linear(2 * D + G, HIDDEN), nn.ReLU(), nn.Linear(HIDDEN, 1))

    def forward(self, x, owner, mask, edges, g, alive):
        h = self.legion(x)
        for layer in self.layers:
            h = layer(h, edges, mask)
        h = h * mask[:, :, None]
        seat = nn.functional.one_hot(owner, PLAYERS).float() * mask[:, :, None]   # (B, N, PLAYERS)
        pooled = seat.transpose(1, 2) @ h                                         # (B, PLAYERS, D)
        others = pooled.sum(1, keepdim=True) - pooled
        z = self.player(torch.cat([pooled, others, g], 2)).squeeze(2)
        return z.masked_fill(~alive, -1e9)


class Data:
    """Positions on the GPU, handed out as padded batches of consecutive positions."""

    def __init__(self, prefixes, stock=False):
        pos, leg, reach, stocks = [], [], [], []
        for i, prefix in enumerate(prefixes):
            p = np.fromfile(prefix + ".pos", dtype=POS)
            p["game"] += i * 10_000_000          # games of different files stay apart
            pos.append(p)
            leg.append(np.fromfile(prefix + ".leg", dtype=LEG))
            reach.append(np.fromfile(prefix + ".reach", dtype=np.uint8))
            f = Path(prefix + ".stock")
            stocks.append(np.fromfile(f, dtype=np.uint8).reshape(-1, K) if f.exists() else np.tile(STACKS.astype(np.uint8), (len(p), 1)))
            assert len(stocks[-1]) == len(p), prefix + ".stock does not match"
        self.pos, self.leg_np, reach = np.concatenate(pos), np.concatenate(leg), np.concatenate(reach)
        self.stock_np = np.concatenate(stocks)
        self.stock = torch.tensor(self.stock_np.astype(np.float32) / STACKS).to(dev) if stock else None
        pos, n = self.pos, len(self.pos)
        counts = pos["legions"].astype(np.int64)
        self.start = np.concatenate([[0], np.cumsum(counts)])
        self.reach_start = np.concatenate([[0], np.cumsum(counts * counts)])
        assert self.start[-1] == len(self.leg_np) and self.reach_start[-1] == len(reach), "the three files do not match"
        self.leg = {k: torch.tensor(self.leg_np[k]).to(dev) for k in LEG.names}
        self.reach = torch.tensor(reach).to(dev)
        self.counts = torch.tensor(counts).to(dev)
        self.start_t, self.reach_start_t = torch.tensor(self.start[:-1]).to(dev), torch.tensor(self.reach_start[:-1]).to(dev)
        seats = torch.arange(PLAYERS, device=dev)
        self.alive = ((torch.tensor(pos["alive"].astype(np.int64)).to(dev)[:, None] >> seats) & 1).bool()
        players = torch.tensor(pos["players"].astype(np.int64)).to(dev)[:, None]
        mover = torch.tensor(pos["mover"].astype(np.int64)).to(dev)[:, None]
        self.score = torch.tensor(pos["score"].astype(np.float32)).to(dev) / 100
        self.until = ((seats[None, :] - mover + players) % players).float()
        self.winner = torch.tensor(pos["winner"].astype(np.int64)).to(dev)
        self.test = pos["game"] % 10 == 0
        self.blocks = np.array_split(np.arange(n), max(1, n // 1024))
        print(f"{n} positions, {len(self.leg_np)} legions, {len(np.unique(pos['game']))} games")

    def batch(self, a, b):
        """The network's inputs for positions a..b-1, and their winners."""
        n = self.counts[a:b]
        N = int(n.max())
        i = torch.arange(N, device=dev)
        mask = i[None, :] < n[:, None]
        at = (self.start_t[a:b, None] + i[None, :]).clamp(max=len(self.leg_np) - 1)
        owner = self.leg["owner"][at].long() * mask
        counts = self.leg["counts"][at].float()
        x = torch.cat([counts, self.leg["musters"][at].float(), nn.functional.one_hot(self.leg["terrain"][at].long(), TERRAINS).float(),
                       self.leg["titan"][at].float()[:, :, None], counts.sum(2, keepdim=True)]
                      + ([self.stock[a:b, None, :].expand(-1, N, -1)] if self.stock is not None else []), 2) * mask[:, :, None]
        pair = mask[:, :, None] & mask[:, None, :]
        r_at = (self.reach_start_t[a:b, None, None] + i[None, :, None] * n[:, None, None] + i[None, None, :]).clamp(max=len(self.reach) - 1)
        reach = self.reach[r_at].float() / 6 * pair
        same = (owner[:, :, None] == owner[:, None, :]) & pair
        me = torch.eye(N, device=dev, dtype=torch.bool)[None] & pair
        edges = torch.stack([reach, reach.transpose(1, 2), (same & ~me).float(), me.float()], 3)
        legions = (nn.functional.one_hot(owner, PLAYERS).float() * mask[:, :, None]).sum(1)
        g = torch.stack([self.score[a:b], legions, self.until[a:b]], 2)
        return (x, owner, mask, edges, g, self.alive[a:b]), self.winner[a:b]

    def loss(self, net, rows, keep):
        inputs, winner = self.batch(rows[0], rows[-1] + 1)
        keep = torch.tensor(keep, device=dev)
        return nn.functional.cross_entropy(net(*inputs)[keep], winner[keep], reduction="sum"), int(keep.sum())

    def held_out(self, net, everything=False):
        total, count = 0.0, 0
        with torch.no_grad():
            for rows in self.blocks:
                keep = np.ones(len(rows), bool) if everything else self.test[rows]
                if keep.any():
                    value, k = self.loss(net, rows, keep)
                    total, count = total + value.item(), count + k
        return total / count


def main():
    args = sys.argv[1:]

    def option(name, default):
        if name not in args:
            return default
        at = args.index(name)
        del args[at]
        return args.pop(at)

    layers, check, epochs = int(option("--layers", 2)), option("--check", None), int(option("--epochs", 10))
    save, no_inc, stock = option("--save", None), "--no-inc" in args, "--stock" in args
    args = [a for a in args if a not in ("--no-inc", "--stock")]
    data = Data(args, stock)
    f = F + K if stock else F
    train_blocks = [b for b in data.blocks if not data.test[b].all()]

    torch.manual_seed(0)
    net = Net(layers, f).to(dev)
    opt = torch.optim.AdamW(net.parameters(), lr=1e-3, weight_decay=1e-4)
    sched = torch.optim.lr_scheduler.OneCycleLR(opt, max_lr=1e-3, total_steps=epochs * len(train_blocks))
    rng = np.random.default_rng(0)
    for epoch in range(epochs):
        for i in rng.permutation(len(train_blocks)):
            rows = train_blocks[i]
            value, k = data.loss(net, rows, ~data.test[rows])
            opt.zero_grad()
            (value / k).backward()
            nn.utils.clip_grad_norm_(net.parameters(), 1.0)
            opt.step()
            sched.step()
        print(f"epoch {epoch + 1}: held-out log-loss {data.held_out(net):.4f}", flush=True)
    print(f"knowing nothing: {torch.log(data.alive[torch.tensor(data.test, device=dev)].sum(1).float()).mean().item():.4f}")
    if check:
        other = Data([check], stock)
        print(f"log-loss on {check}: {other.held_out(net, everything=True):.4f}")

    def table(name, values):
        flat = ", ".join(f"{v:.6e}f" for v in values.detach().cpu().flatten().tolist())
        return f"inline constexpr float {name}[] = {{{flat}}};\n"

    stack = lambda pick: torch.stack([pick(layer) for layer in net.layers])
    l1, l2, p1, p2 = net.legion[0], net.legion[2], net.player[0], net.player[2]
    if save:  # the order of NetWeights in ai/standing_net.cpp
        tables = [l1.weight.T, l1.bias, l2.weight, l2.bias] + [stack(lambda l, n=n: getattr(l, n).weight) for n in "qkvo"] + [
            stack(lambda l: l.o.bias), stack(lambda l: l.edge), stack(lambda l: l.a.weight), stack(lambda l: l.a.bias),
            stack(lambda l: l.b.weight), stack(lambda l: l.b.bias), p1.weight, p1.bias, p2.weight, p2.bias]
        head = np.array([0x4E455431, layers, f, HIDDEN, D, HEADS, FEED, G], dtype="<i4").tobytes()
        Path(save).write_bytes(head + b"".join(t.detach().cpu().float().numpy().astype("<f4").tobytes() for t in tables))
        print(f"weights written to {save}")
    if no_inc:
        return
    out = ("// Generated by train/standing_net.py - do not edit.\n"
           f"inline constexpr int kNetLegionInputs = {f}, kNetHidden = {HIDDEN}, kNetWidth = {D}, kNetHeads = {HEADS}, "
           f"kNetLayers = {layers}, kNetFeed = {FEED}, kNetPlayerInputs = {G};\n"
           + table("kNetW1", l1.weight.T)      # one row of HIDDEN weights per input
           + table("kNetB1", l1.bias) + table("kNetW2", l2.weight) + table("kNetB2", l2.bias)
           + table("kNetWq", stack(lambda l: l.q.weight)) + table("kNetWk", stack(lambda l: l.k.weight))
           + table("kNetWv", stack(lambda l: l.v.weight)) + table("kNetWo", stack(lambda l: l.o.weight))
           + table("kNetBo", stack(lambda l: l.o.bias)) + table("kNetEdge", stack(lambda l: l.edge))
           + table("kNetWa", stack(lambda l: l.a.weight)) + table("kNetBa", stack(lambda l: l.a.bias))
           + table("kNetWb", stack(lambda l: l.b.weight)) + table("kNetBb", stack(lambda l: l.b.bias))
           + table("kNetW3", p1.weight) + table("kNetB3", p1.bias) + table("kNetW4", p2.weight)
           + f"inline constexpr float kNetB4 = {p2.bias.item():.6e}f;\n")
    # A few positions with the net's own answers, for a test to hold C++ to.
    with torch.no_grad():
        p = torch.softmax(net(*data.batch(0, 8)[0]), 1)[:, :3].cpu().numpy()
    out += "inline constexpr double kNetChecks[8][3] = {" + ", ".join("{" + ", ".join(f"{v:.6f}" for v in row) + "}" for row in p) + "};\n"
    raw = lambda name: np.fromfile(args[0] + name, dtype=np.uint8)
    for name, blob in (("kNetCheckPositions", data.pos[:8].tobytes()), ("kNetCheckLegions", data.leg_np[:data.start[8]].tobytes()),
                       ("kNetCheckReach", raw(".reach")[:data.reach_start[8]].tobytes()), ("kNetCheckStock", data.stock_np[:8].tobytes())):
        out += f"inline constexpr unsigned char {name}[] = {{{', '.join(str(b) for b in blob)}}};\n"
    Path(__file__).resolve().parent.parent.joinpath("ai/standing_net_generated.inc").write_text(out)


if __name__ == "__main__":
    main()
