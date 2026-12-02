"""The mulligan, one table per opening log (DESIGN.md 6.6): win% keeping each
first roll, rolling again, and the gain from rolling again with its
standard error.

    build/release/game_sim --players model+r+o,model+r+o,model+r+o --games 40000 --rollouts 4 \\
        --o-splits 0,5 --o-six 9 --opening-log train/data/mulligan_lookahead_3p.tsv
    train/.venv/bin/python train/mulligan_table.py train/data/mulligan_lookahead_3p.tsv
"""
import sys

import numpy as np


def cell(x):
    w = x["won"].mean()
    return f"{100 * w:5.1f}±{100 * (w * (1 - w) / len(x)) ** .5:.1f}"


for path in sys.argv[1:]:
    d = np.genfromtxt(path, names=True, delimiter="\t")
    d = d[d["forced"] == 1]
    n = int(d["player"].max()) + 1
    print(f"{path}: {n} players (level {100 / n:.1f}%) - keep / roll again / gain from rolling again")
    for r in range(1, 7):
        x = d[d["roll1"] == r]
        keep, again = x[x["mulligan"] == 0], x[x["mulligan"] == 1]
        gain = again["won"].mean() - keep["won"].mean()
        se = (keep["won"].var() / len(keep) + again["won"].var() / len(again)) ** .5
        print(f"   roll {r}  {cell(keep)}  {cell(again)}  {100 * gain:+5.1f}±{100 * se:.1f}")
    print()
