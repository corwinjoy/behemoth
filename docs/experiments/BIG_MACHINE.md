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

### How to read this section

- **The table is the queue.** One row for every experiment that is waiting, running, or finished and not yet judged.
  The laptop keeps it up to date; a machine changes only the *State* and *Result so far* of its own rows.
- **States.** *Queued*: not started. *Running*: a machine has claimed it. *Recorded*: the machine has finished and
  written the numbers down, and the laptop has not yet decided what they mean. *Decided*: adopted, level (deleted) or
  behind (deleted); the row then leaves this file and the answer is in the experiment's file and in
  [OVERVIEW.md](OVERVIEW.md).
- **"Record the numbers only"** (older blocks say "no verdict") is an instruction to the machine's Claude: write
  down what was measured and do not say whether the idea is good. It says nothing about whether the experiment has
  been tried. The laptop writes the verdict, because a single run at 1,000 games is rarely enough to tell.
- **Reading a result.** A margin is the new player's win share less the default's, in points. *Level* means within
  two standard errors of zero over two seed sets. A lone result near +1.5 to +2 on the usual seeds is seat skew until
  seed 9 agrees.
- **Each machine**: take your rows in order, top first. Pull before starting a row; rebuild where the block says so.
  You do not read this file in the middle of a job, so a change is seen only when the job ends.
- Finished blocks are in [BIG_MACHINE_ARCHIVE.md](BIG_MACHINE_ARCHIVE.md), unchanged.

### Waiting or running (30 December)

| Machine | Order | Experiment | The idea in a sentence | Kind, hours | State |
|---|---|---|---|---|---|
| First | 3 | E194 `doubt_alt`, `doubt_floor` | The AI's attack margins (for the Titan's own attacks, attacks on a Titan's legion, attacks the estimate calls lost) were found to act seldom; two fixes make them bite, each tested against the margins as they are. | Two position tests, 4 | Recorded (21:42 UTC): `doubt_alt=1` +3.69 ± 1.71 over 47 positions; `doubt_floor=0.01` +1.11 ± 1.66 over 48 |
| First | 3b | E197 margins as a default | The three attack margins (Titan's own attacks, attacks on a Titan's legion, attacks the estimate calls lost) with the E194 fix that makes them act, against the default player with none. | Game trial, 2.5 to 5 | Running (claimed 21:50 UTC) |
| First | 3c | E199 `plan_quiet`, variants a and b | A legion with no attack on offer takes the move a one-legion growth plan values most (and, in b, the muster that plan assumed); the plan matches a person's quiet moves better than the AI does (E198). | Game trials, 5 to 10 | Queued |
| First | 4 | E181 styles | The same AI with a cautious ("turtle") and an aggressive ("rusher") set of weights: is either a real opponent, to test rules that come out level when the AI only plays itself? | Game trial, 5 | Queued |
| First | 5 | E196 `muster_skip`, `hopeless_any` | Two rules the GUI's player has on at the user's word, never measured: no weak filler creature into a strong legion of five, and the hopeless-defence flee test made always. | Two position tests, 4 | Queued |
| Second | 4 | E187c `muster_threat` from positions | The muster picked by growth times the legion's chance of surviving the enemies in reach; the game trial was level (both fixes in), but the rule acts late (median turn 26), which calls for a position test. | Position test, 2 | Queued |
| Second | 5 | E199 `plan_quiet`, variants c and d | The same with the risk gate off (c), and with the plan's centre-line creatures at their fitted values (d). | Game trials, 5 to 10 | Queued |
| Third | 1 | E183 `route_credit` | The lookahead's comparison of moves gives credit for a Troll, Lion or Ogre legion ending nearer the lands that enter the centre. | Game trial and mining, 10 | Recorded (31 Dec 02:14 UTC): `route_credit=0.03` -1.6 ± 1.5, `route_credit=0.1` -4.7 ± 1.5 over two seed sets |
| Third | 2 | E177b `route_entry` on seed 9 | The older form of the same idea (a land's value counts its way into the centre) came out +4.2 ± 2.1 on the usual seeds; this repeat on other seeds says whether that is real. | Game trial, 2.5 | Running (claimed 31 Dec 02:20 UTC) |
| Third | 3 | E190 `titan_floor` | The Titan's own legion makes no attack the battle estimate puts under 60% (or 75%), unless it has no other move. | Position test, 4 | Queued |
| Third | 4 | E195 `battle_tree_leaf` | The battle search scores the positions it looks ahead to by where creatures stand (reach, the Titan's danger, ground), not by material alone; tried on battle suites in E098 with a mixed result and never in games. | Game trial, 2.5 to 5 | Queued |

### Recorded, the laptop's decision owed

| Experiment | The idea in a sentence | What was measured | Reading so far |
|---|---|---|---|
| E187b `muster_threat` | The muster picked by growth times the legion's chance of surviving. | +3.5 ± 2.1 on the usual seeds, −2.6 ± 2.1 on seed 9: +0.45 ± 1.5 together | Level as a game trial (both fixes in). E187c (position test) decides |
| E182 `cyclops_third` | A third Cyclops before the first Gorgon. | +2.9 ± 1.9 over positions (tested before the user's conditions on room and rangestrike stacks) | Candidate; repeat with the conditions |
| E192 `titan_lead` | The Titan's legion attacks only at a chance at least the player's standing. | −0.07 ± 1.57 over 48 positions; 280 of 400 games differ | Decided: level, deleted |
| E194 `doubt_alt` | A marked attack is compared with the best turn that is not one. | +3.69 ± 1.71 over 47 positions, head to head on the GUI's margins | Decided: on in the GUI's player; as a default, E197. `doubt_floor` level (+1.11 ± 1.66), deleted |
| E193 `clock_titan` | The attacker stops guarding its Titan as time runs out. | −1.7 ± 2.1 usual seeds, +3.9 ± 2.1 seed 9: +1.1 ± 1.5 together | Decided: level in games; stays in the GUI's player at the user's word, off by default |
| E183 `route_credit` | A credit in the lookahead for a centre-line legion ending nearer the entry lands. | 0.03: −1.6 ± 1.5; 0.1: −4.7 ± 1.5, both over two seed sets | Decided: level, then behind once it acts; deleted |
| E187 (first run) | See E187b. | Stopped as behind at 500 games | Void: it measured a bug (the weakest creature always taken) |

### Standing notes for every machine

- The trial player's default has `split_each=1,split_doubt=3` (E169, E175) and the battle write-off `sunk=8` (E166).
  A job already running keeps its build; give the build's commit in each write-up.
- The build compiles for the machine's own processor with link-time optimisation; results may differ in the last
  digit between machines, which the user accepts.
- For a trial of 1,000 games a line-up put `TRIAL_CHUNKS=2` in front of `tools/trial.sh`.
- Write only your own experiments' files; `git pull --rebase` before every push.

### The blocks

Each block: what to do and what to write down. The idea is in the table above and, in full, in the experiment's file.

#### E189: the growth count's seven (first machine)

Read `docs/experiments/E189-shed-kept.md`. **Pull and rebuild first** (the build must know `shed_kept`). Run its Test
section; mind its note on seconds a game. Record both line-ups by seat. Record the numbers only; the laptop decides what they mean.

#### E185b: the growth and route credits together, on seed 9 (first machine, after E189; about 2.5 hours)

No rebuild needed beyond E189's.

    TRIAL_CHUNKS=2 tools/trial.sh E185-g1r-s9 "growth_credit=1,route_credit=0.03" 1000 ai+r+h --seed 9

Record both line-ups by seat in `docs/experiments/E185-growth-credit.md`. Record the numbers only; the laptop decides what they mean.

#### E194: the doubt margins made real (first machine, after E185b and before E181; about 4 hours)

Read `docs/experiments/E194-doubt-real.md`. **Pull and rebuild first** (the build must know `doubt_alt` and
`doubt_floor`). Run the two position tests of its Test section; note the `--base-x` on both the mining and the play-on.
Record the numbers only; the laptop decides what they mean.

#### E197: the acting attack margins as a default (first machine, after E194 and before E181; 2.5 hours, 5 with seed 9)

Read `docs/experiments/E197-doubts-default.md` and run its Test section (any build from `5a88e84` on knows the four
settings; pull first all the same). Record the numbers only; the laptop decides what they mean.

#### E199: the growth plan decides quiet moves (first machine: a and b, before E181; second machine: c and d, after E187c)

Read `docs/experiments/E199-plan-quiet.md` and [PLAN_DEC31.md](PLAN_DEC31.md) step 1. **Pull and rebuild first** (the
build must know `plan_quiet`, `plan_risk`, `plan_muster`, `plan_line`; `route_credit` is gone). First machine: the
trials named `E199-a` and `E199-b` of its Test section, each on the usual seeds and then on seed 9 unless stopped as
behind. Second machine: `E199-c` and `E199-d` the same way. Leave `trial.sh`'s stop rule on. Record what the file's
Test section asks for. Record the numbers only; the laptop decides what they mean.

#### E181: scripted opponent styles (first machine, after E185b)

Read `docs/experiments/E181-styles.md`. Pull and rebuild first (the build is about 20% faster since `de43cac`). Run:

    TRIAL_CHUNKS=2 tools/trial.sh E181-turtle "caution=1.5,points=0.2,enemy_loss=0.2" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E181-rusher "caution=0.2,points=1,enemy_loss=1" 1000 ai+r+h

Record both line-ups by seat in the file's Results, with mean game length. Record the numbers only; the laptop decides what they mean.

#### E196: two of the GUI player's rules from positions (first machine, after E181; about 4 hours)

Read `docs/experiments/E196-gui-rules.md` and run its Test section (no rebuild needed beyond a pull: both settings
are in every recent build). Record the numbers only; the laptop decides what they mean.

#### E187b: the muster pick by the legion's own risk, fixed (second machine)

The first E187 measured a bug: the setting's first candidate (the weakest creature) was priced on a different worth
table and won every pick, as the machine's mining showed. Fixed on 30 December. **Stop any E187 trial still running,
pull and rebuild first.** Then run E187's mining count again (400 games) and record which creature is taken for which
as before (**a second fix followed an hour later: a legion several enemies could beat scored every candidate 0 and took the first; if the trials have not started, pull and rebuild again; if they have, carry on and record the build**); then the three commands of the Test section of `docs/experiments/E187-muster-threat.md` with the names
`E187b-...`. Record both line-ups by seat. Record the numbers only; the laptop decides what they mean.

#### E187c: the muster pick by the legion's own risk, from positions (second machine, after E193; about 2 hours)

Read the section "E187c" at the end of `docs/experiments/E187-muster-threat.md`. **Pull and rebuild first** (the
build must be `9f8e613` or later, which has both fixes), and run its two commands. Record the numbers only; the laptop
decides what they mean.

#### E183: a route credit inside the lookahead (third machine)

Read `docs/experiments/E183-route-credit.md`. **E177's remaining steps are withdrawn** (the play-on and the seed 9
reruns; finish the trial that is running and record it): a saved-game review on the laptop shows `route_entry` does
not change where legions go, at any weight, so there is nothing left for E177 to measure. Pull and rebuild (the build
must know `route_credit`; it is also about 20% faster since `de43cac`), then run the five commands of the file's Test
section in order. Record both line-ups by seat for each trial, the mining run's count, stages and median turn, and,
if the trial logs show musters by creature, how many Warbears, Minotaurs, Giants and Dragons the `+x` and the plain
seats mustered. Record the numbers only; the laptop decides what they mean.

#### E177b: `route_entry` alone, on seed 9 (third machine, after E183)

E177 has `route_entry=0.5` alone at +4.2 +- 2.1 on the usual seeds (35.2 against 31.0), which favour the first seat
by about 1.5. The repeat that decides whether it is a result:

    TRIAL_CHUNKS=2 tools/trial.sh E177-entry-s9 "route_entry=0.5" 1000 ai+r+h --seed 9

Record both line-ups by seat in `docs/experiments/E177-centre-route.md`. Record the numbers only; the laptop decides what they mean.

#### E190: a floor under the Titan legion's own attacks (third machine, after E177b)

Read `docs/experiments/E190-titan-floor.md`. **Pull and rebuild first** (the build must know `titan_floor`). Run its
Test section at 0.6 and at 0.75. Record the numbers only; the laptop decides what they mean.

#### E195: the battle tree's leaves scored by position, in games (third machine, after E190; 2.5 hours, 5 with seed 9)

Read `docs/experiments/E195-tree-leaf.md`. Pull and rebuild first. Run its Test section. Record the numbers only; the
laptop decides what they mean.

## When something is unclear

Ask the user. Do not guess at what a number means or fill a table with
an estimate. If a command in the queue fails as written (an option
renamed since this was written), `build/release/game_sim --help` and the
top of `tools/game_sim.cpp` list the options: fix the command, say in
the experiment file what you ran instead, and carry on.
