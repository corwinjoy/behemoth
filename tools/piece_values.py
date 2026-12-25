#!/usr/bin/env python3
"""Battle values of the creatures from designed battles (E142).

Random mixed legions of about equal points (every kind as likely as any other, so the rare ones
are well covered) fight on lands drawn as the masterboard has them, both sides the game's battle
player; a logistic regression of who won on the difference in creature counts gives each kind a
weight on one scale. Printed in points: scaled so that the weights best match power x skill.

  train/.venv/bin/python tools/piece_values.py NAME --battles 200000      (fights, then fits)
  train/.venv/bin/python tools/piece_values.py NAME --battles 0           (fits what is recorded)

Rows go to docs/experiments/results/NAME.tsv as they finish (a rerun adds to them).
ponytail: no Titan (its power moves with the score); one weight for standing on native ground,
whatever the ground; no summons or reinforcements. Per-terrain weights if the one is not enough.
"""
import argparse, os, random, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LANDS = {'brush': 18, 'desert': 7, 'hills': 6, 'jungle': 10, 'marsh': 15, 'mountains': 3, 'plains': 15, 'swamp': 7, 'tower': 6, 'tundra': 3, 'woods': 6}
HAZARDS = {'brush': ['Brambles'], 'desert': ['Sand'], 'hills': ['Tree', 'slope'], 'jungle': ['Brambles', 'Tree'], 'marsh': ['Bog'], 'mountains': ['Volcano', 'slope'],
           'plains': [], 'swamp': ['Bog', 'Tree'], 'tower': [], 'tundra': ['Drift'], 'woods': ['Tree']}

def creatures():
    out = {}
    text = open(os.path.join(ROOT, 'engine/data_generated.inc')).read()
    for m in re.finditer(r'\{"(\w+)", (\d+), (\d+), \d+, ([^,]+(?:\([^)]*\)[^,]*)*), (true|false), (true|false), (true|false)', text):
        name, power, skill, native, slope, flies, ranged = m.groups()
        if name == 'Titan' or int(power) == 0: continue
        out[name] = dict(points=int(power) * int(skill), native=set(re.findall(r'HexTerrain::(\w+)', native)) | ({'slope'} if slope == 'true' else set()),
                         worth=int(power) * int(skill) * (1 + 0.25 * (flies == 'true') + 0.25 * (ranged == 'true')))
    return out

C = creatures()
NAMES = sorted(C)

def legion(rng):
    kinds = rng.sample(NAMES, rng.randint(1, 3))
    return sorted(rng.choice(kinds) for _ in range(rng.randint(3, 7)))

def points(l): return sum(C[c]['points'] for c in l)

def scenario(rng):
    a = legion(rng)
    for _ in range(500):
        d = legion(rng)
        if 0.7 <= points(d) / points(a) <= 1.4: break
    land = rng.choices(list(LANDS), weights=list(LANDS.values()))[0]
    return land, rng.choice(['left', 'bottom', 'right']), a, d

def fight(job):
    (land, side, a, d), n, seed = job
    text = f"{land} {side} A: {' '.join(a).lower()} | D: {' '.join(d).lower()}"
    out = subprocess.run([os.path.join(ROOT, 'build/release/battle_lab'), '--batch', str(n), '--seed', str(seed), '--tree-all', '--x-tree', '4', '--x-tree-defend', '6',
                          '--x-tree-risk', '0.5', text], capture_output=True, text=True).stdout
    share = {k: float(m.group(1)) for k in ('attacker wins', 'defender wins', 'time loss', 'mutual') if (m := re.search(k + r'\s+([\d.]+)%', out))}
    if len(share) < 4: return None
    return f"{land}\t{side}\t{' '.join(a)}\t{' '.join(d)}\t{n}\t{share['attacker wins']}\t{share['defender wins']}\t{share['time loss']}\t{share['mutual']}\n"

def fit(path):
    rows = [l.rstrip('\n').split('\t') for l in open(path)]
    lands = sorted(LANDS)
    X, y, w = [], [], []
    for land, side, a, d, n, aw, dw, tl, mu in rows:
        a, d = a.split(), d.split()
        x = [a.count(c) - d.count(c) for c in NAMES]
        native = lambda l: sum(C[c]['points'] for c in l if C[c]['native'] & set(HAZARDS[land]))
        x.append((native(a) - native(d)) / 10)
        x += [land == t for t in lands]  # how the attacker fares in each land (no other intercept)
        X.append(x), y.append((float(aw) + 0.5 * float(mu)) / 100), w.append(float(n))
    X, y, w = np.array(X, float), np.array(y), np.array(w)
    def solve(X, y, w):
        b = np.zeros(X.shape[1])
        for _ in range(30):  # Newton's method, a light ridge
            p = 1 / (1 + np.exp(-X @ b))
            g = X.T @ (w * (y - p)) - 1e-3 * b
            H = (X * (w * p * (1 - p))[:, None]).T @ X + 1e-3 * np.eye(len(b))
            b += np.linalg.solve(H, g)
        return b
    b = solve(X, y, w)
    rng = np.random.default_rng(1)
    boots = np.array([solve(X[i], y[i], w[i]) for i in (rng.integers(0, len(y), len(y)) for _ in range(20))])
    k = len(NAMES)
    pts = np.array([C[c]['points'] for c in NAMES], float)
    scale = pts @ pts / (pts @ b[:k])
    print(f"{len(rows)} line-ups, {int(w.sum())} battles; attacker won {100 * (w @ y) / w.sum():.1f}%. One point is {1 / scale:.4f} of log-odds.")
    print("| Creature | Power x skill | Worth today | Battle value | +- | Value / points |\n|---|---|---|---|---|---|")
    for i in np.argsort(-b[:k] * scale):
        c = NAMES[i]
        print(f"| {c} | {C[c]['points']} | {C[c]['worth']:g} | {b[i] * scale:.1f} | {boots[:, i].std() * scale:.1f} | {b[i] * scale / C[c]['points']:.2f} |")
    print(f"\nTen points of creatures on their native ground: {b[k] * scale:+.1f} points (+- {boots[:, k].std() * scale:.1f}).")
    print("The attacker's edge by land, in points: " + ', '.join(f"{t} {b[k + 1 + j] * scale:+.0f}" for j, t in enumerate(lands)))

if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('name'); ap.add_argument('--battles', type=int, default=200000); ap.add_argument('--each', type=int, default=4); ap.add_argument('--seed', type=int, default=1)
    args = ap.parse_args()
    assert len(C) == 23, sorted(C)  # every creature but the Titan was read from the engine's table
    path = os.path.join(ROOT, 'docs/experiments/results', args.name + '.tsv')
    rng = random.Random(args.seed)
    jobs = [(scenario(rng), args.each, args.seed * 1000003 + i) for i in range(args.battles // args.each)]
    with ThreadPoolExecutor(os.cpu_count()) as pool, open(path, 'a') as out:
        for i, row in enumerate(pool.map(fight, jobs)):
            if row: out.write(row), out.flush()
            if i % 2000 == 1999: print(f"{i + 1} line-ups fought", file=sys.stderr)
    fit(path)
