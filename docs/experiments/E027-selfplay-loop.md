# E027 — a self-play loop for the position judge

Status: queued for an overnight run on the big machines (15 December). Branch `selfplay`.

## Why

The gains since 14 December (territory, mobility) are hand-written planner terms for things
the position judge (`ai/standing_net`) has no input for. The judge was fitted once, on 2
December, to games by a much older player; fitted again to current play it was two standard
errors behind (E015, 31.2 against 32.9 / 33.2). So: give the judge the missing inputs, fit it
to a less noisy target, and let it improve on its own games, each step measured.

## What is new on the branch

- **Inputs** (`--extras` in `train/standing_net.py`; `read_position(.., extras)`). Per legion,
  summed over the six rolls: lands it could go to; rolls that end where it could muster;
  rolls that end in the Mountains or Tundra. Per pair of legions in reach: the battle model's
  chance that the one wins attacking the other. The recorder always writes them
  (`PREFIX.land`, `PREFIX.fight`); the built-in network does not read them.
- **Target** (`--lam 0.7`). After the fit to the winner, half as many epochs more towards
  `target(t) = (1 - L) v(t+1) + L target(t+1)`, `v` the fitted network's own answer and the
  winner at the game's end: one winner a game is a noisy label for twenty positions.
- **`game_sim --net-base FILE`**: the network the seats without `+n` judge by, so that two
  fitted networks can meet. `--net FILE --net-check PREFIX` prints the network's answers on
  the first eight recorded positions, to hold beside the `check:` lines the fit prints.
- **`tools/selfplay_loop.py`**: the loop; its header says what it does.

## The run

Generation 0 answers which recipe: the old inputs and the winner (`plain`, E015's refit
again), the new inputs (`extras`), the new inputs and the smoother target (`extras-lam`);
each against the built-in judge, 4,000 games a line-up, `ai+r+h` seats. The loop then runs
with the recipe furthest ahead: record with the best network as every seat's judge, fit to
the last three generations, gate against the best over 3,000 games a line-up, promote if
ahead, and measure each promoted network against the built-in judge over 4,000.

Two machines run it under different names, with different games; each pushes the networks it
promotes (`results/E027-nets/`) and its log (`results/E027-loop-NAME.log`) to the branch, and
tries the other's newest network against its own best before each generation.

## Reading the log

"Margin" is the lone trial seat's share less the lone other seat's share in the mirrored
line-up: 0 between equals, +- about 1.7 at 3,000 games a line-up and 1.5 at 4,000. A gate at
"above 0" promotes an equal network half the time, so the figures to trust are the ones
against the built-in judge, and their trend over generations. What would count as working:
those margins rising with the generations, and the last above +3 (two standard errors).

No verdict here: the laptop reads the logs.

## Big run, machine B

15 December, 192 threads and an H200 for the fits, build 92986ed (tests pass; lone-Titan check
Red 0.0%, Blue 99.5%); log `results/E027-loop-B.log`. A first run of 8 hours stopped by itself
after 7.4 hours and generation 9; a second went on from there (its log line says build 6517a68,
which is the same code with the loop's own commits on top) and was stopped by hand at the
user's word after 2.9 hours, at 22:39 UTC. Generation 13 had been recorded and was being fitted:
it has no result. Nothing failed.

Generation 0: 20,000 games by the built-in player. Margins +- 1.5 (4,000 games a line-up).

| Recipe | Positions | Held-out log-loss | Margin against the built-in judge |
|---|---|---|---|
| `plain` | 410,136 | 0.8524 | -0.9 |
| `extras` | 410,136 | 0.8511 | -0.3 |
| `extras-lam` | 410,136 | 0.8492 | +0.7 |

From generation 1, all with `extras-lam`. The margin against the best is +- 1.7 (3,000 games a
line-up), that against the built-in judge +- 1.5; only promoted networks play the second.

| Generation | Games recorded | Positions fitted | Held-out log-loss | Against the best | Promoted | Against the built-in judge |
|---|---|---|---|---|---|---|
| 1 | 29,683 | 990,748 | 0.8360 | +0.8 | yes | +1.5 |
| 2 | 29,683 | 1,576,961 | 0.8309 | -1.2 | no | - |
| 3 | 29,683 | 1,751,613 | 0.8241 | +1.1 | yes | +3.1 |
| 4 | 29,683 | 1,764,174 | 0.8163 | +1.5 | yes | +3.2 |
| 5 | 29,683 | 1,767,164 | 0.8166 | +2.0 | yes | +4.2 |
| 6 | 29,683 | 1,770,462 | 0.8233 | -0.5 | no | - |
| 7 | 29,683 | 1,768,135 | 0.8306 | -1.8 | no | - |
| 8 | 29,683 | 1,768,340 | 0.8300 | +0.5 | yes | +1.6 |
| 9 | 29,683 | 1,769,464 | 0.8271 | +1.1 | yes | +2.6 |
| 10 | 29,683 | 1,771,764 | 0.8183 | +1.9 | yes | +1.4 |
| 11 | 29,683 | 1,778,402 | 0.8193 | +0.5 | yes | +5.4 |
| 12 | 29,683 | 1,781,875 | 0.8116 | +0.5 | yes | +4.9 |
| 13 | 29,683 | stopped | - | - | - | - |

The held-out games change with each generation, so the log-losses are not on one scale. The
other machine's networks against the best here, +- 1.7, none taken: A-g0 -2.0, A-g1 -0.2, A-g2 -1.7, A-g4 -1.4.

The errors above are the ones *Reading the log* gives. From the formula in BIG_MACHINE.md
(47/sqrt(games) a share, and a margin is the difference of two) they would be 1.2 and 1.05.

## Reading of the first night (15 December, laptop)

Logs: `results/E027-loop-A.log` (5 generations in 7.2 hours; its fits took 30 to 50 minutes),
`results/E027-loop-B.log` (10 generations in 7.4 hours, fits of 2 minutes, then started again:
generations 10 to 12 so far). Build 92986ed, about 30,000 games a generation.

**The recipe** (generation 0, 410,000 positions of the built-in player's games, margin against
the built-in judge, 4,000 games a line-up, +- 1.5):

| Recipe | A | B | Both |
|---|---|---|---|
| `plain` (E015's refit again) | -3.2 | -0.9 | -2.1 |
| `extras` | -2.4 | -0.3 | -1.4 |
| `extras-lam` | +0.3 | +0.7 | +0.5 |

The same order on both machines; neither step is two standard errors by itself. The loop went
on with `extras-lam` on both.

**The promoted networks against the built-in judge** (4,000 games a line-up, +- 1.5):

| | Generation: margin |
|---|---|
| A | 1: +2.5, 2: +5.2, 4: +2.4 |
| B | 1: +1.5, 3: +3.1, 4: +3.2, 5: +4.2, 8: +1.6, 9: +2.6, 10: +1.4, 11: +5.4, 12: +4.9 |

All twelve are ahead: on average the lone seat with a fitted network has 34.2 and the lone
seat with the built-in one 31.0, a margin of +3.2. That is the size of what the territory and
mobility terms gave together (E023).

**It does not climb.** B's generations 1 to 5 average +3.0 and 8 to 12 +3.2; the scatter (1.4
to 5.4) is what +- 1.5 gives. The gate ("above 0" at +- 1.7) promotes an equal network half
the time, so "the best" wanders among equals. And the step from generation 0 (+0.5) to the
later ones (+3) came with four times the positions (410,000 to 1.8 million): whether it is
the self-play or only the data is not shown.

**The position benchmark** (laptop, 59 positions, 8 samples, `ai+r`): the built-in judge 67%;
B's generation 12 64%, generation 11 65%, A's generation 2 64%. Level: these networks do not
make the labelled turns more often.

**Made shippable.** The built-in judge may now be a network with the extras:
`train/standing_net.py PREFIX --extras --load FILE` writes a saved network as the built-in
tables. Tried with B's generation 12: nine-digit agreement with the file on recorded positions
and the same 32 games three times over. The built-in tables on the branch are still the old
ones, so that "against the built-in judge" keeps its meaning while trials run.

**Verdict.** The judge with the new inputs and the smoother target, fitted to about 90,000
games, is worth having: next it is confirmed on other games and with two and four players,
and made the built-in one. The loop as it stands is not worth more nights: what limits it
(the network's size, the target, the planner that plays the rollouts) is the next question,
E028.

## Big run

Machine A (192 threads), `tools/selfplay_loop.py --name A --hours 8`, 15 December 12:17 to
19:26, build 92986ed (the later build names in the log are the loop's own log and network
commits; no code changed). Raw lines: `results/E027-loop-A.log`. Margins are +- 1.7 at 3,000
games a line-up (against the best) and +- 1.5 at 4,000 (against the built-in judge).

| Generation | Games recorded | Recorded with | Held-out log-loss | Margin against the best | Promoted | Margin against the built-in judge |
|---|---|---|---|---|---|---|
| 0 `plain` | 20,000 | the built-in player | 0.8234 | (the built-in judge) | no | -3.2 |
| 0 `extras` | the same games | | 0.8211 | (the built-in judge) | no | -2.4 |
| 0 `extras-lam` | the same games | | 0.8192 | (the built-in judge) | yes, and the recipe from here on | +0.3 |
| 1 | 30,081 | `g0-extras-lam.net` | 0.8257 | +2.4 | yes | +2.5 |
| 2 | 30,081 | `g1.net` | 0.8187 | +1.6 | yes | +5.2 |
| 3 | 30,081 | `B-g4.net` | 0.8245 | -1.3 | no | not measured |
| 4 | 30,081 | `B-g4.net` | 0.8182 | +0.4 | yes | +2.4 |

Machine B's networks against the best here, 3,000 games a line-up: `B-g0` -0.2, `B-g1` -0.9,
`B-g4` +2.0 (taken as the best before generation 3; never measured here against the built-in
judge), `B-g5` -0.3, `B-g8` -0.5 (against `g4.net`).

What it shows: of the three recipes only `extras-lam` was not behind the built-in judge; the
margins against the built-in judge went +0.3, +2.5, +5.2, +2.4, so only generation 2 is above
two standard errors (3.0), and generation 4, promoted on a level gate (+0.4), is level with
generation 1.

What went wrong:

- The first run stopped by itself after 7.2 hours and 5 generations (a sixth would not have
  ended in time).
- A second 8 hours were asked for. The session queued to start it waited on itself (tmux
  matched `loop` to `loop2` by prefix), so the machine was idle from 19:26 to 22:16.
- Started by hand at 22:16, the second run tried `B-g8.net` (-0.5) and was stopped on the
  user's word at 22:39, during generation 5's recording. No generation of it finished; the
  state is still at generation 5 with `g4.net` the best, so the same command goes on from
  there.
