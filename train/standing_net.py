"""Train the network that judges a whole masterboard position (DESIGN.md 6.5)
and write its weights as C++ tables for ai/standing_net.cpp.

    build/release/game_sim --players model+r,model+r,model+r --games 5000 --record-net train/data/att
    train/.venv/bin/python train/standing_net.py train/data/att [more prefixes...] [--layers N] [--check PREFIX]
        [--epochs N] [--save FILE] [--no-inc] [--extras] [--lam L] [--load FILE]

--save also writes the weights to FILE, for `game_sim --net FILE` to set
against the built-in network (+n players); --no-inc leaves the built-in
tables (ai/standing_net_generated.inc) as they are.

Every legion is a token (its creatures, what it could muster where it
stands, the terrain, Titan power, height). The tokens attend to one another,
with a bias on each pair from how many of the six rolls would carry one onto
the other; they are then summed by player, and a last network turns a
player's sum, the others' sum and three numbers about the player into a
score. Softmax over the living players is each one's chance of winning.
Whole games are held out; --check reports the loss on another data set.

--load FILE fits nothing: it takes the weights of a --save file (--extras if it was fitted so),
to make that network the built-in one; the prefix then only gives the positions of the test.

--extras adds what the recorder
writes to PREFIX.land and .fight: three numbers of a legion's ground (lands it
could go to, rolls that end where it could muster, rolls that end in the
Mountains or Tundra) and, on each pair in reach, the battle model's chance
that the one wins attacking the other.

--lam L (below 1) then goes on for half the epochs towards a target less
noisy than the winner: with v the fitted network's own answer,
target(t) = (1 - L) v(t+1) + L target(t+1), the winner at the game's end.
"""
import sys
from pathlib import Path

import numpy as np
import torch
from torch import nn

K, TERRAINS, PLAYERS = 24, 11, 6           # creatures, terrains, most players
F, G, HIDDEN, D, HEADS, FEED, EDGE = 2 * K + TERRAINS + 2, 3, 64, 48, 4, 96, 4
POS = np.dtype([("game", "<u4"), ("turn", "<u2"), ("winner", "u1"), ("players", "u1"), ("mover", "u1"),
                ("alive", "u1"), ("legions", "<u2"), ("score", "<u2", PLAYERS)])
LEG = np.dtype([("owner", "u1"), ("terrain", "u1"), ("titan", "u1"), ("counts", "u1", K), ("musters", "u1", K)])
EXTRAS = 3                                 # kNetExtras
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
    def __init__(self, layers):
        super().__init__()
        self.legion = nn.Sequential(nn.Linear(F, HIDDEN), nn.ReLU(), nn.Linear(HIDDEN, D), nn.ReLU())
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

    def __init__(self, prefixes, extras=False):
        self.extras, self.target = extras, None
        pos, leg, reach, land, fight = [], [], [], [], []
        for i, prefix in enumerate(prefixes):
            p = np.fromfile(prefix + ".pos", dtype=POS)
            p["game"] += i * 10_000_000          # games of different files stay apart
            pos.append(p)
            leg.append(np.fromfile(prefix + ".leg", dtype=LEG))
            reach.append(np.fromfile(prefix + ".reach", dtype=np.uint8))
            if extras:
                land.append(np.fromfile(prefix + ".land", dtype=np.uint8).reshape(-1, EXTRAS))
                fight.append(np.fromfile(prefix + ".fight", dtype=np.uint8))
        self.pos, self.leg_np, reach = np.concatenate(pos), np.concatenate(leg), np.concatenate(reach)
        pos, n = self.pos, len(self.pos)
        counts = pos["legions"].astype(np.int64)
        self.start = np.concatenate([[0], np.cumsum(counts)])
        self.reach_start = np.concatenate([[0], np.cumsum(counts * counts)])
        assert self.start[-1] == len(self.leg_np) and self.reach_start[-1] == len(reach), "the three files do not match"
        self.leg = {k: torch.tensor(self.leg_np[k]).to(dev) for k in LEG.names}
        self.reach = torch.tensor(reach).to(dev)
        if extras:
            self.land, self.fight = torch.tensor(np.concatenate(land)).to(dev), torch.tensor(np.concatenate(fight)).to(dev)
            assert len(self.land) == len(self.leg_np) and len(self.fight) == len(reach), "the .land or .fight file does not match"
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
                      + ([self.land[at].float() / 6] if self.extras else []), 2) * mask[:, :, None]
        pair = mask[:, :, None] & mask[:, None, :]
        r_at = (self.reach_start_t[a:b, None, None] + i[None, :, None] * n[:, None, None] + i[None, None, :]).clamp(max=len(self.reach) - 1)
        reach = self.reach[r_at].float() / 6 * pair
        same = (owner[:, :, None] == owner[:, None, :]) & pair
        me = torch.eye(N, device=dev, dtype=torch.bool)[None] & pair
        fight = self.fight[r_at].float() / 255 * pair if self.extras else None
        edges = torch.stack([reach, reach.transpose(1, 2), (same & ~me).float(), me.float()]
                            + ([fight, fight.transpose(1, 2)] if self.extras else []), 3)
        legions = (nn.functional.one_hot(owner, PLAYERS).float() * mask[:, :, None]).sum(1)
        g = torch.stack([self.score[a:b], legions, self.until[a:b]], 2)
        return (x, owner, mask, edges, g, self.alive[a:b]), self.winner[a:b]

    def loss(self, net, rows, keep, soft=False):
        """soft: against self.target (--lam) where there is one, not the winner."""
        inputs, winner = self.batch(rows[0], rows[-1] + 1)
        if soft and self.target is not None:
            winner = self.target[rows[0]:rows[-1] + 1]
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
    save, lam, load = option("--save", None), float(option("--lam", 1)), option("--load", None)
    no_inc, extras = "--no-inc" in args, "--extras" in args
    audit = "--audit" in args
    if audit:
        args.remove("--audit")
    magic = 0x4E455432 if extras else 0x4E455431
    for flag in ("--no-inc", "--extras"):
        if flag in args:
            args.remove(flag)
    if extras:
        global F, EDGE
        F, EDGE = F + EXTRAS, EDGE + 2
    data = Data(args, extras)
    train_blocks = [b for b in data.blocks if not data.test[b].all()]

    torch.manual_seed(0)
    net = Net(layers).to(dev)
    rng = np.random.default_rng(0)

    def fit(epochs, lr):
        opt = torch.optim.AdamW(net.parameters(), lr=lr, weight_decay=1e-4)
        sched = torch.optim.lr_scheduler.OneCycleLR(opt, max_lr=lr, total_steps=epochs * len(train_blocks))
        for epoch in range(epochs):
            for i in rng.permutation(len(train_blocks)):
                rows = train_blocks[i]
                value, k = data.loss(net, rows, ~data.test[rows], soft=True)
                opt.zero_grad()
                (value / k).backward()
                nn.utils.clip_grad_norm_(net.parameters(), 1.0)
                opt.step()
                sched.step()
            print(f"epoch {epoch + 1}: held-out log-loss {data.held_out(net):.4f}", flush=True)

    l1, l2, p1, p2 = net.legion[0], net.legion[2], net.player[0], net.player[2]
    if load:  # --save's order
        raw, at = np.fromfile(load, dtype="<f4", offset=32), 0
        assert np.fromfile(load, dtype="<i4", count=3).tolist() == [magic, layers, F], "--load: not such a network"

        def take(param, transposed=False):
            nonlocal at
            block = torch.tensor(raw[at:at + param.numel()]).view(param.T.shape if transposed else param.shape)
            at += param.numel()
            with torch.no_grad():
                param.copy_(block.T if transposed else block)

        take(l1.weight, True), take(l1.bias), take(l2.weight), take(l2.bias)
        for pick in (lambda l: l.q.weight, lambda l: l.k.weight, lambda l: l.v.weight, lambda l: l.o.weight, lambda l: l.o.bias,
                     lambda l: l.edge, lambda l: l.a.weight, lambda l: l.a.bias, lambda l: l.b.weight, lambda l: l.b.bias):
            for layer in net.layers:
                take(pick(layer))
        take(p1.weight), take(p1.bias), take(p2.weight), take(p2.bias)
        assert at == len(raw)
        print(f"{load}: held-out log-loss on these positions {data.held_out(net):.4f}")
    else:
        fit(epochs, 1e-3)
    if lam < 1 and not load:
        with torch.no_grad():
            v = torch.cat([torch.softmax(net(*data.batch(r[0], r[-1] + 1)[0]), 1) for r in data.blocks]).cpu().numpy()
        target, game = np.eye(PLAYERS, dtype=np.float32)[data.pos["winner"]], data.pos["game"]
        for t in range(len(target) - 2, -1, -1):      # a game's positions are together, in the order played
            if game[t] == game[t + 1]:
                target[t] = (1 - lam) * v[t + 1] + lam * target[t + 1]
        data.target = torch.tensor(target).to(dev)
        print(f"towards the --lam {lam} target (the loss shown is still against the winner):")
        fit(max(1, epochs // 2), 3e-4)
    print(f"knowing nothing: {torch.log(data.alive[torch.tensor(data.test, device=dev)].sum(1).float()).mean().item():.4f}")
    if audit:  # E148: is the judge's chance what happens? Held-out games, every living player, by situation.
        with torch.no_grad():
            v = torch.cat([torch.softmax(net(*data.batch(r[0], r[-1] + 1)[0]), 1) for r in data.blocks]).cpu().numpy()
        pos, leg = data.pos, data.leg_np
        at, owner, height = np.repeat(np.arange(len(pos)), pos["legions"]), leg["owner"].astype(int), leg["counts"].sum(1)

        def per(values):  # summed over each player's legions
            out = np.zeros((len(pos), PLAYERS))
            np.add.at(out, (at, owner), values)
            return out

        legions, creatures, titan = per(np.ones(len(leg))), per(height), per(height * (leg["titan"] > 0))
        centre = per(np.isin(leg["terrain"], (5, 9)))  # Mountains, Tundra
        seats = np.arange(PLAYERS)[None, :]
        living = ((pos["alive"][:, None] >> seats) & 1) > 0
        keep = data.test[:, None] & living
        won = (seats == pos["winner"][:, None]).astype(float)
        share = creatures / np.maximum(creatures.sum(1, keepdims=True), 1) * living.sum(1, keepdims=True)  # 1: an even share
        turn, alive = pos["turn"][:, None] + 0 * seats, living.sum(1)[:, None] + 0 * seats
        game = pos["game"][:, None] + 0 * seats
        band = lambda x, edges: np.digitize(x, edges)
        cuts = {"the judge's chance (tenths)": (np.minimum((v * 10).astype(int), 9), None),
                "turn": (band(turn, [11, 21, 41, 81]), ["1-10", "11-20", "21-40", "41-80", "81+"]),
                "players alive": (alive, None),
                "Titan legion's height": (titan.astype(int), None),
                "legions": (band(legions, [3, 5, 7]), ["1-2", "3-4", "5-6", "7+"]),
                "legions in the Mountains or Tundra": (np.minimum(centre, 2).astype(int), ["0", "1", "2+"]),
                "share of the creatures (1 = even)": (band(share, [0.6, 0.9, 1.1, 1.5]), ["under 0.6", "0.6-0.9", "0.9-1.1", "1.1-1.5", "over 1.5"]),
                "thin Titan legion (3 or fewer) and 5 or more legions": (((titan <= 3) & (legions >= 5)).astype(int), ["no", "yes"]),
                "Titan legion of 6 or 7 and 3 or fewer legions": (((titan >= 6) & (legions <= 3)).astype(int), ["no", "yes"])}
        print("audit: held-out games; gap = the judge's chance less the share won, in points; error by game")
        for name, (key, labels) in cuts.items():
            print(f"audit {name}:")
            for k in np.unique(key[keep]):
                m = keep & (key == k)
                diff = np.where(m, v - won, 0).sum(1)
                _, inverse = np.unique(game[:, 0], return_inverse=True)
                by_game = np.bincount(inverse, diff)
                n = int(m.sum())
                print(f"audit   {labels[k] if labels else k}\t{n}\t{100 * v[m].mean():.1f}\t{100 * won[m].mean():.1f}\t{100 * diff.sum() / n:+.1f}\t+- {100 * by_game.std() * len(by_game) ** 0.5 / n:.1f}")
    if check:
        other = Data([check])
        print(f"log-loss on {check}: {other.held_out(net, everything=True):.4f}")

    def table(name, values):
        flat = ", ".join(f"{v:.8e}f" for v in values.detach().cpu().flatten().tolist())
        return f"inline constexpr float {name}[] = {{{flat}}};\n"

    stack = lambda pick: torch.stack([pick(layer) for layer in net.layers])
    if save:  # the order of NetWeights in ai/standing_net.cpp
        tables = [l1.weight.T, l1.bias, l2.weight, l2.bias] + [stack(lambda l, n=n: getattr(l, n).weight) for n in "qkvo"] + [
            stack(lambda l: l.o.bias), stack(lambda l: l.edge), stack(lambda l: l.a.weight), stack(lambda l: l.a.bias),
            stack(lambda l: l.b.weight), stack(lambda l: l.b.bias), p1.weight, p1.bias, p2.weight, p2.bias]
        head = np.array([magic, layers, F, HIDDEN, D, HEADS, FEED, G], dtype="<i4").tobytes()
        Path(save).write_bytes(head + b"".join(t.detach().cpu().float().numpy().astype("<f4").tobytes() for t in tables))
        print(f"weights written to {save}")
        with torch.no_grad():  # for `game_sim --net FILE --net-check PREFIX` to print the same
            for row in torch.softmax(net(*data.batch(0, 8)[0]), 1).cpu().numpy():
                print("check:", " ".join(f"{v:.4f}" for v in row))
    if no_inc:
        return
    out = ("// Generated by train/standing_net.py - do not edit.\n"
           f"inline constexpr int kNetLegionInputs = {F}, kNetHidden = {HIDDEN}, kNetWidth = {D}, kNetHeads = {HEADS}, "
           f"kNetLayers = {layers}, kNetFeed = {FEED}, kNetPlayerInputs = {G}, kNetEdges = {EDGE};\n"
           + table("kNetW1", l1.weight.T)      # one row of HIDDEN weights per input
           + table("kNetB1", l1.bias) + table("kNetW2", l2.weight) + table("kNetB2", l2.bias)
           + table("kNetWq", stack(lambda l: l.q.weight)) + table("kNetWk", stack(lambda l: l.k.weight))
           + table("kNetWv", stack(lambda l: l.v.weight)) + table("kNetWo", stack(lambda l: l.o.weight))
           + table("kNetBo", stack(lambda l: l.o.bias)) + table("kNetEdge", stack(lambda l: l.edge))
           + table("kNetWa", stack(lambda l: l.a.weight)) + table("kNetBa", stack(lambda l: l.a.bias))
           + table("kNetWb", stack(lambda l: l.b.weight)) + table("kNetBb", stack(lambda l: l.b.bias))
           + table("kNetW3", p1.weight) + table("kNetB3", p1.bias) + table("kNetW4", p2.weight)
           + f"inline constexpr float kNetB4 = {p2.bias.item():.8e}f;\n")
    # A few positions with the net's own answers, for a test to hold C++ to.
    with torch.no_grad():
        p = torch.softmax(net(*data.batch(0, 8)[0]), 1)[:, :3].cpu().numpy()
    out += "inline constexpr double kNetChecks[8][3] = {" + ", ".join("{" + ", ".join(f"{v:.6f}" for v in row) + "}" for row in p) + "};\n"
    raw = lambda name: np.fromfile(args[0] + name, dtype=np.uint8)
    for name, blob in (("kNetCheckPositions", data.pos[:8].tobytes()), ("kNetCheckLegions", data.leg_np[:data.start[8]].tobytes()),
                       ("kNetCheckReach", raw(".reach")[:data.reach_start[8]].tobytes()),
                       ("kNetCheckLand", raw(".land")[:data.start[8] * EXTRAS].tobytes() if extras else b"\0"),
                       ("kNetCheckFight", raw(".fight")[:data.reach_start[8]].tobytes() if extras else b"\0")):
        out += f"inline constexpr unsigned char {name}[] = {{{', '.join(str(b) for b in blob)}}};\n"
    Path(__file__).resolve().parent.parent.joinpath("ai/standing_net_generated.inc").write_text(out)


if __name__ == "__main__":
    main()
