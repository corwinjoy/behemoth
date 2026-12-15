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

**Verdict.** The judge with the new inputs and the smoother target, fitted to about 90,000
games, is worth having: next it is confirmed on other games and with two and four players,
and made the built-in one. The loop as it stands is not worth more nights: what limits it
(the network's size, the target, the planner that plays the rollouts) is the next question,
E028.
