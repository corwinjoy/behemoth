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

### E019 — the territory count corrected — the first machine, running (15 December)

`ground` (on, 0.6) was found to count the musters in every land a roll
passes through, not where the move can end. `ground_ends=1` counts it as
it was meant. The mistaken form measured as a gain, so the corrected one
has to be measured, with the weight fitted again:

```
tools/trial.sh E019-ground-ends "ground_ends=1" 6000 ai+r+h
tools/trial.sh E019-ground-ends "ground_ends=1,ground=0.3" 6000 ai+r+h
tools/trial.sh E019-ground-ends "ground_ends=1,ground=1" 6000 ai+r+h
tools/trial.sh E019-ground-ends "ground_ends=1,ground=1.5" 6000 ai+r+h
```

Then the same four on the benchmark, with the standard player's line:

```
L=$(grep -l "^# \(want\|avoid\):" tests/positions/mined-planner-big/*.behemoth tests/positions/mined-planner/*.behemoth tests/positions/ethan1/*.behemoth tests/positions/play-1214/*.behemoth)
for x in "doubt=1" "ground_ends=1" "ground_ends=1,ground=0.3" "ground_ends=1,ground=1" "ground_ends=1,ground=1.5"; do
  echo "== $x"; python3 tools/bench.py 32 --x "$x" --player ai+r+x -- $L | tail -1
done | tee -a docs/experiments/results/E019-bench.log
```

One table of each in a new `docs/experiments/E019-ground-ends.md`.

### E020 — the Titan's pair by Tower, four players — the second machine, running (15 December)

E018's table again for four players, to see whether the three-player
result holds: the Centaurs ahead from Towers 100, 300 and 500 (where a
first roll of 3 ends in the Plains), level from 200, 400 and 600 (where it
ends in the Marsh). As in E018, two runs with different seeds, every seat
drawing its opening, splits 0 and 5 only:

```
build/release/game_sim --players model+r+o,model+r+o,model+r+o,model+r+o --games 40000 --rollouts 4 --seed 41 --o-splits 0,5 --opening-log train/data/E020_opening_4p_41.tsv
build/release/game_sim --players model+r+o,model+r+o,model+r+o,model+r+o --games 40000 --rollouts 4 --seed 42 --o-splits 0,5 --opening-log train/data/E020_opening_4p_42.tsv
```

The same table as E018 section 2 (win share by home Tower and pair, the
difference, in standard errors, per seed), with one more pair of rows:
Towers 100, 300 and 500 pooled, and 200, 400 and 600 pooled. In a new
`docs/experiments/E020-opening-4p.md`. (A `+o` seat draws its own
opening, so the new policy does not touch these games.)

### Next, for whichever machine is free first: `mobility` (STRATEGY_IDEAS 29)

Needs a pull and rebuild. A land is worth a little for each land a legion
could go on to from it. The laptop is trying weights for the planner
alone; if it has written a weight here by the time a machine is free, use
that one, otherwise these:

```
tools/trial.sh E021-mobility "mobility=2" 6000 ai+r+h
tools/trial.sh E021-mobility "mobility=5" 6000 ai+r+h
```

One table in a new `docs/experiments/E021-mobility.md`.

## When something is unclear

Ask the user. Do not guess at what a number means or fill a table with
an estimate. If a command in the queue fails as written (an option
renamed since this was written), `build/release/game_sim --help` and the
top of `tools/game_sim.cpp` list the options: fix the command, say in
the experiment file what you ran instead, and carry on.
