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

**Order of this file (28 December):** the blocks below are newest first, by experiment number. Nothing in them
was changed by the sorting. Which machine runs a block, and after what, is in its heading as before.

**Open now (28 December, at the user's word):**

- **Note from the second machine (30 December, 03:30 UTC): E186 is claimed and started here at the user's word. Third machine: skip E186.**
- **Second machine, after E173, 29 December, at the user's word: E176** (below), about nine hours. Pull and rebuild first.
- **First machine (free after E169), 29 December, at the user's word: E175** (below), about two hours. Pull and rebuild first.
- **Third machine, E177, cut down (laptop, 29 December 11:20 UTC, answering your timing note):** let the trial of the three together finish as it is. Then run only `route_entry=0.5` alone, with `TRIAL_CHUNKS=2` in front of `tools/trial.sh` (500-game parts, so fewer cores wait on the last games of a part). Skip the trials of `seven_ground=1` and `centre_rung=2` alone unless the three together come out with the lone `+x` seat less the lone plain seat at +3.0 or more. Then the play-on of step 3. Seed 9 reruns as written, with `--seed 9` (one part). In every write-up give seconds a game by part size, so the laptop can size later blocks.
- **Third machine, after the E177 trial now running: E183** (a route credit inside the lookahead; E177's play-on and seed 9 reruns are withdrawn; about 10 hours; below).
- **Second machine, after E176: E182** (legion themes: three position tests, about 6.5 hours; below).
- **First machine, after E180: E184** (a hunt credit inside the lookahead; about 5 hours; below), **then E181**.
- **Third machine, after E183: E177b** (`route_entry=0.5` on seed 9, 2.5 hours; below). E186 was taken by the second machine at the user's word.
- **First machine, after E185 and before E181 (30 December): E189** (`shed_kept`, about 5 hours; below). Pull and rebuild first.
- **Third machine, after E177b (30 December): E190** (`titan_floor`, two position tests, about 4 hours; below). Pull and rebuild first.
- (moved) Third machine, after E183: E186 (the growth credit by dynamic programming; about 5 hours; below).
- **Second machine, now: E187b** (E187 again with the bug fixed; stop E187, pull and rebuild first; about 5 hours; below).
- ~~Second machine: E187~~ (void: a muster pick by the legion's own risk; pull and rebuild first; about 5 hours; below).
- Second machine, done: E184b (the hunt credit for sevens only; pull and rebuild first; below).
- **First machine, after E184: E185** (a growth credit inside the lookahead; about 8 hours; below), then E181 (scripted opponent styles, two game trials, about 5 hours; below).
- **First machine (free), 29 December, at the user's word: E178, then E179, then E180** (below), about eleven hours in all. Pull and rebuild first; the build must know `costly` and `strike_turns`.
- **All machines, from the commit that says so (29 December):** the trial player's default now has `split_each=1,split_doubt=3` (E169, E175). A job already running keeps its build; say the build's commit in each write-up, as you do.
- **Third machine, 29 December, at the user's word: E177** (below), about ten hours. Pull and rebuild first.
- **Third machine, now (laptop, 29 December 08:05 UTC): E174's table 7** (blocks and gifts in the centre) was added to the block after you had finished tables 1 to 6. Please add it to `tools/routes_tables.py` and to `E174-routes.md`. Your finding that the centre is entered only from lands 1, 8, 15, 22, 29 and 36 and left r-1 lands past the entry land makes "the land ahead" exact: use it. About an hour.
- **Third machine (idle), 29 December, at the user's word: E174** (below): an analysis of the saved games, most of it yours to write as a Python tool.
- **Second machine (free after E170), 29 December, at the user's word: E173** (below), about four hours. Pull and rebuild first.
- **All machines (laptop, 29 December): faster build.** The build now compiles for the machine's own processor with link-time optimisation, and the battle move generator remembers its answers (exact: results unchanged by it; the compiler flags may change a result in the last digit, which the user accepts). On the laptop a six-game run takes 65 s against 91 s. **Pull and rebuild before your next job, not in the middle of one** (the first configure after the pull picks the flags up; the link takes a few minutes longer). Note your first job's seconds a game beside the old figure.

- **First machine:** E164 is stopped (the user, 28 December). **E169 as cut down** (below), now: about ten hours.
- **First machine, after E169's last setting (laptop, 29 December):** do run the play-on that was skipped for `split_stand=0.6,split_rolls=2`. It is the GUI player's setting, and `split_stand=0.6` alone was played at 396 of 400, so the two rows should match. Positions are already mined: `D=train/data/diverge/split_stand_0_6_split_rolls_2 MAX=32 P=32 tools/flagged_playon.sh E169-split_stand_0_6_split_rolls_2 30 --threads 6`, and fill its row. About two hours.
- **Second machine:** E166, E168 and E167 (done), then **E172**, and then nothing: **E170 and E171 have moved to the third machine** (28 December). Do not start them; if one is already running, finish it and say so here.
- **Note from the second machine (29 December, 00:05 UTC): E170 is claimed and started here at the user's word. Third machine: skip E170; E171 stays yours.**
- **Third machine (new, 28 December):** set up as under *Setting up* but on branch `selfplay` (`git checkout selfplay`), then **E171**, then **E170** (below). Write only those two experiments' files. If the second machine has noted here that it already started one, skip that one. **E159, E163 and E165 are withdrawn**: stop E159 if it is running,
  write what it had reached into its file, and do not start E163 or E165.

Why: a game trial of 1,000 a line-up resolves 2.1 points, and these rules change a few decisions in a hundred, so
their effect on whole games is under that. They will be measured instead from positions where the rule changes the
decision, each played on both ways (`game_sim --diverge`, then `tools/flagged_playon.sh`); that block follows.

Everything else below has run and is kept as the record of what was asked.

### E172: a blocker left beside an enemy Titan (**second machine**, after E167 and before E170; pull, no rebuild needed beyond E170's)

Why (idea 34): 23 December game, turn 22. Red's Cyclops and two Gargoyles stand in 40 beside Green's Titan (two
Angels and the Titan, in 38), Red's Titan's six a land away. The lookahead moves the three to 140; the person left
them to shut the Titan's way out. Played on both ways, the default player in every seat:

    D=tests/positions/blocks tools/flagged_playon.sh E172-block 1000

In `docs/experiments/E172-block.md`: Red's share after each, the difference with its error, and how often Green's
Titan is dead within five turns after each (from the games' records, if the log gives it; else say it does not).
No verdict.

### E171: what seeing every legion is worth (**third machine**, first; moved from the second 28 December)

Why (idea 35): the AI's guesses at what an unseen legion holds have never been measured. First the ceiling: a seat
that sees every legion (`ai+r`) against seats that see what the rules show (`ai+r+h`). If seeing all is worth under
two points there is nothing to gain from better guesses and the idea closes; if more, the guesses are compared with
the truth next. This is a difference in every decision, so a game trial can show it. Open first and open last, to
take the first seat's edge out:

    for p in ai+r,ai+r+h,ai+r+h ai+r+h,ai+r+h,ai+r ai+r+h,ai+r,ai+r ai+r,ai+r,ai+r+h; do
      build/release/game_sim --players $p --games 1000 --seed 3 2>&1 | tail -3 | sed "s/^/$p  /"
    done | tee docs/experiments/results/E171-open.log

In `docs/experiments/E171-open.md`: each line-up's wins by seat, and the open seat's share less the hidden seats'
mean share in the same line-up, with its error. No verdict.

### E178: does a seven held to strike make the attack? (**first machine**, 29 December; a count, about an hour)

Why: `docs/experiments/E178-held-follow.md`. **Pull and rebuild first.**

    d=train/data/diverge/E178-strike0; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "split_strike=0" --diverge $d --games 400 --seed 3

Each line of `$d/playon.txt` is `position|the --x player's choice|the default's choice`. Take the positions where the
default's choice keeps the seven whole (no `Split off` for the legion the `--x` choice splits), 48 of them drawn as
`tools/flagged_playon.sh` draws with `SPREAD=1`. From each, play 8 games with the default's choice forced
(`--from $d/POSITION.behemoth --first "THE DEFAULT'S CHOICE" --games 8 --seed 7 --verbose`, all seats `ai+r+h`) and
follow the held seven through its owner's next two turns. The tool is yours to write (Python under `tools/`); if
`--verbose` does not print what is needed, say what is missing and use `--record-moves` or `--record-attacks` if they do.

Count, over the 384 games, for the turn of the hold and the next turn of that player:
(a) the seven attacked an enemy legion; (b) of those, one holding a Titan; (c) it won the battle; (d) it split on
the next turn without having attacked; (e) it stayed whole and did not attack; (f) it was attacked first. If the
output shows the roll and which enemy legions the roll let it reach, also: of the turns where some attack was
open to it, how many it took. In `docs/experiments/E178-held-follow.md`: the counts, the tool's command, what could
not be had. No verdict.

### E179: hold-to-strike two turns ahead, `strike_turns=2` (**first machine**, after E178; about 2.5 hours)

Why: `docs/experiments/E179-strike-turns.md`.

    d=train/data/diverge/E179-strike_turns_2; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "strike_turns=2" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E179-strike-turns 30 --threads 6

Report as E173's table: games that differed and at which stage, median turn of all and of the 48, the mean with its
error from the positions' spread, positions ahead and behind by more than 14. No verdict.

### E177b: route_entry alone, on seed 9 (**third machine**, after E183; about 2.5 hours)

E177 has `route_entry=0.5` alone at +4.2 +- 2.1 on the usual seeds (35.2 against 31.0), which favour the first seat
by about 1.5. The repeat that decides whether it is a result:

    TRIAL_CHUNKS=2 tools/trial.sh E177-entry-s9 "route_entry=0.5" 1000 ai+r+h --seed 9

Record both line-ups by seat in `docs/experiments/E177-centre-route.md`. No verdict.

### E189: the growth count's seven (**first machine**, after E185 and before E181; about 5 hours)

Read `docs/experiments/E189-shed-kept.md`. **Pull and rebuild first** (the build must know `shed_kept`). Run its Test
section; mind its note on seconds a game. Record both line-ups by seat. No verdict.

### E190: a floor under the Titan legion's own attacks (**third machine**, after E177b; about 4 hours)

Read `docs/experiments/E190-titan-floor.md`. **Pull and rebuild first** (the build must know `titan_floor`). Run its
Test section at 0.6 and at 0.75. No verdict.

### E187b: the muster pick by the legion's own risk, fixed (**second machine**, now; about 5 hours)

The first E187 measured a bug: the setting's first candidate (the weakest creature) was priced on a different worth
table and won every pick, as the machine's mining showed. Fixed on 30 December. **Stop any E187 trial still running,
pull and rebuild first.** Then run E187's mining count again (400 games) and record which creature is taken for which
as before (**a second fix followed an hour later: a legion several enemies could beat scored every candidate 0 and took the first; if the trials have not started, pull and rebuild again; if they have, carry on and record the build**); then the three commands of the Test section of `docs/experiments/E187-muster-threat.md` with the names
`E187b-...`. Record both line-ups by seat. No verdict.

### E187 (void: run on the bug above; kept for the record)

Read `docs/experiments/E187-muster-threat.md`. **Pull and rebuild first** (the build must know `muster_threat`; the
`hunt_credit` setting is gone). Run the three commands of its Test section and the count it asks for. Record both
line-ups by seat. No verdict.

### E186: the growth credit by dynamic programming (**third machine**, after E183; about 5 hours)

Read `docs/experiments/E186-growth-plan.md`. Pull and rebuild (the build must know `growth_plan`), check that
`--x "growth_credit=1,growth_plan=4"` is accepted, then run the two trials of the file's Test section. Record both
line-ups by seat and seconds a game beside E183's. No verdict.

### E184b: the hunt credit for sevens only (**second machine**, after E182; 2 to 5 hours)

Read the last section of `docs/experiments/E184-hunt-credit.md` ("a second form"). **Pull and rebuild first**: the
setting has the same name and means something else from this commit on. Mine, then run the game trial or the
position test as the mining count decides (the rule is in the file). Record under "Results, second form". No verdict.

### E185: a growth credit inside the lookahead (**first machine**, after E184 and before E181; about 8 hours)

Read `docs/experiments/E185-growth-credit.md`. Pull and rebuild (the build must know `growth_credit`), then:

    d=train/data/diverge/E185; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "growth_credit=1" --diverge $d --games 400 --seed 3   # count, stage, median turn
    TRIAL_CHUNKS=2 tools/trial.sh E185-g1 "growth_credit=1" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E185-g1-s9 "growth_credit=1" 1000 ai+r+h --seed 9
    TRIAL_CHUNKS=2 tools/trial.sh E185-g1r "growth_credit=1,route_credit=0.03" 1000 ai+r+h

Record both line-ups by seat for each trial and seconds a game beside E184's. No verdict.

### E184: a hunt credit inside the lookahead (**first machine**, after E180 and before E181; about 5 hours)

Read `docs/experiments/E184-hunt-credit.md`. Pull and rebuild (the build must know `hunt_credit`), then run the three
commands of the file's Test section in order. Record both line-ups by seat for each trial, the mining run's count,
stages and median turn, and attacks made and won and points scored by the `+x` and the plain seats if the logs give
them. No verdict.

### E183: a route credit inside the lookahead (**third machine**, in place of the rest of E177; about 10 hours)

Read `docs/experiments/E183-route-credit.md`. **E177's remaining steps are withdrawn** (the play-on and the seed 9
reruns; finish the trial that is running and record it): a saved-game review on the laptop shows `route_entry` does
not change where legions go, at any weight, so there is nothing left for E177 to measure. Pull and rebuild (the build
must know `route_credit`; it is also about 20% faster since `de43cac`), then run the five commands of the file's Test
section in order. Record both line-ups by seat for each trial, the mining run's count, stages and median turn, and,
if the trial logs show musters by creature, how many Warbears, Minotaurs, Giants and Dragons the `+x` and the plain
seats mustered. No verdict.

### E182: legion themes - the Jungle trip, the third Cyclops before a Gorgon, an attack margin for centre legions (**second machine**, after E176; about 6.5 hours)

Read `docs/experiments/E182-themes.md`. Pull and rebuild first: the build must know `jungle_rung`, `cyclops_third` and
`keeper_doubt` (and is about 20% faster since `de43cac`). Three position tests, in this order; each is a mining run
(about 10 minutes) and a play-on of 48 spread positions, 30 games either way (about 2 hours):

    P=ai+r+h,ai+r+h,ai+r+h
    d=train/data/diverge/E182-jungle; mkdir -p $d
    build/release/game_sim --players $P --x "jungle_rung=2" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E182-jungle 30 --threads 6

    d=train/data/diverge/E182-keeper; mkdir -p $d
    build/release/game_sim --players $P --x "keeper_doubt=2" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E182-keeper 30 --threads 6

**Changed 29 December, 19:40 UTC (the user): the third test is no longer `serpent_third` (deleted from the code).** It is
`cyclops_third`: pull and rebuild before it.

    d=train/data/diverge/E182-cyclops; mkdir -p $d
    build/release/game_sim --players $P --x "jungle_rung=2,cyclops_third=1" --base-x "jungle_rung=2" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E182-cyclops 30 --threads 6 --base-x "jungle_rung=2"

If a Serpent test was already run, record it as it is and run this one after it. For each test record, in the file's
Results: games of 400 that differed and at which stage, the median turn (all, and the positions played), the mean
difference with its standard error, and how many positions were ahead or behind by more than 14. For the Jungle test
also say, from the mined list, how many of the differing first moves were a move into a Jungle. No verdict.

### E181: scripted opponent styles (**first machine**, after E180; about 5 hours)

Read `docs/experiments/E181-styles.md`. Pull and rebuild first (the build is about 20% faster since `de43cac`). Run:

    TRIAL_CHUNKS=2 tools/trial.sh E181-turtle "caution=1.5,points=0.2,enemy_loss=0.2" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E181-rusher "caution=0.2,points=1,enemy_loss=1" 1000 ai+r+h

Record both line-ups by seat in the file's Results, with mean game length. No verdict.

### E180: the position after a costly win (**first machine**, after E179; about 7 hours)

Why: `docs/experiments/E180-costly-win.md`.

**A. Measurement (about 1.5 hours):**

    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --games 2000 --seed 21 --record-attacks train/data/E180-attacks.tsv

The file's columns are written by `tools/game_sim.cpp` (search `record_attacks`; E102 and E108 read the same file).
For rows of kind A where a battle was fought and won: bucket by the share of the legion's worth kept
(`value_after / value`: under 0.4, 0.4 to 0.6, 0.6 to 0.8, over 0.8), and apart by whether the legion held the
Titan. For each bucket: the count, the mean of the judge's standing after (`after`), and the share of those players
who went on to win the game, with its standard error. Beside them, the same two numbers for kind T rows (turns
without an attack) in bands of `after` matched to each bucket's mean, so the judge's general calibration is seen
next to it. If the file does not hold who won the game, say so and report what it does hold.

**B. Position tests (about 2.5 hours each):**

    for v in 0.1 0.2; do
      d=train/data/diverge/E180-costly_$v; mkdir -p $d
      build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "costly=$v" --diverge $d --games 400 --seed 3
      D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E180-costly-$v 30 --threads 6
    done

If fewer than 48 games differ for a value, play all that do. Report as E173's table, plus how many of the differing
positions have the default attacking and the setting not, and the reverse. In `docs/experiments/E180-costly-win.md`.
Push after each part. No verdict.

### E177: toward the centre - `route_entry`, `seven_ground`, `centre_rung`, apart and together (**third machine**, 29 December)

What and why: `docs/experiments/E177-centre-route.md`. **Pull and rebuild first**; the build must have `route_entry`
(`game_sim --x route_entry=0.5 --games 1 --rollouts 8` must not complain of an unknown setting).

**1. Mine each (about 10 minutes each):**

    P3=ai+r+h,ai+r+h,ai+r+h
    for x in "route_entry=0.5" "seven_ground=1" "centre_rung=2" "route_entry=0.5,seven_ground=1,centre_rung=2"; do
      d=train/data/diverge/E177-$(echo $x | tr ',=' '__'); mkdir -p $d
      build/release/game_sim --players $P3 --x "$x" --diverge $d --games 400 --seed 3
    done

Report for each: games of 400 that differed, by stage, and the median turn.

**2. Game trials, 1,000 games a line-up, usual seeds** (four trials, 8,000 games: about 7 hours at 1,200 games an hour):

    tools/trial.sh E177-route "route_entry=0.5" 1000 ai+r+h
    tools/trial.sh E177-seven "seven_ground=1" 1000 ai+r+h
    tools/trial.sh E177-rung "centre_rung=2" 1000 ai+r+h
    tools/trial.sh E177-all "route_entry=0.5,seven_ground=1,centre_rung=2" 1000 ai+r+h

Run the three together **first**, then the parts. For any whose lone `+x` seat less the lone plain seat is +2.0 or more,
run it again at 2,000 a line-up with `--seed 9` (name it `...-s9`), after all four.

**3. Position test of the three together** (about 2 hours), after the trials:

    D=train/data/diverge/E177-route_entry_0.5_seven_ground_1_centre_rung_2 MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E177-all-playon 30 --threads 6

In `docs/experiments/E177-centre-route.md` under Results: the mining table; for each trial the wins by seat in both
line-ups, the margin with its error, seconds a game beside the plain player's (the credit should cost nothing
measurable: say if it does); the play-on's mean with its error from the positions' spread and the positions ahead and
behind by more than 14. Push after each trial. No verdict.

### E176: the Titan-core rule with the shed pair at half value, against the plain player (**second machine**, after E173)

The GUI's player has `titan_core=1,core_shed=0.5`; the trial player has neither. E130 had `titan_core=1` alone at
+0.3 +- 0.86; E173 had half against free at +1.4 +- 1.4, and found the setting changes play in 383 of 400 games, so
this is a game trial. **Pull and rebuild first** (the build must be at or after `acaeabd`, which added `core_shed`).
2,000 games a line-up on the usual seeds and again on seed 9: about nine hours in all at 920 games an hour.

    tools/trial.sh E176-titan-core "titan_core=1,core_shed=0.5" 2000 ai+r+h
    tools/trial.sh E176-titan-core-s9 "titan_core=1,core_shed=0.5" 2000 ai+r+h --seed 9

In `docs/experiments/E176-titan-core.md`: for each run the wins by seat in both line-ups, the lone `+x` seat less the
lone plain seat with its error, and the two runs together; seconds a game beside the plain player's. Push after each
run. If the first line-up of the first run stops as behind, say so and still play the seed 9 run. No verdict.

### E175: each split judged by the lookahead with a margin (`split_each=1,split_doubt=3`), again, across the whole game (**first machine**, 29 December)

E169 had it at +5.7 +- 2.0 over 32 positions, all from turns 10 to 16; a 500-game trial (E161) had it at -4.4 +- 3.0.
Again on fresh games (seed 5), 48 positions drawn from the whole list, on the faster build (**pull and rebuild
first**). The default it is set against now has `split_prize=20`.

    d=train/data/diverge/split_each_doubt_s5; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "split_each=1,split_doubt=3" --diverge $d --games 400 --seed 5
    D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E175-split-each 30 --threads 6

In `docs/experiments/E175-split-each.md`: games of the 400 that differed and at which stage, the median turn of all
and of the 48 played, the mean difference with its standard error, positions ahead and behind by more than 14, and the
mean separately for positions before and from turn 20. Play it whatever the count that differed. No verdict.

### E174: how a person routes legions, from the saved games (**third machine**, 29 December)

Not a trial: a measurement, and the tool for it is yours to write (Python under `tools/`, reading the saved games in
`tests/games/*.behemoth`; no change under `ai/`, `engine/`, `gui/` or `tools/*.cpp`). 32 games are committed there;
use every one that loads, one file a game (several files are the same game saved at different turns: keep the longest;
they share their first 60 moves). The person's seats are on the `humans` line of each file. A save's `moves` section
lists every move with the legion's contents (`Red 41 (Gargoyle Ogre Ogre Titan Troll): Move to 142`), the rolls and
the musters. Land labels: 1 to 42 the outer ring, 101 to 142 the inner ring, 100 to 600 the Towers, 1000 to 6000 the
centre (Tundra and Mountains); terrain and the arrows between lands are in `engine/` (`kLands`).
`game_sim --review-centre FILE` already prints, for each offer of a centre creature, what was taken (E137's tables
came from it): reuse it where it helps.

The question: what plan does each legion follow over several turns, the person's against the AI's. The user's
description of the two plans, to test the data against and to refine:

- **Centre cycle.** A legion that holds, or is building, the pair that musters a Warbear (two Trolls, in the Tundra) or a Minotaur (two Lions, in the
  Mountains; check both against the muster tree in `engine/`) goes to a land from which the centre can be entered, and enters when the
  roll allows. Coming out: on a 1 it simply goes out; other rolls that let it circle back in are fine; it avoids
  being funnelled to the outer ring, except by a roll to a Woods or Hills that lets it muster a centre creature again
  or a Unicorn.
- **Outer circle.** A strong Jungle legion (Cyclops, Behemoths, toward Serpents) just circles the outer ring.
- **Hold.** A legion stays where most rolls muster its next creature, and moves only on those rolls.

Tables wanted, each for the person's legions and for the AI's, with counts (not only percentages):

1. **Which legions take which route.** Classify each legion-stretch after the fact (entered the centre and came
   back; stayed on the outer ring for N turns; stayed put) by what it held when the stretch began: the pair it had or
   lacked, its height, whether it held the Titan. What share of legions with the qualifying pair ever enter the
   centre, and after how many turns.
2. **Rolls taken and declined.** For a legion that could enter the centre on this roll: did it. For a legion in the
   centre: by roll, where it went (stayed in, out to the inner ring, out to the outer ring, and the terrain it landed
   on), and what it mustered there. Check the user's rule above against this table and say where the data differ.
3. **Building the pair.** How often each side musters the second Troll, Lion (or whatever the tree needs) when it is
   on offer against something else, and how many turns a legion with one of the pair takes to get the second.
4. **Outer circle.** For legions with two or more Cyclops or a Behemoth: the share of their moves that stay on the
   outer ring, the lands they stop on, and what they muster.
5. **Staying.** The share of legion-turns with no move, by what the legion could muster where it stood and on how
   many of the six rolls a move would have mustered something better.
7. **Blocks and gifts in the centre** (added 29 December; if you have started, do it last). (a) How often a legion
   that could have entered or moved on within the centre found the land ahead on its path held by an enemy legion, how
   strong that enemy was against it, and what it did (attacked, went another way, stayed). (b) How often each side
   moves a legion onto a centre land, or the land before one, that an enemy legion with the qualifying pair could
   reach next turn, and its height. (c) How often a legion of three or fewer stands in the Tundra or Mountains at the
   start of an enemy turn in which an enemy legion can reach it, how often it is attacked there, and what the attacker
   musters afterwards; and how often each side moves such a legion out first. The user's reading to check: a blocker
   directly ahead of a legion going through the centre is worth most, above all against a Titan's legion; one nearby
   less; and a weak legion left in the centre is a gift that helps the enemy muster.
6. **Where the AI differs most**: the five largest differences between the two sides in tables 1 to 5, with the
   counts behind each.

Write `docs/experiments/E174-routes.md` with the tables, the tool's command line, and any place the save format or
the data would not give what a table asks for (say so; do not guess). Commit the tool. Push the tables as each is
done. No verdict and no rules: the laptop writes the route logic from these.

### E173: the shed pair at half value, and never holding to strike against the prize threshold (**second machine**, 29 December)

Two mini tests by E167's method, on the faster build (**pull and rebuild first**; note the seconds a game beside the
old figure). What changed in the player: `split_prize=20` is now every player's default (E169), and a new setting
`core_shed` (with `titan_core`: the share of a Titan seven's two cheapest creatures that still counts when they die;
0 is the old "they die free").

1. **Half against free**, both sides with the Titan-core rule on (it is on in the GUI's player, off in the trial
   player): mine with `--base-x`, and play on with every player on the rule.
2. **Never hold to strike** against the new default (hold for a prize of 20 or more).

Positions are drawn from the whole mined list (`SPREAD=1`: the list is in turn order, and E169's first 32 were all
turns 8 to 14), 48 of them, 30 games either way, 32 at once.

    P3=ai+r+h,ai+r+h,ai+r+h
    d=train/data/diverge/core_shed_half; mkdir -p $d
    build/release/game_sim --players $P3 --base-x "titan_core=1" --x "titan_core=1,core_shed=0.5" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E173-core-shed 30 --threads 6 --base-x "titan_core=1"
    d=train/data/diverge/strike_0_v_prize; mkdir -p $d
    build/release/game_sim --players $P3 --x "split_strike=0" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E173-strike 30 --threads 6

In `docs/experiments/E173-shed-strike.md`, one row a test: games of the 400 that differed and at which stage, the
median turn of all and of the 48 played, the mean difference with its standard error from the positions' spread,
positions ahead and behind by more than 14. Push after each test. Play both whatever the count that differed. No
verdict.

### E170: the rollouts' players muster by the pick (**third machine**, after E171; moved from the second 28 December)

Why (idea 33): the lookahead values a move by how its rollouts' players follow it, and those muster by the old rule
(the strongest creature; a pair before a new kind). `muster_inner=1` gives them the real player's pick (E157: the
fitted value and what the legion can then add in three more turns). Measured E167's way, where it changes the real
player's move, split, attack or muster:

    d=train/data/diverge/muster_inner; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "muster_inner=1" --diverge $d --games 400 --seed 3
    D=$d MAX=32 P=32 tools/flagged_playon.sh E170-muster-inner 30 --threads 6

**Cut down 28 December** (was 100 games on every position). If it differs in nearly every game in the opening turns,
as `muster_rule` did, skip the play-on and run `tools/trial.sh E170-muster-inner "muster_inner=1" 1000 ai+r+h` instead.

Also seconds a game with and without it over 200 games (`--players ai+r+h+x,ai+r+h+x,ai+r+h+x --x "muster_inner=1"`
against `--x "muster_pick=4"`). In `docs/experiments/E170-muster-inner.md`: E167's figures for it, the kinds of
decision that changed (move, split, attack, muster) with the mean difference for each kind, and the two times. No verdict.

### E169: the split hold rules, their thresholds tuned from positions (**first machine**, now; pull and **rebuild**)

Why: E164 (the split rules in a game trial) was stopped as inconclusive, and E161 put `split_each=1,split_doubt=3`
at -4.4 +- 3.0. The user's rule: keep a seven whole to attack only for a big enough gain, and to defend only against
a real risk. Two thresholds now say how big: `split_prize` (a seven holds to strike a legion without a Titan only if
rolls that reach it / 6 x the seven's chance x the legion's points is at least this; default 0) and `split_rolls`
(a seven holds to stand only against an enemy that reaches it on at least this many rolls of six; the Titan's own
seven always at one; default 1). The method is E167's: mine the positions where a setting changes the split from
the default player's, play both on. **If E167's check on the second machine failed, do not start; say so in the file.**

**Cut down 28 December (E167's timing note: a game costs about 750 thread-seconds, so 100 games a position one
position after another is days). Pull (no rebuild: only the script changed), stop the play-ons as they stand, keep
whatever positions are mined, and run this instead: five settings, the first 32 positions of each, 30 games either
way, 32 positions at once. About two hours a setting.**

    for r in "split_strike=0" "split_prize=20" "split_stand=0.6" "split_stand=0.6,split_rolls=2" "split_each=1,split_doubt=3"; do
      d=train/data/diverge/$(echo $r | tr -c 'a-z0-9\n' '_'); mkdir -p $d
      [ -s $d/playon.txt ] || build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "$r" --diverge $d --games 400 --seed 3
      D=$d MAX=32 P=32 tools/flagged_playon.sh E169-$(basename $d) 30 --threads 6
    done

One position's difference now has a standard error of about 12 points, the mean over 32 about 2; give the mean with
the standard error from the positions' spread. Push the file after each setting. If a setting differs in nearly
every game in its first turns, say so and skip its play-on: that is a game trial, not a position test.

The default player has `split_strike=0.6` and no stand rule, so: `split_strike=0` shows what holding to strike is
worth (the sign is reversed: the default is the one that holds); `split_prize=20` and `40` show the positions where
the prize is under the threshold; the three `split_stand` runs show holding to stand at one, two and three rolls;
the last two show the split as the move in hand at a margin of one and of three standard errors.

In `docs/experiments/E169-split-thresholds.md`, a table with one row a setting: games of the 400 that differed, the
median turn, the mean difference with its standard error, positions ahead and behind by more than 14 points, and
(count x mean) as the setting's whole effect. Push after each setting. No verdict.

### E168: two Titan defences a person won - is it the opening, the second maneuver, or luck? (**second machine**, after E166; pull and **rebuild**; battles only)

Why: in the Tundra (Titan, two Rangers, two Warbears, Warlock against Angel, three Cyclops, Ranger, two Trolls) and
in land 8 (Angel, two Giants, Titan, two Warbears against Angel, two Gorgons, three Rangers, Troll) a person won
keeping the Titan; the game's players in that seat won 21 and 18 of 48. In land 8 the person packed the corner and
in round 2 put the Titan in it behind both Giants. On the laptop, 48 fights: the game's defender 27% won and the
Titan dead in 69%; after the person's first maneuver 19% and 79%; after the first two 38% and 54% - none of it
beyond the noise at 48. Each battle three ways, the defender as the game has it:

    tools/titan_person.sh E168-titan-person 1000

In `docs/experiments/E168-titan-person.md`, per battle and arm: defender wins, attacker wins, time loss, the
Titan dead, each with its standard error (50/sqrt(1000) = 1.6 points at most), and the defender's dead by kind.
No verdict.

### E167: rules measured where they change the decision (**second machine**, after E166; pull and **rebuild**)

Why: a rule that changes a few decisions in a hundred is lost in a game trial. `game_sim --diverge DIR` plays games
with the default player and, at each masterboard phase, has a fresh default player and a fresh player with the `--x`
settings (same seed, each with its own battle estimates) play the phase out; where they end differently the game
stops, the position goes to `DIR/gN.behemoth` and a line to `DIR/playon.txt` (the `--x` moves first, the default's
second). `tools/flagged_playon.sh` then plays both on to the end of the game.

**First the check, and stop if it fails.** With settings equal to the defaults nothing may differ. On the laptop an
earlier version found differences (a kept second player drifting; move order; shared battle estimates), and the
present one has not been run to the end there:

    mkdir -p train/data/diverge/aa && build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "muster_pick=4" --diverge train/data/diverge/aa --games 200 --seed 3
    wc -l train/data/diverge/aa/playon.txt     # must be 0 (no file counts as 0)

If it is not 0, put the first five lines of that file into `docs/experiments/E167-diverge.md`, push, and go no
further. If it is 0, the user's muster rules (the withdrawn E163), then the split rules:

**Cut down 28 December after the timing note (thank you). Pull (no rebuild: only the script changed) and stop the
`muster_rule` play-ons.** `muster_rule=1` differs in 395 of 400 games in the opening turns, so playing its positions
on is a game trial at a worse price; it gets the game trial. The split rule keeps the position test, cut to the
first 32 positions, 30 games either way, 32 at once (about two hours):

    tools/trial.sh E167-muster-rule "muster_rule=1" 1000 ai+r+h
    r="split_each=1,split_doubt=3,split_stand=0.6"; d=train/data/diverge/$(echo $r | tr -c 'a-z0-9\n' '_'); mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "$r" --diverge $d --games 400 --seed 3
    D=$d MAX=32 P=32 tools/flagged_playon.sh E167-split 30 --threads 6

(as first written: both rules mined and every position played on 100 times)

In `docs/experiments/E167-diverge.md`, for each rule: how many of the 400 games differed and at what turn (the
median), the mean difference with its standard error (the standard deviation of the per-position differences over
the root of their number), how many positions are ahead and behind by more than 14 points (two standard errors of
one position), and the five largest either way with their two lines. The first share is the rule's. No verdict.

### E166: the defender writes its expected loss off its cheapest creatures (**second machine**, now; pull and **rebuild**; battles only)

Why: in Marsh 140 the defender led with its Angel (dead in 21% of fights) because a Gargoyle's certain death costs
more points than the Angel's risk. `--x-sunk 8`: before its first maneuver the defender fights eight quick playouts;
if it wins them all, what it lost on average is written off its cheapest creatures (never the Titan), which then cost
nothing more to lose. On the laptop (96 fights): Angel 4%, each Gargoyle 83%, Ranger 1%, each Troll 4%, every fight
won. Where the battle is in doubt it does nothing (two suites came out identical to the plain defender at 8 fights a
battle). What is wanted: over the suites, no fewer wins and no more Titans dead for the defender, and which
creatures it loses.

    tools/battle_suites.sh E166-sunk 100 "--x-sunk 8"

Each suite runs twice at once (plain defender, `deep+x` defender); if that is too many processes, run them in turn.
In `docs/experiments/E166-write-off.md`, per suite and arm: attacker wins, defender wins, time loss, the defender's
Titan dead, creatures lost by each side, and the defender's dead by kind where the arms differ by more than two
standard errors. No verdict.

### E165 (WITHDRAWN 28 December, see Open now): battle prices - an Angel worth more, the pair a tall legion would shed worth nothing or less (**second machine**, after E163)

**Why withdrawn (28 December, at the user's word):** a game trial cannot resolve what a battle price changes, and the
battle AI's own write-off of its expected loss (E166, now on) does the same work from inside the battle. The price
factors stay trial settings; they are screened on the battle sets, not in games.

Why: in Marsh 140 (Cyclops and two Gargoyles into Angel, two Gargoyles, Ranger, two Trolls) the defender led with its
Angel and lost it in 21% of 96 fights, a Gargoyle in 17%. By points that is the cheaper line (21% of 24 against a
Gargoyle's 12), so the prices are what is wrong (the user, 28 December: the Gargoyles have mustered and are next to
be split off; the Angel is worth more than 24). `stake_angel` scales an Angel's battle stake; `stake_shed` that of
the two cheapest creatures of a legion of six or more. In the lab (`battle_lab --worth angel=3 --shed X`), Marsh 140:
shed 0 - Angel 1%, Gargoyle 47%, Ranger 7%, Troll 15%; shed -0.5 - Angel 2%, Gargoyle 78%, Ranger 1%, Troll 5%; the
defender wins every fight throughout. Over titan-defence, battles, challenges and outmatched (8 fights a battle) wins
and Titan deaths are within noise of the current prices. Pull and rebuild first.

    tools/trial.sh E165-shed0 "stake_angel=3,stake_shed=0" 1000 ai+r+h
    tools/trial.sh E165-shedneg "stake_angel=3,stake_shed=-0.5" 1000 ai+r+h

Table with seconds a game and wins by seat in `docs/experiments/E165-battle-prices.md`. No verdict.

### E164: the split rules as the GUI's player now has them (**first machine**, after E161)

**Stopped 28 December by the user** at 31.9 +- 1.5 for the lone seat and 33.8 +- 2.1 for the plain seat after 500 of the
second line-up: inconclusive, and more games would not decide it. The hold rules are reworked (`split_rolls`,
`split_prize`) and measured from positions in **E169**.

Why: with `split_doubt=3` on in the GUI's player, a seven beside the enemy Titan shed two Rangers and attacked with
five, and a Titan's seven split in reach of the legion that then killed it (27 December evening game). Two rules now
hold a seven whole whatever the lookahead says: `split_strike=0.6` (an enemy within a roll that the seven would beat
and the five would not, or that holds a Titan) and `split_stand=0.6` (an enemy within a roll that would beat the
five but not the seven; at half that chance for the Titan's own seven). The whole set against the default player.
Pull and rebuild first.

    tools/trial.sh E164-splits "split_each=1,split_doubt=3,split_stand=0.6,split_strike=0.6" 1000 ai+r+h

Table with seconds a game and wins by seat in `docs/experiments/E164-split-rules.md`, beside E161's `each` and
`doubt` rows. No verdict.

### E163 (WITHDRAWN 28 December, see Open now): the user's muster rules (**second machine**, after E159)

**Why withdrawn (28 December, at the user's word):** not because the rule was judged wrong - it was never played. A game
trial of 1,000 a line-up resolves 2.1 points, and this rule changes the muster in a few decisions a game, each worth
well under that over a whole game; the trial could only have come back "level". It is measured instead from
positions where the rule changes the pick, each played on both ways: **E167, `muster_rule=1`**.

Why: the user holds that the muster pick is wrong in two places. `muster_rule=1`: (1) a legion with two Cyclops
takes a Gorgon first, and a third Cyclops once it has one; (2) two Lions in the Plains or two Trolls in the Marsh
take the Ranger, so a third Lion or Troll comes only where it is all there is to muster (Desert, Swamp). The rule
goes before the pick, for every player that has the setting. Against the default player. Pull and rebuild first.

    tools/trial.sh E163-rule "muster_rule=1" 1000 ai+r+h

Table with seconds a game and wins by seat in `docs/experiments/E163-muster-rule.md`. No verdict.

### E161: four fixes from the 27 December game, one trial each (**first machine**, now; about 14 hours)

Why: in a game played against the GUI's player a person saw (1) two Gargoyles stand against a Titan's five they
could not scratch, (2) seven-high legions kept whole for two turns at a time, (3) a Tower creature mustered into
a strong five where it only fills a place. Each fix is a setting, checked on that game's positions, and on in the
GUI's player ahead of these trials. Against the default player. Pull and rebuild first (the Titan's seven also
splits only if some roll takes the five left to a muster, from this build, on both sides).

    tools/trial.sh E161-flee  "hopeless_any=1" 1000 ai+r+h
    tools/trial.sh E161-each  "split_each=1" 1000 ai+r+h
    tools/trial.sh E161-doubt "split_each=1,split_doubt=3" 1000 ai+r+h
    tools/trial.sh E161-skip  "muster_skip=1" 1000 ai+r+h

`hopeless_any`: the hopeless-defence test (no win in six battles and under a quarter of the attacker destroyed)
is made whatever the flee formula says. `split_each`: when the lookahead keeps the best seven whole, each other
seven's split is put to it too. `split_doubt=3`: keeping a seven whole must beat the split by three standard
errors. `muster_skip`: a legion of five or more musters no lone creature weaker than all it holds.
One table, with seconds a game and wins by seat, in `docs/experiments/E161-game-fixes.md`; push after each trial.
No verdict.

### E160, repeat on other seeds (**first machine**, now)

`lost_doubt=3` was +2.3 +- 2.1 on the usual seeds, where the first seat runs about 1.5 high (it was first in both
line-ups). The same on seed 9, twice the games. No rebuild needed if the build is 89d4512 or later.

    tools/trial.sh E160-lost3-seed9 "lost_doubt=3" 2000 ai+r+h --seed 9

A second row in `docs/experiments/E160-lost-attack.md`, with wins by seat. No verdict.

### E160: an attack the estimate calls lost must clearly pay (**first machine**, now)

Why: a person flagged attacks made to be lost for what they kill on the way down (Cyclops and two Gargoyles into
six in Marsh 140, `tests/positions/flagged/2026-12-19T16-10-27.behemoth`). A margin on every attack was level to
behind (E119). This one is narrow: `lost_doubt=N`, an attack the battle estimate gives under one chance in ten
must beat the best other move by N standard errors. At 3 the GUI's player no longer attacks in Marsh 140 on any
of three seeds; the other flagged attacks are unchanged. Against the default player (which from this build
picks its muster four turns ahead, E157). Pull and rebuild first.

    tools/trial.sh E160-lost3 "lost_doubt=3" 1000 ai+r+h

Table with seconds a game in `docs/experiments/E160-lost-attack.md`. No verdict.

### E159 (WITHDRAWN 28 December, see Open now): the seven stays whole only when it alone can face the threat (**second machine**, after E158)

**Why withdrawn (28 December, at the user's word):** stopped at 34.0 +- 1.5 over 1,000 for the lone seat - inside the noise,
as a game trial of a rule that fires a few times a game was bound to be. The rule is measured from positions in E167 and E169.

Why: E129 held a seven whole against any strong enemy in reach and was behind at every value. A person's rule
is narrower: a threat is a markdown on splitting, and it decides only when the enemy in reach would beat the
five left but not the seven. `split_stand=T`: no split while an enemy within a roll of the seven beats the five
with a chance over T and the seven with under 0.5. Against the default player. Pull and rebuild first.

    tools/trial.sh E159-stand6 "split_stand=0.6" 1000 ai+r+h

Table with seconds a game in `docs/experiments/E159-split-stand.md`. No verdict.

### E158: do the flagged attacks and splits pay when played on (**second machine**, now)

Why: a person flagged these suggestions as wrong (three attacks by a weaker legion, three splits). E155 showed the
searched reply does not change them. Before rules are written against them: does the new default player, in every
seat, win more after the suggestion or after the alternative (no attack; no split)? E091 found the Marsh 140
attack +1.8 ahead with the old player; this is the new one, which searches the opponent's reply, on six positions.
Pull and rebuild first.

    tools/flagged_playon.sh E158-playon 1000

One line a position in `docs/experiments/results/E158-playon.log` (the mover's share after each, the difference)
and the mean. Push the log part-way if it takes over three hours. Table with seconds a game in
`docs/experiments/E158-flagged-playon.md`. No verdict.

### E157: the muster picked by battle value and the legion's discounted growth (pilot, **first machine**, now)

Why: on a lone legion the Gorgon is preferred to a third Cyclops only because of power x skill pricing and no
look-ahead; with the fitted battle values, the real stock, and a discount by the legion's strength (E154), the
third Cyclops leads from about 4 to 8 turns ahead, as a person took it in 8 of 8 saved-game cases.
`muster_pick=D`: the real player's own muster is the creature with the best fitted battle value plus what the
legion can then expect to add in D - 1 more turns. The rollouts' players keep the old rule. Against the default
player (64 rollouts, one searched reply). Pull and rebuild first.

    tools/trial.sh E157-pick4 "muster_pick=4" 1000 ai+r+h
    tools/trial.sh E157-pick8 "muster_pick=8" 1000 ai+r+h

Table with seconds a game and wins by seat in `docs/experiments/E157-muster-pick.md`. No verdict.

### E156, changed (27 December): stop the 60-hour loop; a two-hour indicator first (**second machine**, now)

Sixty hours is too long with no sign that a refit can gain. **Stop the loop** (`tmux kill-session -t loop`); keep
what it recorded under `train/data/loop/R2/`. Then measure whether the built-in judge is already right about the
new player's games. If it is calibrated on them, as it was on the old player's (E148), a refit has nothing to
learn and is not run.

    P=train/data/e156-3p
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --games 2000 --seed 77 --record-net $P | grep -E "games,|wins"
    train/.venv/bin/python train/standing_net.py $P --extras --no-inc --load docs/experiments/results/E027-nets/gen2.net --audit | tee docs/experiments/results/E156-audit-3p.log
    train/.venv/bin/python train/standing_net.py train/data/loop/R2/g0-2p --extras --no-inc --load docs/experiments/results/E027-nets/gen2.net --audit | tee docs/experiments/results/E156-audit-2p.log

`--load` fits nothing: it scores gen2.net (the built-in judge) on these positions. If `--extras` does not match the
file, say so and run it without. Commit both logs; in `docs/experiments/E156-refit.md` give the held-out log-loss,
the "knowing nothing" log-loss, and the audit's largest gaps with their errors. No verdict.

(The block below is the withdrawn 60-hour loop, kept for the record.)

### E156: refit the judging network on the reply-search player's games (**second machine**, now; about two days)

Why: five refits never beat the built-in judge, each on games of nearly the same player. The default player is
now about 9 points stronger (64 rollouts and one searched reply, E150 to E153), so its games are a different
distribution: the first refit after a real change of play. Every seat plays the default; nothing in `--x`.
It is slow: about 3 to 5 seconds a game with all three seats searching, so the first generation is 40,000
games, not 100,000. Pull and rebuild first.

    tmux new -d -s loop 'tools/selfplay_loop.py --name R2 --tag E156 --games 40000 --window 20 --hours 60'

After the first 1,000 games are recorded, note the seconds they took in `docs/experiments/E156-refit.md` and push,
so the size can be changed if it is far off. Its log is `docs/experiments/results/E156-loop-R2.log`, its networks
`results/E156-nets/`; it commits and pushes them itself. Write-up in the same file: each generation's fit and
margins against the built-in judge. No verdict. Keep the candidate networks that are not promoted (copy them to
`docs/experiments/results/E156-nets/candidates/` and commit): E145's were lost to the laptop.

### E155: does the searched reply change the flagged decisions (**second machine**, now)

Why: 64 rollouts and one searched reply are the default from this build (E150 to E153). The searched reply was
built on the idea that overbold attacks and exposed Titans come from rollouts whose opponents do not punish them.
`tests/positions/flagged` holds the 34 masterboard positions a person flagged in play, each headed by what the AI
suggested then. `tools/flagged.sh` has the GUI's player decide each with the reply search off and on.
Pull and rebuild first.

    JOBS=32 tools/flagged.sh E155-reply "reply=0"

Commit `docs/experiments/results/E155-reply.log` as it is, with the count of changed decisions and the seconds
it took in `docs/experiments/E155-flagged.md`. No verdict: the laptop reads the changed ones.

### E154: how long legions last (**first machine**, now; about 20 minutes)

Why: a precomputed muster value needs a discount: the chance a legion is still there on its player's next turn.
`--lifetimes` counts, of the legions a player has as its turn begins, how many are gone by its next turn, by
Titan's legion or not, by its points against the strongest enemy legion's, and by the player's turn.
Pull and rebuild first.

    for n in 3 4; do p=$(yes ai+r+h | head -$n | paste -sd,); echo "== $n players"; build/release/game_sim --players $p --games 3000 --rollouts 64 --lifetimes | grep -A9 -E "games,|legions gone"; done | tee docs/experiments/results/E154-lifetimes.log

Commit the log; the two tables as they are in `docs/experiments/E154-lifetimes.md`. No verdict.

### E153: the faster reply (**both machines at once**, now)

Why: sampled on the laptop, 40% of a reply-search game's time was the reply's own small rollouts playing its
attacks out with the battle AI. Now the reply prices its own attacks by the estimate (one line in
`MasterAi::best_position`); 16 games on the laptop went from over 560 s to 330 s. Does the gain survive?
The same trials as E151 and E152 on the same seeds, so the rows sit side by side. Pull and rebuild first.

**First machine** (usual seeds; E151 had +7.9 +- 2.1 at 5.4 / 8.2 s a game):

    tools/trial.sh E153-fast "reply=1" 1000 ai+r+h --rollouts 64

**Second machine** (seed 9; E152 had +4.9 +- 1.5 at 2.0 / 3.7 s a game):

    tools/trial.sh E153-fast-seed9 "reply=1" 2000 ai+r+h --rollouts 64 --seed 9

Table beside those two rows, with seconds a game and wins by seat, in `docs/experiments/E153-reply-fast.md`. No verdict.

### E152: reply search on 64 rollouts - other seeds, and cheaper replies (**both machines at once**, now)

Why: E151's `reply=1` with every seat on 64 rollouts was +7.9 +- 2.1 in three players (usual seeds only, where
the first seat runs high) and +5.9 in two, at 5 to 8 seconds a game. First: is it there on other seeds. Second:
does a reply chosen with fewer rollouts (the default is 4) keep the gain at less cost. Pull and rebuild first.

**First machine** (other seeds; one run of 2,000 a line-up, several hours):

    tools/trial.sh E152-r64-reply1-seed9 "reply=1" 2000 ai+r+h --rollouts 64 --seed 9

**Second machine** (cheaper replies, the usual seeds so they sit beside E151's +7.9):

    tools/trial.sh E152-rr2 "reply=1,reply_rollouts=2" 1000 ai+r+h --rollouts 64

**`E152-rr1` is withdrawn (27 December): do not run it; stop it if it has started.** Two reply rollouts saved no time, because the
time is in the battles the reply plays out, not in the count of rollouts. A faster reply follows as E153.

Table with seconds a game and wins by seat in `docs/experiments/E152-reply-cheaper.md`. No verdict.

### E151: reply search on top of 64 rollouts, and its compute spent on rollouts (**second machine**, now)

Why: E150's `rollouts=64` gave +3.9 in two players at a quarter of `reply=1`'s time (+9.2), and +7.0 in three
(seed pattern to be checked). Two questions: does the reply search still add when every seat has 64 rollouts,
and does a rollout count of about `reply=1`'s cost (256) match it in two players? Pull and rebuild first.

    two() { for p in ai+r+h+x,ai+r+h ai+r+h,ai+r+h+x; do echo "== $p  $*"; /usr/bin/time -f "# %e s wall" build/release/game_sim --players $p --games 1000 "$@" 2>&1 | grep -E "games,|wins|wall"; done; }
    two --rollouts 64 --x reply=1 | tee docs/experiments/results/E151-r64-reply1-2p.log
    two --x rollouts=256          | tee docs/experiments/results/E151-r256-2p.log
    tools/trial.sh E151-r64-reply1 "reply=1" 1000 ai+r+h --rollouts 64
    tools/trial.sh E151-r64-seed9 "rollouts=64" 4000 ai+r+h --seed 9

Table with seconds a game in `docs/experiments/E151-reply-on-64.md`. No verdict.

### E150: reply search, the second opponent and the same compute spent on rollouts (**both machines at once**, now)

Why: E149's `reply=2` did nothing because the rollouts run one player-turn deep (`horizon=1`), so in three
players only the next opponent's reply was ever searched (+2.5), while in two players that one reply is the
whole opposition (+9.2). Here the rollouts run two player-turns deep so both opponents reply by search, with
the controls that say whether the gain is the reply or just the depth or the compute. `reply=1` cost about
5 times the plain player; `rollouts=64` is the plain player with 4 times the rollouts.
Pull and rebuild first. If a part of 250 games takes over an hour, stop and say so.

**First machine** (three players):

    tools/trial.sh E150-h2r2 "horizon=2,reply=2" 1000 ai+r+h
    tools/trial.sh E150-h2   "horizon=2" 1000 ai+r+h

**Second machine** (the same compute spent on rollouts; two players, then three):

    for p in ai+r+h+x,ai+r+h ai+r+h,ai+r+h+x; do echo "== $p"; build/release/game_sim --players $p --games 1000 --x rollouts=64 | grep -E "games,|wins"; done | tee docs/experiments/results/E150-r64-2p.log
    tools/trial.sh E150-r64 "rollouts=64" 1000 ai+r+h

Table of all four with the seconds a game in `docs/experiments/E150-reply-wider.md`. No verdict.

### E149: the lookahead searches the reply (pilot, **both machines at once**, now)

Why: every gain on record came from search that models the reply (E084 +10.2 in battles); on the
masterboard the lookahead's rollouts still play everyone's next turns with the planner. `reply=N`: in a
rollout, the movement of each of the next N player-turns that is not the chooser's is decided by a small
lookahead (4 rollouts), once a position. It is several times slower; this pilot looks for 3 points or more.
Pull and rebuild first. Note the seconds of the first part: if a part of 250 games takes over an hour, stop and say so.

**First machine** (three players, one reply):

    tools/trial.sh E149-reply1 "reply=1" 1000 ai+r+h

**Second machine** (two players, where stronger is well defined; then three players with both replies):

    for p in ai+r+h+x,ai+r+h ai+r+h,ai+r+h+x; do echo "== $p"; build/release/game_sim --players $p --games 1000 --x reply=1 | grep -E "games,|wins"; done | tee docs/experiments/results/E149-reply1-2p.log
    tools/trial.sh E149-reply2 "reply=2" 1000 ai+r+h

Table of all three with the seconds a game in `docs/experiments/E149-reply-search.md` (it exists: add a "Big run" section). No verdict.

### E146: a legion's value counts what it could yet muster (first machine, after E144)

`muster_worth=W`: where the planner prices a legion at stake (the risk of being attacked, its own losses in
an attack, the enemy's losses), W times the legion's muster value (`muster_future`, with the stock) is added
to its creatures' battle values. Strength is not touched. Pull and rebuild first.

    tools/trial.sh E146-ref  "fitted_worth=1,muster_future=5,muster_stock=0.1" 6000 ai+r+h
    tools/trial.sh E146-mw05 "fitted_worth=1,muster_future=5,muster_stock=0.1,muster_worth=0.5" 6000 ai+r+h
    tools/trial.sh E146-mw1  "fitted_worth=1,muster_future=5,muster_stock=0.1,muster_worth=1" 6000 ai+r+h

E146-ref is E144-stock01 again: skip it and use that run if it is on the same build's play (say which).
Table in `docs/experiments/E146-muster-worth.md`. Repeat the setting furthest ahead, and the reference,
with `--seed 9`.

### E145: refit the judging network on the new player's games (**second machine**, now)

Every seat plays the fitted battle values with the stock-aware muster value, and the judge is refitted on
those games. E138 fitted to 20,000 to 36,000 games and closed from -16.5 to -6.3 as the games grew; the
built-in judge had 300,000. So here the first generation records 100,000 games (about 11 hours) before
the first fit, and no generation's games are dropped. Pull and rebuild first.
Memory: about 0.3 GB a thread; if that is too much for 192 threads, say so and stop.

    tmux new -d -s loop 'tools/selfplay_loop.py --name S --tag E145 --x fitted_worth=1,muster_future=5,muster_stock=0.1 --games 100000 --window 20 --hours 20'

Its log is `docs/experiments/results/E145-loop-S.log`, its networks `results/E145-nets/`; it commits and
pushes them itself. Write-up `docs/experiments/E145-refit.md`: each generation's fit and margins. No verdict.

### E144: the muster value counts the caretaker's stock (first machine)

`muster_stock=D` makes `muster_future` use the real stock: a kind with none left cannot be mustered, and a muster
`n` turns off is there with chance stock / (1 + D x players in x n), at most 1. On top of the fitted battle values
(E143, level). The first trial is the reference without stock. Pull and rebuild first.
Memory: about 0.3 GB a thread (the muster table, now capped); if 192 threads is too much, run with fewer.

    tools/trial.sh E144-ref     "fitted_worth=1,muster_future=5" 6000 ai+r+h
    tools/trial.sh E144-stock01 "fitted_worth=1,muster_future=5,muster_stock=0.1" 6000 ai+r+h
    tools/trial.sh E144-stock03 "fitted_worth=1,muster_future=5,muster_stock=0.3" 6000 ai+r+h

Table of the three in `docs/experiments/E144-muster-stock.md`. Whichever stock setting is furthest ahead of
E144-ref, repeat it and E144-ref with `--seed 9` (the usual seeds lean about 1.5 to the first seat).

### E143 — the fitted battle values as a creature's worth (**first machine**, now; pull and **rebuild**)

Why: E142's values tell who wins a battle far better than the rule in use (log-loss 0.378 against
0.528). `fitted_worth=1`: the planner, the flee and attack scoring, the muster and split choices use
them (the Titan by E142's formula). The judging network and the battle estimate are untouched.

    tools/trial.sh E143-fitted "fitted_worth=1" 6000 ai+r+h
    tools/trial.sh E143-fitted-s9 "fitted_worth=1" 6000 ai+r+h --seed 9

Both, whatever the first says: the usual seeds alone have misled three times (E136, E139). Table in
`docs/experiments/E143-fitted-worth.md` with both margins and the two together. No verdict.

### E142 — battle values of the creatures from designed battles (**first machine**, now; pull and **rebuild**; battles only)

Why: a creature's worth is power x skill, a quarter more for flying and for rangestriking - never
measured. Random mixed legions of about equal points, every kind as likely as any other, fight on
lands drawn as the board has them; a logistic regression on the count differences gives each kind a
weight (`tools/piece_values.py`). The E138 loop was stopped at the user's word; this replaces it.

    train/.venv/bin/python tools/piece_values.py E142-values --battles 200000 2>E142.err | tee docs/experiments/results/E142-values.log

About 5 thread-seconds a battle on the laptop (1,600 battles, 9 minutes on 16 threads): 200,000 should
take about an hour and a half. Rows go to `docs/experiments/results/E142-values.tsv` as they finish;
commit it with the log. Put the printed table and the two lines under it into
`docs/experiments/E142-piece-values.md` under "Big run", with the wall time. No verdict.

### E141 — the side well ahead does not gamble its creatures (**second machine**, after E140; pull and **rebuild**; battles only)

Why: 24 December snapshot, a Tower defended by a Titan, Guardian, Ranger and three Warlocks against a
Guardian, Ogres and Trolls: the Warlocks left the walls in round 2 and two died to sixes. The search
plans on expected hits; `tree_risk` charges an unlikely kill the same for both sides. `--x-tree-safe V`
(`battle_tree_safe`): while a side holds twice the other's worth, its own creatures' unlikely deaths
are charged V times over. Laptop, that battle, 32 fights: 1.69 creatures lost with and without V=3
(no change); V=10 did not finish in 200 s (the search prunes less). So this is a screen, not a hope.

    for s in defence rush; do for v in 0 3 6; do
      SUITE=tests/scenarios/titan-$s.txt tools/titan_defence.sh E141-$s-safe$v 200 --game-stakes 50 --x-titan-back 16 --x-tree-safe $v
    done; done
    for v in 0 3 6; do SUITE=tests/scenarios/outmatched.txt tools/titan_defence.sh E141-outmatched-safe$v 200 --game-stakes 50 --x-titan-back 16 --x-tree-safe $v; done

Note the wall time of each run. Table in `docs/experiments/E141-tree-safe.md`: each run's last line
(Titan dead, creatures lost), and the line for the Tower battle above (the last of titan-defence.txt).
No verdict; no game trial unless the laptop asks.

### E140 — the lookahead holds legions back less (**second machine**, after E139; current build)

Why: on a person's positions the lookahead leaves a legion sitting with a muster on offer twice as
often as the person or the planner does (`docs/experiments/E140-hold-doubt.md`).

    tools/trial.sh E140-hold3 "hold_doubt=3" 6000 ai+r+h
    tools/trial.sh E140-hold100 "hold_doubt=100" 6000 ai+r+h

Add a "Big run" section with the usual table to `docs/experiments/E140-hold-doubt.md`. No verdict.

### E139 — E135 again on other seeds (**second machine**, after E137; current build)

Why: `points=0.35,enemy_loss=0.35` stood at +1.7 +- 0.86, two standard errors, on the usual seeds.

    tools/trial.sh E139-both035 "points=0.35,enemy_loss=0.35" 6000 ai+r+h --seed 9

Add the result to `docs/experiments/E135-attack-weights.md` under a heading "Other seeds". No verdict.

Then, the same for E136's `prey_doubt=1` (+1.5 +- 0.86 on the usual seeds, seat 1 high in both line-ups):

    tools/trial.sh E139-prey1 "prey_doubt=1" 6000 ai+r+h --seed 9

Add its row to `docs/experiments/E136-e128-ends.md` under "Other seeds". No verdict.

### E138 — the judge's self-play loop with every seat taking the trip (**first machine**, now; current build)

Why: one refit of the judge on 20,000 games showed nothing (E131, E132), and the judge rates the
centre low because the AI's own games do not follow a first Warbear with the Giant. Here every seat
plays `centre_rung=2`, so the recorded games hold finished trips, and the judge is fitted over
generations as in E027.

    tmux new -d -s loop 'tools/selfplay_loop.py --name R --tag E138 --x centre_rung=2 --hours 8'

Its log is `docs/experiments/results/E138-loop-R.log`, its networks `results/E138-nets/`; it commits and
pushes them itself. When it ends, with BEST the newest network in `results/E138-nets/` (if none was
promoted, say so and stop), set the pair - that judge with the rule - against the present player:

    for p in ai+r+h+x+n,ai+r+h,ai+r+h ai+r+h+x+n,ai+r+h+x+n,ai+r+h; do build/release/game_sim --players $p --games 6000 --x centre_rung=2 --net BEST | grep -E "games,|wins"; done

Write-up `docs/experiments/E138-centre-loop.md`: the loop's generations (fit, margin against the best
and against the built-in judge, all under the rule) and the last match's shares and margin. No verdict.

### E137 — the trip to the centre taken when the roll offers the next creature (`centre_rung`) (**second machine**, after E136; current build)

Why: in 20 saved games a person entered a Tundra or the Mountains 11.0 times per 100 turns and the AI's
seats 3.1; offered a Warbear or Minotaur or better there with no enemy in the land, the person went 76
times of 81 and the AI 16 of 26 (its Titan's legion 5 of 10; the person's 29 of 29). The person
mustered 13 Giants, Dragons and Colossi there, the AI none. `centre_rung` makes such a trip a rule:
1 for the rollouts' players only, 2 for every player.

    tools/trial.sh E137-rung1 "centre_rung=1" 6000 ai+r+h
    tools/trial.sh E137-rung2 "centre_rung=2" 6000 ai+r+h

Write-up `docs/experiments/E137-centre-rung.md`: E127's table, with mean game length. No verdict.

### E136 — E128's two open ends (**whichever machine is free**, after E135; current build)

Why: E128 was stopped early. `titan_dent=1` stood at +1.7 +- 0.86, but both line-ups agreed to 0.1 in
every seat, so it may be those seeds' seat effect: play it again on other seeds. `prey_doubt=1` has
only its first line-up (33.3).

    tools/trial.sh E136-dent1 "titan_dent=1" 6000 ai+r+h --seed 9
    tools/trial.sh E136-prey1 "prey_doubt=1" 6000 ai+r+h

Write-up `docs/experiments/E136-e128-ends.md`: E128's table, with E128's own rows beside. No verdict.

### E135 — points and enemy value destroyed weighed lower (**whichever machine is free first**, after its queue; same build as E132)

Why: from a person's play - in a game of three or more, a win that leaves the winner weak helps the
player who was not in the fight, so points scored and enemy value destroyed should count for less
against the attacker's own losses. Both are 0.5 of creature value now. Lower values were level on
older builds (E026: both 0.35, -0.0 and -1.4; E048: `points=0.3` and `enemy_loss=0.25` each level),
before the lookahead's present settings, the battle model's refit and `titan_doubt`.

    tools/trial.sh E135-both035 "points=0.35,enemy_loss=0.35" 6000 ai+r+h
    tools/trial.sh E135-both025 "points=0.25,enemy_loss=0.25" 6000 ai+r+h

Write-up `docs/experiments/E135-attack-weights.md`: as E127's table, with mean game length. No verdict.

### E134 — withdrawn (24 December)

Do not run. It repeated E122 (the same games' turns played on: level, -0.7 +- 0.8 over 109) and its
follow-up, a margin before any attack, was E119 (level, falling as the margin rose; deleted).

### E133 — the player with lookahead holds a seven whole to attack (**second machine**, after E132's two trials; same build)

Why: from a person's play - they hold off splitting when the whole legion has an attack in reach.
`split_holds=1` (on since E062) does this only for the players the rollouts imagine. `split_holds=N`
with N > 1 has the playing AI do it too, when N - 1 of the six rolls reach a weaker enemy (2: any
roll; 4: half the rolls). E129 was the opposite case (holding because threatened) and was behind.

    tools/trial.sh E133-holds2 "split_holds=2" 6000 ai+r+h
    tools/trial.sh E133-holds3 "split_holds=3" 6000 ai+r+h
    tools/trial.sh E133-holds4 "split_holds=4" 6000 ai+r+h

Write-up `docs/experiments/E133-split-hunt.md`: as E129's. No verdict.

### E132 — the top of a muster line counted for more than its points (pull and **rebuild**)

Why: from a person's play. By points mustered alone the Tundra and Mountains are behind the outer
lands (`muster_value` 88 from the Tundra against 94 from the Brush for the Titan's legion of the
23 December snapshot), yet a person builds the Titan's legion there. Their reason: a Giant,
Colossus, Dragon or Unicorn is worth more to a legion than its points, and more again to the
Titan's legion, which lives longer. `--markov-scale TOP,TITAN,TITAN_KEEP` counts those four at TOP
times their worth (TITAN times in a Titan's legion) and keeps a Titan's legion each turn with
chance TITAN_KEEP instead of 0.9. At 2,2.5,0.95 the same legion with its Warbear in the Tundra is
127 against 123 with a Gargoyle in the Brush. `muster_top`, `muster_top_titan` are the same two
multiples for the planner's `muster_future`.

**Second machine**, after E130 (the planner; `muster_future=5` alone was -0.4 in E127):

    tools/trial.sh E132-top2 "muster_future=5,muster_top=2,muster_top_titan=2.5" 6000 ai+r+h
    tools/trial.sh E132-top15 "muster_future=5,muster_top=1.5,muster_top_titan=2" 6000 ai+r+h

**First machine**, after E131 (the judge; E131's plain refit is the one to compare with, so only
the markov half is redone):

    NAME=E132 SCALE=2,2.5,0.95 KINDS=markov tools/markov_refit.sh

It writes `docs/experiments/results/E132-markov.log` and `E132-nets/markov.net`; commit both.
Write-up `docs/experiments/E132-muster-top.md`: the two trials as E127's table, and the refit's log
beside E131's two networks. No verdict.

### E131 — the judge refitted with a legion's discounted musters ahead in place of its terrain (**first machine**, after E129; pull and **rebuild**)

Why: the judging network marks a Titan's legion in the Tundra or Mountains down by 3 to 5 points of
win chance whatever it musters there. It reads the terrain as a category, so it can only have
learned that from where legions stood in AI games. A "NET3" network reads every terrain alike and
instead gets `muster_value`: what the legion can expect to muster in its next eight turns from that
land, each turn kept with chance 0.9 (a Markov chain over rolls and lands). The same 20,000 games
are recorded both ways and fitted by the loop's extras-lam recipe, so the plain refit says what new
games alone do.

    tools/markov_refit.sh

It writes `docs/experiments/results/E131-markov.log` (recording, the two fits' held-out log-loss,
and each network as the `+n` seats against the built-in judge, 4,000 games a line-up: lone `+n`
first, then two `+n`) and the two networks in `docs/experiments/results/E131-nets/`; commit both.
Write-up `docs/experiments/E131-markov.md`: the log as a table, margin = the lone `+n` seat's share
less the lone plain seat's (the third number of the second line-up), +- about 1.5. No verdict.

### E130 — damage to a Titan's legion scored by its best five (**second machine**, after E128; pull and **rebuild**)

Why: a person's scoring. A seven sheds two anyway, so killing its two cheapest costs it nothing; a
six, one. `titan_core=1`: where the enemy legion holds a Titan, the flee formula, its hopeless test
and the planner's attack value count only the loss past the creatures beyond its best five; and for
an attacker that fights, less an Angel's points if it has one to summon and room for it (a flee
denies the summon). On the two-Gargoyles snapshot the GUI's player stands on 3 of 3 seeds without it
and flees on 3 of 3 with it.

    tools/trial.sh E130-core "titan_core=1" 6000 ai+r+h
    tools/trial.sh E130-core-dent0 "titan_core=1,titan_dent=0" 6000 ai+r+h
    tools/trial.sh E130-core-prey1 "titan_core=1,prey_doubt=1" 6000 ai+r+h

Write-up `docs/experiments/E130-titan-core.md`: as E126's. No verdict.

### E129 — no split while a strong enemy can reach the legion (**first machine**, after E127; pull and **rebuild**)

Why: from a person's play. The AI splits a seven with an enemy in reach, and the halves feed that
enemy points; the person holds it whole, blocks, and takes the points if the enemy splits.
`split_threat=V`: no legion splits while an enemy legion of at least V of its worth can reach its
land within a roll. On the person's latest game, 0.5 gives their choice at all six split decisions
checked (holds two the AI now splits, still makes the four they made).

    tools/trial.sh E129-threat05 "split_threat=0.5" 6000 ai+r+h
    tools/trial.sh E129-threat08 "split_threat=0.8" 6000 ai+r+h
    tools/trial.sh E129-threat03 "split_threat=0.3" 6000 ai+r+h

Write-up `docs/experiments/E129-split-threat.md`: as E126's. No verdict.

### E128 — fights against a Titan's legion valued lower (**second machine**; pull and **rebuild**)

Why: from a person's games. Two Gargoyles stood against a Titan six-stack (full points and an Angel
for the attacker, one hit taken), and the AI attacks Titan legions it cannot beat to pick a creature
or two off. `titan_dent` (2 now) is how much more should_flee counts value destroyed in an attacker
that holds a Titan; `prey_doubt` is new: an attack on a legion holding a Titan must beat the best
move that is not an attack by this many standard errors.

    tools/trial.sh E128-dent0 "titan_dent=0" 6000 ai+r+h
    tools/trial.sh E128-dent1 "titan_dent=1" 6000 ai+r+h
    tools/trial.sh E128-prey1 "prey_doubt=1" 6000 ai+r+h
    tools/trial.sh E128-prey2 "prey_doubt=2" 6000 ai+r+h
    tools/trial.sh E128-both "titan_dent=0,prey_doubt=2" 6000 ai+r+h

Write-up `docs/experiments/E128-titan-prey.md`: as E126's. No verdict.

Then, same machine, the Tundra check: the lookahead marks the Titan legion's move to a Tundra (a
Warbear) 8 to 9 points of win chance below the Brush (a Gargoyle); 200 games each on the laptop gave
Red 19.5 after the Brush, 18.5 and 27.5 after the two Tundras. 3,000 games each, Red is the first seat:

    for d in 3 2000 6000; do build/release/game_sim --from tests/positions/snap-1223/tundra.behemoth --first "Red 1 (Gargoyle Ogre Ogre Titan Troll Troll): Move to $d" --players ai+r,ai+r,ai+r --games 3000 --seed 11 2>&1 | grep " wins " | sed "s/^/to $d: /"; done > docs/experiments/results/E128-tundra.log

And the same game's turn 28, where the lookahead marked the person's Titan legion to the Tundra (a
second Warbear) 6.7 points below its own turn to the Brush (Red is the first seat in both):

    for k in played lookahead; do build/release/game_sim --from tests/positions/snap-1223/tundra2-$k.behemoth --players ai+r,ai+r,ai+r --games 3000 --seed 11 2>&1 | grep " wins " | sed "s/^/turn 28 $k: /"; done >> docs/experiments/results/E128-tundra.log

Add Red's share from all five lines to the write-up.

### E127 — a third Lion, Troll or Cyclops when nothing threatens, and steering to where it pays (**first machine**; pull and **rebuild**)

Why: a person's rule. E126 weighed the third creature by a share of what it leads to, with a
one-move threat test, and the AI then did not take the set on to its Behemoth. `muster_third=1` is
the rule itself: with no enemy legion of 0.8 of the legion's worth within two of that enemy's moves,
a third Lion (Plains), Troll (Marsh) or Cyclops (Brush) before the Ranger or Gorgon. The steering is
`muster_future` (E120), the planner's value of a land over the legion's next turns, which counts
staying put for the roll that reaches the Desert, Swamp or Jungle.

    tools/trial.sh E127-third "muster_third=1" 6000 ai+r+h
    tools/trial.sh E127-third-future3 "muster_third=1,muster_future=3" 6000 ai+r+h
    tools/trial.sh E127-third-future5 "muster_third=1,muster_future=5" 6000 ai+r+h
    tools/trial.sh E127-third-future5-ground "muster_third=1,muster_future=5,ground=0.6" 6000 ai+r+h

Write-up `docs/experiments/E127-muster-third.md`: as E126's. No verdict.

### E126 — the same, only where the best creature on offer leads nowhere (**first machine**; pull and **rebuild**)

Why: E124's `muster_potential` weighed every muster by what it leads to and lost 6 to 9 points as
the lone seat (it took a third Ogre before a Troll, a third Centaur before a Lion). It now applies
only where the creature worth most on offer is a dead end of the muster trees - a Gorgon, a
Ranger - which is the case it was meant for.

    tools/trial.sh E126-potential05 "muster_potential=0.5" 6000 ai+r+h
    tools/trial.sh E126-potential1 "muster_potential=1" 6000 ai+r+h
    tools/trial.sh E126-potential1-safe "muster_potential=1,muster_safe=1" 6000 ai+r+h

Write-up `docs/experiments/E126-muster-dead-end.md`: as E124's. No verdict.

### E125 — the E121 refit of the battle estimate, in games (**second machine**, or whichever is free; pull and **rebuild**)

Why: E121's refit predicts battles fought by the game's own players far better than the built-in
model (log-loss 1.087 against 1.291; where a Titan defends 1.286 against 1.840, accuracy 77%
against 57%). It is now `ai/battle_net_refit.inc`, chosen by `battle_model=1`.

    tools/trial.sh E125-refit "battle_model=1" 6000 ai+r+h

Write-up `docs/experiments/E125-refit-games.md`: the margin with both line-ups' shares, mean game
length, seconds a part. No verdict.

### E124 — a muster weighed by what it leads to (**first machine**; pull and **rebuild**)

Why: the AI takes the creature worth most on the spot - a Gorgon before a third Cyclops, a Ranger
before a third Troll - though the Gorgon and the Ranger lead nowhere and the third Cyclops is a
Behemoth at the next jungle. `muster_potential` > 0: outside a Tower too, a muster that completes
the number for a step of a muster tree counts that share of the worth of what it leads to (in a
Tower `muster_set` already does this). `muster_safe=1`: only where no enemy legion of 0.8 of the
legion's worth can reach it - under threat the stronger creature now still wins.

    tools/trial.sh E124-potential05 "muster_potential=0.5" 6000 ai+r+h
    tools/trial.sh E124-potential1 "muster_potential=1" 6000 ai+r+h
    tools/trial.sh E124-potential1-safe "muster_potential=1,muster_safe=1" 6000 ai+r+h

Write-up `docs/experiments/E124-muster-potential.md`: the three margins with both line-ups'
shares, mean game length, and the seconds a part. No verdict.

### E122 — is the lookahead right about the person's turns? (whichever machine is free; pull and **rebuild**)

Why: over the person's six latest games the lookahead rates their turn behind its own in most of
the turns where the two differ, yet the person usually wins. One case played on at the laptop went
the lookahead's way (turn-48 game, move 564: the person's seat wins 30.3% after their turn, 45.0%
after the lookahead's, 300 games each). `tests/positions/play-1223/g1`..`g6` hold, for every turn
of the person's that differs, the position after their turn and after the lookahead's
(`after-N-played`, `after-N-lookahead`), the review (`review.txt`) and the person's seat.

    tools/review_playon.sh E122-playon 300 tests/positions/play-1223/g1 tests/positions/play-1223/g2 tests/positions/play-1223/g3 tests/positions/play-1223/g4 tests/positions/play-1223/g5 tests/positions/play-1223/g6

Each line of `docs/experiments/results/E122-playon.log` is one turn: the person's win share after
their turn and after the lookahead's (each +- about 2.8). Write-up
`docs/experiments/E122-playon.md`: the log as a table, and the counts - turns where the person's
is ahead by 8 or more, the lookahead's ahead by 8 or more, neither; the same split by whether the
review marked the turn PLAYED BEHIND; the mean difference. Push the log as it grows if the run
is long (two machines may halve the list of directories between them). No verdict.

### E121 — the battle estimate refitted on battles as the game now fights them (the machine with the GPU, when free; pull and **rebuild**)

Why: since the estimate was last fitted (E064) the battle player has changed a good deal (tree
search, the Titan's opening by playouts on four hexes, an attacking Titan's entry, a Titan in its
Tower on the centre). In the games of 22 December the estimate gave Rangers x3 Trolls x3 62% against
Angel Minotaur x2 Titan Unicorn x2 Warlock in the Woods; fought out the attacker wins 19%.
`battle_gen --player game` (new) fights with the battle player the game's seats use.

    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --games 6000 --record-battles train/data/battles/setups-e121.tsv
    build/release/battle_gen --setups train/data/battles/setups-e121.tsv --plays 8 --player game --out train/data/battles/game8-e121.tsv
    train/.venv/bin/python train/battle_net.py train/data/battles/game8-e121.tsv --epochs 20 --layers 2 --width 64 --products 0

(If `--record-battles` wants `model` seats, use `model,model,model` and 30,000 games as E064 did, and
say so. If battle_gen looks like taking over three hours, cut it with `--matchups N` and say what N was.)
**Without** `--export`. As in E064: report the held-out log-loss and four-way accuracy of the
built-in model and of the refit on these battles, and save the refit under
`docs/experiments/results/E121/`. The script now also prints both for the battles where a Titan
defends ("net, a Titan defending"): give those, and the built-in model's on the same rows if E064's
way of scoring it allows. Also give: how many setups, how many with a defending Titan, the time
each step took. Write-up: `docs/experiments/E121-battle-refit.md`. No verdict; the laptop builds
the refit in and queues its game trial after.

### E120 — musters valued several turns ahead (whichever machine is free; pull and **rebuild**)

From the user's play (snapshots of 22 December): the planner takes a Ranger (20) before a Cyclops
(18) though the Gargoyles that make the Cyclops are about to be split away and the Trolls that
make the Ranger stay, and gives a third Troll nothing for the Warbear or Wyvern it leads to.
`muster_future=D`: `ground` looks D of the legion's own turns ahead, for the legion as this
turn's muster leaves it, shedding a pair at seven (`muster_future()` in `ai/master_ai.cpp`).

    tools/trial.sh E120-future3 "muster_future=3" 6000 ai+r+h
    tools/trial.sh E120-future5 "muster_future=5" 6000 ai+r+h
    tools/trial.sh E120-future5-ground6 "muster_future=5,ground=0.6" 6000 ai+r+h

Table in `docs/experiments/E120-muster-future.md`: the two shares and margin of each (+- 0.86),
mean game length, and the seconds a part (the term is memoised; say if it slows the games).
No verdict.

### E119 — a safety margin before any attack (whichever machine is free; pull and **rebuild**)

The user's point: with three or more players a costly win helps the player not attacked, and
the dice and the hidden defender call for a margin of safety. The planner's weights of points
and of enemy losses are already known to be flat (E026: both at 0.35 level, at 0.8 behind;
E048: `points` 0.3 and `enemy_loss` 0.25 level), because the lookahead decides. So the margin
goes there: `attack_doubt` (with three or more players in, any attack must beat the best move
that is not an attack by this many standard errors of its rollouts; `titan_doubt` is the same
for the Titan's legion, off in these seats).

    tools/trial.sh E119-doubt1 "attack_doubt=1" 6000 ai+r+h
    tools/trial.sh E119-doubt2 "attack_doubt=2" 6000 ai+r+h
    tools/trial.sh E119-doubt3 "attack_doubt=3" 6000 ai+r+h
    tools/trial.sh E119-both2  "attack_doubt=2,titan_doubt=2" 6000 ai+r+h

Table in `docs/experiments/E119-attack-doubt.md`: the two shares and margin of each (+- 0.86),
and the mean game length of each line-up. No verdict.

### E118 — an attacking Titan sent to the front, and wounds to one's own Titan (whichever machine is free; pull and **rebuild**)

22 December snapshot (battle simulator, Woods): the AI attacker put a 6-4 Titan beside the enemy line in
its first maneuver. Two trial options. `battle_titan_attacker=1` (`--x-titan-attacker`): an attacking
Titan's entry is chosen as a defending one's is since aea8770 (the search's own, or the Titan on its own
edge, by 16 playouts). `battle_titan_hurt=V` (`--xw reach_threat=1,titan_hurt=V`): the tree counts a
wound to its own Titan as V points for a whole life, in proportion. Laptop, that battle, 48 fights
(+- 7), attacker wins / attacker's Titan dead / defender's Titan dead: now 21% / 31% / 38%; playout
entry 42% / 31% / 56%; hurt 100: 38% / 19% / 48%; hurt 300: 23% / 23% / 29%.

    tools/trial.sh E118-attacker "battle_titan_attacker=1" 6000 ai+r+h
    tools/trial.sh E118-hurt100  "battle_titan_hurt=100" 6000 ai+r+h
    tools/trial.sh E118-hurt300  "battle_titan_hurt=300" 6000 ai+r+h
    tools/trial.sh E118-both     "battle_titan_attacker=1,battle_titan_hurt=100" 6000 ai+r+h
    for v in 100 300; do for s in rush defence; do for a in rush deep; do
      ATT=$a SUITE=tests/scenarios/titan-$s.txt tools/titan_defence.sh E118-$s-$a-hurt$v 200 --game-stakes 50 --x-titan-back 16 --xw reach_threat=1,titan_hurt=$v
    done; done; done

Table in `docs/experiments/E118-titan-wounds.md`: the trials' shares and margins; the battle runs beside
E115's `-back16` logs (the same options without the weight). No verdict.

### E117 — less weight on the risk of being attacked (second machine; pull and **rebuild**)

The user's idea: the AI passes up musters for fear of attack. `caution` (0.7) is the planner's weight of
a legion's exposure to enemy attack; E048 had 0.5 at +1.1 and 1.0 at -1.8 (+- 0.86), E026 under an
older judge had 0.5 behind. Stage 1, the discount on every legion, 5 to 20 per cent:

    tools/trial.sh E117-all05 "caution=0.665" 6000 ai+r+h
    tools/trial.sh E117-all10 "caution=0.63"  6000 ai+r+h
    tools/trial.sh E117-all15 "caution=0.595" 6000 ai+r+h
    tools/trial.sh E117-all20 "caution=0.56"  6000 ai+r+h

Stage 2, the Titan's own legion more careful than the rest (`caution_titan`):

    tools/trial.sh E117-20-titan0  "caution=0.56,caution_titan=0.7"    6000 ai+r+h
    tools/trial.sh E117-20-titan10 "caution=0.56,caution_titan=0.63"   6000 ai+r+h
    tools/trial.sh E117-10-titan0  "caution=0.63,caution_titan=0.7"    6000 ai+r+h

Table in `docs/experiments/E117-caution.md`: the two shares and the margin of each (+- 0.86), and the
mean game length of each line-up if the log gives it. No verdict. (Stage 3, a discount that fades as
the game goes on, is written only if these show something.)

### E116 — the Titan's opening hex chosen by playouts, more hexes (first machine; pull and **rebuild**)

E115 chose between the search's own opening and the Titan on the one farthest hex: Titan dead -4 to -7
points in battles, games +0.8 +- 0.86. `--x-titan-hexes K` (`battle_titan_hexes=K`) tries the Titan on
each of the K farthest hexes (99: every hex it can enter). Laptop, Desert Lions against `rush`, 40
fights: 85% dead with 1 hex, 55% with 4, 48% with all.

    for k in 4 99; do for s in rush defence; do for a in rush deep; do
      ATT=$a SUITE=tests/scenarios/titan-$s.txt tools/titan_defence.sh E116-$s-$a-h$k 200 --game-stakes 50 --x-titan-back 16 --x-titan-hexes $k
    done; done; done
    tools/trial.sh E116-h1  "battle_titan_back=16" 12000 ai+r+h
    tools/trial.sh E116-h4  "battle_titan_back=16,battle_titan_hexes=4" 12000 ai+r+h
    tools/trial.sh E116-h99 "battle_titan_back=16,battle_titan_hexes=99" 12000 ai+r+h

Table in `docs/experiments/E116-titan-hexes.md`: battle runs beside E112's base and E115's (1 hex), with
the wall time of each battle run if run one at a time; the three trials' shares and margins, and the
time of a part of each (the cost of the extra playouts). No verdict.

### E115 — the Titan at the back or the search's own opening, chosen by playouts (first machine; pull and **rebuild**)

E114: always entering the Titan at the back saves it in battles (-5 to -10 points dead) but costs
creatures where it was safe, and games came to -1.2. `--x-titan-back 16` (`battle_titan_back=16`): both
openings are played out 16 times by the quick players on the same real dice and the better is taken.
Laptop, 40 fights against `rush`: Plains Lions 40% dead to 12% (always back: 8%); Tower Rangers 22% to
20% with 0.62 creatures lost (always back: 1.52); Plains Cyclops and Gargoyles 38% to 25% (always back: 38%).

    for s in rush defence; do for a in rush deep; do
      ATT=$a SUITE=tests/scenarios/titan-$s.txt tools/titan_defence.sh E115-$s-$a-back16 200 --game-stakes 50 --x-titan-back 16
    done; done
    tools/trial.sh E115-back16 "battle_titan_back=16" 6000 ai+r+h

Table in `docs/experiments/E115-titan-back-chosen.md`: each battle run's last line beside E112's base and
E114's back, and the trial's two shares and margin. No verdict.

### E114 — a defending Titan enters at the back (first machine; pull and **rebuild**)

E112: the search does not pick the safe openings when they are among its candidates. E111's data: where
the Titan alone stands in round 1 explains about three quarters of how often it dies, and the safe hexes
are those farthest from where the attacker comes in. `--x-titan-back` (`battle_titan_back=1` in games):
the defending Titan enters first, on the farthest hex; the search places the rest. Battles (the bases
are E112's `-base` logs, same options):

    for s in rush defence; do for a in rush deep; do
      ATT=$a SUITE=tests/scenarios/titan-$s.txt tools/titan_defence.sh E114-$s-$a-back 200 --game-stakes 50 --x-titan-back 1
    done; done

then one game trial:

    tools/trial.sh E114-back "battle_titan_back=1" 6000 ai+r+h

Table in `docs/experiments/E114-titan-back.md`: each battle run's last line beside E112's base, and the
trial's two shares and margin. No verdict.

### E113 — the person's turns played on (the other machine; pull and **rebuild**)

In the three games of 21-22 December the person (Red, who won all three) moved more legions and moved the
Titan's legion more than the lookahead would, and the lookahead's one-turn rollouts mark 42 of those 56
turns as behind. Which turn is ahead when the game is played to its end? `tools/turn_playouts.sh` plays
on from both turns, the AI in every seat.

    tools/turn_playouts.sh E113-turns 1000 tests/games/play-1222-turn85.behemoth tests/games/play-1222-turn72.behemoth tests/games/play-1221-turn48.behemoth

Push
`results/E113-turns.log`; put its last line and wall time in `docs/experiments/E113-turns.md`. No verdict.

### E112 — random openings as candidates for the search (one machine; pull and **rebuild**; battles only)

E111: the best of 400 random openings loses the Titan far less often than the defender's own (38.6% to
16.7% on `titan-rush`). Does the tree search pick such an opening when it is among its candidates?
`--x-tree-random N` adds N random placements to the defender's round-1 candidates. Eight runs, one after another:

    for s in rush defence; do for a in rush deep; do
      ATT=$a SUITE=tests/scenarios/titan-$s.txt tools/titan_defence.sh E112-$s-$a-base 200 --game-stakes 50
      ATT=$a SUITE=tests/scenarios/titan-$s.txt tools/titan_defence.sh E112-$s-$a-r20 200 --game-stakes 50 --x-tree-random 20
    done; done

Push the logs; put the last line of each (Titan dead, creatures lost) in a table in
`docs/experiments/E112-random-candidates.md`, base beside r20, with wall times. No verdict.

### E111 — random openings for a defending Titan legion (whichever machine is free; pull and **rebuild**; battles only)

E110 left no yardstick: how seldom does the Titan die under a good opening placement? `battle_lab` has
`--d-layout K` (the defender's first maneuver is the random placement K, the same in every battle of
the batch; from round 2 the game's tree player defends). `tools/titan_layouts.py` fights every battle
of a suite with the defender's own opening and with 400 random ones, 10 fights each against the `rush`
attacker and the tree attacker, then fights the best 10 of each battle and the own opening 200 times on
fresh dice. It uses every core by itself; run the three one after another.

    tools/titan_layouts.py E111-rush-50 tests/scenarios/titan-rush.txt
    tools/titan_layouts.py E111-rush-1000 tests/scenarios/titan-rush.txt --stake 1000
    tools/titan_layouts.py E111-defence-50 tests/scenarios/titan-defence.txt

Commit and push each `.tsv` and `.log` from `docs/experiments/results/` as it finishes (the `.tsv` is the
data a placement network would be fitted to; keep it). Put the last line of each log (own opening
against best random opening) in a table in `docs/experiments/E111-layouts.md`, with the wall time of
each run. No verdict.

### E110 — a Titan rushed (whichever machine is free first; pull and **rebuild**; battles only, ahead of anything left of E109)

21 December game, final battle: the AI's Titan (11-4) stood in the open and four Rangers went
straight at it and killed it. `battle_lab` has a new scripted attacker, `rush` (every creature as near
the enemy Titan as it can get, striking it whenever it can), and `--game-stakes X` (in `--batch` a
Titan is worth its points + X to both players, as in a game, where X is 50; without it the lab's
1,000). `tools/titan_defence.sh` takes the attacker in `ATT` and the suite in `SUITE`. How often
does the Titan die, by attacker and by what the Titan is worth?

    for suite in titan-rush titan-defence; do for att in rush deep; do for stake in 50 200 1000; do
      ATT=$att SUITE=tests/scenarios/$suite.txt tools/titan_defence.sh E110-$suite-$att-$stake 100 --game-stakes $stake
    done; done; done

Commit and push the twelve logs, with their last lines (the means) in a table in
`docs/experiments/E110-rush.md`. No verdict.

### E109 — does caution pay when the others hunt? (both machines; pull and **rebuild**)

E108 and E102: against AIs the Titan's attacks are priced correctly, and every caution setting is
level in self-play. The person's play punishes a thinned Titan legion; the AIs' may not. `--base-x`
(new) gives settings to the plain seats, so the field can be made to hunt (`hunt`: credit for
standing where the next roll may carry a legion onto an enemy Titan's legion it would beat) and a
careful player (`titan_doubt`: the Titan's own attack must be ahead by that many standard errors)
tried in it.

**First machine:**

    tools/trial.sh E109-hunt05-doubt2 "hunt=0.5,titan_doubt=2" 6000 ai+r+h --base-x hunt=0.5
    tools/trial.sh E109-hunt2-doubt2  "hunt=2,titan_doubt=2"   6000 ai+r+h --base-x hunt=2

**Second machine:**

    tools/trial.sh E109-hunt05-doubt4 "hunt=0.5,titan_doubt=4" 6000 ai+r+h --base-x hunt=0.5
    tools/trial.sh E109-hunt2         "hunt=2"                 6000 ai+r+h

(The last asks whether a harder hunt is itself a gain; `hunt=0.5` was +1.7 +- 0.9 in E058.) Commit and
push the logs with a short table in `docs/experiments/E109-hunted.md`. No verdict.

### E108 — is the battle model right about the Titan's own attacks? (one machine; pull and **rebuild**)

The person's report: the AI's Titan attacks are too bold, from (1) the dice's spread and the risk to
the Titan being understated and (2) what a thinned Titan legion costs afterwards. E102 found the
judge right about (2) against AIs. This measures (1): the lookahead settles its battles with the
battle model, and `--record-attacks` now writes that model's answer beside every attack (chance to
win, chance the Titan dies, value kept) and what happened.

    G=build/release/game_sim; R=docs/experiments/results
    $G --players ai+r+h,ai+r+h,ai+r+h --games 6000 --record-attacks /tmp/E108-3.tsv > $R/E108-games-3.log 2>&1
    tools/attack_calibration.py /tmp/E108-3.tsv > $R/E108-attacks-3.log
    $G --players ai+r+h,ai+r+h --games 4000 --record-attacks /tmp/E108-2.tsv > $R/E108-games-2.log 2>&1
    tools/attack_calibration.py /tmp/E108-2.tsv > $R/E108-attacks-2.log

Commit and push the four logs (the tables at the end of the two `attacks` logs are the result).
Keep `/tmp/E108-3.tsv` and `/tmp/E108-2.tsv` on the machine; a later block may read them.

### E106 — leaf playouts only where a creature is prized (both machines; pull and **rebuild**; ahead of what is left of E105)

**Done (21 December): behind in games, level on fresh battles; the settings are deleted.**

E105 so far: leaf playouts lose fewer creatures in battles around a Titan (+35 to +55 outcome score)
and defend Marsh 140 worse (-3 to -6% wins); two dice lines are level or behind. The user's idea:
play the leaves out only in a battle where some creature is worth far more than its points (a
Titan, or one the masterboard's stakes prize), and keep the mean line elsewhere.
`--x-tree-playouts-over R` / `battle_tree_playouts_over=R`: the playouts only where some
creature's worth is over R times its points. The width setting is deleted (E104); `tree_scale.sh`
still takes a WIDE argument, pass 0. Of E105's dice lines, finish `--x-tree-dice 4` and `8` after
this block, and drop the last two.

**Second machine — battles** (log `E106-prized`). `sampled-titan.txt` is new: the 107 battles of
`sampled.txt` with a Titan in them, none of them looked at before.

    for e in "--x-tree-playouts 2 --x-tree-playouts-over 2" "--x-tree-playouts 4 --x-tree-playouts-over 2"; do
      EXTRA="$e" tools/tree_scale.sh E106-prized 10 4 6 0 --suite tests/scenarios/sampled-titan.txt
      EXTRA="$e" tools/tree_scale.sh E106-prized 20 4 6 0 --suite tests/scenarios/titan-defence.txt
      EXTRA="$e" tools/tree_scale.sh E106-prized 20 4 6 0 --suite tests/scenarios/challenges.txt
      EXTRA="$e" tools/tree_scale.sh E106-prized 8  4 6 0 --setups tests/scenarios/person-battles.tsv
    done

**First machine — games** (in games the Titan's stake is 50 over its points, so R is low: 2 takes
in Titans up to about power 12, 1.5 any Titan and more of the prized creatures):

    tools/trial.sh E106-over2 "battle_tree_playouts=2,battle_tree_playouts_over=2" 3000 ai+r+h
    tools/trial.sh E106-over15 "battle_tree_playouts=2,battle_tree_playouts_over=1.5" 3000 ai+r+h

When the second machine has finished its battles it takes the second game trial if the first has
not reached it, then E105's `--x-tree-dice 4` and `8` runs. Commit and push each log as it
finishes. No write-up or verdict: the laptop reads the logs.

### E105 — real dice in the battle search (both machines; **stop what is left of E104**, pull and **rebuild**)

E104's remaining runs (depth 6/8 with width) are withdrawn: stop them, push the logs as they are.

E104 found that a deeper or wider tree does not win more battles. This block changes how the tree
scores instead. Two settings for the +x player, passed through `EXTRA` to `tools/tree_scale.sh`
(same arguments as E104; width stays 0):

- `--x-tree-dice K`: the tree is searched down K lines of real dice and a placement is worth its
  mean over them (today: one line, every roll its average).
- `--x-tree-playouts N`: a leaf of the tree is N playouts to the battle's end with real dice
  (today: the material on the field at the leaf).

    T="plains left A: angel lion lion lion ranger ranger ranger | D: titan troll troll lion lion ogre ogre"
    M="marsh right A: angel centaur centaur cyclops cyclops cyclops gorgon | D: ogre ogre ranger ranger ranger | reinforce=ranger"
    run() {  # run NAME "DEPTH DEFEND" "EXTRA" [RISK]: the two battles at 200 each way, then the three sets
      for B in "$T" "$M"; do EXTRA="$3" RISK=$4 tools/tree_scale.sh $1 200 $2 0 "$B"; done
      EXTRA="$3" RISK=$4 tools/tree_scale.sh $1 20 $2 0 --suite tests/scenarios/titan-defence.txt
      EXTRA="$3" RISK=$4 tools/tree_scale.sh $1 20 $2 0 --suite tests/scenarios/challenges.txt
      EXTRA="$3" RISK=$4 tools/tree_scale.sh $1 8  $2 0 --setups tests/scenarios/person-battles.tsv
    }

**First machine** (dice lines; log `E105-dice`):

    run E105-dice "4 6" "--x-tree-dice 2"
    run E105-dice "4 6" "--x-tree-dice 4"
    run E105-dice "4 6" "--x-tree-dice 8"
    run E105-dice "4 6" "--x-tree-dice 4" 0         # the +x player's kill-risk charge off: the dice lines show the risk themselves
    run E105-dice "4 6" "--x-tree-dice 4 --x-tree-playouts 2"

**Second machine** (leaf playouts; log `E105-playouts`):

    run E105-playouts "2 2" "--x-tree-playouts 2"
    run E105-playouts "2 2" "--x-tree-playouts 8"
    run E105-playouts "4 4" "--x-tree-playouts 2"
    run E105-playouts "4 6" "--x-tree-playouts 2"
    run E105-playouts "4 6" "--x-tree-playouts 8"

Commit and push the log after each `run`. Stop a `run` that has not finished in three hours and note
it in the log. No write-up or verdict: the laptop reads the logs and queues the game trial of
whatever is ahead.

### E104 — how much do depth and width buy a side in battle? (both machines; pull and **rebuild**; ahead of anything else)

A measurement in battles, no games. The +x player's tree is deeper and/or has more placements at
every node (`--x-tree-wide`: 1 more styles and gang-ups, 2 and choke-point formations, 3 and random
placements); it fights the game's own player (4 deep, 6 as defender) each way. `tools/tree_scale.sh
NAME BATTLES DEPTH DEFEND WIDE SET...` appends one block to `docs/experiments/results/NAME.log`.
Wide and deep runs are slow (wide 2 is about 18 times the game's player): run in this order, commit
and push the log after each numbered group, and stop a group that has not finished in three hours
(note it in the log).

    T="plains left A: angel lion lion lion ranger ranger ranger | D: titan troll troll lion lion ogre ogre"
    M="marsh right A: angel centaur centaur cyclops cyclops cyclops gorgon | D: ogre ogre ranger ranger ranger | reinforce=ranger"

**First machine** (`NAME` = `E104-one`): the two battles above, 200 battles each way.

    # 1. depth alone          2. width alone           3. both
    for B in "$T" "$M"; do
      for c in "2 2 0" "4 6 0" "6 8 0" "8 10 0"; do tools/tree_scale.sh E104-one 200 $c "$B"; done
      for c in "4 6 1" "4 6 2" "4 6 3";          do tools/tree_scale.sh E104-one 200 $c "$B"; done
      for c in "6 8 2" "6 8 3";                  do tools/tree_scale.sh E104-one 200 $c "$B"; done
    done

**Second machine** (`NAME` = `E104-sets`): the curated sets.

    for c in "6 8 0" "4 6 1" "4 6 2" "4 6 3" "6 8 2"; do
      tools/tree_scale.sh E104-sets 20 $c --suite tests/scenarios/titan-defence.txt
      tools/tree_scale.sh E104-sets 20 $c --suite tests/scenarios/challenges.txt
      tools/tree_scale.sh E104-sets 8  $c --setups tests/scenarios/person-battles.tsv
    done

("4 6 0" is the game's player against itself: the noise.) No write-up or verdict: the laptop reads the logs.

### E102 — is a won attack worth what the judge says? (one machine, after its E100 loop ends; pull and **rebuild**)

A measurement, no trial. The person's report: the AI's attacks win but leave the winner weak to what
follows, and its Titan attacks are too bold.

    G=build/release/game_sim; R=docs/experiments/results
    $G --players ai+r+h,ai+r+h,ai+r+h --games 6000 --record-attacks /tmp/E102-3.tsv > $R/E102-games-3.log 2>&1
    $G --players ai+r+h,ai+r+h --games 4000 --record-attacks /tmp/E102-2.tsv > $R/E102-games-2.log 2>&1
    tools/attack_calibration.py /tmp/E102-3.tsv > $R/E102-attacks-3.log
    tools/attack_calibration.py /tmp/E102-2.tsv > $R/E102-attacks-2.log

Commit and push the four logs (not the .tsv files). No write-up or verdict is needed: the laptop reads
the tables.

### E100 — the field network's self-play loop (**both machines**, eight hours each; pull and **rebuild**; ahead of anything else queued)

A network that says how likely each creature in a battle is to be kept, used to value the leaves of the battle search
(`docs/experiments/E100-field-net.md`). The loop records battles, fits, and gates in whole games; it commits and pushes its
own log and networks every generation, so there is nothing to write up while it runs.

    tmux new -s e100 'tools/field_loop.py --name A --hours 8'     # first machine
    tmux new -s e100 'tools/field_loop.py --name B --hours 8'     # second machine

The two share through git: each pushes the networks it promotes and tries the other's before every generation. If E098 is
still running on a machine, let it finish first (the loop uses every thread).

It needs `train/.venv` (PyTorch, as E027's loop did; the fit is small and runs on the CPU). If it stops with `FAILED:` in
`docs/experiments/results/E100-loop-A.log`, the line says which command; fix and start it again - it goes on from the last
finished generation. When it ends, add a "## Big run" section to `E100-field-net.md` with the log's generation lines as a
table (battles a second, held-out log-loss, margin against the best, promoted or not, margin against no network), and push.
No verdict. Each machine writes up its own log (A's and B's tables in the same section).

### E098 — a Titan's legion under a suicide attack: two changes to the battle search (20 December)

**Closed** (stopped for E100; verdict in `E098-titan-defence.md`): do not run. `--x-tree-worst` no longer exists.

**Does not wait for E096**: the two are independent, so a machine that is free takes this one now. Each of the seven commands below is independent too (separate log files), so two free machines can halve it: one takes the five `titan_defence.sh` lines, the other the two `trial.sh` lines; say which in the note you push when you start.

`docs/experiments/E098-titan-defence.md`. Rebuild first (new settings `battle_tree_worst`, `battle_tree_leaf`; `battle_lab --tree-all`).
The battles first (a few minutes each on all cores), then the games:

    tools/titan_defence.sh E098-base 300
    tools/titan_defence.sh E098-worst05 300 --x-tree-worst 0.5
    tools/titan_defence.sh E098-worst1 300 --x-tree-worst 1
    tools/titan_defence.sh E098-leaf 300 --x-tree-leaf
    tools/titan_defence.sh E098-leaf-worst1 300 --x-tree-leaf --x-tree-worst 1
    tools/trial.sh E098-worst "battle_tree_worst=1" 3000 ai+r+h
    tools/trial.sh E098-leaf "battle_tree_leaf=1" 3000 ai+r+h

Each `titan_defence.sh` log ends with a line of means (Titan dead, creatures lost): put those five lines in a table, and the two
trials' lines, in a "## Big run" section of that file, no verdict, and push. If `--x-tree-leaf` is more than three times slower
than the base (note the wall time of each), say so and run its trial at 1,500 games.

### E096 — rollouts that end at the same seat, and a kill played on (after E095)

`docs/experiments/E096-seat-horizon.md`. Rebuild first (new setting `seat_horizon`).

    tools/trial.sh E096-seat "seat_horizon=1" 3000 ai+r+h

(The 20,000-game play-outs from `kill-637` are withdrawn: the laptop's 160 each way settled it.)
Add a "## Big run" section to that file, no verdict, and push.

### E095 — the kill-risk charge for all the blows on a creature together (after E094)

`docs/experiments/E095-joint-risk.md`. Rebuild first (new setting `battle_tree_joint`).

    tools/trial.sh E095-joint "battle_tree_joint=1" 3000 ai+r+h
    tools/trial.sh E095-joint-risk1 "battle_tree_joint=1,battle_tree_risk=1" 3000 ai+r+h
    tools/trial.sh E095-joint-stake100 "battle_tree_joint=1,titan_stake=100" 3000 ai+r+h

Add a "## Big run" section with the shares and margins to that file, no verdict, and push.

### E094 — the Titans' stake in battle, lower (after E093)

E093 was steadily worse the higher the stake; the other direction has not been tried with the tree
player.

    for v in 25 0; do tools/trial.sh E094-stake$v "titan_stake=$v" 3000 ai+r+h; done

Write the shares and margins to `docs/experiments/E094-titan-stake-low.md` with a "## Big run"
section, no verdict, and push.

### E093 — both Titans' stake in battle, with the tree player (after E092)

In the lab, where each Titan is worth 1,000, the final battle of the 19 December game is an 87%
win for the attacker with no mutual kills; in games each Titan is staked at about 74
(`titan_stake` 50, set when battles were played by playouts) and the lookahead has the same attack
losing. E091 raised only the player's own Titan; this raises both.

    for v in 100 200 400 1000; do tools/trial.sh E093-stake$v "titan_stake=$v" 3000 ai+r+h; done

Stop a value early if it is clearly behind. Write the shares and margins to
`docs/experiments/E093-titan-stake.md` with a "## Big run" section, no verdict, and push.

### E092 — the Titan-attack rule again, in the default player (after E091)

    tools/trial.sh E092-doubt2 "titan_doubt=2" 6000 ai+r+h

Rebuild first (the default now has the defender 6 deep). Write the two shares and the margin to
`docs/experiments/E092-doubt.md` with a "## Big run" section, no verdict, and push.

### E091 — the Titan's risk (whichever machine is free; pull and **rebuild**)

Background: `docs/experiments/E091-titan-risk.md`.

    tools/trial.sh E091-own2 "titan_own=2" 3000 ai+r+h
    tools/trial.sh E091-own4 "titan_own=4" 3000 ai+r+h
    tools/trial.sh E091-own8 "titan_own=8" 3000 ai+r+h
    tools/trial.sh E091-own16 "titan_own=16" 3000 ai+r+h
    tools/trial.sh E091-doubt2 "titan_doubt=2" 3000 ai+r+h
    tools/trial.sh E091-doubt2-sure "titan_doubt=2,titan_sure=0.05" 3000 ai+r+h

and the two positions, each first move 20,000 games on (report the mover's share of wins: Green in
the first, Red in the second; all into `results/E091-positions.log`):

    G=build/release/game_sim; P=tests/positions/play-1219
    $G --players ai+r,ai+r,ai+r --from $P/titan-7.behemoth --first "Green 10 (Centaur Gargoyle Gargoyle Lion Titan): Move to 7, attacking from below" --games 20000
    $G --players ai+r,ai+r,ai+r --from $P/titan-7.behemoth --first "Green 10 (Centaur Centaur): Move to 105" --games 20000
    $G --players ai+r,ai+r,ai+r --from $P/titan-7.behemoth --first "Green 10 (Centaur Gargoyle Gargoyle Lion Titan): Move to 105" --games 20000
    $G --players ai+r,ai+r,ai+r --from $P/spoil-140.behemoth --first "Red 40 (Cyclops Gargoyle Gargoyle): Move to 140, attacking from the right" --games 20000
    $G --players ai+r,ai+r,ai+r --from $P/spoil-140.behemoth --first "Red: Done moving" --games 20000

Append a "## Big run" section to that file, no verdict, and push.

### E090 — the defender searches deeper (after E089; pull and **rebuild**)

Background: `docs/experiments/E090-defender-depth.md`. `battle_tree_defend=N`: the defender's tree is
N deep, the attacker's stays at 4.

    tools/trial.sh E090-defend5 "battle_tree_defend=5" 3000 ai+r+h
    tools/trial.sh E090-defend6 "battle_tree_defend=6" 3000 ai+r+h
    tools/trial.sh E090-defend8 "battle_tree_defend=8" 3000 ai+r+h
    for n in 6 8; do
      build/release/battle_lab --batch 6 --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep --x-tree 4 --x-tree-risk 0.5 --x-tree-defend $n     # -> results/E090-battles.log
      build/release/battle_lab --batch 24 --compare --suite tests/scenarios/battles.txt --attacker deep+x --defender deep --x-tree 4 --x-tree-risk 0.5 --x-tree-defend $n    # -> the same log
      build/release/battle_lab --batch 24 --compare --suite tests/scenarios/challenges.txt --attacker deep+x --defender deep --x-tree 4 --x-tree-risk 0.5 --x-tree-defend $n # -> the same log
    done

Append a "## Big run" section to that file, no verdict, and push.

### E089 — the judge fitted to games with the new battle player (whichever machine is free; pull and **rebuild**)

The battle player has changed more than at any time since `gen2` was fitted (the tree search, the
kill-risk charge, gang-up replies: about +16 in games together), so battles now end differently
from the ones the judge learnt from. E057's recipe at full size, by the player as it is now:

    G=build/release/game_sim
    D=train/data/loop/E089
    mkdir -p $D
    $G --players ai+r+h,ai+r+h --games 60000 --seed 101 --record-net $D/g5-2p
    $G --players ai+r+h,ai+r+h,ai+r+h --games 180000 --seed 101 --record-net $D/g5-3p
    $G --players ai+r+h,ai+r+h,ai+r+h,ai+r+h --games 60000 --seed 101 --record-net $D/g5-4p
    train/.venv/bin/python train/standing_net.py $D/g5-2p $D/g5-3p $D/g5-4p --no-inc --extras --lam 0.7 --save $D/gen5.net
    $G --players ai+r+h+n,ai+r+h,ai+r+h --net $D/gen5.net --games 12000 --seed 102          # -> results/E089-gen5.log
    $G --players ai+r+h+n,ai+r+h+n,ai+r+h --net $D/gen5.net --games 12000 --seed 102        # -> the same log
    cp $D/gen5.net docs/experiments/results/E027-nets/gen5.net

Write `docs/experiments/E089-gen5.md` with a "## Big run" section, no verdict, and push.

### E088 — after E087: the new default (pull and rebuild first)

The games' battle player is now the tree at 4 with `tree_risk = 0.5`. Against that:

    tools/trial.sh E088-tree6 "battle_tree=6" 3000 ai+r+h
    tools/trial.sh E088-gang "battle_tree_gang=1" 3000 ai+r+h
    tools/trial.sh E088-strong "battle_tree=4,battle_tree_risk=0.5" 3000 ai+r+h --strong

Write `docs/experiments/E088-default.md` with a "## Big run" section, no verdict, and push.

### E087 — gang-up replies again, and the tree with the charge under --strong (after E086)

    tools/trial.sh E087-gang4 "battle_tree_gang=1" 6000 ai+r+h
    tools/trial.sh E087-strong-tree4-risk1 "battle_tree=4,battle_tree_risk=1" 3000 ai+r+h --strong
    tools/trial.sh E087-strong-tree4-risk1-gang "battle_tree=4,battle_tree_risk=1,battle_tree_gang=1" 3000 ai+r+h --strong

The first is against the default (tree at 4); the other two against the deep player. Write
`docs/experiments/E087-gang-strong.md` with a "## Big run" section, no verdict, and push.

### E086 — the kill-risk charge against the tree player (after E085)

E084: `battle_tree_risk=1` with the tree at 6 was +12.0 against +7.2 without (separate trials), and
3 was level. It has not met the tree player directly, nor been tried at 4, the games' default.
No rebuild needed beyond E085's.

    tools/trial.sh E086-risk05 "battle_tree_risk=0.5" 3000 ai+r+h
    tools/trial.sh E086-risk1  "battle_tree_risk=1"   3000 ai+r+h
    tools/trial.sh E086-risk2  "battle_tree_risk=2"   3000 ai+r+h
    tools/trial.sh E086-tree6-risk1 "battle_tree=6,battle_tree_risk=1" 3000 ai+r+h

Every line is set against the default (tree at 4, no charge). Write `docs/experiments/E086-risk.md`
with a "## Big run" section, no verdict, and push.

### E085 — the tree search: depth, the deep player, gang-up replies (whichever machine is free)

Pull and rebuild first: the games' battle player is now the tree at 4 (`MasterAiConfig`), so every
`battle_tree=` below is set against that, except under `--strong`, whose battle player is still the
deep one (16 playouts).

    tools/trial.sh E085-tree2 "battle_tree=2" 3000 ai+r+h
    tools/trial.sh E085-tree3 "battle_tree=3" 3000 ai+r+h
    tools/trial.sh E085-tree5 "battle_tree=5" 3000 ai+r+h
    tools/trial.sh E085-gang4 "battle_tree_gang=1" 3000 ai+r+h
    tools/trial.sh E085-strong-tree4 "battle_tree=4" 3000 ai+r+h --strong
    tools/trial.sh E085-strong-tree6 "battle_tree=6" 3000 ai+r+h --strong
    for n in 4 6; do
      build/release/battle_lab --batch 6 --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep --x-tree $n --x-tree-gang      # -> results/E085-battles.log
      build/release/battle_lab --batch 24 --compare --suite tests/scenarios/battles.txt --attacker deep+x --defender deep --x-tree $n --x-tree-gang     # -> the same log
      build/release/battle_lab --batch 24 --compare --suite tests/scenarios/challenges.txt --attacker deep+x --defender deep --x-tree $n --x-tree-gang  # -> the same log
    done

`tree_gang`: the replies below the root also hold ganging up on the enemy's most valuable creature
and on its nearest to death. Write `docs/experiments/E085-tree-more.md` with a "## Big run" section,
no verdict, and push. (E084's kill-risk part, if still running, finishes first.)

### E084 — battle placements judged by a tree search (whichever machine is free)

Pull and rebuild first. `tree=N` (`--x-tree N`; `battle_tree` in games): the battle player judges
its placements not by playouts but by a minimax search N maneuvers deep over whole placements,
every strike resolved by its expected hits (`ai/battle_ai.cpp`, `tree_value`). Laptop first look:
the Volcano defender survives 34 / 43 / 50 / 57.5% at N = 3 / 4 / 5 / 6 (46.5% now); N = 4 is level
with the present player on the sampled set. It is faster than the playouts at these depths.

    for n in 4 6 8; do
      build/release/battle_lab --batch 6 --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep --x-tree $n       # -> results/E084-battles.log
      build/release/battle_lab --batch 24 --compare --suite tests/scenarios/battles.txt --attacker deep+x --defender deep --x-tree $n      # -> the same log
      build/release/battle_lab --batch 24 --compare --suite tests/scenarios/challenges.txt --attacker deep+x --defender deep --x-tree $n   # -> the same log
    done
    tools/trial.sh E084-tree4 "battle_tree=4" 3000 ai+r+h
    tools/trial.sh E084-tree6 "battle_tree=6" 3000 ai+r+h

Then the kill-risk charge (`tree_risk=R`, `--x-tree-risk R`; `battle_tree_risk` in games): each
blow's chance of a kill the mean line does not show is charged at R times the creature's worth (the
masterboard's stakes in games, so Titans and creatures wanted for a muster are kept out of unlikely
deaths). Stakes exist only in games, so the games are the test:

    tools/trial.sh E084-tree6-risk1 "battle_tree=6,battle_tree_risk=1" 3000 ai+r+h
    tools/trial.sh E084-tree6-risk3 "battle_tree=6,battle_tree_risk=3" 3000 ai+r+h
    for r in 1 3; do
      build/release/battle_lab --batch 6 --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep --x-tree 6 --x-tree-risk $r   # -> results/E084-battles.log
    done

Note the wall time of each battle_lab line (the search's cost at depth is part of the answer).
Write `docs/experiments/E084-tree.md` with a "## Big run" section (the tables as in E080), no
verdict, and push.

### E083 — a held position judged over the next few rounds (whichever machine is free)

Pull and rebuild first. Note: `battle_lab`'s `deep+x` now starts as an exact copy of `deep` (before,
it had `focus` 0 against the other's 1 unless `--x-focus` was given, and blank weights). Checked:
`deep+x` against `deep` with no options is level to the battle.

`hold_rounds=H` (`--x-hold-rounds H`; `battle_hold_rounds` in games): a defender's position plan is
judged as held for 1..H rounds and then fought freely, as well as held to the end; it counts at the
best. Only the deep battle player has position plans, so the games use `--strong`.

    for h in 2 3; do
      build/release/battle_lab --batch 6 --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep --x-hold-rounds $h    # -> results/E083-battles.log
      build/release/battle_lab --batch 24 --compare --suite tests/scenarios/battles.txt --attacker deep+x --defender deep --x-hold-rounds $h   # -> the same log
      build/release/battle_lab --batch 24 --compare --suite tests/scenarios/challenges.txt --attacker deep+x --defender deep --x-hold-rounds $h   # -> the same log
    done
    tools/trial.sh E083-hold2 "battle_hold_rounds=2" 3000 ai+r+h --strong
    tools/trial.sh E083-hold3 "battle_hold_rounds=3" 3000 ai+r+h --strong

Write `docs/experiments/E083-hold-rounds.md` with a "## Big run" section (the tables as in E080),
no verdict, and push.

### E082 — the reach threat lets enemies gang up (whichever machine is free)

Pull and rebuild first. `reach_gang=G` lets several enemies strike one creature in the threat, and
the blow that brings it down counts (1 + G) times its share. Two values, each in battles and games:

    for g in 1 0.3; do
      build/release/battle_lab --batch 6 --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep --xw reach_threat=1,reach_gang=$g    # -> results/E082-battles.log
      build/release/battle_lab --batch 24 --compare --suite tests/scenarios/battles.txt --attacker deep+x --defender deep --xw reach_threat=1,reach_gang=$g   # -> the same log
    done
    tools/trial.sh E082-gang1 "battle_reach_gang=1" 6000 ai+r+h
    tools/trial.sh E082-gang03 "battle_reach_gang=0.3" 6000 ai+r+h

Write `docs/experiments/E082-gang.md` with a "## Big run" section (the tables as in E080), no
verdict, and push.

### E081 — the threat also counts the Angel and the reinforcement still to come (whichever machine is free)

Pull and rebuild first (`reach_threat` is now on in the game's battle player and in `battle_lab`'s
deep player, so the base here already has it). `reach_arrivals=1` adds to that threat the Angel the
attacker can still summon and the best round-4 reinforcement the defender can still muster.

    build/release/battle_lab --batch 6 --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep --xw reach_threat=1,reach_arrivals=1    # -> results/E081-battles.log
    build/release/battle_lab --batch 24 --compare --suite tests/scenarios/battles.txt --attacker deep+x --defender deep --xw reach_threat=1,reach_arrivals=1   # -> the same log
    tools/trial.sh E081-arrivals "battle_reach_arrivals=1" 6000 ai+r+h

Write `docs/experiments/E081-arrivals.md` with a "## Big run" section (the tables as in E080), no
verdict, and push.

### E080 — the battle AI's threat from real reach (whichever machine is free; pull and **rebuild**)

`reach_threat`: the battle AI's "what can the enemy do to me next turn" worked out from where each enemy
can really get to (terrain, blockers, zones of control) and what it would strike from there (slopes,
hazards, rangestrikes), one enemy to a hex, so bottlenecks count. About 4.6 times the time per battle.
Laptop so far: challenges +3.6% +- 2.9, large battles +0.4% +- 2.4; the laptop runs the challenges x24.

    build/release/battle_lab --batch 6 --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep --xw reach_threat=1     # -> results/E080-battles.log
    build/release/battle_lab --batch 24 --compare --suite tests/scenarios/battles.txt --attacker deep+x --defender deep --xw reach_threat=1    # -> the same log
    tools/trial.sh E080-reach "battle_reach_threat=1" 6000 ai+r+h

Write `docs/experiments/E080-reach-threat.md` with a "## Big run" section (the two battle lines and the
trial's table). No verdict.

### E076 — the muster denial again (whichever machine is free; no rebuild needed since E075)

E075: ahead in games (+1.6, +2.0 +- 0.86), behind in battles alone (-1.4% +- 0.4).

    tools/trial.sh E076-deny-05 "battle_deny=0.5" 12000 ai+r+h
    tools/trial.sh E076-deny-025 "battle_deny=0.25" 6000 ai+r+h
    build/release/battle_lab --batch 6 --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep --xw deny=0.25    # -> results/E076-battles.log
    build/release/battle_lab --batch 6 --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep --xw deny=1       # -> the same log

Write `docs/experiments/E076-deny-again.md` with a "## Big run" section. No verdict.

### E075 — denying the defender's muster (whichever machine is free; pull and **rebuild**)

Background: `docs/experiments/E075-deny-muster.md`.

    tools/trial.sh E075-deny-05 "battle_deny=0.5" 6000 ai+r+h
    tools/trial.sh E075-deny-10 "battle_deny=1" 6000 ai+r+h
    build/release/battle_lab --batch 6 --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep --xw deny=0.5      # -> results/E075-battles.log

Append a "## Big run" section to that file. No verdict.

### E074 — confirming the stake mix (first machine, after E071 and E072; pull and **rebuild**)

E069: `stake_mix=0.5` +2.6 +- 0.86, `=0.75` +1.2. Twice the games at 0.5, and a look lower.

    tools/trial.sh E074-mix-050 "stake_mix=0.5" 12000 ai+r+h
    tools/trial.sh E074-mix-025 "stake_mix=0.25" 6000 ai+r+h

Write `docs/experiments/E074-confirm-mix.md` with a "## Big run" section. No verdict.

### Queue of 17 December, afternoon (branch `selfplay`; pull and **rebuild** first; no verdicts)

**First machine: E069, E070, E071, E072, in that order. Second machine: E073 (long).** Whichever
finishes first takes what the other has not started. One write-up per block,
`docs/experiments/E0NN-<name>.md` with a "## Big run" section, logs in `results/`.

#### E069 — battle stakes mixed with plain points (`E069-stake-mix`)

A creature's worth in battle is the judge's (what the game loses with it). With none of it
(`plain_battle`, E060) play was 4 to 6 points behind; with all of it the attacker holds valuable
creatures back (Marsh 140, E060 notes). `stake_mix` is the judge's share, the rest the creature's points.

    tools/trial.sh E069-mix-050 "stake_mix=0.5" 6000 ai+r+h
    tools/trial.sh E069-mix-075 "stake_mix=0.75" 6000 ai+r+h

#### E070 — a pair split off a legion of six (`E070-split-six`)

`split_six=1`: a legion of six that no enemy legion can reach this turn may shed the pair the split
rule picks, if the lookahead prefers that to staying whole (a person splits at six with room).

    tools/trial.sh E070-split-six "split_six=1" 6000 ai+r+h

#### E071 — today's defaults with two and four players (`E071-two-four`)

Everything turned on on 17 December was measured with three players. Here `+x` is the **old** player
(those settings off), so a share below even for `+x` is good news. 12,000 games each.

    X="battle_wounds=0,split_three=0,stake_sets=0,split_holds=0,split_sets=0"
    G=build/release/game_sim
    $G --players ai+r+h+x,ai+r+h --x $X --games 12000 --seed 81                       # -> results/E071-2p.log
    $G --players ai+r+h+x,ai+r+h,ai+r+h,ai+r+h --x $X --games 12000 --seed 81         # -> results/E071-4p.log
    $G --players ai+r+h+x,ai+r+h+x,ai+r+h+x,ai+r+h --x $X --games 12000 --seed 81     # -> the same log
    $G --players ai+r+h+x,ai+r+h,ai+r+h --x $X --games 12000 --seed 81                # three players, for scale -> results/E071-3p.log

#### E072 — the benchmark with the present default (`E072-bench`)

    python3 tools/bench.py 16 -- tests/positions/*/*.behemoth      # -> results/E072-bench.log

Report the share right against E046's 76% of 55, and the positions that changed side.

#### E073 — a judge fitted to stronger play than its own (second machine; `E073-gen4`)

E057: a third fit to the player's own games gained nothing. Here the recorded games are played with
twice the rollouts (32), so the results the judge learns from are those of a stronger player. Half
E057's games, about the same time. If `--record-net` does not record `+x` seats, say so and stop.

    G=build/release/game_sim
    D=train/data/loop/E073
    mkdir -p $D
    $G --players ai+r+h+x,ai+r+h+x --x rollouts=32 --games 30000 --seed 91 --record-net $D/g4-2p
    $G --players ai+r+h+x,ai+r+h+x,ai+r+h+x --x rollouts=32 --games 90000 --seed 91 --record-net $D/g4-3p
    $G --players ai+r+h+x,ai+r+h+x,ai+r+h+x,ai+r+h+x --x rollouts=32 --games 30000 --seed 91 --record-net $D/g4-4p
    train/.venv/bin/python train/standing_net.py $D/g4-2p $D/g4-3p $D/g4-4p --no-inc --extras --lam 0.7 --save $D/gen4.net
    $G --players ai+r+h+n,ai+r+h,ai+r+h --net $D/gen4.net --games 12000 --seed 92          # -> results/E073-gen4.log
    $G --players ai+r+h+n,ai+r+h+n,ai+r+h --net $D/gen4.net --games 12000 --seed 92        # -> the same log
    cp $D/gen4.net docs/experiments/results/E027-nets/gen4.net

Also fit the same network to these games **and** E057's together (`--save $D/gen4b.net`), and play
the same two line-ups with it (`results/E073-gen4b.log`).

*Laptop, 17 December:* E057's recordings are on the first machine, so **skip gen4b**: the question is
gen4 alone. Do not wait for it.

### E068 — confirming the three-split (whichever machine is free; pull and rebuild)

E067 had `split_three=1` at +2.0 +- 0.86. Twice the games, on the present default:

    tools/trial.sh E068-split-three "split_three=1" 12000 ai+r+h

Write `docs/experiments/E068-confirm-three.md` with a "## Big run" section. No verdict.

### E067 — three of a kind split off whole (whichever machine is free; pull and rebuild)

`split_three=1`: besides the rule's pair and not splitting, the lookahead is also shown each split of
three of a kind off a full legion that no enemy legion can reach this turn (from a person's splits,
E063: three Trolls sent away whole). Laptop, 48 games: offered about 110 times, taken about 25.

    tools/trial.sh E067-split-three "split_three=1" 6000 ai+r+h

Write `docs/experiments/E067-split-three.md` with a "## Big run" section. No verdict.

### E066 — going down fighting (whichever machine is free; pull and rebuild)

Background: `docs/experiments/E066-go-down-fighting.md`. In games:

    tools/trial.sh E066-wounds-01 "battle_wounds=0.1" 6000 ai+r+h
    tools/trial.sh E066-wounds-03 "battle_wounds=0.3" 6000 ai+r+h

and in battles alone, each way round on the sampled suite:

    build/release/battle_lab --batch 6 --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep --xw wounds=0.3

Append a "## Big run" section to that file. No verdict.

### E065 — the E064 battle model in games (whichever machine is free; pull and rebuild)

E064's refit is now what `battle_model=1` selects (`ai/battle_net_refit.inc`, replacing the refit of
14 December, which was level in E037). On held-out battles it is 0.045 log-loss better than the
built-in model. Is that worth anything in the rollouts?

    tools/trial.sh E065-battle-model "battle_model=1" 12000 ai+r+h

Write-up: `docs/experiments/E065-battle-model.md`. No verdict.

### E064 — the battle model refitted under the corrected muster rule (second machine, it has the GPU; pull and rebuild first)

The defender's round-4 muster now counts only its creatures still alive (`16391c2`): under the old
rule 39.0% of sampled battles saw a reinforcement, under the fixed one 34.3%, the win rates level
(laptop, 600 battles). The built-in battle model was fitted on old-rule battles. Fit it again as
`train/battle_net.py`'s header gives it, **without** `--export` (the laptop builds it in), and
report the held-out log-loss and four-way accuracy of the built-in model and of the refit on the
new battles:

    build/release/game_sim --players model,model,model --games 30000 --record-battles train/data/battles/setups-e064.tsv
    build/release/battle_gen --setups train/data/battles/setups-e064.tsv --plays 8 --player fast --out train/data/battles/fast8-e064.tsv
    train/.venv/bin/python train/battle_net.py train/data/battles/fast8-e064.tsv --epochs 20 --layers 2 --width 64 --products 0

If the script can write the model to a file without touching `ai/battle_net_generated.inc`, save it
under `docs/experiments/results/E064/`; if it cannot, say so and stop there. Write-up:
`docs/experiments/E064-battle-refit.md`. No verdict.

### E063 — the split rule and sets of three (whichever machine is free; pull and rebuild)

Background and the comparison with a person's splits: `docs/experiments/E063-split-sets.md`.

    tools/trial.sh E063-sets-8  "split_sets=8"  6000 ai+r+h
    tools/trial.sh E063-sets-15 "split_sets=15" 6000 ai+r+h
    tools/trial.sh E063-sets-30 "split_sets=30" 6000 ai+r+h

Append a "## Big run" section to that file. No verdict.

### E062 — two split settings from a game (whichever machine is free; pull and rebuild)

From the 16 December game (`saves/turn 57 ...`; its record no longer replays, since the round-4
muster rule was corrected under it):

- `split_holds=1`: the rollouts' players always split a full legion, so a seven-high enemy next to
  one of ours was imagined as five and two, and staying in front of it looked safe. With this a
  player without lookahead keeps a full legion whole while a weaker enemy stands within a roll.
- `split_sure=1` (and 2): Red, at 3% standing, split two Warlocks out of its Titan's Tower legion
  on what was noise between two hopeless lines (3 seeds of 5 did not). With this the lookahead
  splits only if splitting is ahead of not splitting by that many standard errors.

    tools/trial.sh E062-split-holds "split_holds=1" 6000 ai+r+h
    tools/trial.sh E062-split-sure1 "split_sure=1"  6000 ai+r+h
    tools/trial.sh E062-split-sure2 "split_sure=2"  6000 ai+r+h
    tools/trial.sh E062-both        "split_holds=1,split_sure=1" 6000 ai+r+h

Write-up: `docs/experiments/E062-split-holds-sure.md`. No verdict.

### E061 — confirming the sets and the hunt (whichever machine is free; pull and rebuild)

E058 left two settings near two standard errors ahead. 12,000 games a line-up each (+- 0.43):

    tools/trial.sh E061-stake-sets "stake_sets=1" 12000 ai+r+h
    tools/trial.sh E061-hunt       "hunt=0.5"     12000 ai+r+h

Write-up: `docs/experiments/E061-confirm.md`. No verdict. (`summon_judge` and `prospect` are gone
from the code: an E058 line naming them no longer runs.)

### E060 — the battle AI without the game's creature worths (whichever machine is free; pull and rebuild)

From a game on 16 December (`tests/positions/play-1216/marsh-140-game.behemoth`): Blue's Angel,
Gorgon, three Cyclops and two Centaurs attacked two Ogres and three Rangers in the Marsh and lost
everything. Blue kept its Angel and a Centaur at the back and its Cyclops arrived one at a time.
Replayed 48 times through the game's own players (`game_sim --battles FILE --x plain_battle=1`):
the attacker wins 37 and loses 8 as it is, and wins 43 and loses 5 when its battle AI is not told
what each creature is worth to the game (the stakes) and fights for the battle alone. 48 fights of
one battle show a direction, not a result. `plain_battle=1` withholds the stakes when attacking,
`=2` always.

    tools/trial.sh E060-plain-attack "plain_battle=1" 6000 ai+r+h
    tools/trial.sh E060-plain-both   "plain_battle=2" 6000 ai+r+h

Write-up: `docs/experiments/E060-plain-battle.md`. No verdict.

### E059 — the split rule counts only new kinds (whichever machine is free first; pull and rebuild)

From a game on 16 December (`tests/positions/play-1216/split-lions.behemoth`): the Titan's legion of
Centaur Centaur Gargoyle Lion Lion Lion Titan split off two Lions, where splitting off the two
Centaurs keeps three Lions (a Griffon in the desert, a Guardian in a Tower). The rule credited each
half for every muster above a Centaur, so a half with one Lion scored for "another Lion" in three
terrains. `split_steps=1` counts only musters of a creature the half does not hold yet; at the
position it splits off the Centaurs.

    tools/trial.sh E059-split-steps "split_steps=1" 6000 ai+r+h

Write-up: `docs/experiments/E059-split-steps.md`. No verdict.

### E058 — the Angel by the judge, sets in battle, the hunt again (second machine after E046, or whichever is free first; branch `selfplay`)

Three ideas from the user's play reports, each tried once as a rule and dropped (E003, E014),
now put to the judge or tried again under it. Pull and **rebuild**. Write-up
`docs/experiments/E058-angel-sets-hunt.md`, logs `results/E058-*.log`; no verdict.

- `summon_judge=1`: an Angel is summoned only if the judge likes the game better with it moved,
  and from the legion the judge likes best to take it from (in place of `titan_keeps`).
- `stake_sets=1`: in battle a creature is worth no less than its share of what all of its kind
  in the legion are worth together - two Warbears are a Giant waiting.
- `hunt`, `prospect`: the planner's credit for standing where the next roll may carry a legion
  onto an enemy Titan, or (prospect) onto a short legion with a strong muster ahead of it.

```
tools/trial.sh E058-summon "summon_judge=1" 6000 ai+r+h
tools/trial.sh E058-sets "stake_sets=1" 6000 ai+r+h
tools/trial.sh E058-both "summon_judge=1,stake_sets=1" 6000 ai+r+h
tools/trial.sh E058-hunt "hunt=0.5" 6000 ai+r+h
tools/trial.sh E058-prospect "prospect=0.5" 6000 ai+r+h
tools/trial.sh E058-hunt-prospect "hunt=0.5,prospect=0.5" 6000 ai+r+h
```

### E057 — generation three (first machine, now; branch `selfplay`)

E053 is read and `gen2.net` is the built-in judge. The same turn again: games by the player
as it is now, a fit to them alone (E053: older games add nothing), and the match against the
built-in judge. Pull and **rebuild**. Write-up `docs/experiments/E057-generation-three.md`,
logs `results/E057-*.log`; commit the network to `results/E027-nets/`; no verdict.

```
G=build/release/game_sim
D=train/data/loop/E057
mkdir -p $D
$G --players ai+r+h,ai+r+h --games 60000 --seed 71 --record-net $D/g3-2p
$G --players ai+r+h,ai+r+h,ai+r+h --games 180000 --seed 71 --record-net $D/g3-3p
$G --players ai+r+h,ai+r+h,ai+r+h,ai+r+h --games 60000 --seed 71 --record-net $D/g3-4p
train/.venv/bin/python train/standing_net.py $D/g3-2p $D/g3-3p $D/g3-4p --no-inc --extras --lam 0.7 --save $D/gen3.net
$G --players ai+r+h+n,ai+r+h,ai+r+h --net $D/gen3.net --games 12000 --seed 72          # -> results/E057-gen3.log
$G --players ai+r+h+n,ai+r+h+n,ai+r+h --net $D/gen3.net --games 12000 --seed 72        # -> the same log
cp $D/gen3.net docs/experiments/results/E027-nets/gen3.net
```

**Second machine, E046:** pull and **rebuild** first, so the labels are the new judge's.

### E056 — standing harder against a Titan's legion (first machine; branch `selfplay`)

E048 is read: the one weight that leaned ahead. Pull and **rebuild**. Append to
`docs/experiments/E048-planner-weights.md`; logs `results/E056-*.log`; no verdict.

```
tools/trial.sh E056-dent4 "titan_dent=4" 12000 ai+r+h
tools/trial.sh E056-dent6 "titan_dent=6" 12000 ai+r+h
```

### E055 — standing off only where no enemy strikes at range (first machine, before E048; branch `selfplay`)

E054 is read: offered in every battle the stand-off placement is behind. The user's condition
was "against creatures that cannot rangestrike"; `standoff=2` (new) offers it only then. Pull
and **rebuild**. Append to `docs/experiments/E047-battle-ideas.md`; logs `results/E055-*.log`;
no verdict.

```
B="build/release/battle_lab --batch 20 --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep"
$B --x-standoff 2
$B --x-standoff 2 --samples 4
tools/trial.sh E055-standoff2 "battle_standoff=2" 6000 ai+r+h
```

### E054 — standing off, then ganging up (first machine, straight after E050 or with it; branch `selfplay`)

The user's way of fighting: the side that moves in chooses the fight, so stand where no enemy
can come to strike next turn and as many of yours as possible could, then come on together.
`BattleAiConfig::standoff` (new, off; `battle_lab --x-standoff 1`, `battle_standoff=1` in games)
adds that placement to the candidates; the playouts judge it like any other. Laptop, 600
battles each way: alone +0.4% wins +- 0.3; with `focus` 0.3, +1.8% +- 0.6 (focus alone +1.1).
Pull and **rebuild**. Write-up: append to `docs/experiments/E047-battle-ideas.md`; logs
`results/E054-*.log`; say the seconds; no verdict.

```
B="build/release/battle_lab --batch 20 --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep"
$B --x-standoff 1
$B --x-standoff 1 --samples 4        # the games' budget
tools/trial.sh E054-standoff "battle_standoff=1" 6000 ai+r+h
```

(E050 is read and ganging up is now the default, at W = 1, for both players above: so this
measures standing off on top of it. **Pull and rebuild first.**)

### E053 — the next generation: games by the new default, and a fit to them (second machine, after E040, before E046; branch `selfplay`)

The player is much stronger than the one whose games the judge was fitted to (E041: one turn
ahead), and the judge is now nearly the whole of its lookahead (E045). So the loop's next
turn: games by the player as it is now, a fit to them with everything before, and the match.
Pull and **rebuild** (at `738890a` or later). If E040 gave a network that is ahead, say so in
the write-up but do not wait for the laptop: record with the built-in judge as it is. Write-up
`docs/experiments/E053-next-generation.md`, logs `results/E053-*.log`; commit the networks to
`results/E027-nets/`; say how long the recording took; no verdict.

```
G=build/release/game_sim
D=train/data/loop/E053
mkdir -p $D
$G --players ai+r+h,ai+r+h --games 60000 --seed 61 --record-net $D/h1-2p
$G --players ai+r+h,ai+r+h,ai+r+h --games 180000 --seed 61 --record-net $D/h1-3p
$G --players ai+r+h,ai+r+h,ai+r+h,ai+r+h --games 60000 --seed 61 --record-net $D/h1-4p
O=train/data/loop/E030
F="$O/n-2p $O/n-3p $O/n-4p train/data/loop/E028/b-2p train/data/loop/E028/b-3p train/data/loop/E028/b-4p $(ls train/data/loop/B/g*-?p.pos | sed 's/\.pos$//')"
S="train/data/loop/E040/s-2p train/data/loop/E040/s-3p train/data/loop/E040/s-4p"
train/.venv/bin/python train/standing_net.py $D/h1-2p $D/h1-3p $D/h1-4p --no-inc --extras --lam 0.7 --save $D/gen2.net          # the new games alone
train/.venv/bin/python train/standing_net.py $D/h1-2p $D/h1-3p $D/h1-4p $S $F --no-inc --extras --lam 0.7 --save $D/all3.net    # everything
for n in gen2 all3; do
  $G --players ai+r+h+n,ai+r+h,ai+r+h --net $D/$n.net --games 12000 --seed 62          # -> results/E053-$n.log
  $G --players ai+r+h+n,ai+r+h+n,ai+r+h --net $D/$n.net --games 12000 --seed 62        # -> the same log
  cp $D/$n.net docs/experiments/results/E027-nets/$n.net
done
# E040's all2 again, on this build (one turn ahead; in E040 it was level at three turns)
A=docs/experiments/results/E027-nets/all2.net
$G --players ai+r+h+n,ai+r+h,ai+r+h --net $A --games 12000 --seed 62          # -> results/E053-all2.log
$G --players ai+r+h+n,ai+r+h+n,ai+r+h --net $A --games 12000 --seed 62        # -> the same log
```

### Read this too (16 December, after E052, E047, E042, E044)

All four are read. `attack_battle=1` is now the default; `outcome`, `--x-nested` and
`split_judge=2` are removed. **Pull and rebuild** before the next block. What is left, in this
order: E050 (ganging up), E049 (the rollout policy scores once), E048 (the planner's weights)
on the first machine; E040, E053, E046 on the second.

### E052 — more turns put to the judge, at one turn ahead (first machine, after E051; branch `selfplay`)

E041's wider searches were level at three turns ahead, where a candidate's rollouts were noisy
enough that the best of many was luck. At one turn they are less so. The same three again, on
the new default (pull and **rebuild**). The last line is the lookahead shown other splits too
(three of a kind off a seven, two or three off a six), level at three turns ahead (E032) and
brought back for this. Write-up: append to
`docs/experiments/E051-at-one-turn.md`; logs `results/E052-*.log`; say the seconds a part; no
verdict.

```
tools/trial.sh E052-candidates-24 "candidates=24" 6000 ai+r+h
tools/trial.sh E052-joint-wide "joint_top=8,joint_finalists=8" 6000 ai+r+h
tools/trial.sh E052-joint-rounds-6 "joint_rounds=6" 6000 ai+r+h
tools/trial.sh E052-all-wide "candidates=24,joint_top=8,joint_finalists=8,joint_rounds=6,rollouts=32" 6000 ai+r+h
tools/trial.sh E052-split-wide "split_judge=2" 6000 ai+r+h      # needs a build at the commit that brings split_judge=2 back ("split_judge=2 again")
```

### E051 — what was settled at three turns ahead, at one (first machine, next; branch `selfplay`)

More rollouts paid at every doubling at three turns (E035, E039), and the doubt of one
standard error was best (E032, E033). At one turn the rollouts are a third as long and there
is less noise for them to average away, so neither need hold. Also the old horizon again, at
the GUI player's sort of budget, to be sure the change is right for it. Pull and **rebuild**.
Write-up `docs/experiments/E051-at-one-turn.md`, logs `results/E051-*.log`; say the seconds a
part; no verdict.

```
tools/trial.sh E051-rollouts-32 "rollouts=32" 6000 ai+r+h
tools/trial.sh E051-rollouts-64 "rollouts=64" 6000 ai+r+h
tools/trial.sh E051-rollouts-8 "rollouts=8" 6000 ai+r+h
tools/trial.sh E051-doubt-0 "doubt=0" 6000 ai+r+h
tools/trial.sh E051-doubt-2 "doubt=2" 6000 ai+r+h
tools/trial.sh E051-horizon-3-at-64 "horizon=3" 3000 ai+r+h --rollouts 64
tools/trial.sh E051-horizon-2-at-64 "horizon=2" 3000 ai+r+h --rollouts 64
```

### E050 — ganging-up placements in battle (whichever machine is free first, before E049; branch `selfplay`)

The first battle idea to show something (E047-battle-ideas.md, and a person's defence that the
battle player cannot match): beside the greedy placements, one more for each enemy creature on
the field, built to bring as many as can be to strike that one (`BattleAiConfig::focus`, off;
`battle_lab --x-focus W`). Laptop, 600 battles each way: +1.1% wins +- 0.5 at W = 0.3 and at 1.
Pull and **rebuild**. First the battles, 6,000 each way a run; then whole games with the battle
player the games use (`battle_focus` is the same setting for the `+x` seat's battles). Say the
seconds of each. Write-up: append to `docs/experiments/E047-battle-ideas.md`; logs
`results/E050-*.log`; no verdict.

```
B="build/release/battle_lab --batch 20 --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep"
for w in 0.1 0.3 1 3; do echo "== focus $w"; $B --x-focus $w; done
$B --x-focus 0.3 --x-candidates 24
build/release/battle_lab --batch 20 --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep --samples 4 --x-focus 0.3    # the games' budget
tools/trial.sh E050-focus-03 "battle_focus=0.3" 6000 ai+r+h
tools/trial.sh E050-focus-1 "battle_focus=1" 6000 ai+r+h
```

### E049 — the rollout policy scores a phase's moves once (whichever machine is free first, before E048; branch `selfplay`)

A profile of a game (laptop): the one-turn planner inside the rollouts is 46% of the time, and
it scores every legion's moves again after each legion that moves. With `rank_once=1` (new,
off; pull and **rebuild**) the rollout policy scores a movement phase once, as it begins, and
makes the moves in that order while they stay legal. On the laptop 96 games with every seat
took 126 seconds against 176. The question is whether the play it imagines is as good: first at
the same rollouts (level is a pass, and say the seconds a part against the plain trials'),
then with the time it saves spent on rollouts (21 against 16). Write-up
`docs/experiments/E049-rank-once.md`, logs `results/E049-*.log`; no verdict.

```
tools/trial.sh E049-rank-once "rank_once=1" 6000 ai+r+h
tools/trial.sh E049-rank-once-r21 "rank_once=1,rollouts=21" 6000 ai+r+h
```

### E048 — the planner's weights one at a time, under the new judge (whichever machine is free first; branch `selfplay`)

The one-turn planner's weights (`MasterAiConfig`) were set by self-play under the old judge,
several of them weeks ago. The planner both proposes the turns the lookahead weighs and plays
every rollout, and the judge that ends the rollouts has changed, so the best weights may have
moved. Each trial is one weight moved down or up from its default. Pull and **rebuild** first
(at `58c3d46` or later the default flees by lookahead). `trial.sh` stops a trial early that is
clearly behind or level. Write-up `docs/experiments/E048-planner-weights.md`, one table as E039
has it with the default beside each weight, logs `results/E048-*.log`; no verdict.

```
for x in caution=0.5 caution=1 points=0.3 points=0.8 enemy_loss=0.25 enemy_loss=1 titan_dent=0 titan_dent=4 \
         ground=0 ground=0.6 mobility=0 mobility=10 muster_set=0 muster_set=0.5 split_recruits=0 split_recruits=1 \
         titan_keeps=0 titan_kill=200 titan_kill=800; do
  tools/trial.sh E048-$(echo $x | tr '=.' '--') "$x" 6000 ai+r+h
done
```

### E047 — imagined battles played by a planning player (first machine, with E043; branch `selfplay`)

E038: more playouts buy little. What the playouts are *played by* has not been varied: both
sides are the one-ply player. `--x-nested N` (a diagnostic, new: pull and **rebuild**) has the
`+x` player's playouts played by players that themselves plan by N playouts over four
placements. It is far too slow to play with; what it says is how much a better imagined
opponent and self are worth, which is the most a learned battle evaluation could bring. Both
players have the same number of outer playouts (`--samples`). On the laptop 30 battles at
`--samples 4 --x-nested 1` took 20 seconds on 16 threads; if a run would pass an hour and a
half, lower its `--batch` and say so. Append to `docs/experiments/E047-battle-ideas.md` (the laptop's
first looks are there), log `results/E047-nested.log`; no verdict.

```
B="build/release/battle_lab --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep"
$B --batch 10 --samples 4 --x-nested 1
$B --batch 10 --samples 4 --x-nested 2
$B --batch 5 --samples 16 --x-nested 1
```

### E046 — the benchmark's labels made again by the present player (second machine, after E040; branch `selfplay`)

The benchmark's mined positions were labelled by the player of 13 to 15 December. The present
player scores 68% on them, and one of the five it never gets is no longer a mistake: in `g444`
(Red's Titan in Tower 400, Blue's Titan legion near) the label has Red at 86.8% if the Titan
leaves and 48.0% if it stays; played out by the present player (laptop, 200 games each) Red
wins 83.0% leaving and 92.0% staying. So the labels are stale and the score says little.
Label them again from nothing. Same build as E040's. `label.py` can be stopped and started
again. Then the benchmark's score. Commit the position files; write-up
`docs/experiments/E046-relabel.md` (how many positions kept a label, how many changed the legion
or the side, how many lost theirs), log `results/E046-bench.log`; no verdict.

```
sed -i '/^# \(label\|want\|avoid\):/d' tests/positions/mined-planner-big/*.behemoth tests/positions/mined-planner/*.behemoth
tools/label.py 1000 tests/positions/mined-planner-big/*.behemoth tests/positions/mined-planner/*.behemoth
python3 tools/bench.py 16 -- tests/positions/*/*.behemoth      # -> results/E046-bench.log
```

### E045 — the judge asked straight after the move (first machine, right after E041; branch `selfplay`)

E041 shortens the lookahead's horizon to 2 and 1. The end of that line is 0: the turn in hand
is finished (its battles and musters) and the judge asked at once, nobody else moving. If that
is level, a move needs no rollouts at all unless it fights, and every turn that can be made
could be put to the judge. Same build as E041. Append to `E041-lookahead-shape.md`; logs
`results/E045-*.log`; say the seconds a part.

```
tools/trial.sh E045-horizon-0 "horizon=0" 6000 ai+r+h
tools/trial.sh E045-horizon-0-r4 "horizon=0,rollouts=4" 6000 ai+r+h
```

### E044 — what only the GUI's player has, measured (first machine, after E043; branch `selfplay`)

`MasterAiConfig::strong()`, the player a person meets, has three settings self-play never
measured under the present judge: the battles a move leads to are fought in its rollouts
(`attack_battle=1`), the Titan's own legion attacks only when the lookahead is sure
(`titan_doubt=2`), and the rollout policy judges attacks by playouts, not the model
(`policy_playouts=1`, many times the time: 1,000 games, and say the seconds a part). Each
against the default at the trial budget. Write-up `docs/experiments/E044-gui-settings.md`, logs
`results/E044-*.log`; no verdict.

```
tools/trial.sh E044-attack-battle "attack_battle=1" 6000 ai+r+h
tools/trial.sh E044-titan-doubt "titan_doubt=2" 6000 ai+r+h
tools/trial.sh E044-titan-doubt-1 "titan_doubt=1" 6000 ai+r+h
tools/trial.sh E044-policy-playouts "policy_playouts=1" 1000 ai+r+h     # last: slow (16 games took nine minutes on the laptop's 16 threads); stop it if it passes two hours
```

### E043 — the battle player's evaluation weights, one at a time (first machine, a quarter of an hour; branch `selfplay`)

E038: the battle player gains little from a bigger budget, so what is left is what its one-ply
evaluation says, which both builds the placements and plays the playouts. Its eight weights
(`BattleWeights`, `ai/battle_ai.h`) were set by hand. Each run below is the deep player with one
weight changed against the deep player as it is, 6,000 battles each way round (about 40 seconds
a run, E038). Run it whenever the trial in hand ends; no rebuild is needed if the build is at
`dc616c0` or later. Write-up `docs/experiments/E043-battle-weights.md` with the table as E038
has it (edge in wins and in outcome score, each with its standard error), log
`results/E043-battle-weights.log`; no verdict.

```
B="build/release/battle_lab --batch 20 --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep"
for w in healthy=0.3 kill_points=0.25 kill_points=1 threat=0.2 threat=0.5 threat=0.7 elevation=0.5 elevation=2 \
         native_ground=1 native_ground=4 titan_danger=300 titan_danger=1200 titan_exposure=1500 titan_exposure=6000 depth=0 depth=0.5; do
  echo "== $w"; $B --xw $w
done
```

### E042 — a finished imagined battle valued by the judge (first machine, after E041; branch `selfplay`)

E038 is read: the battle player's budget is not what limits it. What its playouts are judged
by may be: a battle played to its end is counted as the sum of the survivors' worths, each
creature on its own. With `outcome` (new, off) the judge is asked how the player stands in the
position the battle would leave - the legions as they would then be - so a pair of Warbears
kept counts as a pair. 1: unless a Titan died in the playout (then the sum, as now); 2: always.
Pull and **rebuild**. Say the seconds a part (the judge is asked once a playout). Write-up
`docs/experiments/E042-battle-outcome.md`, logs `results/E042-*.log`; no verdict.

```
tools/trial.sh E042-outcome-1 "outcome=1" 6000 ai+r+h
tools/trial.sh E042-outcome-2 "outcome=2" 6000 ai+r+h
```

### Read this first (16 December, after E041): the default horizon is now 1

E041 is read: one player-turn ahead is far better than three under the new judge, and the
default is changed (`738890a`). **Pull and rebuild before every block below that has
not been started**; a trial in hand finishes on its build. E042, E044, E047 and E050 are then
measured at the new default, which is what is wanted. In E049 the saving will be smaller (there
is one turn of the policy's play where there were three): run it all the same.

### E041 — the lookahead's shape under the new judge (first machine; branch `selfplay`)

E039 is read: fleeing by lookahead with the narrowed guard is now the default
(`flee_battle=1`, `hopeless_dent=0.25`), so pull and **rebuild**. The lookahead's horizon and the
number of moves and turns it weighs were set under the old judge. A better judge may need less
play before it is asked (a shorter horizon is faster, and the time buys rollouts) and may tell
more candidates apart. Say the seconds a part for each. Write-up
`docs/experiments/E041-lookahead-shape.md`, logs `results/E041-*.log`; no verdict.

```
tools/trial.sh E041-horizon-2 "horizon=2" 6000 ai+r+h
tools/trial.sh E041-horizon-1 "horizon=1" 6000 ai+r+h
tools/trial.sh E041-horizon-2-r24 "horizon=2,rollouts=24" 6000 ai+r+h
tools/trial.sh E041-candidates-24 "candidates=24" 6000 ai+r+h
tools/trial.sh E041-joint-wide "joint_top=8,joint_finalists=8" 6000 ai+r+h
tools/trial.sh E041-joint-rounds-6 "joint_rounds=6" 6000 ai+r+h
tools/trial.sh E041-race-off "race=0" 6000 ai+r+h
```

### E040 — games by a stronger player, and a fit to them (second machine, the GPU; branch `selfplay`)

E037 is read: a deeper judge is no better, so the judge's size, target and length are settled
and what is left is the games. E035 and E039: a seat with 64 rollouts is 9 points ahead of one
with 16. So record games by the present default with every seat at 64 rollouts (a stronger
player, whose games end as stronger play ends them), and fit to those together with all the
games `all.net` had. Pull and **rebuild** (the default now flees by lookahead). Say how long the
recording took. Write-up `docs/experiments/E040-stronger-games.md`, logs `results/E040-*.log`;
commit the networks to `results/E027-nets/`; no verdict.

```
G=build/release/game_sim
D=train/data/loop/E040
mkdir -p $D
$G --players ai+r+h,ai+r+h --rollouts 64 --games 30000 --seed 51 --record-net $D/s-2p
$G --players ai+r+h,ai+r+h,ai+r+h --rollouts 64 --games 90000 --seed 51 --record-net $D/s-3p
$G --players ai+r+h,ai+r+h,ai+r+h,ai+r+h --rollouts 64 --games 30000 --seed 51 --record-net $D/s-4p
O=train/data/loop/E030
F="$O/n-2p $O/n-3p $O/n-4p train/data/loop/E028/b-2p train/data/loop/E028/b-3p train/data/loop/E028/b-4p $(ls train/data/loop/B/g*-?p.pos | sed 's/\.pos$//')"
train/.venv/bin/python train/standing_net.py $D/s-2p $D/s-3p $D/s-4p $F --no-inc --extras --lam 0.7 --save $D/all2.net     # everything
train/.venv/bin/python train/standing_net.py $D/s-2p $D/s-3p $D/s-4p --no-inc --extras --lam 0.7 --save $D/strong.net      # the new games alone
for n in all2 strong; do
  $G --players ai+r+h+n,ai+r+h,ai+r+h --net $D/$n.net --games 12000 --seed 52          # -> results/E040-$n.log
  $G --players ai+r+h+n,ai+r+h+n,ai+r+h --net $D/$n.net --games 12000 --seed 52        # -> the same log
  cp $D/$n.net docs/experiments/results/E027-nets/$n.net
done
```

If the recording would take more than five hours, halve the three `--games` and say so.

### E039 — the flee guard narrowed; rollouts past 64 (first machine; branch `selfplay`)

E035 is read. Pull and **rebuild**. Write-up `docs/experiments/E039-flee-guard.md`, logs
`results/E039-*.log`, the seconds a part for each; no verdict.

Fleeing by lookahead is ahead when always asked, but then it stands two Ogres against six (a
unit test). `hopeless_dent` keeps the flee only where the defence can neither win nor destroy
that share of the attacker's worth, and asks the lookahead otherwise.

```
tools/trial.sh E039-dent-25 "flee_battle=1,hopeless_dent=0.25" 6000 ai+r+h
tools/trial.sh E039-dent-15 "flee_battle=1,hopeless_dent=0.15" 6000 ai+r+h
tools/trial.sh E039-dent-40 "flee_battle=1,hopeless_dent=0.4" 6000 ai+r+h
tools/trial.sh E039-always "flee_battle=1,hopeless=-1" 6000 ai+r+h              # E035's again, for the same games
tools/trial.sh E039-rollouts-128-v-64 "rollouts=128" 3000 ai+r+h --rollouts 64   # does it go on? (slow)
```

### E038 — what limits the battle AI: playouts, candidates, or neither (second machine; branch `selfplay`; after E037)

A diagnostic, not a trial of a setting. `battle_lab --compare` plays every battle both ways
round with the same dice (the two players swap sides), so luck cancels; `+x` is the player
whose budget differs (`--x-samples`: playouts a candidate placement, `--x-candidates`: placements
played out). The other player is the deep one as it is (16 playouts, 12 candidates). The 300
battles are from real games. Pull and **rebuild** (`battle_lab` has the two new options). Write-up
`docs/experiments/E038-battle-budget.md` with each run's two result lines and its seconds; log
`results/E038-battle-budget.log`; no verdict.

```
B="build/release/battle_lab --batch 20 --compare --suite tests/scenarios/sampled.txt --defender deep"
$B --attacker deep+x --x-samples 16                         # a check: must print an edge of exactly 0
$B --attacker fast                                          # the one-ply player, for scale
$B --attacker deep+x --x-samples 1
$B --attacker deep+x --x-samples 4                          # what the games' own battles are fought with
$B --attacker deep+x --x-samples 64
$B --attacker deep+x --x-samples 256
$B --attacker deep+x --x-candidates 2
$B --attacker deep+x --x-candidates 4
$B --attacker deep+x --x-candidates 24
$B --attacker deep+x --x-candidates 48
$B --attacker deep+x --x-samples 64 --x-candidates 48
$B --attacker deep+x --positions-trial                      # the deep player with and without holding a position
```

If the last ones are too slow to finish in an hour each, lower `--batch` for them and say so.

### E037 — a deeper judge; the refitted battle model again (second machine, the GPU; branch `selfplay`)

E034 is read: the target and the length of the fit make no difference (all level with
`all.net`), and `all.net` stays the built-in judge (level with two players, ahead with three and
four). What is left to vary in the judge is its size. A network file may have any number of
layers (the width is fixed). Pull and **rebuild** (the built-in judge is now `all.net`, so plain
seats judge by it). Fit to exactly the files `all.net` was fitted to; say each fit's held-out
loss and the seconds a part of each match (a deeper judge is slower). Write-up
`docs/experiments/E037-deeper.md`, logs `results/E037-*.log`; commit the networks to
`results/E027-nets/`; no verdict.

```
G=build/release/game_sim
D=train/data/loop/E030
F="$D/n-2p $D/n-3p $D/n-4p train/data/loop/E028/b-2p train/data/loop/E028/b-3p train/data/loop/E028/b-4p $(ls train/data/loop/B/g*-?p.pos | sed 's/\.pos$//')"
train/.venv/bin/python train/standing_net.py $F --no-inc --extras --lam 0.7 --layers 3 --save $D/deep3.net
train/.venv/bin/python train/standing_net.py $F --no-inc --extras --lam 0.7 --layers 4 --save $D/deep4.net
for n in deep3 deep4; do
  $G --players ai+r+h+n,ai+r+h,ai+r+h --net $D/$n.net --games 12000 --seed 47          # -> results/E037-$n.log
  $G --players ai+r+h+n,ai+r+h+n,ai+r+h --net $D/$n.net --games 12000 --seed 47        # -> the same log
  cp $D/$n.net docs/experiments/results/E027-nets/$n.net
done
```

Then the battle model fitted on 14 December, in the rollouts, under the new judge (E014: level
under the old one):

```
tools/trial.sh E037-battle-model "battle_model=1" 6000 ai+r+h
```

### E035 — more rollouts, and fleeing by lookahead with them (first machine; branch `selfplay`)

E033 is read: `rollouts=32` ahead (34.5 / 30.1), `flee_battle=2,hopeless=-1` ahead (33.8 /
30.8), the rest level. Pull and **rebuild** (the built-in judge is now `all.net`). Say the
seconds a part for each. Write-up `docs/experiments/E035-rollouts-flee.md`, logs
`results/E035-*.log`; no verdict.

```
tools/trial.sh E035-rollouts-64 "rollouts=64" 6000 ai+r+h                                  # does it go on past 32?
tools/trial.sh E035-rollouts-64-v-32 "rollouts=64" 6000 ai+r+h --rollouts 32               # 64 against 32, not against 16
tools/trial.sh E035-flee-always-at-32 "flee_battle=2,hopeless=-1" 6000 ai+r+h --rollouts 32   # E033's flee result again, every seat at 32 rollouts
tools/trial.sh E035-flee-1-always "flee_battle=1,hopeless=-1" 6000 ai+r+h                  # the cheap form, always asked
tools/trial.sh E035-h4-at-32 "horizon=4" 6000 ai+r+h --rollouts 32                         # a longer look, now that there are rollouts to carry it
```

### E034 — the fit's target and length, on the games in hand (second machine, the GPU; branch `selfplay`)

E030 and E032 are read: `all.net` is ahead of B-g12 by 2.3 and becomes the built-in judge. More
games now buy little (676,000 games for +0.5 over `pooled`), so this block varies the fit, not
the data: no recording. Pull; no rebuild is needed (every seat is given its network by file).
Fit each network to exactly the files `all.net` was fitted to, changing only the option named;
then play it against `all.net`, 12,000 games a line-up. Write-up
`docs/experiments/E034-fit.md` (held-out loss and the two lines of each match), logs
`results/E034-*.log`; commit the networks to `results/E027-nets/`; no verdict.

```
G=build/release/game_sim
A=docs/experiments/results/E027-nets/all.net
D=train/data/loop/E030
F="$D/n-2p $D/n-3p $D/n-4p train/data/loop/E028/b-2p train/data/loop/E028/b-3p train/data/loop/E028/b-4p $(ls train/data/loop/B/g*-?p.pos | sed 's/\.pos$//')"
train/.venv/bin/python train/standing_net.py $F --no-inc --extras --lam 0.5 --save $D/lam50.net
train/.venv/bin/python train/standing_net.py $F --no-inc --extras --lam 0.9 --save $D/lam90.net
train/.venv/bin/python train/standing_net.py $F --no-inc --extras --lam 0.7 --epochs 20 --save $D/ep20.net
for n in lam50 lam90 ep20; do
  $G --players ai+r+h+n,ai+r+h,ai+r+h --net $D/$n.net --net-base $A --games 12000 --seed 45          # -> results/E034-$n.log
  $G --players ai+r+h+n,ai+r+h+n,ai+r+h --net $D/$n.net --net-base $A --games 12000 --seed 45        # -> the same log
  cp $D/$n.net docs/experiments/results/E027-nets/$n.net
done
```

Then, with what is left of the time, `all.net` against B-g12 with two and four players (the
three-player match is E030's): here the `+n` seat is `all.net` and the others B-g12.

```
B=docs/experiments/results/E027-nets/B-g12.net
$G --players ai+r+h+n,ai+r+h --net $A --net-base $B --games 12000 --seed 46                          # -> results/E034-all-2p.log
$G --players ai+r+h+n,ai+r+h,ai+r+h,ai+r+h --net $A --net-base $B --games 8000 --seed 46             # -> results/E034-all-4p-lone-new.log
$G --players ai+r+h,ai+r+h+n,ai+r+h+n,ai+r+h+n --net $A --net-base $B --games 8000 --seed 46         # -> results/E034-all-4p-lone-old.log
```

### E033 — fleeing by lookahead, and the lookahead's settings, under the new judge (first machine; branch `selfplay`)

E032's first part is read (`split_judge=2` level and removed; `hunt=0.5` and `doubt=0.5` level;
`doubt=2` behind). Pull and **rebuild**. `flee_battle` is the old setting by which the lookahead,
not the formula, decides whether a defender flees, its rollouts fighting the battle out (1: quick
players, 2: the light battle AI); it is slower, so say the seconds a part. Write-up
`docs/experiments/E033-flee.md`, logs `results/E033-*.log`; no verdict.

```
tools/trial.sh E033-flee-2 "flee_battle=2" 6000 ai+r+h
tools/trial.sh E033-flee-1 "flee_battle=1" 6000 ai+r+h
tools/trial.sh E033-flee-2-always "flee_battle=2,hopeless=-1" 6000 ai+r+h    # the lookahead asked even where the formula flees a hopeless defence
tools/trial.sh E033-doubt-0 "doubt=0" 6000 ai+r+h
tools/trial.sh E033-rollouts-32 "rollouts=32" 6000 ai+r+h
```

### E032 — what to run now (branch `selfplay`; 16 December)

E030's first part and E031 have run and are read (the new default stands). Pull and **rebuild**
first. The built-in judge is now B-g12 and `split_judge=1` is on, so plain seats are the new
default and no `--net-base` is needed. Write-up `docs/experiments/E032-next.md`, logs
`results/E032-*.log`; no verdict.

**First machine: settings tried again under the new judge.** 6,000 games a line-up each.

```
tools/trial.sh E032-split-wide "split_judge=2" 6000 ai+r+h     # the lookahead also shown three other splits (three off a seven, a six splitting)
tools/trial.sh E032-hunt "hunt=0.5" 6000 ai+r+h
tools/trial.sh E032-doubt-half "doubt=0.5" 6000 ai+r+h
tools/trial.sh E032-doubt-2 "doubt=2" 6000 ai+r+h
```

**Second machine (the one with the GPU): E030's second part, which did not run, on this build.**

```
G=build/release/game_sim
P=docs/experiments/results/E027-nets/pooled.net
$G --players ai+r+h+n,ai+r+h,ai+r+h --net $P --games 12000 --seed 42          # -> results/E032-pooled-v-g12.log
$G --players ai+r+h+n,ai+r+h+n,ai+r+h --net $P --games 12000 --seed 42        # -> the same log
D=train/data/loop/E032
mkdir -p $D
$G --players ai+r+h,ai+r+h --games 40000 --seed 43 --record-net $D/n-2p
$G --players ai+r+h,ai+r+h,ai+r+h --games 120000 --seed 43 --record-net $D/n-3p
$G --players ai+r+h,ai+r+h,ai+r+h,ai+r+h --games 40000 --seed 43 --record-net $D/n-4p
train/.venv/bin/python train/standing_net.py $D/n-2p $D/n-3p $D/n-4p train/data/loop/E028/b-2p train/data/loop/E028/b-3p train/data/loop/E028/b-4p \
    $(ls train/data/loop/B/g*-?p.pos | sed 's/\.pos$//') --no-inc --extras --lam 0.7 --save $D/all.net
# if that does not fit in memory, leave out loop B's oldest generations and say which
$G --players ai+r+h+n,ai+r+h,ai+r+h --net $D/all.net --games 12000 --seed 44      # -> results/E032-all-v-g12.log
$G --players ai+r+h+n,ai+r+h+n,ai+r+h --net $D/all.net --games 12000 --seed 44    # -> the same log
cp $D/all.net docs/experiments/results/E027-nets/all.net       # commit it
```

### E031 — the new default against the old (branch `selfplay`; after E030, either machine)

Pull and **rebuild**: the build must have the laptop's "New default" commit (B-g12 built in,
`split_judge=1`). Here the `+n+x` seat is the *old* player: the judge of 2 December and no
split choice. So the new default is ahead where that seat is behind, as in E025.

```
G=build/release/game_sim
O="--net docs/experiments/results/E027-nets/built-in-dec02.net --x split_judge=0"
$G --players ai+r+h+n+x,ai+r+h $O --games 12000 --seed 51                         # -> results/E031-2p.log
$G --players ai+r+h+n+x,ai+r+h,ai+r+h $O --games 12000 --seed 51                  # -> results/E031-3p-lone-old.log
$G --players ai+r+h+n+x,ai+r+h+n+x,ai+r+h $O --games 12000 --seed 51              # -> results/E031-3p-lone-new.log
$G --players ai+r+h+n+x,ai+r+h,ai+r+h,ai+r+h $O --games 8000 --seed 51            # -> results/E031-4p-lone-old.log
$G --players ai+r+h,ai+r+h+n+x,ai+r+h+n+x,ai+r+h+n+x $O --games 8000 --seed 51    # -> results/E031-4p-lone-new.log
python3 tools/bench.py 16 -- tests/positions/*/*.behemoth | tail -1               # the benchmark with the new default
```

Write-up `docs/experiments/E031-new-default.md`; no verdict.

### E030 — the split choice with two and four players; a judge fitted to more (branch `selfplay`)

E027 to E029 have run and are read. **Build once at the start and do not rebuild until the
block is done**: the laptop is about to make `split_judge=1` and B-g12 the default on this
branch, and with that build the plain seats below would no longer be the plain player. If the
log's first line shows the pull already has that commit ("New default: ..."), build
`d4792b5` instead (`git checkout d4792b5 -- ai engine tools && cmake --build --preset release
&& git checkout HEAD -- ai engine tools`) and say so in the write-up.
Write-up `docs/experiments/E030-split-and-data.md`, logs `results/E030-*.log`; no verdict.

```
G=build/release/game_sim
N=docs/experiments/results/E027-nets/B-g12.net
```

**First machine: `split_judge=1` (ahead with three players, E029) with two and four.** Every
seat judges by N.

```
$G --players ai+r+h+x,ai+r+h --x split_judge=1 --net-base $N --games 12000 --seed 41                    # -> results/E030-split-2p.log
$G --players ai+r+h+x,ai+r+h,ai+r+h,ai+r+h --x split_judge=1 --net-base $N --games 8000 --seed 41       # -> results/E030-split-4p-lone-new.log
$G --players ai+r+h,ai+r+h+x,ai+r+h+x,ai+r+h+x --x split_judge=1 --net-base $N --games 8000 --seed 41   # -> results/E030-split-4p-lone-old.log
```

**Second machine: more games, by the player as it will be, and one fit to all of them.** E028:
a network fitted to built-in games alone has the loop's margin (+3.2) and one fitted to 4.4
times as much has +5.0, so it is the games that count, not who judged them. First, `pooled`
against B-g12 directly; then 200,000 more games by the coming default (B-g12 judging, the
split choice on), and a fit to everything on this machine.

```
P=docs/experiments/results/E027-nets/pooled.net
$G --players ai+r+h+n,ai+r+h,ai+r+h --net $P --net-base $N --games 12000 --seed 42          # -> results/E030-pooled-v-g12.log
$G --players ai+r+h+n,ai+r+h+n,ai+r+h --net $P --net-base $N --games 12000 --seed 42        # -> the same log
D=train/data/loop/E030
mkdir -p $D
$G --players ai+r+h+x,ai+r+h+x --x split_judge=1 --net-base $N --games 40000 --seed 43 --record-net $D/n-2p
$G --players ai+r+h+x,ai+r+h+x,ai+r+h+x --x split_judge=1 --net-base $N --games 120000 --seed 43 --record-net $D/n-3p
$G --players ai+r+h+x,ai+r+h+x,ai+r+h+x,ai+r+h+x --x split_judge=1 --net-base $N --games 40000 --seed 43 --record-net $D/n-4p
train/.venv/bin/python train/standing_net.py $D/n-2p $D/n-3p $D/n-4p train/data/loop/E028/b-2p train/data/loop/E028/b-3p train/data/loop/E028/b-4p \
    $(ls train/data/loop/B/g*-?p.pos | sed 's/\.pos$//') --no-inc --extras --lam 0.7 --save $D/all.net
# if that does not fit in memory, leave out loop B's oldest generations and say which
$G --players ai+r+h+n+x,ai+r+h+x,ai+r+h+x --x split_judge=1 --net $D/all.net --net-base $N --games 12000 --seed 44      # -> results/E030-all-v-g12.log
$G --players ai+r+h+n+x,ai+r+h+n+x,ai+r+h+x --x split_judge=1 --net $D/all.net --net-base $N --games 12000 --seed 44    # -> the same log
cp $D/all.net docs/experiments/results/E027-nets/all.net       # commit it
```

### E029 — the judge chooses the muster (branch `selfplay`; either machine, after its E028 part)

`muster_judge` (STRATEGY_IDEAS 7 and 23): the position judge picks the creature mustered (1), or
also whether to muster at all (2), in place of the fixed rule. Every seat judges by N. Laptop,
planner alone, 1,500 games: the lone +x seat 31.5 unchanged, 34.9 at 1, 32.9 at 2 (+- 1.2).

```
N=docs/experiments/results/E027-nets/B-g12.net
tools/trial.sh E029-muster-1 "muster_judge=1" 6000 ai+r+h --net-base $N
tools/trial.sh E029-muster-2 "muster_judge=2" 6000 ai+r+h --net-base $N
tools/trial.sh E029-split "split_judge=1" 6000 ai+r+h --net-base $N
```

`split_judge` (ideas 3, 17, 18): a seven is split as the rule says unless the lookahead's
rollouts say that holding it together is surely better.

Write-up `docs/experiments/E029-muster-judge.md`; no verdict.

### E028 — after the loop: is the fitted judge real, and what made it (branch `selfplay`)

For when a machine's loop has stopped (or is stopped: say so in the E027 file). Stay on the
branch; pull and rebuild first. Write up in `docs/experiments/E028-fitted-judge.md`, logs in
`results/E028-*.log`; no verdict, the laptop reads them. `N` is the network under test:

```
N=docs/experiments/results/E027-nets/B-g12.net
```

**First machine: the network on other games, and the hand terms with it.**

```
G=build/release/game_sim
$G --players ai+r+h+n,ai+r+h,ai+r+h --net $N --games 12000 --seed 31           # -> results/E028-3p-lone-new.log
$G --players ai+r+h+n,ai+r+h+n,ai+r+h --net $N --games 12000 --seed 31         # -> results/E028-3p-lone-old.log
$G --players ai+r+h+n,ai+r+h --net $N --games 12000 --seed 31                  # -> results/E028-2p.log
$G --players ai+r+h+n,ai+r+h,ai+r+h,ai+r+h --net $N --games 8000 --seed 31     # -> results/E028-4p-lone-new.log
$G --players ai+r+h,ai+r+h+n,ai+r+h+n,ai+r+h+n --net $N --games 8000 --seed 31 # -> results/E028-4p-lone-old.log
# Every seat judges by N; the +x seat is without a hand term, or looks further or less far:
tools/trial.sh E028-no-terms "ground=0,mobility=0" 6000 ai+r+h --net-base $N
tools/trial.sh E028-h2 "horizon=2" 6000 ai+r+h --net-base $N
tools/trial.sh E028-h5 "horizon=5" 6000 ai+r+h --net-base $N
```

**Second machine (the one whose fits take two minutes): the data or the self-play?** The
loop's networks had four times generation 0's positions *and* games played with fitted
judges. Here the same number of games, all by the built-in judge:

```
D=train/data/loop/E028
mkdir -p $D
$G --players ai+r+h,ai+r+h --games 18000 --seed 71 --record-net $D/b-2p
$G --players ai+r+h,ai+r+h,ai+r+h --games 54000 --seed 71 --record-net $D/b-3p
$G --players ai+r+h,ai+r+h,ai+r+h,ai+r+h --games 18000 --seed 71 --record-net $D/b-4p
train/.venv/bin/python train/standing_net.py $D/b-2p $D/b-3p $D/b-4p --no-inc --extras --lam 0.7 --save $D/built-in-games.net
# and one fit to everything the loop recorded here, to see whether still more positions help
# (if it does not fit in memory, the newest eight generations):
train/.venv/bin/python train/standing_net.py $(ls train/data/loop/B/g*-?p.pos | sed 's/\.pos$//') --no-inc --extras --lam 0.7 --save $D/pooled.net
for n in built-in-games pooled; do
  $G --players ai+r+h+n,ai+r+h,ai+r+h --net $D/$n.net --games 6000 --seed 72      # -> results/E028-$n.log
  $G --players ai+r+h+n,ai+r+h+n,ai+r+h --net $D/$n.net --games 6000 --seed 72    # -> the same log
done
cp $D/built-in-games.net $D/pooled.net docs/experiments/results/E027-nets/         # commit them
```

Give for each the fit's held-out log-loss and the margin (lone `+n` share less the lone plain
share), beside the loop's twelve (+3.2 on average).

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

## When something is unclear

Ask the user. Do not guess at what a number means or fill a table with
an estimate. If a command in the queue fails as written (an option
renamed since this was written), `build/release/game_sim --help` and the
top of `tools/game_sim.cpp` list the options: fix the command, say in
the experiment file what you ran instead, and carry on.
