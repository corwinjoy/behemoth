"""Fit the battle-outcome model (DESIGN.md 6.3) to simulated battles.

    build/release/battle_gen --creatures train/creatures.tsv
    train/.venv/bin/python train/battle_model.py train/data/battles_deep.tsv
    train/.venv/bin/python train/battle_model.py train/data/battles_deep.tsv 40 Warbear
        (the harder test: never train on any battle containing a Warbear, test only on those)

Predicts, from the battle's setup alone:
  - the result: attacker wins / defender wins / mutual / time loss
  - for each creature type on each side, the share of them that survive

Two models are fitted and compared, against two reference points:
  prior     always predicts the overall frequencies
  strength  logistic regression on the two legions' total strength
  counts    an MLP on raw creature counts - knows each creature by identity
  set       each creature is described by its properties (power, skill,
            flying, natives...) and a legion is the sum of its creatures'
            encodings - so it has something to say about a stack it never saw

The test set holds out *compositions*: every battle involving a held-out
legion composition is excluded from training. That measures what matters -
how well the model extrapolates to legions it was not trained on.
"""
import csv
import math
import sys
from collections import Counter
from pathlib import Path

import numpy as np
import torch
from torch import nn

HERE = Path(__file__).parent
TERRAINS = ["Brush", "Desert", "Hills", "Jungle", "Marsh", "Mountains", "Plains", "Swamp", "Tower", "Tundra", "Woods"]
RESULTS = "ADMT"

# --- data -------------------------------------------------------------------

creature_rows = list(csv.DictReader(open(HERE / "creatures.tsv"), delimiter="\t"))
NAMES = [r["name"] for r in creature_rows]
INDEX = {n: i for i, n in enumerate(NAMES)}
N = len(NAMES)
TITAN = INDEX["Titan"]


def creature_features():
    f = np.zeros((N, 14), dtype=np.float32)
    for i, r in enumerate(creature_rows):
        power = float(r["power"]) or 6.0  # Titan: base power, raised per battle below
        skill = float(r["skill"])
        f[i] = [power / 10, skill / 4, power * skill / 40] + [
            float(r[k]) for k in ("flies", "rangestrikes", "magic", "lord", "demilord", "native_brambles",
                                  "native_drift", "native_bog", "native_sand", "native_volcano", "native_slope")]
    return f


FEATURES = creature_features()


def counts(text):
    c = np.zeros(N, dtype=np.float32)
    if text != "-":
        for name in text.split():
            c[INDEX[name]] += 1
    return c


def load(path):
    rows = list(csv.DictReader(open(path), delimiter="\t"))
    d = {
        "a": np.stack([counts(r["attacker"]) for r in rows]),
        "d": np.stack([counts(r["defender"]) for r in rows]),
        "a_left": np.stack([counts(r["attacker_left"]) for r in rows]),
        "d_left": np.stack([counts(r["defender_left"]) for r in rows]),
        "reinforce": np.stack([np.minimum(counts(r["reinforce"]), 1) for r in rows]),
        "terrain": np.array([TERRAINS.index(r["terrain"]) for r in rows]),
        "side": np.array([int(r["side"]) // 2 for r in rows]),  # 1,3,5 -> 0,1,2
        "summon": np.array([float(r["summon"]) for r in rows], dtype=np.float32),
        "a_titan": np.array([float(r["attacker_score"]) / 100 for r in rows], dtype=np.float32),
        "d_titan": np.array([float(r["defender_score"]) / 100 for r in rows], dtype=np.float32),
        "result": np.array([RESULTS.index(r["result"]) for r in rows]),
        "matchup": np.array([int(r["matchup"]) for r in rows]),
        "a_key": [" ".join(sorted(r["attacker"].split())) for r in rows],
        "d_key": [" ".join(sorted(r["defender"].split())) for r in rows],
    }
    # Survival share per type, for the types the legion started with. Arrivals
    # (summoned angel, reinforcement) can push a count above the start: capped.
    for s in "ad":
        start = d[s]
        d[s + "_surv"] = np.where(start > 0, np.minimum(d[s + "_left"], start) / np.maximum(start, 1), 0).astype(np.float32)
    return d


def split_by_composition(d, held_out=0.2, seed=0):
    """Hold out compositions, then every battle that involves one of them."""
    keys = sorted(set(d["a_key"]) | set(d["d_key"]))
    rng = np.random.default_rng(seed)
    held = {k for k, r in zip(keys, rng.random(len(keys))) if r < held_out}
    test = np.array([a in held or b in held for a, b in zip(d["a_key"], d["d_key"])])
    return ~test, test, held


# --- models -----------------------------------------------------------------

class CountsModel(nn.Module):
    """Baseline network: creatures are known by identity only."""

    def __init__(self, width=256):
        super().__init__()
        self.body = nn.Sequential(nn.Linear(3 * N + 11 + 3 + 3, width), nn.ReLU(), nn.Linear(width, width), nn.ReLU())
        self.result = nn.Linear(width, 4)
        self.survive = nn.Linear(width, 2 * N)

    def forward(self, b):
        x = torch.cat([b["a"] / 3, b["d"] / 3, b["reinforce"], nn.functional.one_hot(b["terrain"], 11),
                       nn.functional.one_hot(b["side"], 3), b["summon"][:, None], b["a_titan"][:, None],
                       b["d_titan"][:, None]], dim=1)
        h = self.body(x)
        s = self.survive(h)
        return self.result(h), s[:, :N], s[:, N:]


class SetModel(nn.Module):
    """A legion is the sum of its creatures; a creature is its properties.

    Each creature type is encoded from its properties together with the
    terrain (which is what makes a native different from a non-native). A
    legion is the count-weighted sum of those encodings. The result comes
    from both legions' sums; each type's survival from its own encoding plus
    both sums. Nothing in the network is indexed by creature identity.
    """

    def __init__(self, width=128, terrain_dim=8):
        super().__init__()
        self.features = nn.Buffer(torch.tensor(FEATURES))
        self.strength = nn.Buffer(torch.tensor(FEATURES[:, 2] * 40 * (1 + 0.25 * FEATURES[:, 3] + 0.25 * FEATURES[:, 4])))
        self.terrain = nn.Embedding(11, terrain_dim)
        f = FEATURES.shape[1] + terrain_dim
        self.encode = nn.Sequential(nn.Linear(f, width), nn.ReLU(), nn.Linear(width, width), nn.ReLU())
        g = terrain_dim + 3 + 1 + 1 + 1  # terrain, entry side, summon, strength ratio, legion size
        self.result = nn.Sequential(nn.Linear(3 * width + g + 1, width), nn.ReLU(), nn.Linear(width, width), nn.ReLU(),
                                    nn.Linear(width, 4))
        self.survive = nn.Sequential(nn.Linear(3 * width + g + 2, width), nn.ReLU(), nn.Linear(width, width), nn.ReLU(),
                                     nn.Linear(width, 1))

    def tokens(self, b, titan_bonus):
        batch = b["terrain"].shape[0]
        feats = self.features[None].expand(batch, N, -1).clone()
        feats[:, TITAN, 0] += titan_bonus / 10         # power
        feats[:, TITAN, 2] += titan_bonus * 4 / 40     # value
        t = self.terrain(b["terrain"])[:, None].expand(batch, N, -1)
        return self.encode(torch.cat([feats, t], dim=2))  # batch x N x width

    def forward(self, b):
        ta, td = self.tokens(b, b["a_titan"]), self.tokens(b, b["d_titan"])
        # The defender's possible reinforcement counts for something, less than a creature present.
        a = (ta * b["a"][:, :, None]).sum(1)
        d = (td * b["d"][:, :, None]).sum(1)
        r = (td * b["reinforce"][:, :, None]).sum(1)
        t = self.terrain(b["terrain"])
        # Total strength is the single most telling number; handing over the
        # ratio spares the network from having to discover it.
        sa = b["a"] @ self.strength + b["a"][:, TITAN] * b["a_titan"] * 4
        sd = b["d"] @ self.strength + b["d"][:, TITAN] * b["d_titan"] * 4
        ratio = torch.log(sa / sd)[:, None]
        shared = torch.cat([t, nn.functional.one_hot(b["side"], 3), b["summon"][:, None], ratio], dim=1)
        size_a, size_d = b["a"].sum(1, keepdim=True) / 7, b["d"].sum(1, keepdim=True) / 7
        result = self.result(torch.cat([a, d, r, shared, size_a, size_d], dim=1))

        def survival(tokens, own, other, own_size, other_size, count):
            ctx = torch.cat([own, other, shared, own_size, other_size], dim=1)[:, None].expand(-1, N, -1)
            return self.survive(torch.cat([tokens, ctx, count[:, :, None] / 3], dim=2)).squeeze(2)

        return result, survival(ta, a, d + r, size_a, size_d, b["a"]), survival(td, d + r, a, size_d, size_a, b["d"])


def loss_and_metrics(out, b):
    logits, sa, sd = out
    ce = nn.functional.cross_entropy(logits, b["result"])
    present = torch.cat([b["a"] > 0, b["d"] > 0], dim=1)
    target = torch.cat([b["a_surv"], b["d_surv"]], dim=1)
    pred = torch.cat([sa, sd], dim=1)
    bce = nn.functional.binary_cross_entropy_with_logits(pred[present], target[present])
    with torch.no_grad():
        acc = (logits.argmax(1) == b["result"]).float().mean()
        mae = (torch.sigmoid(pred[present]) - target[present]).abs().mean()
    return ce + bce, {"logloss": ce.item(), "accuracy": acc.item(), "survive_bce": bce.item(), "survive_mae": mae.item()}


def tensors(d, mask, device):
    keys = ["a", "d", "reinforce", "terrain", "side", "summon", "a_titan", "d_titan", "result", "a_surv", "d_surv"]
    return {k: torch.tensor(d[k][mask]).to(device) for k in keys}


def forward_in_batches(model, data, batch=16384):
    """The model's outputs over a whole data set, without holding it all on the GPU at once."""
    n = data["result"].shape[0]
    outs = [model({k: v[i:i + batch] for k, v in data.items()}) for i in range(0, n, batch)]
    return tuple(torch.cat(parts) for parts in zip(*outs))


def fit(model, train, test, epochs, device, batch=1024, lr=2e-3):
    model.to(device)
    opt = torch.optim.AdamW(model.parameters(), lr=lr, weight_decay=1e-4)
    n = train["result"].shape[0]
    steps = epochs * math.ceil(n / batch)
    sched = torch.optim.lr_scheduler.OneCycleLR(opt, max_lr=lr, total_steps=steps)
    best = None
    for epoch in range(epochs):
        model.train()
        order = torch.randperm(n, device=device)
        for i in range(0, n, batch):
            idx = order[i:i + batch]
            loss, _ = loss_and_metrics(model({k: v[idx] for k, v in train.items()}), {k: v[idx] for k, v in train.items()})
            opt.zero_grad()
            loss.backward()
            opt.step()
            sched.step()
        model.eval()
        with torch.no_grad():
            _, m = loss_and_metrics(forward_in_batches(model, test), test)
        if best is None or m["logloss"] + m["survive_bce"] < best["logloss"] + best["survive_bce"]:
            best = dict(m, epoch=epoch + 1)
            best_state = {k: v.detach().clone() for k, v in model.state_dict().items()}
    model.load_state_dict(best_state)
    return best


# --- reference points -------------------------------------------------------

def strength(c, titan):
    value = FEATURES[:, 2] * 40 * (1 + 0.25 * FEATURES[:, 3] + 0.25 * FEATURES[:, 4])
    return c @ value + c[:, TITAN] * titan * 4


def reference_points(d, train, test):
    out = {}
    y_train, y_test = d["result"][train], d["result"][test]
    prior = np.bincount(y_train, minlength=4) / len(y_train)
    out["prior"] = {"logloss": float(-np.log(prior[y_test]).mean()), "accuracy": float((y_test == prior.argmax()).mean())}

    # Multinomial logistic regression on log strength ratio and its square.
    def x(mask):
        r = np.log(strength(d["a"][mask], d["a_titan"][mask]) / strength(d["d"][mask], d["d_titan"][mask]))
        return torch.tensor(np.stack([r, r * r], 1), dtype=torch.float32)

    lin = nn.Linear(2, 4)
    opt = torch.optim.LBFGS(lin.parameters(), max_iter=200)
    xt, yt = x(train), torch.tensor(y_train)

    def closure():
        opt.zero_grad()
        loss = nn.functional.cross_entropy(lin(xt), yt)
        loss.backward()
        return loss

    opt.step(closure)
    with torch.no_grad():
        logits = lin(x(test))
        out["strength"] = {"logloss": nn.functional.cross_entropy(logits, torch.tensor(y_test)).item(),
                           "accuracy": (logits.argmax(1).numpy() == y_test).mean().item()}

    # Survival reference: the average survival share, split by who won... is
    # not known in advance, so simply the overall mean share.
    surv = np.concatenate([d["a_surv"][train][d["a"][train] > 0], d["d_surv"][train][d["d"][train] > 0]])
    target = np.concatenate([d["a_surv"][test][d["a"][test] > 0], d["d_surv"][test][d["d"][test] > 0]])
    out["prior"]["survive_mae"] = float(np.abs(target - surv.mean()).mean())
    return out


def repeat_agreement(d, mask):
    """How well one play of a match-up predicts another: the dice's share."""
    by = {}
    for m, r in zip(d["matchup"][mask], d["result"][mask]):
        by.setdefault(m, []).append(r)
    pairs = [v for v in by.values() if len(v) >= 2]
    return sum(v[0] == v[1] for v in pairs) / max(1, len(pairs)), len(pairs)


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else HERE / "data" / "battles_deep.tsv"
    epochs = int(sys.argv[2]) if len(sys.argv) > 2 else 30
    device = "cuda" if torch.cuda.is_available() else "cpu"
    torch.manual_seed(0)
    d = load(path)
    unseen = sys.argv[3] if len(sys.argv) > 3 else None
    if unseen:
        test = (d["a"][:, INDEX[unseen]] > 0) | (d["d"][:, INDEX[unseen]] > 0)
        train, held = ~test, {unseen}
        print(f"holding out every battle with a {unseen}")
    else:
        train, test, held = split_by_composition(d)
    freq = Counter(RESULTS[r] for r in d["result"])
    print(f"{len(d['result'])} battles from {path}; results {dict(freq)}")
    print(f"{len(held)} compositions held out: {train.sum()} battles to train on, {test.sum()} to test on ({device})")
    agree, pairs = repeat_agreement(d, test)
    # If every match-up had a favourite winning with probability p, two plays
    # would agree with probability p^2 + (1-p)^2: invert that for a rough ceiling.
    ceiling = (1 + math.sqrt(max(0.0, 2 * agree - 1))) / 2
    print(f"repeat plays of the same match-up agree on the result {agree:.1%} of the time ({pairs} pairs),"
          f" so the dice cap accuracy at roughly {ceiling:.0%}\n")

    table = reference_points(d, train, test)
    tr, te = tensors(d, train, device), tensors(d, test, device)
    models = {"counts": CountsModel(), "set": SetModel()}
    for name, model in models.items():
        table[name] = fit(model, tr, te, epochs, device)

    print(f"{'model':10} {'log-loss':>9} {'accuracy':>9} {'survivor MAE':>13} {'epoch':>6}")
    for name, m in table.items():
        print(f"{name:10} {m['logloss']:9.3f} {m['accuracy']:9.1%} "
              f"{m.get('survive_mae', float('nan')):13.3f} {m.get('epoch', ''):>6}")

    # Calibration of the set model's attacker-win probability on the test set.
    model = models["set"].eval()
    with torch.no_grad():
        p = torch.softmax(forward_in_batches(model, te)[0], 1)[:, 0].cpu().numpy()
    won = (d["result"][test] == 0)
    print("\nset model, predicted chance the attacker wins vs how often it did (test set):")
    for lo in np.arange(0, 1, 0.1):
        sel = (p >= lo) & (p < lo + 0.1)
        if sel.sum() >= 20:
            print(f"  {lo:.1f}-{lo + 0.1:.1f}: predicted {p[sel].mean():.2f}, actual {won[sel].mean():.2f}  ({sel.sum()} battles)")

    if not unseen:
        torch.save(models["set"].state_dict(), HERE / "battle_model.pt")
        print(f"\nsaved {HERE / 'battle_model.pt'}")


if __name__ == "__main__":
    main()
