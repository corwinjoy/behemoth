# E209: the GUI's Planner AI against its lookahead AI

31 December 2026.

## Question

The GUI has two players since 31 December: the lookahead (`MasterAiConfig::strong()`, 64 rollouts) and the Planner AI
(the same with `rollouts = 0`, the battle model for risk, no cut-off for the Titan's legion, four-turn growth, a flee
by 16 rollouts). On the person's saved turns the planner is the nearer (66% of legions against 61%, E207), and the
odd moves a person meets come from the lookahead overruling it. The lookahead's parts were the largest gains on
record (+11 to +13, +4 to +9), but against older players. Which of today's two wins, and by how much?

## Test

    x="rollouts=0,risk_model=1,risk_titan=1,muster_future=4,flee_lookahead=1,flee_rollouts=16"
    TRIAL_CHUNKS=1 tools/trial.sh E209-planner-gui "$x" 400 ai+r+h --strong

`--strong` makes every seat the GUI's player; the `+x` seats are the Planner AI. 400 games a line-up: a seat's share
is ± 2.35, the margin ± 3.3, enough for the 7 points or more expected.

**Cost unknown: pilot first.** The GUI's player fights its battles with the deep battle player, and six games at
`--rollouts 8` did not finish in 75 thread-minutes on the laptop. Before the trial:

    time build/release/game_sim --players ai+r+h+x,ai+r+h,ai+r+h --games 192 --strong --x "$x"

Record the wall time and the wins. If 192 games take over 90 minutes, do not start the trial: record the pilot's
numbers and stop; the laptop will cut the player's cost first.

## What would mean what

- Lone planner seat behind by 7 or more: the lookahead stays the GUI's default; the planner is a style, not a strength.
- Within 3.3: the two are level in self-play, and the planner's nearness to a person's play decides for it.
- Self-play cannot punish what a person punishes (CLAUDE.md): this measures the two against each other, not against a person.

## Results

Second machine, 1 January 2027, build `494ae20` (192 threads, ctest passed). Numbers only.

**The timing pilot did not finish, so the trial was not started.**

| Step | Result |
|---|---|
| Pilot, 192 games, `ai+r+h+x,ai+r+h,ai+r+h --strong` with the Test section's `--x` | started 03:46 UTC; stopped by a three-hour limit at 06:46 UTC (10,801 s) with the run still going |
| Wins | none to record: `game_sim` prints only when the run ends, and it printed nothing |
| Trial (400 games a line-up) | not started, by the file's 90-minute rule |

The three-hour limit was the second machine's own, set so a pilot somewhat over 90 minutes would still give numbers.
With 192 games on 192 threads each game had its own thread from the start, so at least one game (and possibly every
game) was still unfinished after three hours: over 10,800 thread-seconds for the slowest game, against about 750
for the trial player. How many of the 192 had finished is not known.

## The pilot explained, and the trial cut down (1 January)

The pilot's build (`494ae20`) was from before the fix of `8e18bb1`: with `flee_lookahead` the rollouts' inner players
started flee rollouts of their own without end (the same fault hung the GUI). The pilot hung; it did not measure cost.

Cut down, at the user's word, so that it finishes. **Pull and rebuild first** (`8e18bb1` or later).

    x="rollouts=0,risk_model=1,risk_titan=1,muster_future=4,flee_lookahead=1,flee_rollouts=16"
    time timeout 3600 build/release/game_sim --players ai+r+h+x,ai+r+h,ai+r+h --games 96 --strong --x "$x" 2>&1 | tee docs/experiments/results/E209-pilot2.log

If the pilot ends within the hour, record its time and wins and run the trial at half the size (a seat's share
+- 3.3, the margin +- 4.7; enough to tell a gap of 7 or more from level):

    TRIAL_CHUNKS=1 tools/trial.sh E209-planner-gui "$x" 200 ai+r+h --strong

If the hour's limit stops it, record that and stop.

### Second pilot (second machine, 1 January, build `be597df`)

The build has the fix (`git merge-base --is-ancestor 8e18bb1 be597df` holds; ctest passed).

| Step | Result |
|---|---|
| Pilot, 96 games, the cut-down command under `timeout 3600` | started 12:15 UTC; **stopped by the one-hour limit** (exit 124, 3,601 s) |
| Wins | none: `game_sim` printed nothing before it was stopped (`results/E209-pilot2.log` holds only the machine's line) |
| Trial (200 games a line-up) | not started, by the section's rule |

With 96 games on 192 threads every game had a thread from the start, so at least one game was unfinished after an
hour. How many had finished is not known.

### For the laptop: a six-game probe (not in the queue; the second machine's own, 1 January, build `be597df`)

To see where the time goes, three six-game runs were started together at 13:16 UTC (sharing the 192 threads), each
under `timeout 1500`, with the section's `--x` where a seat is `+x`:

| Line-up (all `--strong`) | Result |
|---|---|
| `ai+r+h,ai+r+h,ai+r+h` (three lookahead players, no `--x`) | **did not finish in 1,500 s** (exit 124, nothing printed) |
| `ai+r+h+x,ai+r+h,ai+r+h` (the pilot's line-up) | 6 games in 340 s, mean length 58 player-turns, 63,776 battle line-ups estimated; wins 0 / 4 / 1 of 6 |
| `ai+r+h+x,ai+r+h+x,ai+r+h+x` (three planners) | 6 games in 51 s, mean length 66 player-turns, 2,314 battle line-ups estimated |

So the Planner AI is cheap, and six games of the pilot's own line-up finish in under six minutes; the run that does
not finish is the GUI's lookahead player in every seat. Six games that take 340 s beside six that are not done after
1,500 s, and a 96-game pilot not done in an hour, fit a game that occasionally never ends (or takes hours) in the
`--strong` lookahead player better than a uniformly high cost. Which game and where was not looked for.

## Verdict

(open)
