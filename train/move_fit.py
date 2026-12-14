"""Fit corrections to the planner's move score from the lookahead's own
judgments of the same moves (DESIGN.md 6.4).

    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --games 3000 --rollouts 16 --record-moves FILE
    train/.venv/bin/python train/move_fit.py FILE.tsv

Each lookahead move decision tries a few candidates, the planner's own choice
first, and gives each its rollouts' gain over that one. The planner's score of
a move (f0) is a weighted sum of terms (f1..f8), and f9..f14 are terms it does
not use (MoveFeatures in ai/master_ai.h). Within each decision, differences in
gain are regressed on differences in f0 and in the terms, weighted by the
gains' precision: gain ~ a * f0 + b . f. The planner's score corrected by b / a
ranks moves as the rollouts do, as far as a linear sum can. Whole games are
held out (one in five); the regret - how much less the chosen candidate gained
than the best one tried - is reported for the planner as it is and corrected.
(December 2026: no correction did better than none; DESIGN.md 6.4.)
"""
import sys

import numpy as np

d = np.loadtxt(sys.argv[1], skiprows=1, dtype=np.float64)
# Decisions with a score that is not a number (recorded before a fix to the planner) are left out.
dk = (d[:, 0] * 8 + d[:, 1]) * 1_000_000 + d[:, 2]
d = d[~np.isin(dk, dk[~np.isfinite(d).all(1)])]
game, seat, decision, gain, error, f = d[:, 0], d[:, 1], d[:, 2], d[:, 3], d[:, 4], d[:, 5:]
K = f.shape[1]
key = (game * 8 + seat) * 1_000_000 + decision
order = np.argsort(key, kind="stable")
key, gain, error, f, game = key[order], gain[order], error[order], f[order], game[order]
starts = np.flatnonzero(np.r_[True, key[1:] != key[:-1]])
group = np.cumsum(np.r_[True, key[1:] != key[:-1]]) - 1
first = starts[group]                      # each row's decision's first candidate (gain 0 by definition)
rows = np.arange(len(key)) != first
test = (game % 5 == 0)
X = (f - f[first])[rows]
y = gain[rows]
w = 1 / (error[rows] ** 2 + 1e-4)          # error 0.01 (one share point) is typical
train = ~test[rows]
scale = np.abs(X[train]).mean(0) + 1e-9
Xs = X / scale
A = Xs[train] * np.sqrt(w[train])[:, None]
AtA, Aty = A.T @ A, A.T @ (y[train] * np.sqrt(w[train]))


def fit(lam):
    """gain ~ a f0 + b . f1..: the correction b is shrunk towards none (the planner as it is), a is not."""
    pen = np.full(K, lam * np.trace(AtA) / K)
    pen[0] = 0
    coef = np.linalg.solve(AtA + np.diag(pen), Aty) / scale
    return coef / coef[0]


def regret(score):
    """Mean over held-out decisions of best gain tried minus the gain of the top-scored candidate."""
    total, n = 0.0, 0
    for s0 in np.flatnonzero(test[starts]):
        a = starts[s0]
        b = starts[s0 + 1] if s0 + 1 < len(starts) else len(key)
        total += gain[a:b].max() - gain[a + int(np.argmax(score[a:b]))]
        n += 1
    return total / n


print(f"{len(starts)} decisions, {len(key)} candidates; held-out regret of the planner as it is: {regret(f[:, 0]):.5f}")
best = None
for lam in [10.0, 1.0, 0.1, 0.01, 0.001, 0.0001]:
    adjust = fit(lam)
    r = regret(f[:, 0] + f[:, 1:] @ adjust[1:])
    print(f"  penalty {lam:g}: corrected {r:.5f}")
    if best is None or r < best[0]:
        best = (r, lam, adjust)
r, lam, adjust = best
names = ["score", "recruit", "risk there", "risk staying", "kept (attack)", "points", "enemy loss", "Titan kill p^2",
         "own Titan dies", "attack", "Titan's legion", "Titan: risk there", "Titan: risk staying", "Titan attacks", "attack won"]
print(f"best penalty {lam:g}:")
for k in range(1, K):
    print(f"  adj{k:<2} {names[k]:<20} {adjust[k]:+.4g}")
