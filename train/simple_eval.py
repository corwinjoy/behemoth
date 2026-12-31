# How well does a simple count of points predict the winner, on the held-out games the judge is tested on?
import sys, numpy as np
P, K = 6, 24
POS = np.dtype([("game", "<u4"), ("turn", "<u2"), ("winner", "u1"), ("players", "u1"), ("mover", "u1"), ("alive", "u1"), ("legions", "<u2"), ("score", "<u2", P)])
LEG = np.dtype([("owner", "u1"), ("terrain", "u1"), ("titan", "u1"), ("counts", "u1", K), ("musters", "u1", K)])
# Angel Archangel Behemoth Centaur Colossus Cyclops Dragon Gargoyle Giant Gorgon Griffon Guardian Hydra Lion Minotaur Ogre Ranger Serpent Titan Troll Unicorn Warbear Warlock Wyvern
PTS = np.array([24, 36, 24, 12, 40, 18, 27, 12, 28, 18, 20, 24, 30, 15, 16, 12, 16, 36, 0, 16, 24, 18, 20, 21], float)
pos, leg = np.fromfile(sys.argv[1] + ".pos", dtype=POS), np.fromfile(sys.argv[1] + ".leg", dtype=LEG)
at, owner = np.repeat(np.arange(len(pos)), pos["legions"]), leg["owner"].astype(int)
pts = (leg["counts"].astype(np.float32) @ PTS.astype(np.float32)).astype(float) + leg["titan"] * 4.0  # the Titan at its power times 4
def per(v):
    out = np.zeros((len(pos), P)); np.add.at(out, (at, owner), v); return out
alive = ((pos["alive"][:, None] >> np.arange(P)) & 1).astype(bool)
test = pos["game"] % 10 == 0
win = pos["winner"]
ok = alive[np.arange(len(pos)), win] & (alive.sum(1) > 1)
def loss(e, beta, rows):
    z = np.where(alive, beta * np.log(np.maximum(e, 1.0)), -np.inf)
    z = z - z.max(1, keepdims=True)
    lp = z - np.log(np.exp(z).sum(1, keepdims=True))
    return -lp[rows, win[rows]].mean()
def fit(name, e):
    tr, te = np.where(~test & ok)[0], np.where(test & ok)[0]
    beta = min(np.arange(0.25, 8.01, 0.25), key=lambda b: loss(e, b, tr))
    print(f"{name:44s} power {beta:4.2f}  held-out log-loss {loss(e, beta, te):.4f}")
    return beta
te = np.where(test & ok)[0]
print(f"{len(pos)} positions, {len(np.unique(pos['game']))} games, {len(te)} held out; knowing nothing {np.log(alive[te].sum(1)).mean():.4f}")
total, titan = per(pts), per(pts * (leg["titan"] > 0))
fit("points in all legions", total)
for m in (2, 3, 5):
    fit(f"the same, the Titan's legion at {m}x", total + (m - 1) * titan)
fit("the same at 3x, plus the score", total + 2 * titan + pos["score"])
fit("the Titan's legion alone", titan)
# The Titan itself counted t times over (before the legion's multiple): its power is much of whether its legion lives.
own = per(leg["titan"] * 4.0)
for m in (2, 3, 4):
    for t in (2, 3):
        fit(f"Titan's legion at {m}x, the Titan itself {t}x more", total + (m - 1) * titan + m * (t - 1) * own)
