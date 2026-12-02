"""Tables from an opening log (DESIGN.md 6.6): how each first-turn decision
turned out, by Tower.

    build/release/game_sim --players model+l+o,model+l+o,model+l+o --games 400000 --opening-log train/data/opening.tsv
    train/.venv/bin/python train/opening_analysis.py train/data/opening.tsv

Players marked +o draw their split, their mulligan rule and their use of a
first-turn 6 at random, so differences between rows are the effect of the
choice. `win` is games won; `s8` is the network's estimate of the player's
chance after eight rounds, a steadier measure of the same thing.
"""
import sys

import numpy as np

SPLITS = ["T:CCG A:GOO", "T:CCO A:GGO", "T:CGG A:COO", "T:GGO A:CCO", "T:COO A:CGG", "T:GOO A:CCG", "T:CGO A:CGO"]
TERRAIN = ["Brush", "Desert", "Hills", "Jungle", "Marsh", "Mountains", "Plains", "Swamp", "Tower", "Tundra", "Woods"]
CREATURE = ["Angel", "Archangel", "Behemoth", "Centaur", "Colossus", "Cyclops", "Dragon", "Gargoyle", "Giant", "Gorgon", "Griffon",
            "Guardian", "Hydra", "Lion", "Minotaur", "Ogre", "Ranger", "Serpent", "Titan", "Troll", "Unicorn", "Warbear", "Warlock", "Wyvern"]

d = np.genfromtxt(sys.argv[1], names=True, delimiter="\t")
d = d[d["forced"] == 1]
players = int(d["player"].max()) + 1
print(f"{len(d)} player-games, {players} players a game; level is {100 / players:.1f}%\n")


def cell(rows):
    n = len(rows)
    if n < 200:
        return f"{'-':>14}"
    w = rows["won"].mean()
    return f"{100 * w:5.1f}±{100 * (w * (1 - w) / n) ** 0.5:3.1f} {100 * rows['stand8'].mean():4.1f}"




towers = ["100", "200", "300", "400", "500", "600", "all"]


def by_tower(title, row_names, row_of, data=d):
    print(title)
    print(f"{'':16}" + "".join(f"{c:>15}" for c in towers) + "   (win% ± s.e., s8%)")
    for r, name in enumerate(row_names):
        rows = data[row_of(data) == r]
        print(f"{name:16}" + "".join(" " + cell(rows[rows["tower"] == 100 * (t + 1)]) for t in range(6)) + " " + cell(rows))
    print()


# --- splits -------------------------------------------------------------------
by_tower("Starting split, by Tower", SPLITS, lambda x: x["split"])
school = np.array([2, 1, 0, 0, 1, 2, 2])   # gargoyles with the Titan / with the Angel / split
by_tower("Gargoyles", ["both with Titan", "both with Angel", "one each"], lambda x: school[x["split"].astype(int)])

# Neighbours: is the next Tower round the board (either way) taken?
label = (d["tower"] / 100).astype(int)
bits = d["towers"].astype(int)
up = (bits >> (label % 6 + 1)) & 1
down = (bits >> ((label - 2) % 6 + 1)) & 1
crowd = up + 2 * down
for c, name in enumerate(["no neighbour", "neighbour at +100", "neighbour at -100", "both"]):
    by_tower(f"Starting split with {name}", SPLITS, lambda x: x["split"], d[crowd == c])

# --- mulligan -------------------------------------------------------------------
print("Mulligan: win% (s8%) keeping the first roll / rolling again, by first roll and Tower")
for r in range(1, 7):
    rows = d[d["roll1"] == r]
    line = f"roll {r}  "
    for t in list(range(6)) + [None]:
        sub = rows if t is None else rows[rows["tower"] == 100 * (t + 1)]
        keep, again = sub[sub["mulligan"] == 0], sub[sub["mulligan"] == 1]
        line += f"  {100 * keep['won'].mean():4.1f}/{100 * again['won'].mean():4.1f} ({100 * keep['stand8'].mean():4.1f}/{100 * again['stand8'].mean():4.1f})"
    print(line + f"   n={len(rows)}")
print("        " + "".join(f"{t:>26}" for t in towers) + "\n")

# --- a six -------------------------------------------------------------------------
six = d[d["roll"] == 6]
if "plan" in six.dtype.names:
    plan = six["plan"].astype(int)
else:   # an older log: tell the plan from what was done
    to_tower = six["tele_terrain"] == 8
    plan = np.where(six["tele"] == 0, 0, np.where(six["tele"] == 1, np.where(to_tower, 1, 2), np.where(to_tower, 3, 4)))
six_plans = ["no teleport", "Titan to Tower", "Titan to land", "Angel to Tower", "Angel to land",
             "T to Tower (AI)", "T to land (AI)", "A to Tower (AI)", "A to land (AI)"]
print("A first-turn 6, by Tower")
print(f"{'':16}" + "".join(f"{c:>15}" for c in towers))
for p, name in enumerate(six_plans):
    rows = six[plan == p]
    print(f"{name:16}" + "".join(" " + cell(rows[rows["tower"] == 100 * (t + 1)]) for t in range(6)) + " " + cell(rows))
print()
for who, code, chosen in (("Titan's", 1, False), ("Angel's", 2, False), ("Titan's", 1, True), ("Angel's", 2, True)):
    rows = six[(six["tele"] == code) & ((plan > 4) == chosen)]
    if len(rows) < 1000:
        continue
    who += " (AI's choice of land)" if chosen else " (land at random)"
    print(f"{who} legion teleports: by where it lands, and by what it musters there")
    for t, name in enumerate(TERRAIN):
        sub = rows[rows["tele_terrain"] == t]
        if len(sub) >= 200:
            print(f"  {name:10} {cell(sub)}  n={len(sub)}")
    col = "muster_titan" if code == 1 else "muster_angel"
    for c in np.unique(rows[col]).astype(int):
        sub = rows[rows[col] == c]
        if len(sub) >= 200:
            print(f"  musters {CREATURE[c] if c >= 0 else 'nothing':10} {cell(sub)}  n={len(sub)}")
    lands = [(sub["won"].mean(), int(l), len(sub), sub["stand8"].mean()) for l in np.unique(rows["tele_land"])
             for sub in [rows[rows["tele_land"] == l]] if len(sub) >= 300]
    print("  best lands:", ", ".join(f"{l} {100 * w:.1f}% (s8 {100 * s:.1f}, n={n})" for w, l, n, s in sorted(lands, reverse=True)[:8]))
    print("  worst lands:", ", ".join(f"{l} {100 * w:.1f}% (s8 {100 * s:.1f}, n={n})" for w, l, n, s in sorted(lands)[:4]))
    print()
