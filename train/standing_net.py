"""Train the network that judges a whole masterboard position (DESIGN.md 6.5)
and write its weights as C++ tables for ai/standing_net.cpp.

    build/release/game_sim --players model+r,model+r,model+r --games 10000 --record-net train/data/net
    train/.venv/bin/python train/standing_net.py [--future] train/data/net [more prefixes...]

Every legion goes through the same small network (its creatures, what it
could muster where it stands, the terrain, Titan power, height); the results
are summed by player; a second network turns a player's sum, the others' sum
and three numbers about the player into a score; softmax over the living
players is each one's chance of winning. Whole games are held out.
"""
import sys
from pathlib import Path

import numpy as np
import torch
from torch import nn

K, TERRAINS, PLAYERS = 24, 11, 6           # creatures, terrains, most players
F, G, HIDDEN, EMBED = 2 * K + TERRAINS + 2, 3, 64, 32
POS = np.dtype([("game", "<u4"), ("turn", "<u2"), ("winner", "u1"), ("players", "u1"), ("mover", "u1"),
                ("alive", "u1"), ("legions", "<u2"), ("score", "<u2", PLAYERS), ("future", "<u2", PLAYERS)])
LEG = np.dtype([("owner", "u1"), ("terrain", "u1"), ("titan", "u1"), ("counts", "u1", K), ("musters", "u1", K)])
dev = "cuda" if torch.cuda.is_available() else "cpu"


def load(prefixes):
    pos, leg = [], []
    for i, prefix in enumerate(prefixes):
        p = np.fromfile(prefix + ".pos", dtype=POS)
        p["game"] += i * 10_000_000          # games of different files stay apart
        pos.append(p)
        leg.append(np.fromfile(prefix + ".leg", dtype=LEG))
    return np.concatenate(pos), np.concatenate(leg)


class Net(nn.Module):
    def __init__(self, future=False):
        super().__init__()
        self.future = future
        self.legion = nn.Sequential(nn.Linear(F, HIDDEN), nn.ReLU(), nn.Linear(HIDDEN, EMBED), nn.ReLU())
        self.player = nn.Sequential(nn.Linear(2 * EMBED + G, HIDDEN), nn.ReLU(), nn.Linear(HIDDEN, 1))

    def forward(self, x, slot, n_positions, g, alive):
        """x: legion inputs; slot: position * PLAYERS + owner of each; g: (positions, PLAYERS, G)."""
        e = self.legion(x)
        pooled = torch.zeros(n_positions * PLAYERS, EMBED, device=x.device).index_add_(0, slot, e)
        pooled = pooled.view(n_positions, PLAYERS, EMBED)
        others = pooled.sum(1, keepdim=True) - pooled
        z = self.player(torch.cat([pooled, others, g], 2)).squeeze(2)
        return z.masked_fill(~alive, -1e9 if not self.future else 0.0)


def legion_inputs(leg):
    counts = leg["counts"].float()
    terrain = torch.nn.functional.one_hot(leg["terrain"].long(), TERRAINS).float()
    return torch.cat([counts, leg["musters"].float(), terrain, leg["titan"].float()[:, None], counts.sum(1, keepdim=True)], 1)


def main():
    future = "--future" in sys.argv   # target: creature worth three rounds on, instead of the winner
    prefixes = [a for a in sys.argv[1:] if not a.startswith("--")]
    pos, leg = load(prefixes)
    n = len(pos)
    start = np.concatenate([[0], np.cumsum(pos["legions"].astype(np.int64))])
    assert start[-1] == len(leg), "position and legion files do not match"
    of_position = np.repeat(np.arange(n), pos["legions"])
    print(f"{n} positions, {len(leg)} legions, {len(np.unique(pos['game']))} games")

    t = {k: torch.tensor(leg[k]).to(dev) for k in ("owner", "terrain", "titan", "counts", "musters")}
    slot_all = torch.tensor(of_position).to(dev) * PLAYERS + t["owner"].long()
    seats = torch.arange(PLAYERS, device=dev)
    alive_all = ((torch.tensor(pos["alive"].astype(np.int64)).to(dev)[:, None] >> seats) & 1).bool()
    players = torch.tensor(pos["players"].astype(np.int64)).to(dev)[:, None]
    mover = torch.tensor(pos["mover"].astype(np.int64)).to(dev)[:, None]
    n_legions = torch.zeros(n * PLAYERS, device=dev).index_add_(0, slot_all, torch.ones(len(leg), device=dev)).view(n, PLAYERS)
    g_all = torch.stack([torch.tensor(pos["score"].astype(np.float32)).to(dev) / 100, n_legions,
                         ((seats[None, :] - mover + players) % players).float()], 2)
    winner_all = torch.tensor(pos["winner"].astype(np.int64)).to(dev)
    future_all = torch.tensor(pos["future"].astype(np.float32)).to(dev) / 100

    test_games = pos["game"] % 10 == 0
    blocks = np.array_split(np.arange(n), max(1, n // 4096))       # runs of consecutive positions
    train_blocks = [b for b in blocks if not test_games[b].all()]

    def batch(rows):
        """rows: consecutive positions. Returns the net's inputs for them."""
        a, b = rows[0], rows[-1] + 1
        legs = slice(start[a], start[b])
        x = legion_inputs({k: v[legs] for k, v in t.items()})
        return x, slot_all[legs] - a * PLAYERS, b - a, g_all[a:b], alive_all[a:b], winner_all[a:b], future_all[a:b]

    def loss_on(net, rows, keep):
        x, slot, count, g, alive, winner, target = batch(rows)
        z = net(x, slot, count, g, alive)
        keep = torch.tensor(keep, device=dev)
        if future:   # squared error over the living players, in hundreds of worth
            mask = alive[keep]
            return ((z[keep] - target[keep]) ** 2)[mask].sum(), int(mask.sum())
        return nn.functional.cross_entropy(z[keep], winner[keep], reduction="sum"), int(keep.sum())

    def evaluate(net):
        total, count = 0.0, 0
        with torch.no_grad():
            for rows in blocks:
                if test_games[rows].any():
                    value, k = loss_on(net, rows, test_games[rows])
                    total, count = total + value.item(), count + k
        return total / count

    torch.manual_seed(0)
    net = Net(future).to(dev)
    epochs = 12
    opt = torch.optim.AdamW(net.parameters(), lr=2e-3, weight_decay=1e-4)
    sched = torch.optim.lr_scheduler.OneCycleLR(opt, max_lr=2e-3, total_steps=epochs * len(train_blocks))
    rng = np.random.default_rng(0)
    for epoch in range(epochs):
        for i in rng.permutation(len(train_blocks)):
            rows = train_blocks[i]
            value, k = loss_on(net, rows, ~test_games[rows])
            opt.zero_grad()
            (value / k).backward()
            opt.step()
            sched.step()
        print(f"epoch {epoch + 1}: held-out {'squared error' if future else 'log-loss'} {evaluate(net):.4f}", flush=True)

    # Uninformed baseline: every living player equally likely.
    alive_count = alive_all[torch.tensor(test_games, device=dev)].sum(1).float()
    print(f"winner's log-loss knowing nothing: {torch.log(alive_count).mean().item():.4f}")

    # With the future target, standing is softmax(scale * log(predicted worth)): fit the scale.
    log_scale = 0.0
    if future:
        held = [rows for rows in blocks if test_games[rows].any()]
        def winner_loss(scale, predict):
            total, count = 0.0, 0
            with torch.no_grad():
                for rows in held:
                    x, slot, n_rows, g, alive, winner, target = batch(rows)
                    w = predict(x, slot, n_rows, g, alive, rows)
                    z = (scale * torch.log(w.clamp(min=0.05))).masked_fill(~alive, -1e9)
                    keep = torch.tensor(test_games[rows], device=dev)
                    total += nn.functional.cross_entropy(z[keep], winner[keep], reduction="sum").item()
                    count += int(keep.sum())
            return total / count
        by_net = lambda x, slot, n_rows, g, alive, rows: net(x, slot, n_rows, g, alive)
        scales = [1.0, 1.5, 2.0, 2.5, 3.0, 3.5, 4.0, 5.0]
        losses = [winner_loss(sc, by_net) for sc in scales]
        log_scale = scales[int(np.argmin(losses))]
        print("winner's log-loss from predicted worth, by scale:", ", ".join(f"{sc}: {l:.4f}" for sc, l in zip(scales, losses)))
        print("winner's log-loss from worth three rounds on itself (hindsight):",
              ", ".join(f"{sc}: {winner_loss(sc, lambda x, slot, n_rows, g, alive, rows: future_all[rows[0]:rows[-1] + 1]):.4f}" for sc in (2.0, 3.0)))

    def table(name, values):
        flat = ", ".join(f"{v:.6e}f" for v in values.detach().cpu().flatten().tolist())
        return f"inline constexpr float {name}[] = {{{flat}}};\n"

    l1, l2, p1, p2 = net.legion[0], net.legion[2], net.player[0], net.player[2]
    out = ("// Generated by train/standing_net.py - do not edit.\n"
           f"inline constexpr int kNetLegionInputs = {F}, kNetHidden = {HIDDEN}, kNetEmbed = {EMBED}, kNetPlayerInputs = {G};\n"
           + table("kNetW1", l1.weight.T)      # one row of HIDDEN weights per input
           + table("kNetB1", l1.bias) + table("kNetW2", l2.weight) + table("kNetB2", l2.bias)
           + table("kNetW3", p1.weight) + table("kNetB3", p1.bias) + table("kNetW4", p2.weight)
           + f"inline constexpr float kNetB4 = {p2.bias.item():.6e}f;\n")
    # A few positions with the net's own answers, for a test to hold C++ to.
    out += f"inline constexpr float kNetLogScale = {log_scale}f;\n"
    x, slot, count, g, alive, winner, _ = batch(blocks[0][:8])
    with torch.no_grad():
        z = net(x, slot, count, g, alive)
        if future:
            z = (log_scale * torch.log(z.clamp(min=0.05))).masked_fill(~alive, -1e9)
        p = torch.softmax(z, 1)[:, :3].cpu().numpy()
    out += "inline constexpr double kNetChecks[8][3] = {" + ", ".join("{" + ", ".join(f"{v:.6f}" for v in row) + "}" for row in p) + "};\n"
    for name, data in (("kNetCheckPositions", pos[:8]), ("kNetCheckLegions", leg[:start[8]])):
        out += f"inline constexpr unsigned char {name}[] = {{{', '.join(str(b) for b in data.tobytes())}}};\n"
    Path(__file__).resolve().parent.parent.joinpath("ai/standing_net_generated.inc").write_text(out)


if __name__ == "__main__":
    main()
