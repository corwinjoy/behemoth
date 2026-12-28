# E158: do the flagged attacks and splits pay when played on

The block is in `BIG_MACHINE.md`. Second machine, build `56bacdf`, ctest passed, started 27 December
11:58 UTC. Run as written: `tools/flagged_playon.sh E158-playon 1000`. No verdict here.

## Results: all six positions (second machine, build `56bacdf`)

Each share is the mover's wins over 1,000 games (seed 7) with the default player in every seat; a share
has an error of up to 1.6 points and a difference 2.2. Seconds are from the time each line appeared, for
the position's two runs together.

| Position | Suggested (flagged) | Alternative | After the suggestion | After the alternative | Difference | Seconds | s a game |
|---|---|---|---|---|---|---|---|
| `2026-12-19T16-10-27` | Red 40 (Cyclops Gargoyle Gargoyle) attacks 140 | Done moving | 15.8 | 11.0 | **+4.8** | 7,546 | 3.8 |
| `2026-12-22T19-40-41` | Green 120 (Cyclops Cyclops Cyclops Ranger) attacks 21 | Move to 116 | 58.7 | 67.4 | **-8.7** | 6,035 | 3.0 |
| `2026-12-10T22-38-41` | Green 134 (Angel Centaur Centaur Centaur Cyclops) attacks 130 | Move to 37 | 31.8 | 35.0 | -3.2 | 9,028 | 4.5 |
| `2026-12-03T19-52-46` | Red 500 splits off Centaur Centaur | Done splitting | 30.7 | 30.2 | +0.5 | 11,079 | 5.5 |
| `2026-12-16T20-34-46` | Green 6 (Titan's legion: Centaur Centaur Gargoyle Lion Lion Lion Titan) splits off Centaur Centaur | Done splitting | 38.6 | 30.2 | **+8.4** | 8,977 | 4.5 |
| `2026-12-22T19-20-02` | Green 125 (Angel Cyclops Cyclops Lion Lion Lion Ranger) splits off Lion Lion | Done splitting | 47.9 | 45.9 | +2.0 | 9,195 | 4.6 |

Mean over the six: +0.63 (each +- 2.2, so the mean +- 0.9). By kind: the three attacks +4.8, -8.7, -3.2
(mean -2.4 +- 1.3); the three splits +0.5, +8.4, +2.0 (mean +3.6 +- 1.3). The run took 51,860 s (14.4 hours),
11:58 UTC 27 December to 02:22 UTC 28 December.

## For the laptop: an engine bug the user found while reading this (not fixed here)

**A defender that wins because the attacker concedes gets no reinforcement.** The user's reading of the
rules (14.2): the defender is still entitled to one. In `engine/game.cpp`, `GameAction::Concede`:

    settle(s, by_attacker ? s.defender : s.attacker, points, !by_attacker, false);

The last argument is `may_reinforce`, and it is `false` on both branches. A fought battle the defender
wins passes `victor == s.defender` there (the `settle` call after the battle), so that case is right,
whatever round the battle ends in. The change that would follow the rule is `by_attacker` in place of
the last `false`; `settle` and `advance` already check that the legion has not mustered and has
something to muster. Not made here: `engine/` is the laptop's.

It does not touch any trial: the AI never concedes (`ai/master_ai.cpp` returns `Fight` at both concede
stages), so the case arises only when a person attacking in the GUI concedes.

The user's view of the Marsh 140 attack, for whoever reads the +4.8 above: a good defender gives up its
two Gargoyles first and loses almost nothing, takes 42 points and musters, so the attack should not
pay; if it pays here it may be because the AI defends worse than that. Which of the defender's
creatures die in that battle has not been counted.
