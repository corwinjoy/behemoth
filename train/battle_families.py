"""Compare model families for the battle-outcome estimator (DESIGN.md 6.3).

    train/.venv/bin/python train/battle_families.py train/data/battles_fast.tsv [held-out creature]

All are scored on battles involving legion compositions that were held out
of training (or, with a creature named, on battles containing a creature the
model never saw). Families:

  strength      logistic regression on the log strength ratio
  counts-lr     logistic regression on raw creature counts and terrain
  counts-gbm    boosted trees on the same: knows creatures only by identity
  proj-lr       logistic regression on a *projection*: each legion reduced to
                the sums of its creatures' properties (power, skill, flying,
                rangestrike, native to this terrain...), with attacker x
                defender and terrain interactions
  proj-lr-k     the same after reducing the properties to k principal factors
  proj-gbm      boosted trees on the projected legions

The projection models describe a creature by what it can do, so they have
something to say about a creature or a stack they were never shown.
"""
import sys

import numpy as np
from sklearn.ensemble import HistGradientBoostingClassifier
from sklearn.linear_model import LogisticRegression
from sklearn.metrics import log_loss
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import StandardScaler

from battle_model import FEATURES, INDEX, N, NAMES, TERRAINS, TITAN, load, split_by_composition

# Which native abilities pay off on each land's battle map.
COLS = {"brambles": 8, "drift": 9, "bog": 10, "sand": 11, "volcano": 12, "slope": 13}
HOME = {"Brush": ["brambles"], "Desert": ["sand"], "Hills": ["slope"], "Jungle": ["brambles"], "Marsh": ["bog"],
        "Mountains": ["slope", "volcano"], "Plains": [], "Swamp": ["bog"], "Tower": [], "Tundra": ["drift"], "Woods": []}
NATIVE_HERE = np.zeros((len(TERRAINS), N), dtype=np.float32)
for t, name in enumerate(TERRAINS):
    for hazard in HOME[name]:
        NATIVE_HERE[t] = np.maximum(NATIVE_HERE[t], FEATURES[:, COLS[hazard]])


def onehot(x, n):
    return np.eye(n, dtype=np.float32)[x]


def context(d):
    return np.concatenate([onehot(d["terrain"], len(TERRAINS)), onehot(d["side"], 3), d["summon"][:, None],
                           d["reinforce"].sum(1, keepdims=True)], axis=1)


def identity_features(d):
    return np.concatenate([d["a"], d["d"], d["a_titan"][:, None], d["d_titan"][:, None], context(d)], axis=1)


def projected(d, basis):
    """Each legion as sums over its creatures of `basis` (N x k), plus the worth of its natives here."""
    sides = []
    for s in "ad":
        z = d[s] @ basis
        # The Titan's power grows with its player's score.
        titan = (d[s][:, TITAN] * d[s + "_titan"])[:, None]
        extra = np.concatenate([d[s].sum(1, keepdims=True),                                  # height
                                titan * 0.4,                                                 # extra Titan points / 10
                                ((d[s] * NATIVE_HERE[d["terrain"]]) @ FEATURES[:, 2:3])],    # points native to this land
                               axis=1)
        sides.append(np.concatenate([z, extra], axis=1))
    return sides


def projection_features(d, basis, interactions=True):
    za, zd = projected(d, basis)
    parts = [za, zd, context(d)]
    if interactions:
        parts.append((za[:, :, None] * zd[:, None, :]).reshape(len(za), -1))   # attacker x defender
        tower = (d["terrain"] == TERRAINS.index("Tower")).astype(np.float32)[:, None]
        parts += [za * tower, zd * tower]                                      # the Tower's walls favour one side
    return np.concatenate(parts, axis=1)


def strength_features(d):
    worth = FEATURES[:, 2] * 40 * (1 + 0.25 * FEATURES[:, 3] + 0.25 * FEATURES[:, 4])
    a = d["a"] @ worth + d["a"][:, TITAN] * d["a_titan"] * 4
    b = d["d"] @ worth + d["d"][:, TITAN] * d["d_titan"] * 4
    return np.log(a / b)[:, None]


def principal_factors(k):
    centred = FEATURES - FEATURES.mean(0)
    _, _, vt = np.linalg.svd(centred / (centred.std(0) + 1e-6), full_matrices=False)
    return (centred / (centred.std(0) + 1e-6)) @ vt[:k].T


def lr():
    return make_pipeline(StandardScaler(), LogisticRegression(max_iter=300, C=0.3))


def gbm():
    return HistGradientBoostingClassifier(max_iter=400, learning_rate=0.06, max_leaf_nodes=31, l2_regularization=1.0,
                                          early_stopping=True, validation_fraction=0.1, random_state=0)


def main():
    d = load(sys.argv[1])
    held_creature = sys.argv[2] if len(sys.argv) > 2 else None
    if held_creature:
        c = INDEX[held_creature]
        test = (d["a"][:, c] > 0) | (d["d"][:, c] > 0)
        train = ~test
        print(f"held-out creature {held_creature}: {test.sum()} test battles")
    else:
        train, test, held = split_by_composition(d)
        print(f"{len(held)} compositions held out: {train.sum()} train / {test.sum()} test battles")
    rng = np.random.default_rng(0)
    train_idx = np.flatnonzero(train)
    lr_idx = rng.choice(train_idx, min(len(train_idx), 150_000), replace=False)   # enough for a linear model
    y = d["result"]

    families = {
        "strength": (strength_features(d), lr, lr_idx),
        "counts-lr": (identity_features(d), lr, lr_idx),
        "counts-gbm": (identity_features(d), gbm, train_idx),
        "proj-lr (no interactions)": (projection_features(d, FEATURES, False), lr, lr_idx),
        "proj-lr": (projection_features(d, FEATURES), lr, lr_idx),
        "proj-lr-4": (projection_features(d, principal_factors(4)), lr, lr_idx),
        "proj-lr-6": (projection_features(d, principal_factors(6)), lr, lr_idx),
        "proj-gbm": (projection_features(d, FEATURES, False), gbm, train_idx),
    }
    fitted = {}
    print(f"\n{'model':28} {'inputs':>7} {'log-loss':>9} {'accuracy':>9}")
    for name, (x, make, idx) in families.items():
        model = make().fit(x[idx], y[idx])
        p = model.predict_proba(x[test])
        full = np.zeros((p.shape[0], 4))
        full[:, model.classes_ if not hasattr(model, "steps") else model.steps[-1][1].classes_] = p
        acc = (full.argmax(1) == y[test]).mean()
        print(f"{name:28} {x.shape[1]:7d} {log_loss(y[test], full, labels=[0, 1, 2, 3]):9.4f} {acc:9.1%}")
        fitted[name] = (model, x, full)

    # How often two plays of the same match-up agree: what the dice allow.
    order = np.argsort(d["matchup"][test], kind="stable")
    m, r = d["matchup"][test][order], y[test][order]
    same = m[1:] == m[:-1]
    print(f"\nrepeat plays of one match-up agree {(r[1:][same] == r[:-1][same]).mean():.1%} of the time")

    if held_creature:
        return
    # Per terrain: does the model follow what the land does to the result?
    best = "proj-gbm"
    _, _, p = fitted[best]
    print(f"\nby terrain ({best}): attacker win rate, actual and predicted, and accuracy")
    for t, name in enumerate(TERRAINS):
        rows = d["terrain"][test] == t
        print(f"  {name:10} {rows.sum():6d} battles   actual {np.mean(y[test][rows] == 0):5.1%}   predicted {p[rows, 0].mean():5.1%}"
              f"   accuracy {(p[rows].argmax(1) == y[test][rows]).mean():5.1%}")

    # The same battle moved from land to land: natives at home, and the Tower.
    def probe(attacker, defender):
        row = {k: v[:1].copy() for k, v in d.items() if isinstance(v, np.ndarray)}
        for side, legion in (("a", attacker), ("d", defender)):
            row[side][:] = 0
            for c in legion.split():
                row[side][0, INDEX[c]] += 1
            row[side + "_titan"][:] = 0
        row["summon"][:] = 0
        row["reinforce"][:] = 0
        row["side"][:] = 1
        line = f"  {attacker} v {defender}:"
        for name in ("Plains", "Brush", "Marsh", "Desert", "Tundra", "Mountains", "Tower"):
            row["terrain"][:] = TERRAINS.index(name)
            line += f"  {name} {fitted[best][0].predict_proba(projection_features(row, FEATURES, False))[0, 0]:.0%}"
        print(line)

    print(f"\nattacker's chance by land ({best}), same legions:")
    probe("Lion Lion Lion Centaur", "Cyclops Cyclops Gargoyle Gargoyle")   # defender native to brambles
    probe("Cyclops Cyclops Gargoyle Gargoyle", "Lion Lion Lion Centaur")   # attacker native to brambles
    probe("Lion Lion Lion Centaur", "Troll Troll Ogre Ogre")               # defender native to bog and drift
    probe("Lion Lion Ranger Ranger", "Lion Lion Ranger Ranger")            # the Tower's walls


if __name__ == "__main__":
    main()
