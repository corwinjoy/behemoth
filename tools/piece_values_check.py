# E142's consistency checks on docs/experiments/results/E142-values.tsv: train/.venv/bin/python tools/piece_values_check.py (from the repository's root)
import sys, re, numpy as np
sys.path.insert(0, 'tools')
import piece_values as pv
C, NAMES = pv.C, pv.NAMES
text = open('engine/data_generated.inc').read()
info = {m.group(1): (int(m.group(2)), int(m.group(3))) for m in re.finditer(r'\{"(\w+)", (\d+), (\d+),', text)}
fl = {c: C[c]['worth'] / C[c]['points'] for c in NAMES}
# flies / ranged from the engine row
flags = {}
for m in re.finditer(r'\{"(\w+)", \d+, \d+, \d+, ([^,]+(?:\([^)]*\)[^,]*)*), (true|false), (true|false), (true|false)', text):
    flags[m.group(1)] = (m.group(4) == 'true', m.group(5) == 'true')
rows = [l.rstrip('\n').split('\t') for l in open('docs/experiments/results/E142-values.tsv')]
lands = sorted(pv.LANDS)
def build(rows):
    X, y, w = [], [], []
    for land, side, a, d, n, aw, dw, tl, mu in rows:
        a, d = a.split(), d.split()
        x = [a.count(c) - d.count(c) for c in NAMES]
        nat = lambda l: sum(C[c]['points'] for c in l if C[c]['native'] & set(pv.HAZARDS[land]))
        x.append((nat(a) - nat(d)) / 10); x += [land == t for t in lands]
        X.append(x); y.append((float(aw) + 0.5 * float(mu)) / 100); w.append(float(n))
    return np.array(X, float), np.array(y), np.array(w)
def solve(X, y, w):
    b = np.zeros(X.shape[1])
    for _ in range(30):
        p = 1 / (1 + np.exp(-X @ b)); g = X.T @ (w * (y - p)) - 1e-3 * b
        H = (X * (w * p * (1 - p))[:, None]).T @ X + 1e-3 * np.eye(len(b)); b += np.linalg.solve(H, g)
    return b
k = len(NAMES); pts = np.array([C[c]['points'] for c in NAMES], float)
X, y, w = build(rows); b = solve(X, y, w); scale = pts @ pts / (pts @ b[:k]); v = b[:k] * scale
halves = [solve(*build(rows[i::2]))[:k] * scale for i in (0, 1)]
plain = [r for r in rows if r[0] in ('plains', 'tower')]; rough = [r for r in rows if r[0] not in ('plains', 'tower')]
vp, vr = solve(*build(plain))[:k] * scale, solve(*build(rough))[:k] * scale
print('creature  pow sk  value | half1 half2 | plains+tower  other lands')
for i in np.argsort(-v):
    c = NAMES[i]; print('%-9s %3d %d  %5.1f | %5.1f %5.1f | %5.1f %5.1f' % (c, *info[c], v[i], halves[0][i], halves[1][i], vp[i], vr[i]))
print('largest half-to-half gap: %.1f points' % max(abs(halves[0] - halves[1])))
# value as a function of power, skill, flying, rangestriking
P = np.array([info[c][0] for c in NAMES], float); S = np.array([info[c][1] for c in NAMES], float)
F = np.array([flags[c][0] for c in NAMES], float); R = np.array([flags[c][1] for c in NAMES], float)
A = np.column_stack([np.ones(k), np.log(P), np.log(S), F, R]); co, res, *_ = np.linalg.lstsq(A, np.log(v), rcond=None)
pred = np.exp(A @ co)
print('\nvalue = %.2f x power^%.2f x skill^%.2f x %.2f if it flies x %.2f if it rangestrikes' % (np.exp(co[0]), co[1], co[2], np.exp(co[3]), np.exp(co[4])))
print('fit against the formula (value / formula):')
print('  ' + '  '.join('%s %.2f' % (NAMES[i], v[i] / pred[i]) for i in np.argsort(-v / pred)))
# how well each rule predicts the battles: log-loss of who won from the summed difference
def loss(vals):
    z = X[:, :k] @ vals; Z = np.column_stack([z, X[:, k:]]); bb = solve(Z, y, w); p = 1 / (1 + np.exp(-Z @ bb))
    return -(w @ (y * np.log(p) + (1 - y) * np.log(1 - p))) / w.sum()
worth = np.array([C[c]['worth'] for c in NAMES])
print('\nlog-loss of who won: power x skill %.4f, worth today %.4f, the power-skill formula %.4f, free values %.4f' % (loss(pts), loss(worth), loss(pred), loss(v)))
