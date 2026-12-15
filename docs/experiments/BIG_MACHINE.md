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

**Item 17** — the check of that default, the other way round (the +x
seat is the old player, so it should come out *behind*), and whether
`decisive` with the hunt adds to it:

    tools/trial.sh E002-off "joint=0" 12000 ai+r+h
    build/release/game_sim --players ai+r+h+x,ai+r+h --x joint=0 --games 20000 | grep -E "games,|wins" | tee -a docs/experiments/results/E002-off.log
    tools/trial.sh E011-on-whole-turns "decisive=1,policy_decisive=0,hunt=0.5" 12000 ai+r+h

For the first, run with `TRIAL_CHUNKS=1`: early stopping would stop it
as "behind", which here is the expected answer and wants all its games.
If the old player comes out *ahead* in the two-player run, say so at
once: two players were never tried before it was turned on.

### The refitted battle model — run next

The 14 December plan (A to G) is done and written up in
[E014-play-reports.md](E014-play-reports.md), *Third block*. Left of it:
the model on branch `refit` (95df08e) has no measure against the one on
`main`. Two builds cannot share a game, so, cheaply first: score the
*shipped* model on the same held-out battles (`train/data/battles/fast8.tsv`,
the one setup in ten `battle_net.py` holds out). If its log-loss is
within 0.01 of the refit's 0.920, say so and stop: there is nothing to
gain. If it is clearly worse, say by how much; the laptop then adds a
switch so the two can meet in one game.

### E015 — the lookahead's short sight ([E015-short-horizon.md](E015-short-horizon.md))

**1. Further ahead.** The +x seat looks 6 or 8 player-turns ahead where
the others look 3; it thinks about 1.7 and 2.2 times as long, so the
runs are slower:

```
tools/trial.sh E015-horizon "horizon=6" 6000 ai+r+h
tools/trial.sh E015-horizon "horizon=8" 6000 ai+r+h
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

### E014 — reports from play ([E014-play-reports.md](E014-play-reports.md)) — run first

Three settings from the 13 December game, 6,000 games a line-up each (early stopping as usual):

    tools/trial.sh E014-recruiter-1   "recruiter=1"   6000 ai+r+h
    tools/trial.sh E014-recruiter-05  "recruiter=0.5" 6000 ai+r+h
    tools/trial.sh E014-recruiter-2   "recruiter=2"   6000 ai+r+h
    tools/trial.sh E014-keeps-off     "titan_keeps=0" 6000 ai+r+h    # the old behaviour as +x: titan_keeps is on (5) now
    tools/trial.sh E014-muster-off    "muster_set=0"  6000 ai+r+h    # likewise: the Tower muster rule is on now

`recruiter` is the one that matters: it is off, and a pass turns it on. The other two check that
what was turned on at the user's word costs nothing (in the last two, a +x seat *ahead* is the bad sign).

### E004 / E006 — the planner values support and ground ([E004-support.md](E004-support.md))

```sh
for x in support=1 support=2 ground=0.3 ground=0.6 ground=0.3,support=1; do
  tools/trial.sh E004-support "$x" 6000 ai+r+h
done
for x in support=1 support=2 ground=0.3 ground=0.6 ground=0.3,support=1; do
  tools/trial.sh E004-support-planner "$x" 6000 ai
done
```

Run this block next, before the rest of the queue. Two new terms in the
planner's score: a legion my others can reach is dearer to attack, and a
land is worth next turn's muster from it. `support=1` makes the planner
find a covering move on the benchmark. The first loop is the real
player; the second the planner alone (`ai`, no lookahead), which took
the laptop half an hour a line-up.

### E012 — how sure the lookahead must be ([E012-mined-positions.md](E012-mined-positions.md))

```sh
for x in stop_doubt=1.5 stop_doubt=2 stop_doubt=2.5 doubt=1.5 doubt=2; do
  tools/trial.sh E012-doubt "$x" 6000 ai+r+h
done
```

Two mined positions show the lookahead overruling the planner by luck:
ending the movement, and a hopeless attack, each offered at every step
of a turn. `stop_doubt` asks more only of ending the movement; `doubt`
of every candidate. Trials now stop early when behind.

### E003 — what is left of it ([E003-remnant-and-hunt.md](E003-remnant-and-hunt.md))

```sh
for p in 0.5 1 2; do tools/trial.sh E003-prospect "prospect=$p" 6000 ai+r+h; done
tools/trial.sh E003-prospect-hunt "prospect=1,hunt=0.5" 6000 ai+r+h
```

Enemy legions with a muster ahead of them as targets (the user's idea):
in the value of an attack, then also as something to close on.

### E012 — more positions mined from self-play ([E012-mined-positions.md](E012-mined-positions.md))

```sh
mkdir -p /tmp/mine && build/release/game_sim --players ai+r,ai+r,ai+r --games 2000 --seed 12 --mine /tmp/mine | grep games,
ls /tmp/mine/*.behemoth | MINE_SHALLOW=ai xargs -P 12 -n 40 tools/mine.py 2000 tests/positions/mined-planner > /dev/null
```

Each game stops at one movement phase of rounds 11 to 15. The planner
alone and the lookahead player each make the turn; where they differ
both are played out (2,000 games a side), and positions with a gap of 8
points or more are copied to `tests/positions/mined-planner/` with both
turns and the shares in their notes. Commit that directory. (`xargs -P`
runs several at once; if `game_sim` already uses every thread, lower
`-P`.) The laptop then isolates the deciding move and labels them.

## When something is unclear

Ask the user. Do not guess at what a number means or fill a table with
an estimate. If a command in the queue fails as written (an option
renamed since this was written), `build/release/game_sim --help` and the
top of `tools/game_sim.cpp` list the options: fix the command, say in
the experiment file what you ran instead, and carry on.
