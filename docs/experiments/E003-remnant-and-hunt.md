# E003 — The remnant after a win, and the hunt for it

Status: running (13 December). Weaknesses W2 and W4 in [PLAN.md](PLAN.md).

## Question
In the Ethan1 game (E001) the AI's Titan legion attacked a bait, won, was
left as Titan and Angel, and was hunted down three turns later. Is that
attack a mistake the AI can be shown to make, and what stops it?

## A new measure: games played out from a position

    build/release/game_sim --players ai+r,ai+r --from POSITION.behemoth [--first "MOVE; MOVE"] --games N

plays every game from the position (after the moves given, written as
the game record writes them; a wrong one lists the possible ones). Every
legion is seen: a position carries no record of who saw what. To hold a
legion where it is, mark it `moved mustered` in a copy of the file. This
is a truer mark of a turn than the lookahead's own rollouts of a round
or two, and costs minutes.

## Findings

(Measured again on 13 December after a fault in `--from` was mended: the
first numbers written here mixed the two sides' wins and are withdrawn.
Raw lines: [results/E003-positions.log](results/E003-positions.log);
1,000 games each, `ai+r` in both seats, ± 1.5 at a third, ± 1.1 at 85.)

**1. Between two AIs the attack on the bait is better than holding.**
From `tests/positions/ethan1/behind-1150` (Red to move, roll 3):

| Red's Titan legion | Red wins | Blue wins |
|---|---|---|
| attacks the bait (`--first "Red 33 (Cyclops Cyclops Gorgon Gorgon Gorgon Titan): Move to 134, attacking from below"`) | 32.4 | 64.1 |
| is held (`moved mustered`) | 24.7 | 73.4 |
| as the AI chooses (it attacks) | 31.7 | 64.1 |

Red is losing either way (the network's 0.27 for it is about right),
and holding is 7.7 points worse (± 2.0). So by the AI's own play the
attack was not the mistake; what it cost shows only in the next finding.
Whether a person as Blue makes the attack worse than these numbers say
is not something these games can tell.

**2. The win left Red far worse off than the attack promised.** From
`ethan1/behind-1279` - the attack won, Red's Titan legion is Titan and
Angel - Blue wins 85.6% and Red 12.3%. The AI does finish it, most of
the time. So Red went from about 32% before the attack to 12% after
winning it. The estimate had said 81% to win with 51 points of value
left; either Titan-and-Angel is the bad end of what "a win" covers, or
the estimate flatters the attack. **This is the thing to look at next**:
the spread of what is left after a win, not its mean (W2 as first
stated), judged by playing out each kind of remnant.

**3. Neither change under trial moves that position.** Blue with
`hunt=0.5` wins 84.1%, with `hunt=1` 85.0%, with `titan_keeps=4` 84.6%;
Red with `titan_keeps=4` wins 12.3% (plain: Blue 85.6, Red 12.3). The
position is past saving, and Blue needs no help to win it.

**4. What the person's hunt needed was three mistakes by the AI**, read
off the record (moves 1150 to 1425):

1. the attack on the bait (move 1150);
2. at move 1352 another Red legion, attacking, **summoned the Angel out
   of the Titan's legion**, leaving the Titan alone. The battle AI
   decides a summon by the battle alone, and the Angel is taken from the
   first legion in the list that has one;
3. the lone Titan then moved (130 to 128) to a land Blue's Titan legion
   reached on its next roll.

## Changes under trial

- `titan_keeps` (0: off): an Angel is not summoned out of the Titan's
  own legion if that would leave it fewer creatures than this, and is
  taken from another legion that has one by preference. For mistake 2.
  Not yet done: the estimate of an attack still counts on the Angel.
- `hunt`: as above. Kept in the code for E005/E007 to build on; no
  evidence for it alone.
- `prospect` (0: off; added on the user's word, 13 December): the hunt
  is not for Titans only. Early and in the middle of a game the legions
  to go after are the short or weak ones with a strong muster ahead of
  them - Warbears, Minotaurs, Behemoths on the way - before they muster
  up. With `prospect` an enemy legion with room counts, to its attacker,
  for its creatures and also for `prospect` times its ladder (what it is
  on the way to mustering: the measure the standing network already
  uses); and with `hunt` as well, such a legion is a prize to stand a
  roll away from, as a Titan is. Not done: aiming at those creatures
  *on the battlefield* in a battle that will not be won outright (the
  battle AI's stakes know the legion's worth, not which creature is the
  recruiter) - a battle-AI experiment of its own.

## Small run
The three tables above. `titan_keeps=4` runs (48 games, to see that it
does); its trial needs thousands of games and is in the big machine's
queue.

## Big run
[BIG_MACHINE.md](BIG_MACHINE.md), items 12 to 15. Results go here:

Big machine: 192 threads, binary built from 49e12d7. Shares are of games
won (2 to 3% are drawn); 6,000 games a line-up, ± 0.6 a seat.

**Item 12** — `for k in 3 4 5; do tools/trial.sh E003-keeps "titan_keeps=$k" 6000 ai+r+h; done`.
Raw lines: [results/E003-keeps.log](results/E003-keeps.log).

| `titan_keeps` | Lone +x | Its two plain rivals | The pair of +x | Lone plain |
|---|---|---|---|---|
| 3 | 33.2 | 31.7 / 32.7 | 31.9 / 32.4 | 33.0 |
| 4 | 32.9 | 31.7 / 33.0 | 31.7 / 32.2 | 33.4 |
| 5 | 33.0 | 32.2 / 32.4 | 31.5 / 32.2 | 33.9 |

The lone +x seat is level at every setting, and so is the lone plain
seat (the highest, 33.9 at 5, is one standard error over a third). In
the pair, the first +x seat is under a third by more than two standard
errors at each setting (31.9, 31.7, 31.5), the more the higher the
setting; against an even share of about 32.5 once draws are counted,
those are under two.

**Item 13** — stopped by hand part way (13 December): the user thinks
the hunt term superseded. Only the first line-up of `hunt=0.25` finished
(`tools/trial.sh E003-hunt "hunt=0.25" 6000 ai+r+h`): lone +x 33.5
against 32.5 / 31.9, level. The pair's line-up and `hunt=1` were not
run. Raw lines: [results/E003-hunt.log](results/E003-hunt.log).

**Item 13, in full** — `for h in 0.25 1; do tools/trial.sh E003-hunt "hunt=$h" 6000 ai+r+h; done`,
run again from the start after the laptop asked for it to decide the
term (same log, after the stop note; the heading `6a059e4+dirty` is the
log itself being written and an unpushed results commit: the binary is
49e12d7's).

| `hunt` | Lone +x | Its two plain rivals | The pair of +x | Lone plain |
|---|---|---|---|---|
| 0.25 | 33.2 | 32.7 / 32.1 | 32.3 / 33.3 | 32.0 |
| 1 | 33.2 | 31.9 / 32.5 | 32.6 / 31.8 | 33.2 |

Level at both settings: the lone +x seat is 33.2 in each (33.5 in the
stopped run), and the lone plain seat is 32.0 and 33.2, the first 2.2
standard errors under a third but under one from an even share of about
32.5 once draws are counted.

**Item 13b** — `for p in 0.5 1 2; do tools/trial.sh E003-prospect "prospect=$p" 6000 ai+r+h; done; tools/trial.sh E003-prospect-hunt "prospect=1,hunt=0.5" 6000 ai+r+h`
(binary built from caa0929). Raw lines:
[results/E003-prospect.log](results/E003-prospect.log),
[results/E003-prospect-hunt.log](results/E003-prospect-hunt.log).

| Setting | Lone +x | Its two plain rivals | The pair of +x | Lone plain |
|---|---|---|---|---|
| `prospect=0.5` | 32.7 | 33.0 / 31.9 | 32.8 / 31.6 | 33.3 |
| `prospect=1` | 32.7 | 32.6 / 32.3 | 33.0 / 32.0 | 32.3 |
| `prospect=2` | 31.5 | 32.2 / 34.0 | 32.1 / 32.6 | 32.7 |
| `prospect=1,hunt=0.5` | 31.6 | 33.2 / 32.7 | 33.4 / 30.7 | 33.6 |

No setting is ahead anywhere. At 0.5 and 1 both line-ups are level. At 2
and with the hunt added the lone +x seat is behind a third by 1.8 and
1.7, about three standard errors (a little under two from an even share
of about 32.5 once draws are counted), and the lone plain seat is level.

**Item 13b again, on the whole-turn default** (14 December, build
2c3416d; the same commands, appended to the same two logs; headings
saying `+dirty` are the logs themselves being appended to, no code
changed). 6,000 games a line-up in four parts, ± 0.6 a seat, an even
seat about 32.5.

| Setting | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `prospect=0.5` | 32.5 | 33.5 / 31.3 | 33.1 / 31.3 | 33.1 |
| `prospect=1` | 31.4 | 33.6 / 31.9 | 32.2 / 32.5 | 32.9 |
| `prospect=2` | 31.7 | 33.0 / 32.5 | 31.3 / 32.2 | 33.6 |
| `prospect=1,hunt=0.5` | 31.5 | 32.7 / 33.3 | 32.1 / 32.2 | 33.3 |

No setting is ahead. The lone +x seat is level at 0.5 and 0.8 to 1.1
under even at the other three (under two standard errors each).

**Item 14** — the two positions played out by `ai+r,ai+r` at 64
rollouts and four turns ahead, 10,000 games each, on the mended `--from`
(binary built from caa0929; 20 minutes for the two). Raw lines:
[results/E003-positions-64.log](results/E003-positions-64.log). The
16-rollout column is the laptop's, from findings 1 and 2 above.

| Position | Red wins, 64 rollouts | Blue wins, 64 rollouts | Red / Blue at 16 rollouts |
|---|---|---|---|
| `behind-1150` (Red to move, the AI choosing) | 32.5 ± 0.5 | 63.5 | 31.7 / 64.1 |
| `behind-1279` (after the win; Blue to finish) | 15.6 ± 0.4 | 82.2 | 12.3 / 85.6 |

At 1150 the stronger players give the same as the weaker: Red about 32%.
At 1279 Red wins 15.6% against 12.3%: Blue finishes the Titan a little
less often with more rollouts, not more.

## Verdict
(none yet)

## What this changes in the plan
- Played-out positions (`--from`) do tell positions apart (12% to 32% to
  a lone-Titan check at 0%), so they can carry the benchmark (E011).
- The attack on the bait is not, by itself, the lesson: holding was
  worse. The lesson is what a "won" battle can leave. Next here: at
  1150, play the battle many times, sort the wins by what the Titan's
  legion keeps, and play each kind out; then make the planner charge an
  attack by its Titan for the bad remnants in proportion.
- `titan_keeps` and `hunt`/`prospect` still need whole-game trials (big
  machine, items 12 to 13b); one lost position cannot judge them.
