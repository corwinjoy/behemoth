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
| First | 4b | E203 depth and `follow` (rows a, a2, c) | Looking a turn further has always lost; is it weak play at depth, and does searching the mover's own next move (as the opponent's reply is searched) mend it? Two players. | Game trial, about 5.5 hours | Recorded (31 Dec 16:19 UTC): a -6.05, a2 -4.85, c -3.3, each ± 2.2. `follow` worth +1.55 ± 3.1: no gain, deleted; the depth penalty stands; row b decides the rest |
| First | 4c | E204 `reply_near` | The opponent's reply inside a rollout is searched only when that opponent can reach one of our legions on its roll; elsewhere the planner's move. For speed: about a third less time a turn on the laptop. | Game trial, about 5.5 hours | **Decided: level, 12.6% less time, under the bar; deleted.** -1.2 ± 1.5 over both seed sets (31 Dec 22:51 UTC) |
| Second | 9 | E196 `muster_skip`, `hopeless_any` | Two rules the GUI's player has on at the user's word, never measured: no weak filler creature into a strong legion of five, and the hopeless-defence flee test made always. | Two position tests, 4 | Queued (moved from the first machine, 31 Dec 21:35 UTC: the second is free; pull first) |
| Second | 7 | E203 depth at 256 rollouts (row b) | The same loss with four times the samples: if it shrinks, the cause is dice noise. Two players. | Game trial, about 4 hours | **Decided: not noise.** Recorded (31 Dec 18:58 UTC): b -5.8 ± 2.2 against a -6.05 |
| Third | 3 | E190 `titan_floor` | The Titan's own legion makes no attack the battle estimate puts under 60% (or 75%), unless it has no other move. | Position test, 4 | **Decided: level at both values; off by default, GUI's player only.** Recorded (31 Dec 17:41 UTC): 0.6 -0.28 ± 1.93, 0.75 -0.41 ± 1.93 over 48 positions each |
| Third | 3c | E201 `screen_turn` | When a strong enemy can reach the Titan's legion, a two-legion turn (the Titan's legion moves or stays, another legion moves) that leaves it the fewest rolls is offered to the turn search; the forced test says whether such turns are worth playing. | Position test with the four-way line, 4 | Recorded (1 Jan 07:28 UTC): 48 positions, forced pair -2.15 ± 1.52; with `screen_turn=2` continuing -0.70 ± 1.36; interaction +1.46 ± 2.00. Funnel: 1780 threatened, 324 offered, 22 chosen |
| Second | 8 | E195 `battle_tree_leaf` | The battle search scores the positions it looks ahead to by where creatures stand (reach, the Titan's danger, ground), not by material alone; tried on battle suites in E098 with a mixed result and never in games. | Game trial, 2.5 to 5 | **Decided: behind, deleted.** Lone `+x` 27.9 ± 1.5 after the first line-up (31 Dec 21:16 UTC) |
| First | 5 | E208 Titan against a hunter | A person kills the AI's Titan by holding a flier back and landing it beside the Titan; a scripted hunter now plays that line. Ten settings of the battle player, the Titan attacking and defending, against the hunter and against the ordinary AI. | Battle screen, about 2 | Recorded (1 Jan 04:15 UTC): all forty runs, the table is in the experiment file |
| Second | 10 | E209 Planner AI against lookahead AI | The GUI now has two players; which wins when they meet? Every seat the GUI's player, the trial seats without rollouts. | Game trial with a timing pilot that can stop it, 2 to 6 | Queued (31 Dec; pull and rebuild first) |
| Second | 12 | E209 again, cut down | The first pilot ran on a build with the flee hang and measured nothing. A 96-game pilot capped at an hour, then the trial at 200 games a line-up. | Game trial, 1 to 4 | Queued (1 Jan, after E214; pull and rebuild first) |
| Second | 13 | E215 line value | Step 0 of the intent plan: how often each player follows a muster line (inner-ring moves, musters by creature, game length), and whether a position is worth more to the AI with the line creature swapped in. | Yardstick runs and a swap play-on, 5 | Queued (1 Jan, after E209; pull and rebuild first) |
| First | 8 | E216 `intent` | Legions that hold a line asset score their moves and musters by the board-wide growth plan; on the laptop it doubles Behemoths and Serpents and is about 8 points behind planner against planner. Eight rows say which half costs and whether the risk weight buys it back. | Game trials of the planner-only player, 2 | Recorded (2 Jan 02:03 UTC): seven rows stopped as behind after the first line-up (lone `+x` 21.9 to 26.4); c `intent_part=2` -0.5 ± 1.5; the tables are in the experiment file |
| Third | 5 | E217 game length | The user's question: are games too short for a line to pay, because Titans are risked and lost too readily? Every seat made more careful (Titan caution, all caution, the battle player's Titan charge), read for game length, how seats go out, and the line yardstick. | All-seat runs of both players, 3 | Recorded (2 Jan 07:20 UTC): length lookahead 71 (yardstick) / 73 / 73 / 74 / 71 / 71, planner 69 / 69 / 68 / 70 / 69 / 68; inner ring and top-of-line musters within a few hundredths to tenths of the yardstick; tables in E217-length.md |
| Any free | - | E219 A: `risk_vacate`, `risk_summon` | A bug in the planner's risk (a legion that moves was still counted as blocking the way past its old land) and the attacker's Angel in that risk; both on in the GUI's Planner AI, measured here planner against planner. | Game trials of the planner, 1.5 | Running on the second machine (its claim de6c827, 2 Jan 06:08 UTC; the first machine withdrew its own at the user's word and ran nothing) |
| Any free | - | E219 B: battle estimates | The fitted model and the quick playouts against 300 fights a scenario by the full battle player, Titan-defender scenarios and all sampled ones: is either estimate wrong enough to mend? | Battle screen, 1 | Recorded by the first machine (2 Jan 07:15 UTC): the two tables and the summary are in the experiment file |
| Any free | - | E220 `guard` | Step 3 of the battle plan: the battle search is shown one more placement, the Titan where few hexes touch it with its own creatures on them. Titan attacking and defending, against the flier-hunter and the ordinary AI, four strengths. | Battle screen, 1.5 | Recorded by the first machine (2 Jan): the twenty runs, the table is in the experiment file |
| Any free | - | E218 `pin_titan` | A legion whose standing still shuts an enemy Titan's exits stays put, and neither it nor a legion that could strike that Titan on its land splits, when the battle model gives the striker a real chance. From the user's game; on in the GUI's players. | Position test with the setting kept on, 4.5 | Recorded by the first machine (2 Jan 11:26 UTC): 102 of 400 differ, median turn 46; over 48 positions first move alone -0.41 +- 1.47, with CONT +0.28 +- 1.54 |
| Second | - | E221 `muster_up` | The user's muster and split doctrine (muster up; a third base creature only when nothing stronger is on offer; no filler into a six-high legion; split off the pair that musters up alone), alone and with intent's muster half. In the GUI's players, untested in games. | Game trial: planner rows 1.5, lookahead rows 10 | Running (claimed 2 Jan 09:05 UTC; build cecb52d) |
| Third | - | E222 risk term in the lookahead | The planner's expected-loss risk term (+6.7 planner against planner, E219) switched on in the lookahead player, whose candidates the planner ranks. | Game trial, two seed sets, 10 | Running (claimed 2 Jan 09:05 UTC; build cecb52d) |
| Any free | - | E224 `risk_summon_titan` | The planner's risk term counts the Angel an attacker can summon, only when the legion at risk holds the Titan (for every legion it was 4.5 behind, E219). The user's idea of 2 January. | Game trial, planner, two seed sets, 1 | Waiting |
| Any free | - | E223 the saved games' Titan fights | The 82 battles a person fought against an AI Titan's legion in the saved games, refought by the AI's attack and by the hunter, with no Titan setting, the GUI's `titan_kill`, and `guard` beside it. | Battle screen, 12 runs, 2 | Recorded by the first machine (2 Jan 14:58 UTC): sixteen lines in the file |

### Recorded, the laptop's decision owed

| Experiment | The idea in a sentence | What was measured | Reading so far |
|---|---|---|---|
| E199 `plan_quiet` a to d | A legion with no attack on offer takes the growth plan's best move. | Lone `+x` seat 24.4, 23.0, 22.8, 26.4 against 32.5 even; each stopped as behind | Decided: behind, deleted; the four-way test withdrawn |
| E187 `muster_threat` | The muster picked by growth times the legion's chance of surviving. | Game trial +0.45 ± 1.5; positions −4.51 ± 1.75 over 48 | Decided: behind, deleted |
| E182 `cyclops_third` | A third Cyclops before the first Gorgon. | +2.9 ± 1.9 over positions (tested before the user's conditions on room and rangestrike stacks) | Candidate; repeat with the conditions |
| E192 `titan_lead` | The Titan's legion attacks only at a chance at least the player's standing. | −0.07 ± 1.57 over 48 positions; 280 of 400 games differ | Decided: level, deleted |
| E194 `doubt_alt` | A marked attack is compared with the best turn that is not one. | +3.69 ± 1.71 over 47 positions, head to head on the GUI's margins | Decided: on in the GUI's player; as a default, E197. `doubt_floor` level (+1.11 ± 1.66), deleted |
| E193 `clock_titan` | The attacker stops guarding its Titan as time runs out. | −1.7 ± 2.1 usual seeds, +3.9 ± 2.1 seed 9: +1.1 ± 1.5 together | Decided: level in games; stays in the GUI's player at the user's word, off by default |
| E183 `route_credit` | A credit in the lookahead for a centre-line legion ending nearer the entry lands. | 0.03: −1.6 ± 1.5; 0.1: −4.7 ± 1.5, both over two seed sets | Decided: level, then behind once it acts; deleted |
| E197 margins as a default | The three attack margins with the E194 fix, against the default player. | −0.6 ± 2.1 usual seeds, −1.2 ± 2.1 seed 9: −0.9 ± 1.5 | Decided: level; the margins stay a GUI-player rule |
| E177b `route_entry` on seed 9 | A land's value counts its way into the centre. | +4.2 ± 2.1 usual seeds, −0.7 ± 2.1 seed 9: +1.75 ± 1.5 | Decided: level; stays in the GUI's player only, at the user's word |
| E181 styles | The same AI with cautious ("turtle") and aggressive ("rusher") weights, as a different opponent. | Lone turtle 28.3 (−5.6 ± 2.1), lone rusher 32.5 (−2.6 ± 2.1) | Decided: both usable as a third seat, neither stronger; retesting rules against them is parked (PLAN_SEARCH) |
| E202 `battle_tree_rush` | The battle search's simulated sides also consider a rush at the enemy Titan. | −1.7 ± 2.1 usual seeds, −4.3 ± 2.1 seed 9: −3.0 ± 1.5, at 19% more time | Decided: no gain and dearer; deleted |
| E211 `battle_titan_kill` | In the battle search every blow on a Titan is charged its exact chance of killing it at a price of its own; it kept Titans alive in the battle screen (E208). What does the caution cost in games? | usual seeds −1.4 ± 2.1, seed 9 +0.4 ± 2.1: −0.5 ± 1.5 | Decided: level in mirror games, fewer Titans dead in the battle suites (E208); off for the trial player, on in the GUI's players |
| E210 `pin` | The battle evaluation credits holding an enemy rangestriker in contact, where it cannot shoot, and charges its own being held. | The `+x` side's wins up 2 in one battle cell of six, down defending with Warlocks | Decided: level; deleted |
| E214 `muster_shed` | The multi-turn muster pick charges a muster for the pair it pushes out of a full legion, so it values what the legion becomes and not the count of musters (the Centaur taken before a second Warbear). | +0.84 ± 1.73 over 48 positions (305 of 400 games differ, median turn 27) | Decided: level; off for the trial player, on in the GUI's players (it fixes the two musters flagged in play) |
| E214b `muster_plan` | The muster pick made by the board-wide growth plan, which counts musters and not turns and so sees a Warbear pair's Giant; it takes the third Centaur and third Ogre from the opening. | Lone seat 27.4 ± 1.5 against an even 32.5, stopped as behind | Decided: behind; deleted |
| E212 `strike_titan` | A seven stays whole when an enemy Titan's legion it beats (and the five would not) is two moves away, and is then sent towards it. The two-turn hold for any enemy lost (E179); this one is for a Titan only and has the follow-up move. | −1.67 ± 1.63 over 48 positions; −1.11 ± 1.77 with the follow-up moves too | Decided: not a gain; deleted |
| E213 `stake_growth` | The battle player's price of a creature gains what its legion's musters would lose without it, so that a lone Lion or Gargoyle is guarded and Centaurs that have mustered go in front. | Wins and deaths by kind within noise over 12,000 sampled battles | Decided: level; deleted |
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

#### E201: the Titan-screen turn, forced (third machine, after E190 and before E195; about 4 hours)

Read `docs/experiments/E201-titan-screen.md` and [PLAN_DEC31.md](PLAN_DEC31.md) step 3. **Pull and rebuild first** (the
build must know `screen_turn`). Run its Test section and record what it asks for. Record the numbers only; the laptop
decides what they mean.

#### E181: scripted opponent styles (first machine, after E185b)

Read `docs/experiments/E181-styles.md`. Pull and rebuild first (the build is about 20% faster since `de43cac`). Run:

    TRIAL_CHUNKS=2 tools/trial.sh E181-turtle "caution=1.5,points=0.2,enemy_loss=0.2" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E181-rusher "caution=0.2,points=1,enemy_loss=1" 1000 ai+r+h

Record both line-ups by seat in the file's Results, with mean game length. Record the numbers only; the laptop decides what they mean.

#### E203: why a turn further loses, and the mover's own next turn searched (first machine after E181, before E196; second machine after E202)

Step 0 of [PLAN_SEARCH.md](PLAN_SEARCH.md); the question and the reading are in [E203-depth-follow.md](E203-depth-follow.md).
**Pull and rebuild first** (`follow` is new), then `ctest --preset release`. Two players, 1,000 games each seat order.

    two() { for p in ai+r+h+x,ai+r+h ai+r+h,ai+r+h+x; do echo "== $p $*"; /usr/bin/time -f "%e s" build/release/game_sim --players $p --games 1000 "$@" 2>&1 | grep -E "games,|wins| s$"; done; }

First machine (about 0.7, 1.8 and 3 hours):

    two --x "horizon=2"                  | tee docs/experiments/results/E203-a.log
    two --x "horizon=2,reply=2"          | tee docs/experiments/results/E203-a2.log
    two --x "horizon=2,reply=2,follow=1" | tee docs/experiments/results/E203-c.log

Second machine (about 4 hours; if the first seat order takes over 3 hours, record it and skip the second):

    two --rollouts 256 --x "horizon=2"   | tee docs/experiments/results/E203-b.log

Record in `E203-depth-follow.md` under Results, a row for each seat order: the `+x` player's wins, the plain
player's, seconds, mean length; and the margin over both orders (+- 2.2). Record the numbers only; the laptop decides
what they mean.

#### E204: the reply searched only where it can reach us (first machine after E203, before E196; about 5.5 hours)

The question and the reading are in [E204-reply-near.md](E204-reply-near.md). **Pull and rebuild first**
(`reply_near` is new), then `ctest --preset release`.

    TRIAL_CHUNKS=2 tools/trial.sh E204-near "reply_near=1" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E204-near-s9 "reply_near=1" 1000 ai+r+h --seed 9
    for x in reply_near=0 reply_near=1; do echo "== $x"; /usr/bin/time -f "%e s" build/release/game_sim --players ai+r+h+x,ai+r+h+x,ai+r+h+x --games 384 --seed 5 --x $x 2>&1 | grep -E "games,|wins|reply_near| s$"; done | tee docs/experiments/results/E204-time.log

Play the seed 9 trial even if the first is a little behind; skip it only if `trial.sh` stops the first as behind.
Record in `E204-reply-near.md` under Results: both line-ups by seat for each trial, the margins, and from the timing
pair the seconds, the mean length and the `reply_near:` line. Record the numbers only; the laptop decides what they
mean.

#### E196: two of the GUI player's rules from positions (second machine, now; moved from the first on 31 December; about 4 hours)

Read `docs/experiments/E196-gui-rules.md` and run its Test section (no rebuild needed beyond a pull: both settings
are in every recent build). Record the numbers only; the laptop decides what they mean.

#### E190: a floor under the Titan legion's own attacks (third machine, after E177b)

Read `docs/experiments/E190-titan-floor.md`. **Pull and rebuild first** (the build must know `titan_floor`). Run its
Test section at 0.6 and at 0.75. Record the numbers only; the laptop decides what they mean.

#### E195: the battle tree's leaves scored by position, in games (second machine, now; moved from the third on 31 December; 2.5 hours, 5 with seed 9)

Read `docs/experiments/E195-tree-leaf.md`. Pull and rebuild first. Run its Test section. Record the numbers only; the
laptop decides what they mean.

## When something is unclear

Ask the user. Do not guess at what a number means or fill a table with
an estimate. If a command in the queue fails as written (an option
renamed since this was written), `build/release/game_sim --help` and the
top of `tools/game_sim.cpp` list the options: fix the command, say in
the experiment file what you ran instead, and carry on.

#### E208: the Titan against a hunter (first machine, now; about 2 hours)

Read `docs/experiments/E208-titan-hunt.md`. **Pull and rebuild first** (`battle_lab` must know `--attacker hunter`,
`--x-titan-kill` and `--x-swoop`). Run its Test section as written: all forty runs start at once and the loop waits.
Record the last line of each log in the file's Results table, and commit the logs. Numbers only; the laptop decides.

#### E209: the GUI's Planner AI against its lookahead AI (second machine, after E196; 2 to 6 hours, a pilot first)

Read `docs/experiments/E209-planner-gui.md`. **Pull and rebuild first** (the build must know `flee_lookahead` and
`risk_model`). Run the timing pilot in its Test section; only if 192 games finish within 90 minutes, run the trial.
Record the numbers only; the laptop decides what they mean.

#### E211: the Titan's death by its chance, in games (first machine, now; about 5 hours)

Read `docs/experiments/E211-titan-kill.md`. **Pull and rebuild first** (the build must know `battle_titan_kill`). Run
its Test section: the `--diverge` check, then the two trials. Record the numbers only; the laptop decides.

#### E210: pinning rangestrikers (first machine, beside or after E211; about 1.5 hours)

Read `docs/experiments/E210-pin.md`. The same build as E211. Run its Test section as written (24 runs at once).
Record the table of the 24 runs in the file and commit the logs. Numbers only; the laptop decides.

#### E212: a seven held for an enemy Titan two moves away (third machine, after E201; about 4.5 hours)

Read `docs/experiments/E212-strike-titan.md`. **Pull and rebuild first** (the build must know `strike_titan`). Run its
Test section. Record the numbers only; the laptop decides what they mean.

#### E214: the muster pick charges for the pair pushed out (second machine, now; about 5 hours)

Read `docs/experiments/E214-muster-shed.md`. **Pull and rebuild first** (the build must know `muster_shed`). Run its
Test section: the mining first, and by its count the game trial or the position test. Record the numbers only; the
laptop decides what they mean.

#### E214b: the muster pick by the board-wide plan (second machine, after E214; about 5 hours)

Read the section "Arm b" of `docs/experiments/E214-muster-shed.md`. **Pull and rebuild first** (the build must know
`muster_plan`). Run its two trials. Record the numbers only.

#### E221: `muster_up` in games (second machine, now; planner rows 1.5 hours, then lookahead rows about 10)

Read `docs/experiments/E221-muster-up.md`. **Pull and rebuild first.** Run its Test in the order written; push the
planner rows as soon as they are done. Record the numbers only.

#### E222: the risk term in the lookahead player (third machine, now; about 10 hours)

Read `docs/experiments/E222-risk-lookahead.md`. **Pull and rebuild first.** Run its Test. Record the numbers only.

#### E224: the attacker's Angel in the risk to the Titan's legion only (whichever machine is free first; about 1 hour)

Read `docs/experiments/E224-summon-titan.md`. **Pull and rebuild first** (the build must know `risk_summon_titan`). Run
its Test. Record the numbers only.

#### E223: the saved games' Titan fights as a suite (the first machine after E218, or whichever is free; about 2 hours)

Read `docs/experiments/E223-person-titan.md`. **Pull and rebuild first** (`tools/titan_defence.sh` must take the new
rows, `battle_lab` must know `--a-script`). Run its Test. Record the sixteen last lines only.

#### E218 step 2: the pin rule (a free machine, after E220; about 4.5 hours)

Read the section "Step 2: `pin_titan`" of `docs/experiments/E218-trap.md`. **Pull and rebuild first** (the build must
know `pin_titan`). Run its Test. Record the numbers only.

#### E220: a guarded placement for the Titan (a free machine, after E219's tests; about 1.5 hours)

Read `docs/experiments/E220-guard.md`. **Pull and rebuild first** (`battle_lab` must know `--x-guard`). Run its Test
section. Record the last line of each log in a table only.

#### E219 test A: the planner's risk fixes (whichever machine is free first; about 1.5 hours)

Read `docs/experiments/E219-risk-and-estimates.md`. **Pull and rebuild first** (the build must know `risk_vacate` and
`risk_summon`). Run its Test A. Record the numbers only.

#### E219 test B: the battle estimates against fights played (the next free machine; about 1 hour)

Read `docs/experiments/E219-risk-and-estimates.md`. **Pull and rebuild first** (`battle_lab` must print the playouts' odds
under `BH_ESTIMATE`). Run its Test B with `tools/titan_calibrate.sh`. Record the tables and the summary numbers only.

#### E217: game length under more careful play (third machine, now; about 3 hours)

Read `docs/experiments/E217-length.md`. **Pull and rebuild first** (the build prints the `lines:` rows). Run its Test
section's five rows, both players. Record the numbers only.

#### E216: intent, planner against planner (first machine, now; about 2 hours)

Read `docs/experiments/E216-intent.md`. **Pull and rebuild first** (the build must know `intent` and `intent_part`). Run
its Test section's eight rows. Record the numbers only.

#### E215: what a muster line is worth, and how far the AI follows one (second machine, after E209; about 5 hours)

Read `docs/experiments/E215-line-value.md`. **Pull and rebuild first** (the build prints the `lines:` rows). Run its
Test section: the two yardstick runs, then the swap test. Record the numbers only.

#### E209 again, cut down (second machine, after E214b; 1 to 4 hours)

Read the section "The pilot explained, and the trial cut down" of `docs/experiments/E209-planner-gui.md`. **Pull and
rebuild first**: the first pilot hung on a fault fixed in `8e18bb1`. Run the 96-game pilot under its one-hour limit,
then, only if it ended in time, the 200-game trial. Record the numbers only.

#### E213: battle prices from the muster line (first machine, after E211 and E210; about 1.5 hours)

Read `docs/experiments/E213-stake-growth.md`. **Pull and rebuild first** (the lab must know `--growth`). Run its Test
section. Record the numbers only; the laptop decides what they mean.

