# E015 — why the lookahead turns down the attack at Tower 200

Status: cause found (14 December, laptop); two cures queued for the big machine.

`tests/positions/play-1214/tower-200.behemoth`: Green's Centaur, Centaur in a Tower, a roll of
1. Played out (3,000 games an arm, E014 third block) the attack on Ogre, Ogre in 6 is the best
turn: Green wins 33.9%, against 30.5% for the Brush and 27.3% holding. The planner puts it
first (20.1). The standard lookahead holds in 33 turns of 48 and the strong one takes the
Brush in 31 and never attacks.

## What the lookahead sees

Rollout gain over the attack, thousandths of standing, 128 rollouts (`--explain --horizon`):

| Turns ahead | Marsh | Brush | End the movement | Chosen |
|---|---|---|---|---|
| 1 | -16 ± 3 | -19 ± 3 | -6 ± 3 | the attack |
| 2 | -1 ± 5 | +3 ± 5 | +20 ± 4 | end |
| 3 (standard) | +12 ± 6 | +24 ± 6 | 0 ± 8 | Brush |
| 4 (strong) | +15 ± 6 | +17 ± 7 | +9 ± 6 | Brush |
| 8 | +7 ± 11 | +6 ± 11 | -13 ± 11 | the attack |

The attack is first one turn ahead, loses between two and four, and is back at eight.

- **Not the judge.** The linear estimate (`net=0`) says the same at 2 and 3 turns (Brush +22
  and +19).
- **Not the battle.** Forced, 40 seeds: won 34 (the estimate says 0.88), 32 of them with the
  Angel in the legion.
- **It is the Angel's old legion.** The Angel comes from Gargoyle, Gargoyle, Troll, Troll(, Troll)
  in 132. In the two player-turns after the attack (planner players, 40 seeds) Blue's
  Titan legion (Cyclops, Gargoyle x2, Titan, Warlock x2) attacks that legion in 20; when Green
  holds, in none (Blue's Ogres go for the Centaurs in the Tower instead, 20 of 40). With
  `sampled_battles=0`, where the rollout's battle is drawn from the model and no Angel changes
  legion, the attack is far ahead at 2 and 3 turns (the others -26 to -57 ± 5).
- **That attack costs Blue**: of the 20, its Titan legion of six is down to three or four in
  nine and not to be found in two. In the games played out the attack takes 5.0 from Blue's
  share (44.4 to 39.4) and gives Green 6.6.

So the lookahead is right about what happens and wrong about what it is worth: two to four
turns on, Green has lost a legion and Blue has not yet paid for the Titan legion it thinned
taking it. Neither judge counts a thinned Titan legion for what it turns out to cost - the
user's point about whittling a Titan's legion down, which `titan_dent` made in the flee choice
alone. (Not shown: that Blue's attack is itself a mistake, which would make it the planner's
fault as Blue.)

## Is Blue's attack a mistake? No (15 December)

`tests/positions/hand/titan-132.behemoth`: made by hand from Tower 200 after the attack went
well (Angel, Centaur, Centaur, Lion in 6; the Titan's legion with its Cyclops; Red's turn left
out), Blue to move on a 3. The planner and the lookahead send Blue's Titan legion onto
Gargoyle, Gargoyle, Troll, Troll, Troll in 16 turns of 16 (planner's score 52.2). Played out,
600 games an arm (± 1.7 for Blue, ± 2.0 for Green):

| Blue's Titan legion | Red | Blue | Green |
|---|---|---|---|
| Attacks 132 | 19.8 | 21.8 | 56.7 |
| Moves away, to 35 | 13.5 | 23.5 | 61.0 |

Level for Blue; it costs Green about four points and gives Red six. So the planner as Blue is
not at fault, and the lookahead is right that the donor's loss hurts Green: what it has wrong
is only the size, against what the attack on 6 gained. (Green stands far higher here than at
Tower 200 because the position takes the battle's best outcome.)

## Cures to try

1. **Look further.** The benchmark's eleven labelled positions (8 samples, `ai+r`): 51% at 3
   turns, 57% at 6, 59% at 8 (Tower 200: 38, 38, 62); about 1.7 and 2.2 times the time. Level
   within the noise of 88 samples: whole games decide.
2. **A judge fitted to today's play.** The network dates from 2 December, before whole-turn
   search, `ground`, `titan_dent` and `titan_keeps`: positions with a Titan legion thinned by
   defenders that stand are new to it.

## Big run

15 December, 192 threads, build dba1258 (tests pass; lone-Titan check Red 0.0%,
Blue 99.0%).

**1. Further ahead** (`results/E015-horizon.log`; `ai+r+h`, the lone +x seat
against two plain; each stopped by `tools/trial.sh` after 1,500 games as behind,
+- 1.2, so the second line-up was not played):

| +x setting | Lone +x | Two plain |
|---|---|---|
| `horizon=6` | 27.1 | 34.8 / 34.7 |
| `horizon=8` | 25.9 | 34.7 / 37.0 |

Both are more than four standard errors under an even 32.5, the longer the
further.

**1b. The same on the 90 mined positions** (`results/E015-screen.log`;
`tools/screen.py` with a fresh cache, since the player that plays the turns
out has changed since the 14 December cache; 554 turns played out, 500 games
each). The difference is paired by position, from a second pass with `-v`
that gave the same means:

| Setting | Mean worth of the turns made | Against `horizon=3` |
|---|---|---|
| `horizon=3` (as shipped) | 46.21 | |
| `horizon=6` | 46.12 | -0.09 +- 0.27 |
| `horizon=8` | 45.50 | -0.72 +- 0.36 |

`horizon=6` is level with the shipped 3 on the positions; `horizon=8` is two
standard errors under it. The worth of the turns made differs from the shipped player's in
83 and 84 of the 90 positions.

**2. The standing network fitted to today's play** (`results/E015-net.log`;
commands as queued, binary dba1258). Recorded from `ai+r` self-play: 20,000
three-player, 6,000 two-player and 6,000 four-player games (643,779 positions
from 31,079 games). The fit (10 epochs, 11 minutes on the CPU): held-out
log-loss 0.8293 against 0.9916 knowing nothing. `--check` was not run: the
shipped network's own data is not on this machine. The weights are at
`train/data/now.net` here (git-ignored, not pushed). The `+n` seats judge by
it, 6,000 games a line-up, +- 0.6 a seat:

| Line-up | `+n` (new network) | Plain (built-in) |
|---|---|---|
| One `+n` against two plain | 31.2 | 32.9 / 33.2 |
| Two `+n` against one plain | 32.0 / 31.9 | 33.7 |

The lone `+n` seat is 1.3 under an even 32.5 and the lone plain seat 1.2 over
it, each two standard errors.
