# E013 — One player keeps the Gargoyles together

Status: done (13 December), both big runs in; not adopted.

## Question (the user's theory)
With four or more players, perhaps three, if everyone else splits the
Gargoyles, is it better to keep both in one legion and muster round the
edge than to fight everyone for the centre? If so, the last player to
start could choose its split by what the others did. The opening study
drew every player's split at random, so it never measured one player
against a field that all splits.

## Method
One seat (`+o`) is forced to a split; every other seat plays the
policy's (a Gargoyle in each legion). Mulligan and first-turn 6 are the
policy's for all. `model+r`, 4 rollouts, 20,000 games a run; the seats
take turns at the players.

## Big run
[results/E013-gargoyles-big.log](results/E013-gargoyles-big.log). The
forced seat's share of wins (± 0.3):

| Players | Gargoyles split (control) | Both with the Angel | Both with the Titan |
|---|---|---|---|
| 3 | 32.8 | 26.7 (−6.1) | 29.7 (−3.1) |
| 4 | 24.4 | 20.6 (−3.8) | 22.2 (−2.2) |
| 5 | 19.4 | 16.6 (−2.8) | 17.6 (−1.8) |
| 6 | 16.2 | 13.6 (−2.6) | 15.8 (−0.4) |

## Reading
- **Against a field that splits, keeping them together loses at every
  player count**, by many standard errors except with the Titan at six
  players (level). The cost shrinks with more players, as the theory
  says it should, but does not turn into a gain.
- With the Angel it is also the split that is put out first most often
  (36.5% against 32.8% with three players).
- This differs from the opening study, where both with the Angel was
  level from four players on: there the field was mixed, so some
  neighbours had a weak split too.
- **What this cannot show:** the AI plays the kept pair as it plays any
  legion. It has no notion of mustering round the edge or of staying out
  of the centre (W-list in PLAN.md: no land has value), so the plan the
  theory rests on is not being played. The result says the split does
  not pay *for this AI*; a player that knew the edge plan might do
  better. Worth a second look once the planner values territory.

## Verdict
Not adopted: no adaptive split for the last player.

## Hidden-player check
[results/E013-gargoyles-big-hidden.log](results/E013-gargoyles-big-hidden.log):
`ai+r+h`, 6,000 games a run (± 0.6). The forced seat's share of wins:

| Players | Gargoyles split (control) | Both with the Angel | Both with the Titan |
|---|---|---|---|
| 3 | 33.4 | 27.4 | 29.1 |
| 4 | 24.1 | 20.6 | 22.4 |
| 5 | 19.4 | 16.0 | 17.7 |
| 6 | 16.0 | 13.3 | 14.6 |

The same picture with the stronger player: behind at every count, with
the Angel by more than with the Titan.
