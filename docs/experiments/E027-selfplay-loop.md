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
