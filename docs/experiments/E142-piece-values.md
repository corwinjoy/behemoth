# E142 — battle values of the creatures from designed battles

At the user's word (25 December): piece value from first principles. Worth today is power x skill,
times 1.25 for a flyer and again for a rangestriker (`worth()` in `ai/master_ai.cpp`); the planner,
the flee and attack scoring and the stakes the battle player is given all use it.

`tools/piece_values.py`: legions of 3 to 7 creatures of one to three kinds, every kind but the Titan
as likely as any other, the defender redrawn until its points are 0.7 to 1.4 of the attacker's; the
land drawn as the masterboard has them (18 Brush ... 3 Tundra), the side at random; both sides the
game's battle player (tree 4 and 6 deep, risk 0.5), four battles a line-up. A logistic regression of
who won (a mutual kill a half, a time loss the defender's) on the difference in counts of each kind,
the difference in points standing on native ground, and the land. Values are printed in points: the
weights scaled to best match power x skill; +- from 20 bootstrap refits.

Limits: the values are of creatures as this battle player plays them; no Titan; one weight for native
ground whatever the ground; additive, so a legion of many small creatures against a few large ones of
the same points shows as the small ones being worth less.

## Laptop check (25 December, 1,600 battles, 9 minutes)

Attacker won 50.7%. Largest moves from power x skill, value / points: Colossus 1.29, Archangel 1.27,
Giant 1.13 above; Ogre 0.41, Lion 0.64, Troll 0.66, Centaur 0.66, Warbear 0.71, Cyclops 0.73 below
(each +- about 0.1). Ten points on native ground: +1.2 points. The Tower costs the attacker 26 points.
Too few battles to use; the big run is queued (first machine).
