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

### E012 — the mined positions labelled for the benchmark — done (15 December): all 90 through, 48 labelled

Everything queued before 15 December (E014 F, E015, E016) has run and is
written up; all of it was level or behind. What is left is the benchmark
itself: 90 verified mined positions, of which the laptop has been through
16 (9 labelled, 7 with no one deciding move). The laptop has stopped; the
other 74 are this machine's.

`tools/label.py` replays both noted turns of a position and, where the gap
holds, each differing legion alone; the legion that carries the gap becomes
a `# want:` or `# avoid:` note in the file. It writes a `# label:` note
either way, so a rerun skips what is done and it can be stopped at any
time. It takes the widest gaps first.

```
tools/label.py 1000 tests/positions/mined-planner-big/*.behemoth | tee -a docs/experiments/results/E012-label.log
```

Commit and push the position files and the log every twenty positions or
so, and at the end. This is the one case where this machine changes files
under `tests/positions/`: only the notes `label.py` writes.

Then score the labelled ones, the standard player and the two settings
kept for the benchmark:

```
L=$(grep -l "^# \(want\|avoid\):" tests/positions/mined-planner-big/*.behemoth tests/positions/mined-planner/*.behemoth tests/positions/ethan1/*.behemoth tests/positions/play-1214/*.behemoth)
for x in "doubt=1" "decisive=1,policy_decisive=0,hunt=0.5" "decisive=1,hunt=0.5" "horizon=6"; do
  echo "== $x"; python3 tools/bench.py 32 --x "$x" --player ai+r+x -- $L | tail -1
done | tee -a docs/experiments/results/E012-bench.log
```

(`doubt=1` is the default, so the first line is the standard player.)
Report in E012-mined-positions.md: how many of the 90 took a label, how
many had no one deciding move, and the four scores.

### E017 — two more ideas from the guides ([STRATEGY_IDEAS.md](STRATEGY_IDEAS.md), 12 and 3) — after the labelling

Needs a pull and rebuild. `feeds`: the risk to a legion counts what its
taker would muster in that land. `split_waits`: a seven stays whole while
no roll from its land musters anything as good as the five left would
hold.

```
tools/trial.sh E017-feeds "feeds=1" 6000 ai+r+h
tools/trial.sh E017-feeds "feeds=2" 6000 ai+r+h
tools/trial.sh E017-split-waits "split_waits=1" 6000 ai+r+h
tools/trial.sh E017-attack-line "attack_line=1" 6000 ai+r+h
```

Results in a new `docs/experiments/E017-guide-rules-2.md`: one table, as E016.

### E018 — two ideas from the splitting thread ([STRATEGY_IDEAS.md](STRATEGY_IDEAS.md), 17 and 19) — after E017

Needs a pull and rebuild.

**1. A threatened seven stays whole** (`split_calm`: no split while an
enemy in reach would beat the five left with this chance):

```
tools/trial.sh E018-split-calm "split_calm=0.5" 6000 ai+r+h
tools/trial.sh E018-split-calm "split_calm=0.3" 6000 ai+r+h
```

**1b. Three of a kind that have done their job go off together**
(`split_rung`; the source says two-player games, so both):

```
tools/trial.sh E018-split-rung "split_rung=1" 6000 ai+r+h
for p in ai+r+h+x,ai+r+h; do echo "== --x split_rung=1  $p  6000 games"; build/release/game_sim --players $p --x split_rung=1 --games 6000 | grep -E "games,|wins"; done | tee -a docs/experiments/results/E018-split-rung-2p.log
```

**2. The Titan's pair by Tower.** No new play if the opening study's logs
are still on this machine (the `--opening-log` rows behind
`docs/opening-study/lookahead_*`): from the rows where the Gargoyles were
split and the pairs kept (splits 0 and 5 of `kOpeningSplits`), tabulate
the win share by home Tower and by which pair the Titan took, for 3 and 4
players. If the logs are gone, record them again the way
docs/opening-study/README.md says (lookahead player, `+o`, splits 0 and 5
only if `--o-splits` allows it), 80,000 three-player games. The question:
is there a Tower where one pair is ahead of the other by more than two
standard errors? One table in a new `docs/experiments/E018-split-thread.md`,
with the `split_calm` lines.

## When something is unclear

Ask the user. Do not guess at what a number means or fill a table with
an estimate. If a command in the queue fails as written (an option
renamed since this was written), `build/release/game_sim --help` and the
top of `tools/game_sim.cpp` list the options: fix the command, say in
the experiment file what you ran instead, and carry on.
