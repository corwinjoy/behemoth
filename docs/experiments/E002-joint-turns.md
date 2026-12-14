# E002 — Whole-turn candidates
Status: on by default     Date: 2026-12-12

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

| Setting | Line-up (3,000 games, ± 0.9) | +x | plain |
|---|---|---|---|
| `joint=1` | one against two | 31.4 | 32.4 / 33.3 |
| `joint=1` | two against one | 31.1 / 30.5 | 35.8 |
| `joint=2` | one against two | 31.5 | 31.7 / 33.9 |

One round is **worse** than the move-by-move lookahead: with `joint=1`
the lone plain seat wins 35.8, 2.7 standard errors over a third, and
pairs alone (`joint=2`) do not mend it. A turn that may differ from the
planner's in one or two legions is a narrower search than the one it
replaces. The remaining laptop runs were stopped when the big machine
turned out to do 6,000 games in two and a half minutes.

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

**Item 5** — not run yet: put off to the end of the queue at the user's
word (13 December), to be run after items 6 to 11 with whatever settings
they favour. The command works as written. A 192-game probe of its first
line-up (run directly, not through `tools/trial.sh`, so not in the
results log) took 3,365 s on 192 threads, about 18 s of wall time a game
by throughput, and estimated 10.4 million battle line-ups; its shares
(+x 37.5, plain 28.6 / 31.8) are ± 3.4 a seat and show nothing. The full
run was started and stopped by hand 57 minutes into its first line-up;
[results/E002-big-strong.log](results/E002-big-strong.log) has only its
heading. At the probe's rate the item is 8 to 10 hours here.

**Item 5 by positions** (14 December, at the user's word, in place of
the whole-game run) — the strong player with and without
`joint=1,joint_rounds=3,joint_top=4`, on positions mined from self-play
(`game_sim --mine`, one movement phase a game, rounds 11 to 15):

`MINE_OPTS="--strong --rollouts 128 --horizon 4" MINE_X=joint=1,joint_rounds=3,joint_top=4 tools/mine.py 300 OUT POSITIONS`

Each player's turn is taken (4 samples); where the two differ, both are
played out 300 games by `ai+r` and the mover's share of wins compared.
Stopped by hand after 967 of 1,595 positions, the average level and not
moving. Raw lines: [results/E002-strong-positions-300.log](results/E002-strong-positions-300.log).

| | |
|---|---|
| Positions | 967 |
| The same turn | 574 |
| A different turn | 393 |
| Mean change in the mover's share, where different | +0.10 ± 0.29 |
| Up / down | 183 / 199 |
| 8 points or more and over two standard errors | 41 (24 up, 17 down) |

The spread of the changes (5.7 points) is wider than 300 games' noise
(about 3.8), so some single positions do move, both ways; the widest are
g19 (−30.0), g385 (−19.7), g9 and g934 (+15.0 each). None of these was
verified with more games. Limits: the playouts are by `ai+r`, not the
strong player, with every legion seen; the positions are the standard
player's own mid-game ones; a first run with `--strong` after `--x`
compared the strong player with itself and was thrown away.

The same question on the labelled Ethan1 positions (`tools/bench.py 192`,
five positions, share of turns that are a wanted one):

| Player | All five | behind-499 | behind-578 |
|---|---|---|---|
| Default | 66 | 20 | 15 |
| Default, `joint=2,joint_rounds=3,joint_top=4` | 71 | 32 | 26 |
| `--strong` | 60 | 0 | 0 |
| `--strong`, `joint=2,joint_rounds=3,joint_top=4` | 73 | 67 | 0 |
| `--strong`, `joint=1,joint_rounds=3,joint_top=4` | 65 | 27 | 0 |

The other three positions (1135, 308, 342) are at or near 100 for every
player. These scores were not logged to a file.

**Item 6** — `tools/trial.sh E002-confirm "joint=2,joint_rounds=3,joint_top=4" 12000 ai+r+h --seed 2`
(item 2 again, four times the games, other dice; ± 0.43 a seat). Raw
lines: [results/E002-confirm.log](results/E002-confirm.log).

| Line-up | +x | plain |
|---|---|---|
| one +x against two plain, 12,000 games | 33.8 | 31.3 / 32.5 |
| two +x against one plain, 12,000 games | 33.4 / 32.9 | 31.3 |

The lone plain seat is behind a third by 2.0, between four and five
standard errors (item 2 had 3.7 behind); the lone +x seat is 0.5 over a
third, about one standard error: level by the rule as written. Two
things to weigh on the laptop side, not settled here. The shares sum to
97.6 (2.4% of games drawn), so an even seat's share is nearer 32.5 than
33.3: against that the lone +x seat is 1.3 over (three standard errors)
and the lone plain seat 1.2 under. And the second seat has been the
lowest in every one-against-two run with these players (31.4, 31.3 in
item 3 without the ranking, 30.2, 31.3 here), while the lone +x always
sits first and the lone plain third: a run with every seat plain would
show whether the seats are even. Changes per decision: one legion's move
0.39, a legion held 0.21, two legions' moves 0.14.

**Item 7** — `tools/trial.sh E002-confirm-64 "joint=2,joint_rounds=3,joint_top=4" 8000 ai+r+h --rollouts 64 --horizon 4 --seed 2`
(item 4 again, four times the games, other dice; ± 0.53 a seat). Raw
lines: [results/E002-confirm-64.log](results/E002-confirm-64.log).

| Line-up | +x | plain |
|---|---|---|
| one +x against two plain, 8,000 games | 33.5 | 32.6 / 31.6 |
| two +x against one plain, 8,000 games | 33.8 / 32.9 | 30.7 |

As item 6: the lone plain seat is behind a third by 2.6, five standard
errors (item 4 had 2.9); the lone +x seat is 0.2 over a third, level.
Draws are 2.3 to 2.6% here too. The second seat is not the lowest in
this run (32.6 against the third's 31.6), which goes against the seat
pattern noted under item 6. Changes per decision: one legion's move
0.46, a legion held 0.25, two legions' moves 0.16.

**Item 8** — `for t in 2 3 6 8; do tools/trial.sh E002-top "joint=2,joint_rounds=3,joint_top=$t" 6000 ai+r+h; done`
(how many legions to rank in; 6,000 games a line-up, ± 0.6 a seat). Raw
lines: [results/E002-top.log](results/E002-top.log). The rows for 4 and
for no ranking are items 6 and 3, for comparison.

| `joint_top` | Lone +x | Lone plain | The pair of +x | Pairs changed a decision |
|---|---|---|---|---|
| 2 | 33.2 | 31.3 | 32.6 / 33.4 | 0.04 |
| 3 | 32.8 | 30.7 | 33.3 / 33.2 | 0.09 |
| 4 (item 6, 12,000, ± 0.43) | 33.8 | 31.3 | 33.4 / 32.9 | 0.14 |
| 6 | 33.4 | 31.3 | 32.7 / 33.5 | 0.21 |
| 8 | 34.0 | 31.8 | 32.5 / 33.2 | 0.25 |
| off (item 3, 3,000, ± 0.9) | 33.2 | 32.7 | 32.0 / 32.5 | 0.22 |

Nothing separates 2, 3, 6 and 8 from each other or from 4: in every one
the lone +x seat is level (the highest, 34.0, is 1.2 standard errors
over a third) and the lone plain seat is behind a third by 1.5 to 2.6
(two and a half to over four standard errors), and no two rows differ by
two standard errors of a difference (0.85). At 2 hardly any pairs are
chosen (0.04 a decision) and the result is the same.

**Item 9** — `for r in 1 2 5; do tools/trial.sh E002-rounds "joint=2,joint_rounds=$r,joint_top=4" 6000 ai+r+h; done`
(how many rounds; 6,000 games a line-up, ± 0.6 a seat). Raw lines:
[results/E002-rounds.log](results/E002-rounds.log). All three ran on the
binary built from 8307bb9; the log's headings for 2 and 5 name a464e40
because the laptop's E003 commit was pulled while the loop ran (the
binary was rebuilt only after it). The row for 3 is item 6.

| `joint_rounds` | Lone +x | Lone plain | The pair of +x | Changes a decision (one move / held / pair) |
|---|---|---|---|---|
| 1 | 32.2 | 34.0 | 31.9 / 31.6 | 0.28 / 0.14 / 0.13 |
| 2 | 33.8 | 32.2 | 33.5 / 31.8 | 0.37 / 0.19 / 0.14 |
| 3 (item 6, 12,000, ± 0.43) | 33.8 | 31.3 | 33.4 / 32.9 | 0.39 / 0.21 / 0.14 |
| 5 | 33.6 | 30.1 | 34.7 / 32.9 | 0.40 / 0.21 / 0.14 |

The lone plain seat's share falls with every round added: 34.0, 32.2,
31.3, 30.1. One round against five is 3.9 apart, four and a half
standard errors of a difference. With one round the +x seats are the
ones behind (the pair 31.9 / 31.6, each over two standard errors under a
third; the lone +x 32.2, just under two). The lone +x seat is level from
two rounds on and does not rise further (33.8, 33.8, 33.6).

**Item 10** — `tools/trial.sh E002-nopairs "joint=1,joint_rounds=3,joint_top=4" 6000 ai+r+h`
(no pairs: single moves and holds only; ± 0.6 a seat). Raw lines:
[results/E002-nopairs.log](results/E002-nopairs.log). From here on the
binary is built from a464e40 (the laptop's E003 code, off by default).

| `joint` | Lone +x | Lone plain | The pair of +x | Changes a decision (one move / held / pair) |
|---|---|---|---|---|
| 1 | 34.1 | 30.0 | 33.9 / 33.5 | 0.59 / 0.24 / 0.00 |
| 2 (item 6, 12,000, ± 0.43) | 33.8 | 31.3 | 33.4 / 32.9 | 0.39 / 0.21 / 0.14 |

Without pairs the result is no worse: the lone plain seat is 3.3 behind
a third (over five standard errors) against 2.0 with pairs, a difference
of 1.3, under two standard errors of a difference (0.74); the lone +x
seat is 0.8 over a third, level.

**Item 11** — `for f in 2 8; do tools/trial.sh E002-finalists "joint=2,joint_rounds=3,joint_top=4,joint_finalists=$f" 6000 ai+r+h; done`
(the second stage's width; ± 0.6 a seat). Raw lines:
[results/E002-finalists.log](results/E002-finalists.log).

| `joint_finalists` | Lone +x | Lone plain | The pair of +x | Changes a decision (one move / held / pair) |
|---|---|---|---|---|
| 2 | 33.5 | 32.5 | 32.5 / 33.0 | 0.34 / 0.18 / 0.14 |
| 4 (item 6, 12,000, ± 0.43) | 33.8 | 31.3 | 33.4 / 32.9 | 0.39 / 0.21 / 0.14 |
| 8 | 34.5 | 30.6 | 33.3 / 33.6 | 0.44 / 0.23 / 0.15 |

The lone plain seat's share falls as the second stage widens (32.5,
31.3, 30.6): 2 against 8 is 1.9 apart, a little over two standard errors
of a difference (0.85). With 2 finalists both line-ups are level. With 8
the lone +x seat is 1.2 over a third, two standard errors, the only run
in this series where it reaches that; the lone plain seat is 2.7 behind.

**Item 17** (14 December, build cf1509b, whole turns on by default; the
+x seat is the old player, `joint=0`) —
`TRIAL_CHUNKS=1 tools/trial.sh E002-off "joint=0" 12000 ai+r+h`, then
`game_sim --players ai+r+h+x,ai+r+h --x joint=0 --games 20000`. Raw
lines: [results/E002-off.log](results/E002-off.log).

| Line-up | Old player (+x) | Whole-turn player |
|---|---|---|
| One old against two, 12,000 games, ± 0.43 | 31.6 | 32.7 / 33.2 |
| Two old against one, 12,000 games, ± 0.43 | 32.4 / 32.2 | 33.0 |
| Two players, 20,000 games, ± 0.35 | 48.3 | 49.3 |

The old player is not ahead anywhere. As the lone seat it is 0.9 under
an even 32.5 (two standard errors); with two players it is 1.0 behind,
about one and a half standard errors of the difference.

## Reading so far (13 December; not a verdict)

With rounds and the legion ranking (`joint=2,joint_rounds=3,joint_top=4`):

| Players | Lone +x | Its two plain rivals | Two +x | Lone plain |
|---|---|---|---|---|
| `model+r`, 6,000 | 33.4 | 31.7 / 32.5 | 32.5 / 32.8 | 32.4 |
| `ai+r+h`, 3,000 | 33.2 | 31.4 / 33.2 | 34.5 / 33.6 | **29.6** |
| `ai+r+h`, 64 rollouts, 4 turns, 2,000 | 34.2 | 30.2 / 32.6 | 34.5 / 33.1 | **30.4** |
| `ai+r+h`, no ranking, 3,000 | 33.2 | 31.3 / 33.6 | 32.0 / 32.5 | 32.7 |

- Rounds repair the one-round form: nothing here is behind.
- With the real (hidden, playout) players the whole-turn seats average
  33.9 over the two rows and the plain seats 31.2: about +2.6 a seat.
  But the gain shows as the plain seat losing when it is alone (29.6,
  30.4: four and nearly three standard errors under a third), not as the
  +x seat winning when it is alone (33.2, 34.2: level). Half the keep
  rule. Why the lone seat does not gain is not understood: one guess is
  that the two plain seats' losses to each other stay what they were.
- The ranking of legions is what does it: without `joint_top` the same
  runs are level throughout. It also spends the search differently (0.40
  single changes and 0.14 pairs a decision, against 0.27 and 0.22).
- With the fitted model for battles (`model+r`) there is nothing: the
  gain needs battle estimates worth planning around.

Not yet enough to turn on. Next (BIG_MACHINE.md, items 6 on): the same
again with four times the games and another seed, and each part taken
out in turn.

## Verdict

Written 13 December, after items 6 to 11. Item 5 (`--strong`) is still
to run.

An even seat among three is about 32.5, not a third: 2.4% of games are
drawn, and the all-plain control in E013 (`ai+r+h`, 6,000 games) gave
33.4 / 32.4 / 31.7. Against that:

| Form | Lone +x | Lone plain | Games a line-up |
|---|---|---|---|
| `joint=2,joint_rounds=3,joint_top=4` | 33.8 (+1.3) | 31.3 (−1.2) | 12,000 (± 0.43) |
| the same, 64 rollouts, 4 turns | 33.5 (+1.0) | 30.7 (−1.8) | 8,000 (± 0.53) |
| `joint=1,joint_rounds=3,joint_top=4` (no pairs) | 34.1 (+1.6) | 30.0 (−2.5) | 6,000 (± 0.6) |
| `joint=2,...,joint_finalists=8` | 34.5 (+2.0) | 30.6 (−1.9) | 6,000 (± 0.6) |

- **A small gain that holds: one to two points a seat**, in both
  line-ups once the even share is put at 32.5 (the "lopsided" reading
  above measured against a third). It needs the rounds (one round is
  behind) and the ranking of legions (without it, level).
- **The pairs add nothing.** Without them (`joint=1`) the result is as
  good or better, and at `joint_top=2`, where hardly a pair is chosen,
  the same. The gain is from holding a legion and from choosing the turn
  whole over a few rounds, not from two legions moving together. The
  question this experiment asked (joint moves the planner would not make
  singly) is answered no, for pairs found this way.
- **It costs nothing in time**: 255 to 260 s for 6,000 games against 283
  s for a plain trial on the same machine.
- **It does not mend what E001 found** (the Titan still attacks the
  bait at move 1150), nor is it a trap: those need the judging changed
  (E003, E011), not the candidates.

**Kept as a candidate, not yet on by default**: `joint=1,joint_rounds=3,
joint_top=4`. Before it is turned on: the no-pairs form once more at
12,000 games with another seed, in two-player games (never tried), and
on the benchmark (`tools/bench.py`). The pair code can go once that
form is on.

**Turned on, 14 December, at the user's word**: `joint=1`,
`joint_rounds=3`, `joint_top=4` are now `MasterAiConfig`'s defaults, so
every lookahead player searches whole turns (`--x joint=0` is the old
one). Done before the confirming run: that run is now item 17 the other
way round (the old player as the +x seat), with the two-player trial it
never had. The big machine's study by positions found nothing gained or
lost on top of `--strong` (+0.10 ± 0.29 over 393 positions), so the
GUI's strong player is expected to be unchanged in strength. On the
nine labelled positions the whole-turn player scores 56% against 58%:
better where the lookahead overruled the planner wrongly (g0, g19, g40,
578), worse at g2 and g43. The pair code (`joint=2`) is unused and can
go.
