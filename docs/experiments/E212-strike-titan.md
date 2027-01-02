# E212: a seven held for an enemy Titan two moves away

31 December 2026. The user's snapshot (`tests/positions/hand/titan-hold-135.behemoth`, round 11): Green's seven on 135
(two Behemoths, three Cyclops, Titan, Warlock) is advised to shed two Cyclops. Red's Titan legion stands on 33, two
moves off. Played out 60 times, the seven wins that attack in 95% and kills the Titan in 98%; the five wins 65% and
loses its own Titan in 17%. Over the next two rolls the seven can stand on 33 about 39% of the time, if Red stays.

## On record

E179: the two-turn hold for **any** enemy, -1.8 +- 1.8 over 48 positions, deleted, "not to be rerun without
follow-through that changes how often the attack is open". E178: of 384 held sevens, 13 attacked a turn later.
This differs in two ways: it holds only for a **Titan's** legion (the prize is a player), and the held seven is sent
towards it (the planner's hunt credit, at weight 1, for a seven).

## The setting

`strike_titan` (off; `--x strike_titan=0.25`). In `choose_split`: a seven stays whole if an enemy Titan's legion is out
of reach this roll, the seven's chance against it is over `split_strike` and the five's is not, and the chance of
standing on it after the seven's next two rolls is at least the setting. In `rank_moves`: a seven gets the hunt
credit for lands from which a roll reaches a Titan's legion it beats.

Laptop: the planner splits in the snapshot by default and holds with it at 0.25 and at 0.1. In 24 self-play games at
8 rollouts, 22 differ (the hunt credit moves sevens in most games).

## Test

A rule at the split, with a follow-up over the next two turns: a position test with the setting kept on for the
mover (`CONT`), about 4.5 hours.

    d=train/data/diverge/E212; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "strike_titan=0.25" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 CONT="strike_titan=0.25" tools/flagged_playon.sh E212-strike-titan 30 --threads 6

Record: how many of 400 differed, at which stage, the median turn; the mean difference with its error for the first
move alone and with `CONT` on (the `cont-diff` column), the four-way line, and the positions beyond 14 either way.
If 300 or more differ with a median turn of 15 or under, say so: the laptop will then queue a game trial instead of
reading the play-on as the verdict.

## What would mean what

`CONT` on, ahead by two errors over 48 positions: a candidate, to be confirmed. Level or behind: E179 again; the
setting goes, and the snapshot stays a case where a person holds and this AI cannot make the hold pay.
The trial is a mirror: the defending Titan's owner is the same AI and may simply walk away.

## Results

Third machine, build afe7d78, 192 threads; ctest passes.

**Mining** (400 games, seed 3, `strike_titan=0.25`, 241 s): **398 of 400** differ: Move 308, Split 90; median turn
**14** (7 to 53). **That is 300 or more with a median turn of 15 or under**, the mark the Test section names for a
game trial. The play-on runs on as written meanwhile.

**Four-way play-on, 48 positions** (30 games each of four ways, seed 7, `--threads 6`), in two halves of 24 as in
E201: the first 24 of the `SPREAD=1` draw (`results/E212-strike-titan.log`, 16,587 s), then lines 25 to 48 of the same
draw from a list of their own (`results/E212-strike-titan-b.log`, 14,667 s; `train/data/diverge/E212-b`, links to the
same saves). Of the 48, 36 at Move and 12 at Split; median turn 13 (8 to 36).

| | First 24 | Second 24 | All 48 |
|---|---|---|---|
| First move alone (plain continuation) | -0.28 +- 2.42 | -3.07 | **-1.67 +- 1.63** |
| With `CONT` on (`cont-diff`) | -0.12 +- 2.57 | -2.09 | **-1.11 +- 1.77** |
| `CONT` after the alternative | -2.50 | +0.00 | -1.25 |
| `CONT` after the suggestion | -2.35 | +0.98 | -0.69 |
| Interaction | +0.15 +- 3.18 | +0.98 +- 2.22 | **+0.57 +- 1.92** |

First move alone: 3 positions ahead and 5 behind by more than 14, 7 exactly level. With `CONT`: 3 ahead, 7 behind.
Furthest ahead (first move; with `CONT`): g309 +26.6 (+10.0), g183 +20.0 (+13.3), g252 +20.0 (+10.0); furthest behind:
g53 -26.6 (-16.7), g251 -23.3 (-3.3), g124 -20.0 (-23.3). (The script's "mean over 25 positions" lines count the
four-way line as a position; the figures here are over the position lines only.)

Count times mean: 398 x -1.11 / 400, about -1.1 points a game with `CONT` on. Timing: mining 4 minutes, play-on
8.7 hours. Third machine, 1 January 07:35 to 16:21 UTC.

(the big machine's numbers)

## Verdict

**Not a gain; to be deleted** (1 January). 48 positions: the hold's first move -1.67 +- 1.63, and -1.11 +- 1.77 with
the setting also on for the follow-up moves (interaction +0.57 +- 1.92). It changes the choice in 398 of 400 games
(median turn 14), so it is not rare, and it does not pay even when the seven is then sent at the Titan. With E179
(any enemy two moves off: -1.8 +- 1.8) the two-turn hold has now lost in both forms.
