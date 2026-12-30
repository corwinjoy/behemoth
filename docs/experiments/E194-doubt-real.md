# E194: the doubt margins made real (`doubt_alt`, `doubt_floor`)

**The fault (found 30 December while building E190).** A marked move (the Titan's own attack, an attack on a Titan's
legion, an attack the estimate calls lost) must beat the alternative by `N x` the lookahead's standard error. Two
things stop that from acting:

1. The whole-turn search keeps as finalists only turns that screened ahead of the turn in hand. When the turn in hand
   holds the marked attack and no unmarked turn screened ahead, there is nothing to measure the margin against, and the
   attack stands. `doubt_alt=1`: the best unmarked turn of the screening joins the finalists anyway.
2. The rollouts of two turns share dice, so the error of their difference is small and often exactly 0, and N times 0
   is 0. `doubt_floor=f`: for a marked move the error is taken as at least f (in shares of a win; 0.01 is one point).

The GUI's player has `titan_doubt=2,prey_doubt=1,lost_doubt=3`; the trial player has none of them. The test is head
to head: those three margins as the baseline on both sides, and the fix on top.

On record: the margins themselves were level in games (E091, E092 Titan attack; E128 prey; E160 lost attacks,
+2.3 ± 2.1 on the usual seeds). Those measured the margins as they then acted.

## Laptop checks

Build and unit tests pass. 24 quick games (`--rollouts 8`), the three margins as the baseline on both sides: the
baseline against itself 0 differ; `doubt_alt=1` 23 of 24; `doubt_floor=0.01` 23 of 24; both 24 of 24. So each acts in
nearly every game, which itself shows how seldom the margins acted before.

## Test (two position tests, about 2 hours each)

    B="titan_doubt=2,prey_doubt=1,lost_doubt=3"
    d=train/data/diverge/E194-alt; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --base-x "$B" --x "$B,doubt_alt=1" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E194-alt 30 --threads 6 --base-x "$B"
    d=train/data/diverge/E194-floor; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --base-x "$B" --x "$B,doubt_floor=0.01" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E194-floor 30 --threads 6 --base-x "$B"

Report for each: the count that differed, by stage, the median turn, the mean with its error, and the positions beyond
14 either way.

If the mining shows 300 or more of 400 differing at a median turn of 15 or under, say so: a game trial is then the
better test and the laptop will write one.

**What would mean what.** Ahead by two errors: the fix goes into the GUI's player and the three margins are tried
again as a default. Level: the margins stay as they are (the fix is deleted). Behind: the margins as written are too
strong once they act; say so to the user, since the GUI's player has them.

## Results

### Big run (first machine)

Build 5a88e84, 30 December. Both settings head to head on the baseline `titan_doubt=2,prey_doubt=1,lost_doubt=3`
(`--base-x` in the mining and in the play-on), 400 games mined on `--seed 3`, 48 positions drawn with `SPREAD=1`,
30 games either way. The mean's error is from the positions' spread.

| Setting | Games of 400 that differed | Stage | Median turn (all / played) | Mean difference | Ahead by >14 | Behind by >14 | Mining, play-on |
|---|---|---|---|---|---|---|---|
| `doubt_alt=1` | 372 | 358 Move, 13 Split, 1 Flee | 16 (3 to 56) / 15 | +3.69 ± 1.71 over 47 positions | 8 | 2 | 488 s, 18,178 s |
| `doubt_floor=0.01` | 385 | 309 Move, 76 Split | 19 (4 to 53) / 18 | +1.11 ± 1.66 over 48 positions | 4 | 4 | 207 s, 7,592 s |

`doubt_alt=1`:

- **47 positions, not 48.** One position (g2) is left out. Its baseline arm ran for 5 hours on one thread after the
  other 47 positions had finished (the last at 16:22 UTC), and I stopped that one process by hand at 19:32 UTC so the
  block could go on. Its `doubt_alt` arm had finished at 93.3; with no baseline share there is no difference for it.
  The log's own last line ("mean over 48 positions … +5.56") counts g2 as +93.3 and is wrong; a note in the log says
  so. The play-on time above is mostly that wait.
- **The mining rule.** 372 of 400 differ, at a median turn of 16. That is over the 300 games but one turn past the
  rule's median of 15, so by the rule as written it stays a position test.
- Furthest ahead: g12 +33.4 (turn 9), g227 +23.4 (turn 24), g177 +23.3 (turn 8). Furthest behind: g51 -30.0
  (turn 13), g210 -16.7 (turn 12), g266 -13.4 (turn 7). Four positions came out exactly level.

`doubt_floor=0.01`:

- All 48 positions played in full.
- **The mining rule.** 385 of 400 differ, at a median turn of 19: over the 300 games, past the median of 15, so a
  position test by the rule.
- Furthest ahead: g255 +30.0 (turn 13), g399 +23.3 (turn 35), g142 +23.3 (turn 20). Furthest behind: g271, g228 and
  g176, each -20.0 (turns 12, 14, 18). Six positions came out exactly level.

## Verdict

**`doubt_alt`: ahead, +3.69 +- 1.71 over 47 positions** (30 December). On in the GUI's player (`strong()`); the margins
as a default are E197. `doubt_floor` is still running.

**`doubt_floor`: level, +1.11 +- 1.66 over 48 positions** (4 ahead, 4 behind; 385 of 400 games differ, median turn 19).
Deleted. The block is done.
