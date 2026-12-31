# E206: how much of the judge is a count of points?

31 December 2026, a quick check at the user's suggestion. Not a trial of play.

## Question

A person's evaluation: total the points in your legions, the Titan's legion's pieces at about 3x (and the Titan
itself more). How does that predict the winner beside the judge's network?

## Test

`train/.venv/bin/python train/simple_eval.py train/data/att`: each living player's count, raised to one fitted
power, as a share of the living players' (the form of the judge's own answer); log-loss against the winner on the
held-out tenth of the games (the split of `train/standing_net.py`). Recorded three-player games of 1 December.

## Results

All 98,875 games (230,988 held-out positions):

| Evaluation | Held-out log-loss |
|---|---|
| Knowing nothing | 0.9167 |
| The Titan's legion alone | 0.8813 |
| Points in all legions | 0.7858 |
| Titan's legion at 2x / 3x / 5x | 0.7789 / 0.7769 / 0.7801 |
| 3x, plus the score | 0.7843 |
| 3x, the Titan itself 2x / 3x more | 0.7744 / 0.7741 |
| 4x, the Titan itself 2x / 3x more | 0.7745 / 0.7739 |

The first 30,027 games (the whole set does not fit the laptop's GPU), with the network fitted on them for three
epochs:

| Evaluation | Held-out log-loss |
|---|---|
| Knowing nothing | 0.9201 |
| Points in all legions | 0.7911 |
| Titan's legion at 3x | 0.7819 |
| 3x, the Titan itself 2x more | 0.7789 |
| The network (legions, musters open where they stand, terrain, reach between legions) | 0.7559 |

## Verdict

The count with the Titan's legion at 3x and the Titan doubled gives 86% of the network's gain over knowing nothing
(0.141 of 0.164). 3x is the best plain multiple. What the network adds is 0.023: where legions stand, what they can
muster there and who can reach whom. A fit statistic, not a result about games (five better fits were level or
behind in play); the network here is a three-epoch fit on 30,027 older games, not the built-in one.
