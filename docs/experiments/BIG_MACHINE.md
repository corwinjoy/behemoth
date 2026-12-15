# Instructions for the big machine

For Claude (or a person) on the number-crunching machine. The laptop does
the coding and small runs; this machine runs the long trials and reports
back through git. Read [README.md](README.md) (how experiments are
recorded) and [PLAN.md](PLAN.md) (what they are for) first: ten minutes.

## Rules

1. **Run and record; do not change the AI.** No edits under `ai/`,
   `engine/`, `tools/*.cpp` or `gui/`. If a run exposes a bug (a crash, a
   game that does not end, a number that cannot be right), stop that run,
   write what happened into the experiment's file under *Big run*, and go
   on to the next item. Fixes are made on the laptop.
2. **Results go in two places**: the raw lines, which `tools/trial.sh`
   appends to `docs/experiments/results/NAME.log` by itself; and a short
   table under *Big run* in the experiment's `Ennn-*.md`, with one
   sentence saying what it shows. Do not write a verdict or change the
   ledger's status: that is decided with the laptop's results beside
   yours.
3. **Report numbers as they are**, with the standard error. With G games
   one seat's share is ± 47/√G points (0.9 at 3,000, 0.6 at 6,000). A
   difference under two standard errors is "level", not "slightly
   ahead".
4. **Commit after each finished item**, small and often, so nothing is
   lost and the laptop can see progress:

       git pull --rebase
       git add docs/experiments
       git commit -m "E002 big run: <what ran>, <the headline number>"
       git push

   Pushing to `main` is fine. If the rebase conflicts, keep both sides'
   text (the laptop edits the same experiment files) and never discard
   the laptop's lines. Check `git config user.name` and `user.email` are
   set before the first commit; if not, ask the user rather than guess.
5. **Do not start anything not in the queue below** without asking. If
   the queue is empty, say so and stop.

## Setting up

    git clone git@github.com:corwinjoy/behemoth.git && cd behemoth     # or: git pull
    cmake --preset release && cmake --build --preset release -j
    ctest --preset release                                             # must pass before any trial

Needs CMake 3.24+, a C++20 compiler and git. The GUI and Python are not
needed for trials. Then check the speed, and note it in your first commit
message (threads, and seconds for this):

    nproc
    build/release/game_sim --players model+r+x,model+r,model+r --games 200 --x ground=0.3

On the laptop (16 threads) that is about 80 seconds. `game_sim` uses every
core by itself (`--threads N` to limit it), so run **one trial at a
time**. For long runs use `tmux` or `nohup`, so a dropped connection does
not kill them.

## How a trial is run

    tools/trial.sh NAME "settings" [GAMES] [BASE] [more game_sim options]

plays one seat with the settings (+x) against two without, then two with
against one without, and appends the result lines to
`docs/experiments/results/NAME.log`. `BASE` is the kind of player in
every seat:

| BASE | Is | Processor time a game (16 rollouts) |
|---|---|---|
| `model+r` | lookahead, battles estimated by the fitted model | about 4 s |
| `ai+r` | lookahead, battles estimated by playouts | several times that |
| `ai+r+h` | the same, seeing only what the rules show: the real player | the same |

Options after BASE go to `game_sim` for every seat (`--rollouts 64
--horizon 4`, `--strong`).

**Trials stop early** (from 13 December). The games are played in four
parts with seeds 1 to 4, and after each the deciding seat (the lone +x,
then the lone plain) is checked against an even share of 32.5:

- *behind*: the +x side is worse by 3 standard errors. The line-up
  stops, and if it is the first, the second is not played.
- *level*: its share and 2 standard errors either way lie within 1 point
  of even. Only runs of about 9,000 games or more can stop this way.

The log says `stopped early: behind` or `level` and gives the share over
the games played; report that, with the number of games. `TRIAL_CHUNKS=1`
(or a `--seed` of your own) plays the old way, in one part;
`TRIAL_BAND=2` widens what counts as level. A run that is ahead is never
stopped.

What "passes" (CONTRIBUTING.md): the lone +x seat ahead of a third by two
standard errors, and the lone plain seat behind a third in the other
line-up.

## Queue

In this order. What was run before 14 December (E002 items 1 to 11, E003
items 12 to 14 and 16, E010, E011, E013, the verification of the mined
positions) is written up in each experiment's file and is no longer
listed here; `git log -- docs/experiments/BIG_MACHINE.md` has the old
queue.

**Positions played out** (`--from`, `tools/position_study.py`,
`tools/mine.py`): check the build once after cloning. Red must come out
near 0% and Blue near 100%:

    grep -v "^legion Red \(110\|41\|127\|106\|7\|28\|9\):" tests/positions/ethan1/behind-1279.behemoth > /tmp/lone.behemoth
    build/release/game_sim --players ai+r,ai+r --from /tmp/lone.behemoth --games 200 | grep wins

**Whole-turn search is on by default from 14 December** (at the user's
word: `joint=1,joint_rounds=3,joint_top=4`). After a pull and rebuild,
every plain seat (`ai+r`, `ai+r+h`, `model+r`) searches whole turns, so
every trial below measures a setting *on top of* it. Results from
earlier builds are not comparable with later ones seat for seat. The
old player is `--x joint=0`.

### The refitted battle model in whole games — after E015

The refit fits the held-out battles better (0.920 against 0.963, 84.8%
against 83.7%); the last refit also fitted better and played 2.1 points
worse, so games decide. Both models are now in the binary:
`battle_model=1` gives the +x seat the refit (inside its rollouts; for a
`model` seat, in every estimate). Needs a pull and rebuild, so run it
when E015 has finished, not in the middle:

```
tools/trial.sh E014-refit "battle_model=1" 6000 ai+r+h
tools/trial.sh E014-refit-model "battle_model=1" 20000 model+r
```

Results under *Third block*, F, in E014-play-reports.md.

### E015 — the lookahead's short sight ([E015-short-horizon.md](E015-short-horizon.md)) — running (1, 1b, 2 in order)

**1. Further ahead.** The +x seat looks 6 or 8 player-turns ahead where
the others look 3; it thinks about 1.7 and 2.2 times as long, so the
runs are slower:

```
tools/trial.sh E015-horizon "horizon=6" 6000 ai+r+h
tools/trial.sh E015-horizon "horizon=8" 6000 ai+r+h
```

**1b. The same on the 90 mined positions** (quick; a second opinion, not
a verdict: this screen put whole-turn search the wrong way round):

```
for x in "horizon=3" "horizon=6" "horizon=8"; do echo "== $x"; tools/screen.py /tmp/screen-cache.json "$x" tests/positions/mined-planner-big/*.behemoth; done | tee -a docs/experiments/results/E015-screen.log
```

**2. The standing network fitted to today's play.** Record positions
from the current standard player, fit, and set the new weights against
the built-in ones (`+n` seats judge by `--net FILE`); nothing under `ai/`
changes (`--no-inc`):

```
build/release/game_sim --players ai+r,ai+r,ai+r --games 20000 --record-net train/data/now3
build/release/game_sim --players ai+r,ai+r --games 6000 --record-net train/data/now2
build/release/game_sim --players ai+r,ai+r,ai+r,ai+r --games 6000 --record-net train/data/now4
train/.venv/bin/python train/standing_net.py train/data/now3 train/data/now2 train/data/now4 --save train/data/now.net --no-inc
for p in ai+r+h+n,ai+r+h,ai+r+h ai+r+h+n,ai+r+h+n,ai+r+h; do
  echo "== --net now.net  $p  6000 games"; build/release/game_sim --players $p --net train/data/now.net --games 6000 | grep -E "games,|wins"
done | tee -a docs/experiments/results/E015-net.log
```

Report the held-out loss it prints (and, with `--check`, the loss of
both networks on the other's data if that is easy) and the two line-ups.
If the options are not as written here (`standing_net.py` and
`docs/design/history/6.5-evaluation.md` say how the shipped one was
made), follow those and say what you ran.

### Two rules from desJardins's guide ([STRATEGY_IDEAS.md](STRATEGY_IDEAS.md), 1 and 2) — last

After E015 and the refit's trial; needs a pull and rebuild.

```
tools/trial.sh E016-teleport "teleport_risk=1" 6000 ai+r+h
tools/trial.sh E016-full-flee "full_flee=1" 6000 ai+r+h
tools/trial.sh E016-third-cyclops "third_cyclops=1" 6000 ai+r+h
```

Results in a new `docs/experiments/E016-guide-rules.md`: one table, as E014's blocks.

Everything queued before this (item 17, E003, E004 / E006, E012, E014) has
run and is written up in its experiment's file; `git log --
docs/experiments/BIG_MACHINE.md` has the old blocks.

## When something is unclear

Ask the user. Do not guess at what a number means or fill a table with
an estimate. If a command in the queue fails as written (an option
renamed since this was written), `build/release/game_sim --help` and the
top of `tools/game_sim.cpp` list the options: fix the command, say in
the experiment file what you ran instead, and carry on.
