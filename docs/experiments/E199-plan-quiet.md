# E199: the empty-board growth policy decides quiet moves (`plan_quiet`)

Step 1 of [PLAN_DEC31.md](PLAN_DEC31.md). From E198: the empty-board plan's best move (`planned_growth`) is a person's
quiet move 74% of the time and the AI's 65%. As a credit in the lookahead the plan changed few moves (E185, E186:
level). Here it decides.

## What the setting does

`plan_quiet=N` (N musters ahead; 0: off). In `choose_move`, before the lookahead: a legion of the mover's under seven
high, not yet moved, with **no attack on offer**, takes the free move the plan values most, if that beats staying by
0.5% and the risk gate lets it. Every player, the lookahead's simulated ones too (those change only the opponent's
simulated reply: the horizon is one player-turn). Not while a whole turn the search accepted is being carried out.

- `plan_risk=R`: the move is refused if a heuristic chance of being beaten on the land next turn passes R (1: never).
  A heuristic, not a probability: strength ratio, reach from the board before the move, enemies independent.
  `plan_risk=0` is the first form (no enemy of 0.8 of its worth within two moves), which hardly fired.
- `plan_muster=1`: the muster is the plan's own pick on the land.
- `plan_line=S`: the plan's scale on Warbear, Minotaur, Giant, Dragon, Colossus (default 1.5, E198's best fit).
- Fixed: discount 0.9. Not enforced: the plan's "stay", its split at seven.

## Checks before the trial (the laptop)

Saved games, at a person's 1,690 quiet decisions (30 games; in-sample for the plan's settings):

| Player | Titan's legion: lands where the person did | Others | Its move is the plan's best (Titan / others) |
|---|---|---|---|
| The GUI's player | 68.7% | 67.1% | 68.9% / 64.6% |
| `plan_quiet=6` (risk 0, first form) | 67.5% | 64.7% | 71.5% / 66.1% |
| `plan_quiet=6,plan_risk=0.1` | 72.9% | 67.3% | 80.1% / 72.0% |
| `plan_quiet=6,plan_risk=0.25` | 74.6% | 67.0% | 82.1% / 72.9% |
| `plan_quiet=6,plan_risk=1` | 76.6% | 69.1% | 88.9% / 81.7% |

(Run before the fix that keeps the override out of an accepted turn, and before `plan_muster`.)

Time, six games at `--rollouts 8` on six threads: 236 s without (54 player-turns a game), 128 s with risk 0.25 (67),
132 s with risk 1 (70). No cost; the override saves a search. The `+x` seat won none of those six with it and one
without: six games, no evidence, but the trial's stop rule (three errors behind) is to be left on.

That the settings act, and that `plan_quiet=0` gives no differing game: see Results, "the laptop".

## Test (game trials; 2.5 hours a variant, 5 with seed 9)

    TRIAL_CHUNKS=2 tools/trial.sh E199-a "plan_quiet=6,plan_risk=0.25" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E199-b "plan_quiet=6,plan_risk=0.25,plan_muster=1" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E199-c "plan_quiet=6,plan_risk=1" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E199-d "plan_quiet=6,plan_risk=0.25,plan_muster=1,plan_line=1" 1000 ai+r+h

and each again with `-s9` in the name and `--seed 9`, unless its first run was stopped as behind.

Record for each: both line-ups by seat, seconds a game, mean length; and, if the logs give musters by creature, how
many Minotaurs, Warbears, Dragons, Giants, Behemoths and Serpents the `+x` and the plain seats mustered a game.

### The four-way test (third machine; about 4 hours)

The first use of `CONT` in `flagged_playon.sh` (PLAN_DEC31 step 2): from positions where the plan's move and the
default's differ, each is played on twice, with the mover's seat continuing as the default player and as the plan's.

    S="plan_quiet=6,plan_risk=0.25,plan_muster=1"
    d=train/data/diverge/E199-4way; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "$S" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 CONT="$S" tools/flagged_playon.sh E199-4way 30 --threads 6

Record the mining count, stages and median turn, and the log's "four-way" line: the first move's effect with the
baseline continuing and with the plan continuing, the continuation's effect after each first move, and the
interaction with its error. A first move that is level alone and ahead with its continuation is the explanation
offered for the level play-ons of E113, E133 and E172; this is its first direct test.

## What would mean what

Smallest gain worth having: 2 points (what 2,000 games a line-up over two seed sets can see at two errors is 3).

- A variant two errors ahead over both seed sets: confirmed at twice the games; then the plan's "stay" is enforced.
- All level: inconclusive for commitment in general, and this movement policy is not funded further; the four
  variants say which part mattered (a against c: the gate; a against b: the muster; b against d: the centre scale).
- Behind: the same, and the musters by creature say whether the legions reached their lines and lost anyway (the
  finding of E183) or never reached them.
- In no case does this decide step 3 of the plan (whole-turn candidates).

## Results

### The laptop (31 December, the build with the accepted-turn fix and `plan_muster`)

`--diverge`, 12 games at `--rollouts 8`: `plan_quiet=0` differs in 0 of 12; `plan_quiet=6,plan_risk=0.25` in 12 of 12
(first difference at Move); with `plan_muster=1` in 12 of 12 (first difference at Muster in 22 of 24 lines: the plan's
muster differs from the muster rule's from the opening). Tests pass.

### Second machine: variants c and d

Build `af87c4e`, tests passed, a six-game check of variant d's settings at `--rollouts 8` ran clean, `TRIAL_CHUNKS=2`.
Numbers only.

| Run | Line-up | Games | Wins by seat (%) | Lone seat | s a game (wall) | Mean length |
|---|---|---|---|---|---|---|
| `E199-c` (`plan_quiet=6,plan_risk=1`), usual seeds | `+x,plain,plain` | 500 of 1,000 | 22.8 / 37.8 / 37.2 | `+x` 22.8 +- 2.1, 4.6 errors under 32.5 | 5.7 | 68 player-turns |
| | `+x,+x,plain` | not played | | | | |
| `E199-d` (`plan_quiet=6,plan_risk=0.25,plan_muster=1,plan_line=1`), usual seeds | `+x,plain,plain` | 1,000 | 26.4 / 36.4 / 34.6 | `+x` 26.4 +- 1.5, 4.1 errors under 32.5 | 4.3 | 70 |
| | `+x,+x,plain` | not played | | | | |

`trial.sh` stopped `E199-c` as behind after its first part of 500 games (2,878 s). No margin, and no seed 9 run, as
the block says. The trial logs do not give musters by creature (wins, put out, first out and length only), so the
count of Minotaurs, Warbears, Dragons, Giants, Behemoths and Serpents is not recorded.

`E199-d` played its whole first line-up (27.4 after 500 games, 26.4 after 1,000; 4,340 s) and `trial.sh` then ruled it
behind, so the second line-up was not played: no margin. The `+x` seat was first out in 38 to 40% of games, the plain
seats in 28 to 32% (in `E199-c`: 43% against 25 and 32%).

Seed 9 for `E199-d`: not run. My script looked for the words "stopped early", which `trial.sh` prints only when it
stops inside a line-up, so it started the seed 9 trial at 05:45 UTC; I stopped it a minute later, unfinished and
unrecorded, since the block says no seed 9 after a trial stopped as behind. Both variants are done.

### Big run (first machine: a and b)

Build 8d55880, 31 December. Every seat `ai+r+h`; 1,000 games a line-up in two parts (`TRIAL_CHUNKS=2`), the stop rule
on. Even is about 32.5; one share is ± 1.49.

| Trial | Line-up | Wins by seat | Lone seat's share | Seconds a game | Mean length (player-turns) |
|---|---|---|---|---|---|
| `E199-a` (`plan_quiet=6,plan_risk=0.25`), usual seeds | `+x,plain,plain` | 24.4 / 39.4 / 32.8 | 24.4 ± 1.49 (the `+x` seat) | 3.9 | 71, 69 |
| `E199-a`, usual seeds | `+x,+x,plain` | not played | | | |
| `E199-b` (`plan_quiet=6,plan_risk=0.25,plan_muster=1`), usual seeds | `+x,plain,plain` | 23.0 / 39.6 / 33.6 (500 of 1,000 games) | 23.0 ± 2.10 (the `+x` seat) | 4.1 | 69 |
| `E199-b`, usual seeds | `+x,+x,plain` | not played | | | |

`E199-a`: stopped by `trial.sh` as behind after the first line-up (the lone `+x` seat 8.1 below even, 5.4 errors;
27.2 and 21.6 in the two parts), so the second line-up was not played and seed 9 is not run. The `+x` seat was
first out in 39.5% of games (plain seats 27.9% and 32.6%) and, when put out, at player-turn 57 on average in
both parts (plain seats 58 to 61). 03:38 to 04:43 UTC.

`E199-b`: stopped by `trial.sh` as behind after its first part of 500 games (the lone `+x` seat 9.5 below even, 4.5
errors), so the rest was not played and seed 9 is not run. The `+x` seat was first out in 38.8% of games (plain seats
27.2% and 34.0%) and, when put out, at player-turn 55 on average (plain seats 61 and 58). 04:44 to 05:18 UTC.

The logs do not give musters by creature, so those counts are not recorded.

A slip of mine: my chain script looked for the wrong words in the log and started `E199-a-s9` at 04:43; I killed it
a minute later with no games reported and removed its log.

## Verdict

**Behind in all four forms (31 December): the lone `+x` seat at 24.4, 23.0, 22.8 and 26.4 against 32.5 even**, each
four to five errors under and stopped by the trial's own rule. `plan_quiet`, `plan_risk`, `plan_muster` and
`plan_line` are deleted; the study tools (`--plan-study`, `--review-centre --discount`) stay.

What this does and does not show:

- **Shown:** taking the empty-board plan's best move for a legion with no attack on offer costs about 8 points, with
  the risk gate (a, b, d) or without it (c), with the plan's muster (b, d) or the default's (a), with the centre line
  scaled or not (d). The seat is first out in 39% of games against 27 to 33%: the plan walks legions to where they
  are caught, and the gate (worth, pre-move board, one turn) does not stop it.
- **Shown about method:** the saved-game check passed (agreement with the person's quiet moves rose from 68.7 to
  74.6% for the Titan's legion) and the games lost by 8 points. Agreement with a person's moves on a measure that
  cannot see the other legions is not evidence of strength, and is not to be used as a gate again.
- **Not shown:** that following a multi-turn intention cannot pay. The plan's "stay", its split at seven and a risk
  check on the board after the move were never built (see "known gaps"). But a loss of 8 points is far from a
  near-miss those could close, so no further form of the override is to be built without a new reason.
- The four-way test (third machine) is withdrawn: with the continuation itself worth -8 in games, which half of it
  loses is not worth four hours.

