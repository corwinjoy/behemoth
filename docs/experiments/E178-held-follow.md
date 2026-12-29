# E178: does a seven held to strike make the attack?

E173 has never holding (`split_strike=0`) +2.7 +- 1.7 ahead of holding for a prize of 20 or more; E169 had +3.3 +- 2.2
against the hold without a threshold. A play-on measures the hold as the AI continues it, and nothing commits the held
seven to the attack (E172: a prepared attack made in 0 of 192 games). A count, not a trial.

- If the held seven seldom attacks when the roll lets it: the rule has not been tested as meant. Build the
  follow-through and test the two together.
- If it usually attacks and holding still loses: the hold costs games as built; off for the trial player.

## Results

First machine, 29 December, 11:21 to 11:55 UTC. Build 58ad87e (the faster
build; the default player has `split_each=1,split_doubt=3` and
`split_prize=20`), tests pass.

Mining as queued (`split_strike=0`, 400 games, seed 3; 1,601 s): 320 games
differed, and in 315 of them the default keeps whole a legion that
`split_strike=0` splits. 48 of the 315 were drawn as
`tools/flagged_playon.sh` draws with `SPREAD=1`; every held legion is a
seven. 8 games from each with the default's choice forced: 384 games.

    python3 tools/held_follow.py train/data/diverge/E178-strike0

**What was run instead of the block's command.** `--verbose` plays one game
a run whatever `--games` says, so the 8 games of a position are 8 runs on
seeds 7 to 14. Each run is stopped six player-turns on (`--turns`), which
covers the turn of the hold and its owner's next turn; nothing later is
counted. The games took two minutes in all.

| | The turn of the hold | The owner's next turn |
|---|---|---|
| Held legions followed | 384 | 367 |
| of them still seven high | 384 | 328 |
| (a) attacked an enemy legion | 79 | 13 (12 of the sevens) |
| (b) of those, one holding a Titan | 38 | 5 |
| (c) won the battle | 73 | 12 |
| (d) split without having attacked | 0 | 237 (all sevens) |
| (e) stayed whole and did not attack | 305 | 117 (79 of the sevens) |
| (f) attacked first, between the two turns | | 14 (8 of them lost there) |

- The 367 followed into the next turn are the 384 less 6 that lost their
  attack on the turn of the hold, 8 that lost when attacked first, 2 whose
  owner had no further turn before the stop, and 1 game that ended on that
  turn.
- One legion attacked on both turns; 12 attacked on the next turn only. So
  91 of the 384 held sevens attacked on one of the two turns.
- Of the 328 still seven high at the owner's next turn: 12 attacked, 237
  split, 79 stayed whole without attacking.
- (c) counts the attacker's legion standing on the land afterwards, so it
  includes a defender that fled.
- (e) includes 3 legions on the turn of the hold and 2 on the next whose
  Angel was summoned to another legion's battle; they are otherwise whole.
- The 39 followed legions under seven high at the next turn (after their
  attack, or after being attacked): 1 attacked, 38 did not.

**What could not be had.** `--verbose` prints the legions at the start of
each player-turn and each engagement with both legions' contents; it does
not print the roll or which enemy legions the roll let a legion reach. So
"of the turns where some attack was open to it, how many it took" is not
counted. `--record-attacks` does not hold it either (it records attacks
made and turns, not attacks declined), and `--record-moves` was not tried.

The per-game lines are in `docs/experiments/results/E178-held-follow.log`.
No verdict.
