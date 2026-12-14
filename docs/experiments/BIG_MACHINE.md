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
    build/release/game_sim --players model+r+x,model+r,model+r --games 200 --x joint=2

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

### First, before anything else in the queue: E011, the position benchmark

**Any `--from` or `position_study.py` result made with a build before
13 December's fix is void** (the seats took turns at the players from
game to game, so every position came out even): stop such a run, delete
its log, and start again after pulling. Check the build first:

    grep -v "^legion Red \(110\|41\|127\|106\|7\|28\|9\):" tests/positions/ethan1/behind-1279.behemoth > /tmp/lone.behemoth
    build/release/game_sim --players ai+r,ai+r --from /tmp/lone.behemoth --games 200 | grep wins     # first line (Red) near 0%, second (Blue) near 100%

`git pull` and rebuild. Each position from the game against a person is
played out to the end after the turn the person played and after the
AI's own, and the mover's share of wins compared
(`tools/position_study.py --help` is its heading). The laptop does 400
games a side; this is the deep pass that decides which turns go into the
benchmark as known right.

    tools/position_study.py 5000 -- tests/positions/ethan1/*.behemoth | tee docs/experiments/results/E011-positions-5000.log
    tools/position_study.py 2500 --rollouts 64 --horizon 4 -- tests/positions/ethan1/*.behemoth | tee docs/experiments/results/E011-positions-64.log

Commit each log when it is done (one line a position; nothing else to
write up). If the first takes over an hour, say so in the commit message
and still run the second.

Take them in order. Each line is one `tools/trial.sh` call, both
line-ups. Times are guesses for 16 threads; scale by your core count.

### E002 — whole-turn candidates ([E002-joint-turns.md](E002-joint-turns.md))

The settings: `joint=2` whole turns with pairs of moves; `joint_rounds=3`
the best turn found becomes the one to beat, three times; `joint_top=4`
pairs only among the four most important legions.

| # | Command | Why | Time |
|---|---|---|---|
| 1 | `tools/trial.sh E002-big-model "joint=2,joint_rounds=3,joint_top=4" 6000` | The laptop's small run again with twice the games: is there anything at all | 1 h |
| 2 | `tools/trial.sh E002-big-hidden "joint=2,joint_rounds=3,joint_top=4" 3000 ai+r+h` | The real player: hidden, playout estimates | 3-5 h |
| 3 | `tools/trial.sh E002-big-hidden-plain "joint=2,joint_rounds=3" 3000 ai+r+h` | Without the legion ranking, to see what the ranking is worth | 3-5 h |
| 4 | `tools/trial.sh E002-big-64 "joint=2,joint_rounds=3,joint_top=4" 2000 ai+r+h --rollouts 64 --horizon 4` | More rollouts: the screening stage uses half of them, so it should be the more reliable here | 8-12 h |
| 5 | `tools/trial.sh E002-big-strong "joint=2,joint_rounds=3,joint_top=4" 1000 ai+r+h --strong --rollouts 128 --horizon 4` | The GUI's player. Slow (deep battles): run last, and stop it if a game takes over two minutes of wall time on average | a day |

Items 1 to 4 are done (13 December; results in E002's file). Item 5 is
still to run. Then, now that this machine is known to do 3,000 hidden
games in two and a half minutes:

| # | Command | Why |
|---|---|---|
| 6 | `tools/trial.sh E002-confirm "joint=2,joint_rounds=3,joint_top=4" 12000 ai+r+h --seed 2` | Item 2 again, four times the games, other dice: is +2.6 a seat real, and does the lone +x seat gain or only the lone plain seat lose |
| 7 | `tools/trial.sh E002-confirm-64 "joint=2,joint_rounds=3,joint_top=4" 8000 ai+r+h --rollouts 64 --horizon 4 --seed 2` | Item 4 likewise |
| 8 | `for t in 2 3 6 8; do tools/trial.sh E002-top "joint=2,joint_rounds=3,joint_top=$t" 6000 ai+r+h; done` | How many legions to rank in |
| 9 | `for r in 1 2 5; do tools/trial.sh E002-rounds "joint=2,joint_rounds=$r,joint_top=4" 6000 ai+r+h; done` | How many rounds |
| 10 | `tools/trial.sh E002-nopairs "joint=1,joint_rounds=3,joint_top=4" 6000 ai+r+h` | Are the pairs worth anything, or is it the ranked single moves and the holds |
| 11 | `for f in 2 8; do tools/trial.sh E002-finalists "joint=2,joint_rounds=3,joint_top=4,joint_finalists=$f" 6000 ai+r+h; done` | The second stage's width |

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

### E003 — the Titan's own keeping, and the hunt ([E003-remnant-and-hunt.md](E003-remnant-and-hunt.md))

After items 6 to 11 (minutes each). `git pull` and rebuild first: these
need the code of 13 December.

| # | Command | Why |
|---|---|---|
| 12 | `for k in 3 4 5; do tools/trial.sh E003-keeps "titan_keeps=$k" 6000 ai+r+h; done` | The Titan's legion keeps its Angel unless it stays this high |
| 13 | `for h in 0.25 1; do tools/trial.sh E003-hunt "hunt=$h" 6000 ai+r+h; done` | The hunt term in whole games (level from one position on the laptop) |
| 13b | `for p in 0.5 1 2; do tools/trial.sh E003-prospect "prospect=$p" 6000 ai+r+h; done; tools/trial.sh E003-prospect-hunt "prospect=1,hunt=0.5" 6000 ai+r+h` | Enemy legions with a muster ahead of them as targets: in the value of an attack, then also as something to close on |
| 16 | `build/release/game_sim --players ai+r+x,ai+r --x decisive=1 --games 20000 \| grep -E "games,\|wins" \| tee docs/experiments/results/E011-decisive-2p.log`; the same with `ai+r+h+x,ai+r+h` and with `--rollouts 64 --horizon 4` (8,000 games), appended with `tee -a` | `decisive` in whole two-player games (E011): level on the laptop's 1,000 |
| 14 | `for p in 1150 1279; do build/release/game_sim --players ai+r,ai+r --from tests/positions/ethan1/behind-$p.behemoth --games 10000 --rollouts 64 --horizon 4; done 2>&1 \| grep -E "games,\|wins" \| tee docs/experiments/results/E003-positions-64.log` | The two positions played out by stronger players: is Red (first seat) still even at 1150, and does Blue (second seat) finish the Titan at 1279 with more rollouts |
| 15 | the same as 14 with `--strong --rollouts 128 --horizon 4 --games 1000` in place of `--rollouts 64 --horizon 4 --games 10000`, to `E003-positions-strong.log` | The GUI's player in the same two positions; hours: run it with item 5 at the end |

For 8 to 13, one table per item in E002's file (setting, lone +x, lone
plain, the pair's two shares), and one sentence. A loop appends all its
settings to the same results file: that is intended.

### E013 — one player keeps the Gargoyles together against a field that splits them

The user's theory: with four or more players (perhaps three), if everyone else
splits the Gargoyles, keeping both in one legion and mustering round the edge
may beat fighting for the centre. The opening study drew every player's split
at random, so it never measured this. One seat (`+o`) is forced to the splits
named; the others play the policy's split. Mulligan and 6 are the policy's
(`--o-mulligans 22` with three players, `14` with more). The first line of
each run is the forced seat; level is 100 / players. Splits `0,5` are the
control and should come out level.

```sh
for n in 3 4 5 6; do
  rest=$(printf ',model+r%.0s' $(seq 2 $n)); m=$([ $n = 3 ] && echo 22 || echo 14)
  for s in 0,5 1,4 2,3; do
    echo "== $n players, --o-splits $s, model+r --rollouts 4, 20000 games"
    build/release/game_sim --players model+r+o$rest --o-splits $s --o-six 9 --o-mulligans $m \
        --rollouts 4 --games 20000 --seed 131 | grep -E "games,|wins"
  done
done | tee docs/experiments/results/E013-gargoyles-big.log
```

Then the same loop with `ai+r+h+o` and `ai+r+h` in place of `model+r+o` and
`model+r`, without `--rollouts 4`, 6,000 games, to
`E013-gargoyles-big-hidden.log`. Splits: 0, 5 gargoyles split; 1, 4 both with
the Angel; 2, 3 both with the Titan.

### E010 — splits by context ([E010-splits-by-context.md](E010-splits-by-context.md))

```sh
for x in split_safe=0.02 split_safe=0.1 split_safe=0.3 split_safe=0.02,split_six=1 split_safe=0.1,split_six=1 split_safe=0.3,split_six=1; do
  tools/trial.sh E010-splits "$x" 6000 ai+r+h
done
```

Three of a kind shed from a seven, and a six splitting, only where neither
half is in danger. Both lost badly as blanket rules; the question is
whether any setting is level or better.

### E011 — `decisive` with the hunt, in whole games

```sh
for x in policy_decisive=1 decisive=1,policy_decisive=0,hunt=0.5 decisive=1,hunt=0.5; do
  echo "== $x, ai+r+x against ai+r, 20000 two-player games"
  build/release/game_sim --players ai+r+x,ai+r --x $x --games 20000 | grep -E "games,|wins"
  echo "== $x, three players"; tools/trial.sh E011-decisive-hunt-3p "$x" 6000 ai+r+h
done | tee docs/experiments/results/E011-decisive-hunt.log
```

The three are: the rollout policy's half alone (mends 578), the root's half with the hunt alone (mends 499), and both.
This replaces item 16 (rebuild first: `decisive` now also weighs both
Titans in exposure and in the hunt). It scores 95% on the five benchmark
positions against 65% for the standard player; level in 2,000 two-player
games on the laptop.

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

### E012 — positions mined from self-play ([E012-mined-positions.md](E012-mined-positions.md))

First, verify the laptop's eight finds (their two noted turns played out again):

```sh
tools/mine.py 3000 /tmp/verified tests/positions/mined-planner/*.behemoth | tee docs/experiments/results/E012-verify-planner.log
```

The same for `tests/positions/mined-decisive/*.behemoth`, to `E012-verify-decisive.log`.

Then mine at scale. The planner-against-lookahead pairing (the second
`xargs` line) is the one that finds things; run it first, and the
64-rollout pairing only if there is time.

```sh
mkdir -p /tmp/mine && build/release/game_sim --players ai+r,ai+r,ai+r --games 2000 --seed 12 --mine /tmp/mine | grep games,
ls /tmp/mine/*.behemoth | xargs -P 12 -n 40 tools/mine.py 2000 tests/positions/mined > /dev/null   # 12 at once, 16 threads each
ls /tmp/mine/*.behemoth | MINE_SHALLOW=ai xargs -P 12 -n 40 tools/mine.py 2000 tests/positions/mined-planner > /dev/null   # the planner against the lookahead
```

Each game stops at one movement phase of rounds 11 to 15. `tools/mine.py`
has a shallow and a deep player make the turn; where they differ both are
played out (2,000 games a side), and the positions with a gap of 8 points
or more are copied to `tests/positions/mined/` with both turns and the
shares in their notes. Commit that directory. (`xargs -P` runs several
at once; if `game_sim` already uses every thread, lower `-P` or pass
nothing and wait.)

### Review of the human game under each setting (minutes each)

    for x in joint=0 joint=2,joint_rounds=3 joint=2,joint_rounds=3,joint_top=4; do
        echo "== $x"; build/release/game_sim --review tests/games/Ethan1.behemoth --rollouts 256 --horizon 4 --x $x | tail -4
    done | tee docs/experiments/results/E002-review-256.log

The last lines give, for each player, how the turns actually played
compare with the AI's. Put the three small tables in E002's file. A
setting is better at finding good turns the nearer the "mean gain where
different" is to what a person would call fair; more *ahead* turns for
Blue means the setting is missing turns the person found.

## When something is unclear

Ask the user. Do not guess at what a number means or fill a table with
an estimate. If a command in the queue fails as written (an option
renamed since this was written), `build/release/game_sim --help` and the
top of `tools/game_sim.cpp` list the options: fix the command, say in
the experiment file what you ran instead, and carry on.
