#!/usr/bin/env python3
"""Is a won attack worth what the judge says it is (E102)?

    tools/attack_calibration.py FILE.tsv     (from game_sim --record-attacks FILE.tsv)

For groups of turns: the judge's mean standing of the mover when the turn was over, the share of
those games the mover went on to win, and the difference (minus: the judge was too hopeful).
Turns with no attack are the yardstick; won attacks are split by what was left of the winner.
"""
import csv
import sys
from collections import defaultdict

rows = list(csv.DictReader(open(sys.argv[1]), delimiter="\t"))
turns = [r for r in rows if r["kind"] == "T"]
att = [r for r in rows if r["kind"] == "A"]
attacked = {(r["game"], r["turn"]) for r in att}


def line(name, rs, key="after"):
    if len(rs) < 30:
        return
    n = len(rs)
    pred = sum(float(r[key]) for r in rs) / n
    won = sum(int(r["won_game"]) for r in rs) / n
    se = (won * (1 - won) / n) ** 0.5
    known = [r for r in rs if r["kind"] == "A" and r["won_battle"] == "1" and r["gone"] != "-1"]
    gone = f"   winner gone by its next turn {100 * sum(int(r['gone']) for r in known) / len(known):4.1f}%" if known else ""
    print(f"{name:46s} n {n:6d}   judge {100 * pred:5.1f}%   won the game {100 * won:5.1f}% +- {100 * se:3.1f}   {100 * (won - pred):+5.1f}{gone}")


print(f"{len(set(r['game'] for r in rows))} games, {len(turns)} turns, {len(att)} attacks\n")
line("turns with no attack", [r for r in turns if (r["game"], r["turn"]) not in attacked])
line("turns with an attack", [r for r in turns if (r["game"], r["turn"]) in attacked])
for lo, hi in ((0, .2), (.2, .4), (.4, .6), (.6, .8), (.8, 1.01)):
    line(f"  no attack, judge {lo:.1f}-{min(hi, 1):.1f}", [r for r in turns if (r["game"], r["turn"]) not in attacked and lo <= float(r["after"]) < hi])
print()
line("attacks lost", [r for r in att if r["won_battle"] == "0"])
won = [r for r in att if r["won_battle"] == "1"]
line("attacks won", won)
line("attacks won, as picked (the judge before)", won, "before")
for titan in ("0", "1"):
    for lo, hi in ((1, 2), (3, 4), (5, 7)):
        g = [r for r in won if r["titan"] == titan and lo <= int(r["height_after"]) <= hi]
        line(f"  won, {'Titan legion' if titan == '1' else 'other legion'}, {lo}-{hi} left", g)
print()
for lo, hi in ((0, .34), (.34, .67), (.67, 1.01)):
    g = [r for r in won if lo <= int(r["value_after"]) / max(int(r["value"]), 1) < hi or (hi > 1 and int(r["value_after"]) >= int(r["value"]))]
    line(f"  won, {int(100 * lo)}-{min(int(100 * hi), 100)}% of the legion's value left", g)

# E108: is the battle model, which settles the lookahead's battles, right about attacks - and about the Titan's own?
if att and "p_win" in att[0]:
    print("\nfought attacks: the battle model as the attack was picked, beside what happened")
    for titan in ("1", "0"):
        for lo, hi in ((0, .5), (.5, .7), (.7, .85), (.85, .95), (.95, 1.01)):
            g = [r for r in att if r["titan"] == titan and r["fought"] == "1" and lo <= float(r["p_win"]) < hi]
            if len(g) < 30:
                continue
            n = len(g)
            w = [r for r in g if r["won_battle"] == "1"]
            mean = lambda k, rs=g: sum(float(r[k]) for r in rs) / max(len(rs), 1)
            lost = 1 - len(w) / n
            # what a winner kept of its value: the model's mean is over all outcomes, so compare over all too (a loser keeps 0)
            kept = sum(int(r["value_after"]) for r in g) / n
            line2 = f"  {'Titan legion' if titan == '1' else 'other legion'}, model wins {lo:.2f}-{min(hi, 1):.2f}  n {n:6d}   lost: model {100 * (1 - mean('p_win')):4.1f}% real {100 * lost:4.1f}% +- {100 * (lost * (1 - lost) / n) ** .5:3.1f}"
            if titan == "1":
                d = sum(int(r["died"]) for r in g) / n
                line2 += f"   Titan dead: model {100 * mean('p_titan'):4.1f}% real {100 * d:4.1f}%"
            print(line2 + f"   value kept: model {mean('p_left'):5.1f} real {kept:5.1f}   won the game {100 * mean('won_game'):4.1f}%")
