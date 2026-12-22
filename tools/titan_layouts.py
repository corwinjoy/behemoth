#!/usr/bin/env python3
"""Random opening placements for a defending Titan legion, scored by whether the Titan lives (E111).

  tools/titan_layouts.py NAME SUITE [--layouts 400] [--fights 10] [--top 10] [--refight 200] [--stake 50]

Every battle of SUITE, against the rush attacker and the tree attacker: the defender's own opening
(layout 0) and LAYOUTS random ones (battle_lab --d-layout), FIGHTS fights each; from round 2 the game's
tree player defends. Then the TOP layouts of each battle (fewest Titan deaths over both attackers,
then fewest creatures lost) and layout 0 are fought REFIGHT times on fresh dice, so that the best of
many is not flattered by luck. Writes docs/experiments/results/NAME.tsv (every layout) and NAME.log
(the refight: what a good opening is worth).
"""
import argparse, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

p = argparse.ArgumentParser()
p.add_argument("name"); p.add_argument("suite")
p.add_argument("--layouts", type=int, default=400); p.add_argument("--fights", type=int, default=10)
p.add_argument("--top", type=int, default=10); p.add_argument("--refight", type=int, default=200)
p.add_argument("--stake", default="50")
a = p.parse_args()
battles = [l.strip() for l in open(a.suite) if l.strip() and not l.startswith("#")]
ATT = ("rush", "deep")

def fight(job):
    b, att, k, n, seed = job
    o = subprocess.run(["build/release/battle_lab", "--batch", str(n), "--seed", str(seed), "--tree-all", "--attacker", att, "--defender", "deep+x",
                        "--x-tree", "4", "--x-tree-defend", "6", "--x-tree-risk", "0.5", "--game-stakes", a.stake, "--d-layout", str(k), battles[b]],
                       capture_output=True, text=True).stdout
    g = lambda rx, d="0": (re.search(rx, o) or [None, d])[1]
    return b, att, k, float(g(r"Tit (\d+)%")), float(g(r"attacker wins +([\d.]+)%")), float(g(r"defender ([\d.]+)\n")), g(r"layout: (.*)", "own")

def run(jobs):
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        return list(pool.map(fight, jobs))

out = "docs/experiments/results/" + a.name
rows = run([(b, att, k, a.fights, 1) for b in range(len(battles)) for k in range(a.layouts + 1) for att in ATT])
with open(out + ".tsv", "w") as f:
    f.write("battle\tattacker\tlayout\ttitan_dead\tattacker_wins\tlost\tplacement\n")
    for r in rows: f.write("\t".join(map(str, r)) + "\n")
score = {}  # (battle, layout) -> [Titan dead summed over attackers, creatures lost, placement]
for b, att, k, tit, _, lost, where in rows:
    s = score.setdefault((b, k), [0, 0, where]); s[0] += tit; s[1] += lost
best = {b: [0] + sorted((k for (bb, k) in score if bb == b and k > 0), key=lambda k: score[b, k][:2])[:a.top] for b in range(len(battles))}
again = run([(b, att, k, a.refight, 2) for b in best for k in best[b] for att in ATT])
with open(out + ".log", "w") as f:
    means = {}
    for b in best:
        f.write(battles[b] + "\n")
        for k in best[b]:
            r = {att: next(x for x in again if x[:3] == (b, att, k)) for att in ATT}
            f.write("  layout %4d  Titan dead: rush %3.0f%%  tree %3.0f%%   lost: %.2f %.2f   %s\n" % (k, r["rush"][3], r["deep"][3], r["rush"][5], r["deep"][5], score[b, k][2]))
        own = [x[3] for x in again if x[0] == b and x[2] == 0]
        # ponytail: "the best" is the best of TOP on the refight's own dice, so still a little flattered; a third set of dice if the gap is small
        top = min(([x[3] for x in again if x[0] == b and x[2] == k] for k in best[b][1:]), key=sum, default=own)
        means[b] = (sum(own) / 2, sum(top) / 2)
    f.write("mean over %d battles, Titan dead (both attackers): own opening %.1f%%, best random opening %.1f%%\n" % (len(means), sum(m[0] for m in means.values()) / len(means), sum(m[1] for m in means.values()) / len(means)))
sys.stdout.write(open(out + ".log").read())
