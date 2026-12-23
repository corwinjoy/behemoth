"""Fit the battle-outcome model the engine uses, on battles from real games
(DESIGN.md 6.3), and compare it with a regression on the same inputs.

    build/release/game_sim --players model,model,model --games 30000 --record-battles train/data/battles/setups.tsv
    build/release/battle_gen --setups train/data/battles/setups.tsv --plays 8 --player fast --out train/data/battles/fast8.tsv
    train/.venv/bin/python train/battle_net.py train/data/battles/fast8.tsv \
        --epochs 20 --layers 2 --width 64 --products 0 --export 1     (what ai/battle_net_generated.inc holds)

Every model predicts the eight outcome classes the engine uses (who wins,
keeping little / some / most of its value; mutual; time loss). Reported on
held-out setups (one in ten, every play of it): log-loss over the eight
classes and accuracy on the four-way result, for
  refit     a logistic regression on the projected legions and their
            attacker x defender products (what the engine used until
            December 2026, then fitted to sampled match-ups)
  net       a network on the projected legions plus each side's creature
            counts, fitted on the GPU
"""
import sys
from pathlib import Path

import numpy as np
import torch
from sklearn.linear_model import LogisticRegression
from torch import nn

sys.path.insert(0, str(Path(__file__).parent))
from battle_families import projection_features  # noqa: E402
from battle_model import FEATURES, TITAN, load  # noqa: E402

dev = "cuda" if torch.cuda.is_available() else "cpu"

# Outcome classes: attacker wins keeping little / some / most of its legion's
# value, the same three for the defender, mutual elimination, time loss.
BINS = 3
CLASSES = 2 * BINS + 2


def values(d, side):
    """Value (power x skill) of the legion at the start and of what is left."""
    worth = FEATURES[:, 2] * 40
    titan = d[side + "_titan"] * 4
    start = d[side] @ worth + d[side][:, TITAN] * titan
    left = d[side + "_left"] @ worth + d[side + "_left"][:, TITAN] * titan
    return start, left


def outcome_classes(d):
    y = np.zeros(len(d["result"]), dtype=np.int64)
    share = np.zeros(len(y))
    for r, side in ((0, "a"), (1, "d")):
        start, left = values(d, side)
        s = np.clip(left / start, 0, 1)
        rows = d["result"] == r
        y[rows] = r * BINS + np.minimum((s[rows] * BINS).astype(int), BINS - 1)
        share[rows] = s[rows]
    y[d["result"] == 2] = 2 * BINS
    y[d["result"] == 3] = 2 * BINS + 1
    return y, share


SOURCES = []  # the held-out rows' source file, set by main


def report(name, p, y, result):
    if len(set(SOURCES)) > 1:
        for f in sorted(set(SOURCES)):
            m = SOURCES == f
            report1(f"{name}[{f}]", p[m], y[m], result[m])
        return
    return report1(name, p, y, result)


def report1(name, p, y, result):
    p = np.clip(p, 1e-7, 1)
    p = p / p.sum(1, keepdims=True)
    loss = -np.log(p[np.arange(len(y)), y]).mean()
    four = np.stack([p[:, 0:3].sum(1), p[:, 3:6].sum(1), p[:, 6], p[:, 7]], 1)
    print(f"  {name:8s} 8-class log-loss {loss:.4f}   result accuracy {(four.argmax(1) == result).mean():.1%}")
    return loss


def opts_train_on(args):
    if "--train-on" not in args:
        return []
    i = args.index("--train-on")
    value = args[i + 1]
    del args[i:i + 2]
    return value.split(",")


def main():
    args = sys.argv[1:]
    opts = {"--epochs": 30, "--width": 256, "--layers": 2, "--counts": 1, "--skip-lr": 0, "--products": 1, "--export": 0}
    for key in list(opts):
        if key in args:
            opts[key] = int(args[args.index(key) + 1])
            del args[args.index(key):args.index(key) + 2]
    epochs, width, layers = opts["--epochs"], opts["--width"], opts["--layers"]
    # Several files may be given (--train-on picks which of them to fit to;
    # by default all): each is held out one setup in ten and reported apart.
    train_on = [int(k) for k in opts_train_on(args)]
    parts_d = []
    for f, path in enumerate(args):
        cache = Path(path + ".npz")
        if not cache.exists():
            d = load(path)
            d["summon"] = np.minimum(d["summon"], 1)  # 2 marks an Archangel
            y, share = outcome_classes(d)
            x = projection_features(d, FEATURES).astype(np.float32)
            np.savez(cache, x=x, y=y, share=share, a=d["a"], d=d["d"], result=d["result"], matchup=d["matchup"])
        c = np.load(cache)
        parts_d.append({k: c[k] for k in ("a", "d", "result", "matchup", "x", "y", "share")} | {"source": np.full(len(c["y"]), f)})
    d = {k: np.concatenate([p[k] for p in parts_d]) for k in parts_d[0]}
    x, y, share = d["x"], d["y"], d["share"]
    held = d["matchup"] % 10 == 0
    fit = np.isin(d["source"], train_on) if train_on else np.ones(len(y), bool)
    train = ~held & fit
    test = held
    global SOURCES
    SOURCES = d["source"][test]
    print(f"{len(y)} battles, fitting to {train.sum()}; class shares {np.round(np.bincount(y, minlength=CLASSES) / len(y), 3)}")

    # Agreement between repeat plays of a setup: what the dice leave to predict.
    prior = np.bincount(y[train], minlength=CLASSES) / train.sum()
    report("prior", np.tile(prior, (test.sum(), 1)), y[test], d["result"][test])

    mean, std = x[train].mean(0), x[train].std(0) + 1e-6
    if not opts["--skip-lr"]:
        rng = np.random.default_rng(0)
        idx = rng.choice(np.flatnonzero(train), min(400_000, train.sum()), replace=False)
        lr = LogisticRegression(max_iter=500, C=0.3).fit((x[idx] - mean) / std, y[idx])
        report("refit", lr.predict_proba((x[test] - mean) / std), y[test], d["result"][test])

    # Without --products the network gets the two projected legions and the
    # context only, not the attacker x defender products the regression needs.
    plain = 2 * 17 + (x.shape[1] - 2 * 17 - 17 * 17 - 2 * 17)
    parts = [((x - mean) / std)[:, :plain] if not opts["--products"] else (x - mean) / std]
    if opts["--counts"]:
        parts.append(np.concatenate([d["a"], d["d"]], 1).astype(np.float32))
    z = np.concatenate(parts, 1).astype(np.float32)
    print(f"network: {z.shape[1]} inputs, {layers} x {width}")
    Z, Y = torch.tensor(z, device=dev), torch.tensor(y, device=dev)
    tr, te = torch.tensor(np.flatnonzero(train), device=dev), torch.tensor(np.flatnonzero(test), device=dev)
    torch.manual_seed(0)
    stack, n_in = [], z.shape[1]
    for _ in range(layers):
        stack += [nn.Linear(n_in, width), nn.ReLU()]
        n_in = width
    net = nn.Sequential(*stack, nn.Linear(n_in, CLASSES)).to(dev)
    opt = torch.optim.AdamW(net.parameters(), lr=1e-3, weight_decay=1e-4)
    sched = torch.optim.lr_scheduler.CosineAnnealingLR(opt, epochs)
    for epoch in range(epochs):
        net.train()
        perm = tr[torch.randperm(len(tr), device=dev)]
        for k in range(0, len(perm), 4096):
            i = perm[k:k + 4096]
            loss = nn.functional.cross_entropy(net(Z[i]), Y[i])
            opt.zero_grad()
            loss.backward()
            opt.step()
        sched.step()
        if epoch % 10 == 9 or epoch == epochs - 1:
            net.eval()
            with torch.no_grad():
                p = torch.softmax(net(Z[te]), 1).cpu().numpy()
            print(f" epoch {epoch + 1}:", end="")
            report("net", p, y[test], d["result"][test])
    m = d["d"][test][:, TITAN] > 0  # E121: the battles the estimate was caught out on
    report1("net, a Titan defending", p[m], y[test][m], d["result"][test][m])
    report1("prior, a Titan defending", np.tile(prior, (m.sum(), 1)), y[test][m], d["result"][test][m])
    if opts["--export"]:
        assert not opts["--products"] and opts["--counts"], "the engine builds the plain inputs and the counts"
        export(net, mean[:plain], std[:plain], plain, z, share, y)


def export(net, mean, std, plain, z, share, y):
    """ai/battle_net_generated.inc: the network, its input scaling folded into
    the first layer, each class's mean share of value kept, and a few rows
    with their predictions for the test."""
    lin = [m for m in net if isinstance(m, nn.Linear)]
    w1 = lin[0].weight.detach().cpu().numpy().astype(np.float64)
    b1 = lin[0].bias.detach().cpu().numpy().astype(np.float64)
    scale = np.ones(w1.shape[1])
    shift = np.zeros(w1.shape[1])
    scale[:plain], shift[:plain] = 1 / std, -mean / std
    b1 = b1 + w1 @ shift
    w1 = w1 * scale
    centre = np.array([share[y == c].mean() if c < 6 else 0 for c in range(CLASSES)])

    def table(name, a):
        flat = np.asarray(a, dtype=np.float32).ravel()
        body = ",\n    ".join(", ".join(f"{v:.8e}f" for v in flat[i:i + 6]) for i in range(0, len(flat), 6))
        return f"inline constexpr float {name}[] = {{\n    {body},\n}};\n"

    # The battle AI the model predicts is the one of this commit (BATTLE_COMMIT, when the
    # battles were generated at another): a change to how battles are fought makes it out of date.
    import datetime, os, subprocess
    commit = os.environ.get("BATTLE_COMMIT") or subprocess.run(["git", "rev-parse", "--short", "HEAD"], capture_output=True, text=True).stdout.strip()
    out = ["// Generated by train/battle_net.py --export - do not edit.\n",
           f"// Fitted {datetime.date.today()} to {len(y)} battles fought by the battle AI of commit {commit}.\n",
           f"inline constexpr int kBnetInputs = {w1.shape[1]};\n", f"inline constexpr int kBnetHidden = {w1.shape[0]};\n",
           f"inline constexpr int kBnetLayers = {len(lin) - 1};\n",
           table("kBnetW1", w1), table("kBnetB1", b1)]
    for k, layer in enumerate(lin[1:-1], 2):
        out += [table(f"kBnetW{k}", layer.weight.detach().cpu().numpy()), table(f"kBnetB{k}", layer.bias.detach().cpu().numpy())]
    out += [table("kBnetOut", lin[-1].weight.detach().cpu().numpy()), table("kBnetOutBias", lin[-1].bias.detach().cpu().numpy()),
            "inline constexpr double kBnetShare[] = {" + ", ".join(f"{v:.6f}" for v in centre) + "};\n"]
    # Checks: raw inputs (unscaled) and the network's probabilities.
    rows = np.random.default_rng(1).choice(len(z), 8, replace=False)
    raw = z[rows].astype(np.float64).copy()
    raw[:, :plain] = raw[:, :plain] * std + mean
    with torch.no_grad():
        p = torch.softmax(net(torch.tensor(z[rows], device=dev)), 1).cpu().numpy()
    out += [table("kBnetCheckInputs", raw), table("kBnetCheckP", p)]
    path = Path(__file__).parent.parent / "ai" / "battle_net_generated.inc"
    path.write_text("".join(out))
    print(f"wrote {path}; share of value kept per class: {np.round(centre, 2)}")


if __name__ == "__main__":
    main()
