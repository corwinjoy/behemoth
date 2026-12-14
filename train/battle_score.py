"""Score generated battle models (ai/battle_net_generated.inc files) on the held-out
setups of a battle file's .npz cache, the same split and classes as train/battle_net.py."""
import re, sys
import numpy as np

def tables(path):
    t = {}
    for name, body in re.findall(r"inline constexpr (?:float|double) (\w+)\[\] = \{(.*?)\};", open(path).read(), re.S):
        t[name] = np.array([float(v.rstrip("f")) for v in body.replace("\n", " ").split(",") if v.strip()])
    return t

c = np.load(sys.argv[1])
x, y, result = c["x"], c["y"], c["result"]
test = c["matchup"] % 10 == 0
plain = 2 * 17 + (x.shape[1] - 2 * 17 - 17 * 17 - 2 * 17)
z = np.concatenate([x[test][:, :plain], c["a"][test], c["d"][test]], 1).astype(np.float64)
y, result = y[test], result[test]
print(f"{test.sum()} held-out battles, {z.shape[1]} inputs")
for path in sys.argv[2:]:
    t = tables(path)
    n = z.shape[1]
    h = np.maximum(z @ t["kBnetW1"].reshape(-1, n).T + t["kBnetB1"], 0)
    h = np.maximum(h @ t["kBnetW2"].reshape(len(t["kBnetB2"]), -1).T + t["kBnetB2"], 0)
    o = h @ t["kBnetOut"].reshape(8, -1).T + t["kBnetOutBias"]
    p = np.exp(o - o.max(1, keepdims=True)); p /= p.sum(1, keepdims=True)
    # the file's own check rows: the forward pass here must give the file's answers
    ci = t["kBnetCheckInputs"].reshape(-1, n)
    hc = np.maximum(np.maximum(ci @ t["kBnetW1"].reshape(-1, n).T + t["kBnetB1"], 0) @ t["kBnetW2"].reshape(len(t["kBnetB2"]), -1).T + t["kBnetB2"], 0)
    oc = hc @ t["kBnetOut"].reshape(8, -1).T + t["kBnetOutBias"]
    pc = np.exp(oc - oc.max(1, keepdims=True)); pc /= pc.sum(1, keepdims=True)
    assert np.abs(pc - t["kBnetCheckP"].reshape(-1, 8)).max() < 1e-3, "forward pass disagrees with the file's check rows"
    p = np.clip(p, 1e-7, 1); p /= p.sum(1, keepdims=True)
    ll = -np.log(p[np.arange(len(y)), y])
    four = np.stack([p[:, 0:3].sum(1), p[:, 3:6].sum(1), p[:, 6], p[:, 7]], 1)
    print(f"{path}: 8-class log-loss {ll.mean():.4f} +- {ll.std() / np.sqrt(len(ll)):.4f}   result accuracy {(four.argmax(1) == result).mean():.1%}")
