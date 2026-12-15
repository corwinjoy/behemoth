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

**Two machines run this queue.** Each has its own block below, writes only
that block's result files and write-up, and pulls with `git pull --rebase`
before every push. Pull and rebuild first: the opening has changed (the
Titan takes the Centaurs from Towers 100, 300 and 500).

E019 to E024 have run and are written up (15 December). Pull and rebuild
first: **the default player has changed** (`ground_ends=1`, `ground=0.3`,
`mobility=5`), and `risk_model` and `bait` are gone.

### E025 — the new default against the old, two and four players — the first machine

Here the +x seat is the *old* player (the settings put back), so read the
tables the other way round: the new default is ahead where +x is behind.

```
OLD="ground_ends=0,ground=0.6,mobility=0"
build/release/game_sim --players ai+r+h+x,ai+r+h --x $OLD --games 12000 | tee docs/experiments/results/E025-2p.log
build/release/game_sim --players ai+r+h+x,ai+r+h,ai+r+h,ai+r+h --x $OLD --games 8000 | tee docs/experiments/results/E025-4p-lone-old.log
build/release/game_sim --players ai+r+h,ai+r+h+x,ai+r+h+x,ai+r+h+x --x $OLD --games 8000 | tee docs/experiments/results/E025-4p-lone-new.log
tools/trial.sh E025-3p "$OLD" 6000 ai+r+h
```

One table (win share a seat type, its standard error, the distance from
even in standard errors) in a new `docs/experiments/E025-new-default.md`.

### E026 — the weights fitted again on the new default — the second machine

STRATEGY_IDEAS 25 (attack more: the worth of points and of an enemy's
losses, both 0.5 now) and `caution` (0.7 now), which was fitted before the
territory and mobility terms existed:

```
tools/trial.sh E026-weights "points=0.65,enemy_loss=0.65" 6000 ai+r+h
tools/trial.sh E026-weights "points=0.8,enemy_loss=0.8" 6000 ai+r+h
tools/trial.sh E026-weights "points=0.35,enemy_loss=0.35" 6000 ai+r+h
tools/trial.sh E026-weights "caution=0.5" 6000 ai+r+h
tools/trial.sh E026-weights "caution=0.9" 6000 ai+r+h
tools/trial.sh E026-weights "mobility=8" 6000 ai+r+h
tools/trial.sh E026-weights "mobility=3" 6000 ai+r+h
```

One table, with the standard errors against 32.5 and 33.3 as E022 has
them, in a new `docs/experiments/E026-weights.md`.

### E027 — the self-play loop, overnight (both machines, branch `selfplay`)

Read `docs/experiments/E027-selfplay-loop.md`. This is on a branch, and the loop itself commits
and pushes its log and networks to that branch; nothing else is to be committed there.

```
git fetch origin && git checkout selfplay && git pull
cmake --build --preset release && ctest --preset release
train/.venv/bin/python -c "import torch, numpy"     # if this fails: python3 -m venv train/.venv && train/.venv/bin/pip install torch numpy
tmux new -d -s loop 'tools/selfplay_loop.py --name A --hours 8'      # the second machine: --name B
```

It needs the whole machine: let a running block finish (or stop it and say so in its
write-up) first. It writes `docs/experiments/results/E027-loop-A.log` as it goes and stops by
itself. If it dies, the same command goes on from the last finished generation (give it the
hours that are left). When it has stopped: add a "Big run" section to the E027 file with the
log's figures as a table (generation, games recorded, held-out log-loss, margin against the
best, promoted or not, margin against the built-in judge), the build, and anything that went
wrong; go back to `main` afterwards (`git checkout main`).

## When something is unclear

Ask the user. Do not guess at what a number means or fill a table with
an estimate. If a command in the queue fails as written (an option
renamed since this was written), `build/release/game_sim --help` and the
top of `tools/game_sim.cpp` list the options: fix the command, say in
the experiment file what you ran instead, and carry on.
