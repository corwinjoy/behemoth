# Working on Behemoth

A C++20 Titan engine, AI and Godot GUI. This file is mostly about one thing: how to find out
quickly and reliably whether a change to the AI is better. Background:
[docs/experiments/OVERVIEW.md](docs/experiments/OVERVIEW.md) (what was tried and why it worked or
not), [docs/experiments/README.md](docs/experiments/README.md) (the ledger),
[docs/experiments/BIG_MACHINE.md](docs/experiments/BIG_MACHINE.md) (the queue for the big machines),
[CONTRIBUTING.md](CONTRIBUTING.md).

## Before any experiment

1. **Look it up.** Grep `docs/experiments/E*.md` and OVERVIEW.md for the idea. About sixty rules have
   been tried; most ideas have a relative on record. Do not rerun one without a reason the old result
   does not cover.
2. **Put the change behind a setting**, off by default, settable with `game_sim --x name=value`.
   One change to a setting: a bundle hides a bad part (E130).
3. **Show that the setting acts.** A fixed-seed run with and without it must differ, and a run with the
   setting at its default value must not (`--diverge` gives 0 lines). Two trials on record measured
   nothing because the feature was off underneath (E081, E082).
4. **Work out the cost before queuing.** A full game of the trial player costs about 750
   thread-seconds: about 920 games an hour on a 192-thread machine, about 80 an hour on the laptop.
   Write the expected hours in the queue block. Blocks have been queued that would have run for days.
5. **Write the experiment file first** (`docs/experiments/Ennn-name.md`): the question, the command,
   and what result would mean what.

## Which test to use

Pick by how often the change alters a decision, not by how important it feels.

| The change | Use | Why |
|---|---|---|
| Alters play in most games from the opening on (search depth, rollouts, the judge, a muster policy, a weight) | **Game trial**, both line-ups, two seed sets | The effect is spread over the whole game |
| A rule that fires in some positions (split holds, flee rules, attack margins, a blocker) | **Position test**: mine where it changes the decision, play both choices on | A game trial dilutes it below what any affordable size resolves (E159) |
| A battle-player change | **Battle suites** to screen, then a **game trial** to decide | Suites and games have disagreed in sign (E084, E114); the suites have no real stakes |
| A lesson from one flagged position | **A case** in `tests/positions/cases.txt`, plus one of the above if it could cost elsewhere | One position is an anecdote; several "obvious" fixes lost games (E060, E093) |
| A claim about what a person does differently | **Saved-game statistics** (`--review`, `tools/agree.sh`) | Self-play cannot punish what a person punishes |

`game_sim --diverge DIR --x "setting" --games 400` tells you which row you are in: it reports how many
of 400 games differ and at what turn. **If 300 or more differ with a median turn of 15 or under, it is a
game trial.** Otherwise it is a position test.

## Game trials

    tools/trial.sh E123-name "setting=value" 1000 ai+r+h              # usual seeds 1 to 4
    tools/trial.sh E123-name-s9 "setting=value" 2000 ai+r+h --seed 9  # always, before believing it

- **Two line-ups**, `+x,plain,plain` then `+x,+x,plain`. The margin is the lone `+x` seat's share less
  the lone plain seat's. Even is about 32.5, not a third.
- **Errors.** One seat's share is ± 47/√games: ± 1.5 at 1,000, ± 0.6 at 6,000. The margin is √2 times
  that. 1,000 games a line-up sees only effects of 4 points or more; 6,000 sees 2.
- **The usual seeds favour the first seat by about 1.5 points.** Any margin near +1.5 to +2 on them is
  not evidence until repeated on `--seed 9`. Six results of that size vanished this way (E135, E136,
  E150). Combine the two seed sets and require two standard errors on the combination.
- **Read the wins by seat.** If both line-ups show nearly the same seat shares, the setting changed
  few games and the margin is seat skew (E083, E096, E128).
- **Shared seeds mean near settings are not independent.** Two neighbouring values that both come out
  +1.7 on the same seeds are one finding, not two.
- **A single run at two errors is a candidate, not a result.** Confirm at twice the games before a
  default changes. Several such runs halved or vanished (E056, E068, E076, E092).
- **Confirm a large change the other way round** (the old behaviour as `+x`) and with two and four
  players.
- **Part size on the big machines.** `trial.sh` plays a trial in four parts, and each part waits on its last games
  with most cores idle: 250-game parts ran at 380 games an hour on 192 threads (E177), 2,000-game parts at about 900
  (E160). For a trial of 1,000 games a line-up put `TRIAL_CHUNKS=2` (or 1) in front; size queue blocks from that.
- **Run a reference beside any timing comparison.** Seconds a game compare only between runs of the
  same shape on the same build; one straggler game can hold a part for 20 minutes.

## Position tests (paired play-ons)

The method of E167, and the default for rules.

    d=train/data/diverge/NAME; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "setting=value" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E123-name 30 --threads 6

- **What it does.** Self-play is run with the new and the default player choosing side by side; the
  first position in each game where they choose differently is saved. Each saved position is then
  played to the end from both choices, the same number of games on the same seeds, and the mover's win
  share is compared. The pairing is what makes it efficient: both arms start from the identical
  position and meet the same dice streams.
- **Size.** 30 games each way gives one position a standard error of about 12 points; the mean over 32
  positions about 2, over 48 about 1.7. More positions beat more games a position: the spread between
  positions (about 7 points, E113) is larger than the dice.
- **Report** the count of games that differed and at which stage (Split, Move, Muster, Flee), the
  median turn, the mean difference with its standard error from the positions' spread, and how many
  positions were ahead or behind by more than 14. Count times mean is the rule's whole effect.
- **Use `SPREAD=1`.** The mined list is in turn order; the first 32 are all from turns 8 to 14 (E169).
- **Head to head.** To compare two non-default settings, give the baseline with `--base-x "..."` when
  mining and again as an extra option to the play-on.
- **Positions with a swing beyond two errors** go into `tests/positions/cases.txt` once confirmed.

**The limit, and it matters.** The AI plays every seat after the first move, so the test measures the
move *as this AI continues it*. A hold, a block or a trip to the centre whose point is the next two
turns will look worthless, because the AI does not make the follow-up (E133, E172). For those: build
the follow-through first and test the two together, or force the follow-up moves with further
`--first` moves. A person's single turns played on this way come out level (E113, E122) although the
person wins the games.

**Truncated play-ons scored by the judge** (play on for a fixed number of rounds, then average the
judge's standing instead of the win) are not built. They would cost a fraction of a game and each game
would return a probability instead of a win or a loss. They also score the result by the very judge
whose blind spots are in question (thin Titan legions, the centre: E156, E132). Before using one,
validate it: the same positions both ways, truncated and to the end, and the two must rank the choices
alike.

## Battle changes

    tools/battle_suites.sh ...        # the standing suites
    tools/titan_defence.sh ...        # Titan defence and rush

- Screen on **fresh battles**, not the ones that inspired the idea (E106). At least a few hundred
  fights a line: 72 battles gave +6.2%, 240 gave +0.4% (E105).
- Report deaths by kind with counts, so an error can be put on them.
- Keep the baseline an exact copy of the default (a `focus` mismatch confounded five experiments,
  E080 to E083).
- A battle gain is a hypothesis about games. The tree lost battles in the lab and won games by 10
  points (E084); entering the Titan at the back saved Titans and lost games (E114).

## What is not evidence

- **The 55-position benchmark** (`tools/bench.py`). It moved the wrong way on the largest gain on
  record (E031). A regression check only.
- **Held-out log-loss.** Better fits of the judge and of the battle model were level or behind in games
  five times (E034, E037, E065, E089, E143).
- **The lookahead's own mark of a move** (`--explain`, `--review`). Its rollouts share dice, so its
  error bars are far too narrow; it rated the winner behind in 313 of 380 turns (E122, E147).
- **Laptop runs under about 2,000 games**, or 200-game play-ons (± 3.3). They show that play differs.
- **One battle or one position**, however clear it looks.

## Deciding

- **Adopt** on two standard errors over two seed sets (game trial), or on a mean beyond two errors over
  at least 32 spread positions (position test), and no measurable cost in time.
- **Level** results are deleted from the code. The exception is a setting the user asks to keep for
  the GUI's player: it goes in `MasterAiConfig::strong()` with the trial's numbers in the comment, and
  on the list in OVERVIEW.md section 8.
- **Behind** by three errors stops a trial (`trial.sh` does this) and the setting is deleted.
- Record the verdict in the experiment file. Many files have none, and the question gets asked again.

## Running things

- **Builds.** `cmake --build --preset release -j 3`, then `ctest --preset release`. Check the build
  output for errors before trusting ctest: it passes on a stale binary. The build is native with
  link-time optimisation, so results differ slightly between machines; that is accepted.
  `tools/pgo.sh` gives a further 6 to 13% for long runs.
- **The laptop** has 16 threads and 30 GB. Cap builds and runs (`ulimit -v 12000000`, `-j 3`). GUI
  rebuild: `JOBS=3 nice systemd-run --user --scope -q -p MemoryMax=14G -p MemorySwapMax=0 ./build.sh --test`.
  Do not edit sources or pull while a build runs.
- **The big machines** run and record only: no verdicts, no edits under `ai/`, `engine/`, `gui/` or
  `tools/*.cpp`. They do not read the queue in the middle of a job, so a correction pushed while one
  runs is seen only afterwards. Pulling or pushing replaces files under a running job's `tee`.
- **Branch** `selfplay`; commit as the repository's owner (the git identity is not set on every
  machine). `saves/` and `snapshots/` are not in git: a position the machines need goes under
  `tests/positions/`.
- **Pilot first.** Six games at `--rollouts 8` proves a command line in a minute. A day-long job gets a
  one-hour pilot whose result can stop it.
