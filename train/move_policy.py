"""Train the move scorer (DESIGN.md 6.4) from the lookahead's own decisions
and write it as C++ tables for ai/move_policy.cpp.

    build/release/game_sim --players model+r,model+r,model+r --games 6000 --record-moves train/data/moves/r16.bin
    train/.venv/bin/python train/move_policy.py train/data/moves/r16.bin [more files...] [--epochs N] [--no-inc]

Each lookahead move decision is a group of candidates: the planner's own
choice first, then the others, each with the planner's features of the move
(MoveFeatures in ai/master_ai.h) and how much better than the planner's
choice its rollouts came out. A small network scores a move from its
features, fitted to pick what the lookahead picked (--loss mse: so that the
difference of two scores is the difference their rollouts showed). Whole groups are held out; what is reported is the
rollout gain of the move the scorer would pick, against the planner's (0)
and against the best candidate's (an upper bound, flattered by noise).
"""
import sys
from pathlib import Path

import numpy as np
import torch
from torch import nn

F, HIDDEN, MAXC = 27, 64, 16
REC = np.dtype([("group", "<u4"), ("gain", "<f4"), ("error", "<f4"), ("f", "<f4", F)])
dev = "cuda" if torch.cuda.is_available() else "cpu"


def load(paths):
    """Groups as padded arrays: features (G, MAXC, F), gains (G, MAXC), mask (G, MAXC)."""
    rows = np.concatenate([np.fromfile(p, dtype=REC) for p in paths])
    group = np.concatenate([[0], np.cumsum(np.diff(rows["group"].astype(np.int64)) != 0)])  # files restart numbering
    starts = np.flatnonzero(np.r_[True, np.diff(group) != 0])
    slot = np.arange(len(rows)) - np.repeat(starts, np.diff(np.r_[starts, len(rows)]))
    keep = slot < MAXC
    g = group[keep]
    n = int(group[-1]) + 1
    x = np.zeros((n, MAXC, F), np.float32)
    t = np.zeros((n, MAXC), np.float32)
    e = np.zeros((n, MAXC), np.float32)
    m = np.zeros((n, MAXC), bool)
    x[g, slot[keep]] = rows["f"][keep]
    t[g, slot[keep]] = rows["gain"][keep]
    e[g, slot[keep]] = rows["error"][keep]
    m[g, slot[keep]] = True
    return x, t, m, e


class Scorer(nn.Module):
    def __init__(self):
        super().__init__()
        self.net = nn.Sequential(nn.Linear(F, HIDDEN), nn.ReLU(), nn.Linear(HIDDEN, HIDDEN), nn.ReLU(), nn.Linear(HIDDEN, 1))

    def forward(self, x):
        return self.net(x).squeeze(-1)


def report(model, x, t, m):
    with torch.no_grad():
        u = model(x).masked_fill(~m, -1e9)
        pick = u.argmax(1)
        chosen = t.gather(1, pick[:, None]).squeeze(1)
        best = t.masked_fill(~m, -1e9).max(1).values
        planner_kept = (pick == 0).float().mean()
    return chosen.mean().item(), best.mean().item(), planner_kept.item()


def main():
    args = sys.argv[1:]
    epochs, write_inc, loss_kind = 30, True, "pick"
    files = []
    i = 0
    while i < len(args):
        if args[i] == "--epochs": epochs = int(args[i + 1]); i += 2
        elif args[i] == "--no-inc": write_inc = False; i += 1
        elif args[i] == "--loss": loss_kind = args[i + 1]; i += 2
        else: files.append(args[i]); i += 1
    x, t, m, e = load(files)
    clear = np.where(m, t - e, -1e9)
    picks = np.where(clear.max(1) > 0, clear.argmax(1), 0)
    n = len(x)
    held = (np.arange(n) // 1000) % 10 == 0  # blocks of decisions: about whole games
    torch.manual_seed(0)
    X, T, M = (torch.tensor(a, device=dev) for a in (x, t, m))
    tr, te = torch.tensor(~held, device=dev), torch.tensor(held, device=dev)
    Xtr, Ttr, Mtr = X[tr], T[tr], M[tr]
    Ptr = torch.tensor(picks, device=dev)[tr]
    print(f"{n} decisions, {int(m.sum())} candidates; held out {held.sum()}")
    model = Scorer().to(dev)
    opt = torch.optim.Adam(model.parameters(), lr=1e-3, weight_decay=1e-5)
    batch = 4096
    for epoch in range(epochs):
        perm = torch.randperm(len(Xtr), device=dev)
        total = 0.0
        for k in range(0, len(perm), batch):
            b = perm[k:k + batch]
            u = model(Xtr[b])
            if loss_kind == "mse":
                d = u - u[:, :1]
                loss = (((d - Ttr[b]) ** 2) * Mtr[b]).sum() / Mtr[b].sum()
            else:  # the lookahead's own pick: the candidate whose gain cleared one standard error, if any
                loss = nn.functional.cross_entropy(u.masked_fill(~Mtr[b], -1e9), Ptr[b])
            opt.zero_grad()
            loss.backward()
            opt.step()
            total += loss.item() * len(b)
        if epoch % 5 == 4 or epoch == epochs - 1:
            chosen, best, kept = report(model, X[te], T[te], M[te])
            print(f"epoch {epoch + 1}: train mse {total / len(perm):.6f}; held out: picked gain {chosen:+.4f} "
                  f"(planner 0, best {best:+.4f}), keeps planner's move {kept:.1%}")
    # The planner's own score alone (feature 1), for comparison: it would always keep the planner's choice
    # except where it ranks ending the move differently.
    if write_inc:
        write(model, x[:8])


def write(model, checks):
    layers = [model.net[0], model.net[2], model.net[4]]
    out = ["// Written by train/move_policy.py: the move scorer (DESIGN.md 6.4). Do not edit.\n"]

    def table(name, a):
        a = a.detach().cpu().numpy().astype(np.float32)
        body = ", ".join(f"{v:.8e}f" for v in a.reshape(-1))
        dims = "".join(f"[{d}]" for d in a.shape)
        out.append(f"inline constexpr float {name}{dims} = {{{body}}};\n" if a.ndim == 1 else
                   f"inline constexpr float {name}{dims} = {{{body}}};\n".replace(f"{name}{dims} = {{", f"{name}[{a.size}] = {{"))

    out.append(f"inline constexpr int kMoveHidden = {HIDDEN};\n")
    table("kMoveW1", layers[0].weight), table("kMoveB1", layers[0].bias)
    table("kMoveW2", layers[1].weight), table("kMoveB2", layers[1].bias)
    table("kMoveW3", layers[2].weight)
    out.append(f"inline constexpr float kMoveB3 = {layers[2].bias.item():.8e}f;\n")
    with torch.no_grad():
        scores = model(torch.tensor(checks.reshape(-1, F)[:8], device=dev)).cpu().numpy()
    table("kMoveCheckInputs", torch.tensor(checks.reshape(-1, F)[:8]))
    table("kMoveCheckScores", torch.tensor(scores))
    Path(__file__).resolve().parent.parent.joinpath("ai/move_policy_generated.inc").write_text("".join(out))
    print("wrote ai/move_policy_generated.inc")


if __name__ == "__main__":
    main()
