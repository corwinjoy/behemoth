# Scores battle models given as .inc files on the held-out battles of an npz cache; touches nothing.
import os, re, sys
import numpy as np
def inc(path):
    t = open(path).read(); g = {}
    for n, b in re.findall(r"inline constexpr (?:float|double) (\w+)\[\] = \{(.*?)\};", t, re.S):
        g[re.sub("^kB(net|refit)", "", n, flags=re.I)] = np.array([float(v.strip().rstrip("f")) for v in b.replace("\n", " ").split(",") if v.strip()])
    return g
def net(g, z):
    h = len(g["B1"]); x = np.maximum(z @ g["W1"].reshape(h, -1).T + g["B1"], 0)
    x = np.maximum(x @ g["W2"].reshape(-1, h).T + g["B2"], 0)
    o = x @ g["Out"].reshape(8, -1).T + g["OutBias"]; o -= o.max(1, keepdims=True); p = np.exp(o); return p / p.sum(1, keepdims=True)
c = np.load(sys.argv[1]); x = c["x"]; plain = 2 * 17 + (x.shape[1] - 2 * 17 - 17 * 17 - 2 * 17)
held = c["matchup"] % 10 == 0
if os.environ.get("TITAN"): held &= c["d"][:, int(os.environ["TITAN"])] > 0  # E121: only the battles where a Titan defends
z = np.concatenate([x[:, :plain], c["a"], c["d"]], 1)[held].astype(np.float64); y = c["y"][held]; r = c["result"][held]
print(f"{len(y)} held-out battles of {len(held)}, {len(np.unique(c['matchup'][held]))} setups; results A/D/M/T", np.round(np.bincount(c["result"], minlength=4) / len(held), 4))
for path in sys.argv[2:]:
    g = inc(path); k = g["CheckInputs"].reshape(8, -1)
    err = abs(net(g, k) - g["CheckP"].reshape(8, -1)).max()
    p = np.clip(net(g, z), 1e-7, 1); each = -np.log(p[np.arange(len(y)), y])
    m = c["matchup"][held]; _, i = np.unique(m, return_inverse=True); n = np.bincount(i); dev = np.bincount(i, each - each.mean())
    four = np.stack([p[:, :3].sum(1), p[:, 3:6].sum(1), p[:, 6], p[:, 7]], 1).argmax(1) == r
    d4 = np.bincount(i, four - four.mean())
    print(f"{path}: log-loss {each.mean():.4f} +- {np.sqrt((dev**2).sum()) / len(y):.4f}, four-way accuracy {four.mean():.2%} +- {np.sqrt((d4**2).sum()) / len(y):.2%} (its own check rows within {err:.1e})")
    if path == sys.argv[2]: base = each
    else:
        df = each - base; dd = np.bincount(i, df - df.mean()); print(f"  less the first: log-loss {df.mean():+.5f} +- {np.sqrt((dd**2).sum()) / len(y):.5f}")
