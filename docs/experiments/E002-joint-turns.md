# E002 — Whole-turn candidates
Status: running      Date: 2026-12-12

## Question
Does the lookahead choose better when it decides a whole movement phase
at once, among whole turns, some of which change two legions' moves
together? Aimed at W1 (no plans that need two legions). It also closes a
hole E001 showed: the lookahead never compared a legion's move with that
legion simply staying, unless the planner would stop the whole turn
there.

## Change
`MasterAiConfig::joint` (0: off). `MasterAi::choose_turn`, at the first
move of a movement phase:

1. Candidates are whole turns, each played to "done moving" by the
   planner around what is forced (`complete_turn`):
   - the planner's own turn (the one to beat);
   - one legion forced to each of the planner's twelve best moves;
   - each legion the planner moves, held where it is; and nothing moving;
   - with `joint=2`: every pair of those twelve moves that are for
     different legions, forced together.
   Turns that leave the legions in the same places count once. Typically
   20 to 70.
2. All are screened on half the rollouts. The best `joint_finalists` (4)
   that came out ahead are then put to the full rollouts on fresh dice
   against the planner's turn, with the usual doubt of one standard
   error. The two stages are there because the best of sixty noisy means
   is not to be trusted (the doubt threshold was what made the lookahead
   work at all, design/history §6.4).
3. The turn chosen is kept and played out move by move.

Added the same day:

- `joint_rounds` (1): the turn chosen becomes the one to beat, and the
  search is made again with one or two *more* legions changed, so many
  times. Without it a turn can differ from the planner's in at most two
  legions, where the move-by-move lookahead can change every one.
- `joint_top` (0: off): pairs are tried only among the moves of this many
  legions, the most important first - the Titan's, then by worth plus
  what the legion is on the way to mustering (`ladder`) - each with its
  best three moves whatever the planner makes of them. A pair of Ogres is
  not worth the rollouts. (The user's suggestion: high-value stacks and
  stacks with good musters ahead first; two-stacks are speculative.)

Not in joint mode: the first turn's opening, and `--record-moves`.
`game_sim` prints how often the choice differed from the planner's turn,
and how. Cost is about the same as before (48 games: 397 and 351
processor-seconds for joint 1 and 2, against 428).

## Expectation
- `joint=1` against plain: about level or a little ahead. It searches
  roughly what the move-by-move lookahead does, plus holds, with a
  stricter test. If it is clearly behind, the two-stage test is too
  strict or half the rollouts too few to screen with.
- `joint=2` over `joint=1`: the size of the prize for pairs in self-play.
  Small is expected: self-play does not punish what pairs are for.
- On `tests/positions/ethan1`: the *ahead* turns (119, 253) should be
  found; whether the Titan still takes the bait at 1150 now that holding
  it is a candidate.

## Small run
`tools/trial.sh E002-joint "joint=1" 3000` and the same with `joint=2`
(`model+r`, 16 rollouts, three turns ahead).

Raw lines: [results/E002-joint.log](results/E002-joint.log). So far:

| Setting | Line-up | +x | plain |
|---|---|---|---|
| `joint=1` | one against two, 3,000 games | 31.4 | 32.4 / 33.3 |

Level or a little behind (± 0.9), as expected of the one-change form.
The rest are running.

On the human game (`game_sim --review tests/games/Ethan1.behemoth
--rollouts 128 --horizon 4 --x joint=N`; the turns played against the
trial player's, judged by the plain player's rollouts):

| Trial player | Red: mean gain where different | Blue: mean gain | Blue ahead / behind |
|---|---|---|---|
| plain lookahead | −15.6 | −63.5 | 2 / 11 |
| `joint=1` | +2.1 | −45.6 | 1 / 9 |
| `joint=2` | −0.6 | −49.8 | 1 / 10 |

The played turns look *better* against the whole-turn player than
against the plain one: by the plain player's rollouts, the one-round
whole-turn player chooses turns about 18 thousandths worse than the
move-by-move lookahead does. That is what `joint_rounds` is for. It finds
one of the two turns the plain lookahead missed (move 119). At move 1150
the Titan still attacks the bait though holding it is now a candidate:
that error is in the judging, not the proposing (E003).

## Big run
The queue and the rules for it are in [BIG_MACHINE.md](BIG_MACHINE.md).
Results go here:

Big machine: 192 threads, commit 8307bb9; the 200-game speed check took
12 s. Shares are of games won; the rest are draws.

**Item 1** — `tools/trial.sh E002-big-model "joint=2,joint_rounds=3,joint_top=4" 6000`
(`model+r`, 16 rollouts; ± 0.6 a seat). Raw lines:
[results/E002-big-model.log](results/E002-big-model.log).

| Line-up | +x | plain |
|---|---|---|
| one +x against two plain, 6,000 games | 33.4 | 31.7 / 32.5 |
| two +x against one plain, 6,000 games | 32.5 / 32.8 | 32.4 |

Level in both line-ups: no seat is two standard errors from a third. The
stop rule (+x behind in both) does not apply, so the queue goes on.
Changes per whole-turn decision: one legion's move 0.41, a legion held
0.23, two legions' moves 0.15.

**Item 2** — `tools/trial.sh E002-big-hidden "joint=2,joint_rounds=3,joint_top=4" 3000 ai+r+h`
(hidden, playout estimates, 16 rollouts; ± 0.9 a seat). Raw lines:
[results/E002-big-hidden.log](results/E002-big-hidden.log).

| Line-up | +x | plain |
|---|---|---|
| one +x against two plain, 3,000 games | 33.2 | 31.4 / 33.2 |
| two +x against one plain, 3,000 games | 34.5 / 33.6 | 29.6 |

The lone +x seat is level (33.2); the lone plain seat is behind a third
by 3.7 points, about four standard errors. So one half of the keep rule
is met and the other is not. Changes per decision: one legion's move
0.40, a legion held 0.21, two legions' moves 0.14.

**Item 3** — `tools/trial.sh E002-big-hidden-plain "joint=2,joint_rounds=3" 3000 ai+r+h`
(item 2 without `joint_top`; ± 0.9 a seat). Raw lines:
[results/E002-big-hidden-plain.log](results/E002-big-hidden-plain.log).

| Line-up | +x | plain |
|---|---|---|
| one +x against two plain, 3,000 games | 33.2 | 31.3 / 33.6 |
| two +x against one plain, 3,000 games | 32.0 / 32.5 | 32.7 |

Level in both line-ups. Beside item 2, the lone +x seat is the same
(33.2 both) and the lone plain seat is 32.7 here against 29.6 with the
ranking: a difference of 3.1, about two and a half standard errors of a
difference (1.2). Changes per decision: one legion's move 0.27, a legion
held 0.21, two legions' moves 0.22.

**Item 4** — `tools/trial.sh E002-big-64 "joint=2,joint_rounds=3,joint_top=4" 2000 ai+r+h --rollouts 64 --horizon 4`
(± 1.05 a seat). Raw lines:
[results/E002-big-64.log](results/E002-big-64.log).

| Line-up | +x | plain |
|---|---|---|
| one +x against two plain, 2,000 games | 34.2 | 30.2 / 32.6 |
| two +x against one plain, 2,000 games | 34.5 / 33.1 | 30.4 |

The same shape as item 2: the lone +x seat is level (0.9 over a third,
under one standard error); the lone plain seat is 2.9 behind a third,
2.8 standard errors. Changes per decision: one legion's move 0.46, a
legion held 0.24, two legions' moves 0.17.

## Verdict
