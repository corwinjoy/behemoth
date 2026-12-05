"""Offline test of a board-aware move scorer (DESIGN.md 6.4): can a network
that sees the whole position rank the lookahead's candidate moves better
than the planner does?

    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --games 3000 --rollouts 16 --record-moves PREFIX
    train/.venv/bin/python train/move_net.py PREFIX [--epochs N]

The position goes through the standing network's legion tokens and
attention (train/standing_net.py, trained from scratch here); each candidate
is scored from the moving legion's token, the terrain it moves to and the
planner's terms (MoveFeatures), on top of the planner's own score. Trained to
pick each decision's best candidate (softmax over its candidates against the
softmax of their gains); whole games held out (one in five), and the regret -
the best gain tried less the gain of the top-scored candidate - compared with
the planner's.
"""
import sys
from pathlib import Path

import numpy as np
import torch
from torch import nn

sys.path.insert(0, str(Path(__file__).resolve().parent))
import standing_net as sn  # noqa: E402

args = sys.argv[1:]
epochs = 8
if "--epochs" in args:
    i = args.index("--epochs")
    epochs = int(args[i + 1])
    del args[i:i + 2]
prefix = args[0]
dev = sn.dev

data = sn.Data([prefix])
t = np.loadtxt(prefix + ".tsv", skiprows=1)
t = t[np.isfinite(t).all(1)]
game, gain, position, token, land, f = t[:, 0], t[:, 3], t[:, 5].astype(np.int64), t[:, 6].astype(np.int64), t[:, 7].astype(np.int64), t[:, 8:]
order = np.argsort(position, kind="stable")
game, gain, position, token, land, f = game[order], gain[order], position[order], token[order], land[order], f[order]
cand_start = np.searchsorted(position, np.arange(len(data.pos) + 1))       # candidates of position p: cand_start[p]..cand_start[p+1]
test_pos = data.pos["game"] % 5 == 0
LANDS = 96  # kLandCount at most; the land a candidate moves to is learned as an embedding
K = f.shape[1]
fx = np.c_[np.sign(f) * np.log1p(np.abs(f)), (token < 0).astype(np.float64)]
FX = torch.tensor(fx, dtype=torch.float32, device=dev)
F0 = torch.tensor(f[:, 0], dtype=torch.float32, device=dev)
TOK = torch.tensor(np.maximum(token, 0), device=dev)
STOP = torch.tensor(token < 0, device=dev)
LAND = torch.tensor(np.maximum(land, 0), device=dev)
GAIN = torch.tensor(gain, dtype=torch.float32, device=dev)


class MoveNet(nn.Module):
    def __init__(self):
        super().__init__()
        self.legion = nn.Sequential(nn.Linear(sn.F, sn.HIDDEN), nn.ReLU(), nn.Linear(sn.HIDDEN, sn.D), nn.ReLU())
        self.layers = nn.ModuleList(sn.Layer() for _ in range(2))
        self.land = nn.Embedding(LANDS + 1, 16)
        self.head = nn.Sequential(nn.Linear(sn.D + 16 + K + 1, 64), nn.ReLU(), nn.Linear(64, 1))
        nn.init.zeros_(self.head[2].weight)
        nn.init.zeros_(self.head[2].bias)
        self.a = nn.Parameter(torch.tensor(0.1))

    def forward(self, inputs, pos_of, rows):
        x, owner, mask, edges, g, alive = inputs
        h = self.legion(x)
        for layer in self.layers:
            h = layer(h, edges, mask)
        tok = h[pos_of, TOK[rows]] * (~STOP[rows])[:, None]
        z = torch.cat([tok, self.land(LAND[rows]), FX[rows]], 1)
        return self.a * F0[rows] + self.head(z).squeeze(1)


def group_ce(score, target, grp, n):
    def logsoftmax(v):
        mx = torch.full((n,), -1e30, device=dev).scatter_reduce(0, grp, v, "amax")
        z = torch.zeros(n, device=dev).index_add(0, grp, torch.exp(v - mx[grp]))
        return v - mx[grp] - torch.log(z[grp])
    return -(torch.exp(logsoftmax(target)) * logsoftmax(score)).sum() / n


net = MoveNet().to(dev)
opt = torch.optim.AdamW(net.parameters(), lr=float(__import__("os").environ.get("LR", "1e-3")), weight_decay=1e-4)
blocks = np.array_split(np.arange(len(data.pos)), max(1, len(data.pos) // 512))
train_blocks = [b for b in blocks if not test_pos[b].all()]
rng = np.random.default_rng(0)


def run(b, keep):
    a, z = b[0], b[-1] + 1
    inputs, _ = data.batch(a, z)
    lo, hi = cand_start[a], cand_start[z]
    rows = torch.arange(lo, hi, device=dev)
    pos_of = torch.tensor(position[lo:hi] - a, device=dev)
    keep_rows = torch.tensor(keep[position[lo:hi] - a], device=dev)
    return net(inputs, pos_of, rows), rows, pos_of, keep_rows


tau = float(__import__("os").environ.get("TAU", "0.01"))
for epoch in range(epochs):
    for i in rng.permutation(len(train_blocks)):
        b = train_blocks[i]
        score, rows, pos_of, keep = run(b, ~test_pos[b])
        if not keep.any():
            continue
        loss = group_ce(score[keep], GAIN[rows][keep] / tau, pos_of[keep], len(b))
        opt.zero_grad()
        loss.backward()
        nn.utils.clip_grad_norm_(net.parameters(), 1.0)
        opt.step()
    # held-out regret
    total = total_planner = 0.0
    n = 0
    with torch.no_grad():
        for b in blocks:
            if not test_pos[b].any():
                continue
            score, rows, pos_of, _ = run(b, test_pos[b])
            score = score.cpu().numpy()
            for p in b[test_pos[b]]:
                lo, hi = cand_start[p], cand_start[p + 1]
                if hi - lo < 2:
                    continue
                g = gain[lo:hi]
                total += g.max() - g[int(np.argmax(score[lo - cand_start[b[0]]:hi - cand_start[b[0]]]))]
                total_planner += g.max() - g[int(np.argmax(f[lo:hi, 0]))]
                n += 1
    print(f"epoch {epoch + 1}: held-out regret {total / n:.5f}, planner {total_planner / n:.5f} ({n} decisions)", flush=True)
