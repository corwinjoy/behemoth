# E014 — reports from play (13 December game)

Status: open. Four of the AI's choices questioned by the user while playing Blue against two AIs,
each looked into with the position saved in `tests/positions/play-1213/` (the game to turn 37 is
`tests/games/play-1213-turn37.behemoth`).

## 1. A first Gargoyle before a third Ogre (`muster-500`)

Ogre, Ogre, Troll in a Tower: the AI mustered a Gargoyle. Cause: musters were scored by the
creature's own worth (a Gargoyle 15, it flies; an Ogre 12) plus half a point for each one held.

Change (on, `muster_set` 0.25): in a Tower a muster that makes up the number for a step of a muster
tree counts for a quarter of what the step leads to. A first form applied everywhere took a third
Centaur before a Lion and a third Ogre before a Troll, and the old rule's seat won 44% of 200
games against it; outside a Tower the higher creature on offer stays the choice.

Trial, planner alone, the old rule (`--x muster_set=0`) as +x, 3,000 games a line-up (+-0.9):
lone +x 32.5 (plain 31.7, 33.8); two +x 32.5, 31.9, lone plain 33.2. Level. Unit test:
"muster: a third of a kind before a first Gargoyle".

## 2. Green's attack on 106, and the Angel taken from its Titan (`play-1213-turn37`, move 678)

Cyclops x2, Ranger x4 attacked Cyclops x3, Gargoyle x2, Gorgon x2 in brush and lost everything,
with the Angel summoned from the Titan's legion next door; Red's remnant then attacked that
legion (Gorgon, Titan, Troll, Troll) and left the Titan alone.

- The attack: the estimate was 0.88 to win. The same battle played 300 times by the battle AI on
  both sides: attacker wins 93.7% (fast players), 93.0% (deep). By the AI's own play it was a good
  attack that met its bad tail.
- The summons is the mistake: it took the Titan's legion from five to four with an enemy legion a
  land away. `titan_keeps` (E003; removed in the cleanup as level in self-play, where nobody
  punishes it) is back and on at 5: the Titan's legion keeps its Angel unless five stay.
  ponytail: by height alone; "an enemy can reach it" would be the truer test.

## 3. The legion in the Tower as a blocker (`block-100`)

The AI moved Cyclops, Cyclops, Gargoyle out of Tower 100; the user would have left it there to
stand in the way of Red's Ogre, Ogre, Ranger, Ranger, Warbear, Warbear in 41.

`block` (off): staying is credited with the fall in what each enemy legion could muster next turn
with this land a battle and no longer a way through. Here it comes to nothing (120 with and
without, summed over the six rolls): what the Tower shuts off is more than one turn away. Open:
a measure over two turns, or of the Tower's teleport.

## 4. Both Warbears lost taking the Tower (`tower-battle`)

Red's legion took the Tower from the user and lost both Warbears doing it. `recruiter` (off):
in battle a creature is worth, to its owner and to the enemy, the musters its legion would lose
with it (its share of the ladder: a Warbear of two is half a Unicorn and half a Giant), and the
first of a kind above the first rank the kind itself (one Warbear musters another).

The battle forced (Blue stands and fights), 60 games each, Warbears Red has left after it:

| recruiter=1 for | none left | one | both | mean |
|---|---|---|---|---|
| nobody | 13 | 30 | 17 | 1.07 |
| the attacker | 0 | 19 | 40 | 1.67 (and one battle lost) |
| the defender | 21 | 33 | 6 | 0.75 |
| both | 4 | 22 | 34 | 1.50 |

Both halves work: the attacker shields them, the defender goes for them. Left to itself the AI
playing Blue flees this battle (48 of 48), which is why self-play never showed the loss.
Whole-game trials are in the big machine's queue.

## 5. A full legion split before an attack (`split-1`)

Ranger x4, Troll x3 in land 1, Green's Lion, Lion, Minotaur, Ranger shut in next door: the AI
split off Troll, Troll and attacked with five. `split_check` (off) plays the rule's split out
against not splitting: it still split, 12 times of 12.

Played out between AIs, 400 games each (+-1.5): Blue wins 10.5% after the split, 8.8% staying
whole (Red 73.8 and 77.5). No difference to be seen, in a position Blue is losing either way;
as with the bait (E003), playouts between AIs cannot say what a person would make of it.

## Big run

14 December, 192 threads, build 2c3416d (the first log's heading says
`+dirty`: a stray line in a results log in that checkout, no code
changed). `tools/trial.sh NAME "x" 6000 ai+r+h`, four parts, ± 0.6 a
seat at 6,000 games, an even seat about 32.5. Logs:
`results/E014-recruiter-1.log`, `-recruiter-05.log`, `-recruiter-2.log`,
`E014-keeps-off.log`, `E014-muster-off.log`.

| Setting (+x) | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `recruiter=0.5` | 30.6 | 34.2 / 32.9 | not played (behind) | |
| `recruiter=1` | 26.1 (1,500 games, ± 1.2; stopped as behind) | 36.4 / 34.7 | not played | |
| `recruiter=2` | 19.3 (1,500 games, ± 1.2; stopped as behind) | 39.3 / 38.3 | not played | |
| `titan_keeps=0` (the old behaviour) | 32.3 | 31.6 / 33.4 | 32.5 / 32.0 | 33.3 |
| `muster_set=0` (the old rule) | 32.6 | 32.5 / 32.3 | 32.0 / 32.1 | 33.2 |

`recruiter` is behind at every weight, the more the higher. With
`titan_keeps` and `muster_set` the old behaviour as +x is not ahead in
either line-up.

## After the big run (14 December, laptop)

**`recruiter` with each side's total kept.** The value only moved between a side's creatures
(each side's stakes scaled back to their sum before it): in the forced Tower battle the attacker
kept 1.20 Warbears against 0.92 (60 seeds, 7 battles lost against 6), and in whole games it was
as far behind as before: lone +x 26.1 at `recruiter=1` (1,000 games, `ai+r+h`). So the loss is
not the player being shy of every battle; what it is is not known. The change was taken out
again; `recruiter` stays off.

## 6. A Tower left for the Brush (`play-1214/tower-200`)

Centaur, Centaur in Tower 200, a roll of 1: the AI moved to the Brush. The planner scores that
below staying (-2.1) and puts the attack on Ogre, Ogre in 6 first (19.1; 88% to win, counting on
the Angel); the lookahead took the Brush on +22 +-19 thousandths from 16 rollouts. The same
fault as at the mined positions (E012): the planner overruled on little. `doubt`, the plain
cure, is behind in whole games. Open.

The user would not attack: the win needs the Angel, and an Angel in a legion of three is a
prize. `angel_into` (off): no Angel is summoned into an attacking legion of fewer creatures than
this, and the planner's estimate of such an attack leaves the Angel out (the rollouts' battles
still count on it). At 4: the attack forced, 40 seeds, won 25 with no Angel in the legion
(34 won without the setting, 31 of them with the Angel there); the planner's score for the
attack falls from 19.1 to 5.1.

## 7. Fleeing a Titan's legion (`play-1214/flee-36`)

Blue's Cyclops, Gargoyle x2, Titan, Warlock x2 attacks Ogre x3, Troll in the Marsh at 36; the AI
fled. The user fought, killed both Gargoyles and a Warlock and mustered a Troll in round 4.

- The battle between AIs (`battle_lab`, deep against deep, `reinforce=troll`, 80 seeds): the
  attacker always wins and loses 1.74 creatures on average (none 3, one 27, two 39, three 10,
  four 1); both Gargoyles and a Warlock, or better, 11 times of 80. Over by round 3 in 52 of 80:
  the defender seldom lasts to its Troll (mean points 56.5 of 68 over 200 battles).
- The game played out (`ai+r` x3, 400 games each, +-2.2): Green wins 27.0% after fleeing and
  23.8% after fighting; Blue 52.5% and 55.2%. Not better between AIs, which neither fight the
  battle as the user did nor go after a thinned Titan's legion later.
- `titan_dent` (off): `should_flee` counts value destroyed in an attacker that holds a Titan
  this much more. At 1 and above the AI stands here in 3 tries of 5 (0 of 5 without).

Both settings are queued for whole-game trials.

**`angel_into` remade** (14 December, at the user's word: the height rule is too crude, and an
Angel into a short Titan's legion is good). Now a share: the Angel is not summoned if the
legion, as it is alive in the battle and with the Angel, stands to lose more than this share of
its worth to the enemies in reach of the land (the planner's `exposure`); the planner asks the
same of what the estimate leaves, and then estimates the attack without the Angel. Never the
Titan's legion. At Tower 200 it changes nothing at any share: no enemy legion reaches land 6 on
any roll of the next turn, so by one turn's reach the Angel there is safe. What the user fears
is the turns after; the measure does not see them (the same limit as `block`). It does change
play elsewhere (40 planner games on one seed differ at 0.2). The numbers above for
`angel_into=4` are the height rule's, which is gone.

**`titan_dent=2` in whole games** (laptop, `ai+r+h`, 1,000 games a line-up, +-1.5; the user's
point: one battle shows little, standing every time whittles the Titan's legion down): lone +x
32.7 (plain 33.3, 31.6); pair of +x 33.3, 33.1, lone plain 30.6. Level, the plain seat a little
under when outnumbered; it costs nothing. The big run decides. Nothing in the AI yet goes after
the thinned legion, so the gain a person would take from it is not in these numbers.

**Second block** (14 December, build 9f74698; `titan_dent` and
`angel_into`, sections 6 and 7). `tools/trial.sh NAME "x" 6000 ai+r+h`,
four parts, ± 0.6 a seat, an even seat about 32.5. Logs:
`results/E014-dent-1.log`, `-dent-2.log`, `E014-angel-4.log`, `-angel-5.log`.

| Setting (+x) | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `titan_dent=1` | 32.6 | 32.5 / 31.9 | 33.3 / 32.0 | 31.8 |
| `titan_dent=2` | 34.0 | 31.6 / 31.9 | 33.4 / 32.7 | 31.2 |
| `angel_into=4` | 33.0 | 32.3 / 32.1 | 32.1 / 32.8 | 32.3 |
| `angel_into=5` | 32.1 | 32.2 / 33.1 | 32.8 / 31.4 | 33.2 |

`titan_dent=2`: the lone +x seat is 1.5 over even (two and a half
standard errors) and the lone plain seat 1.3 under (two). The other
three are within two standard errors of even in every seat.

The `angel_into` rows are the height rule's, as build 9f74698 had it, before it was remade as a share.

## 8. 14 December: two defaults on, and the plan for the big machine

`titan_dent=2` and `ground=0.6` are on by default, at the user's word, on the second block and
E004's rerun (lone +x 34.0 / 33.8, lone plain 31.2 / 31.5); never tried together. On the laptop:
unit tests and the GUI self-test pass; the ten-position benchmark is 52% with them and 55%
without (8 samples a position: level). At `tower-200` the standard player now holds the two
Centaurs in 7 turns of 12, attacks in 3 and takes the Brush in 2.

Queued (BIG_MACHINE.md, "14 December plan"): A, the old behaviour as +x; B, the user's three
positions played out arm by arm (Tower 200, Tower 100 as a blocker, the flee in 36); C, the
Angel rule at three shares, to be deleted if level; D, `hunt` again and `hunt_angel` (new, off:
the hunt's credit for an enemy legion that holds an Angel and would lose); E, whether a deeper
lookahead still leaves Tower 200; F, held: the battle model fitted again once the passive
defender is mended.

Open, for the laptop: the defender that does not last to its reinforcement; reach over two
turns (blocker, trap, Angel as bait).

### Third block

14 December, 192 threads, the binary built from 0aadb58 throughout (log
headings after 11:20 name later commits: pulled, not rebuilt).
`tools/trial.sh NAME "x" 6000 ai+r+h`, four parts, ± 0.6 a seat at
6,000 games, an even seat about 32.5.

**A. The two new defaults**, the old behaviour as +x. Logs:
`results/E014-dent-ground-off.log`, `E014-dent-off.log`, `E006-ground-off.log`.

| Setting (+x) | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `titan_dent=0,ground=0` | 29.9 (3,000 games, ± 0.9; stopped as behind) | 33.2 / 33.8 | not played | |
| `titan_dent=0` | 30.8 | 32.9 / 34.0 | 31.9 / 30.9 (4,500 games; stopped as behind) | 34.9 |
| `ground=0` | 31.3 | 33.2 / 32.9 | 31.5 / 33.0 | 32.9 |

The old behaviour is behind in all three: both off most, `titan_dent`
off in both line-ups, `ground` off by 1.2 as the lone seat (two standard
errors) and level in the pair.

**B. The user's positions played out** (`ai+r` in every seat, 3,000
games an arm; the mover's share of wins, ± 0.8 for Green, ± 0.45 for
Blue at block-100; [results/E014-positions.log](results/E014-positions.log)).
No move came back as unknown.

| Position (mover) | Turn | Mover wins |
|---|---|---|
| tower-200 (Green) | The two Centaurs held (the user's) | 27.3 |
| | Attack on 6 | 33.9 |
| | To the Brush at 10 | 30.5 |
| | To the Marsh at 108 | 27.8 |
| block-100 (Blue) | The legion held in the Tower (the user's) | 6.3 |
| | To 142 (the AI's) | 7.5 |
| | To 4 | 6.8 |
| | Attack on 41 | 6.0 |
| flee-36 (Green) | Flee | 26.9 |
| | Stand and fight | 25.9 |

Between AIs: at Tower 200 the attack is 6.6 over holding and the Brush
3.2 over (a difference there is ± 1.2); at Tower 100 the four are within
1.5 of each other (a difference is ± 0.6), the move to 142 highest;
fleeing and fighting at 36 are level.

**E. Does a deeper lookahead still leave Tower 200?** The turn made 48
times (same log):

| Player | Centaurs held | To the Brush at 10 | Attack on 6 |
|---|---|---|---|
| Standard (`ai+r`) | 33 | 6 | 9 |
| `--strong --rollouts 64 --horizon 4` | 17 | 31 | 0 |

**C. The Angel rule as a share** (`results/E014-angel-share.log`; 6,000
games a line-up, ± 0.6):

| Setting (+x) | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `angel_into=0.0001` | 31.6 | 32.0 / 34.1 | 32.2 / 31.0 | 33.7 |
| `angel_into=0.2` | 32.2 | 32.7 / 32.4 | 32.8 / 31.2 | 33.8 |
| `angel_into=0.5` | 32.6 | 32.1 / 32.5 | 31.5 / 32.7 | 33.2 |

No share is ahead. The lone plain seat is 1.2 and 1.3 over even at
0.0001 and 0.2 (two standard errors); every other seat is within two.

**D. The hunt** (`results/E014-hunt.log`, `E014-hunt-angel.log`,
`E014-hunt-both.log`; 6,000 games a line-up, +- 0.6 a seat):

| +x setting | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `hunt=0.5` | 32.6 | 31.6 / 33.2 | 33.3 / 31.6 | 32.6 |
| `hunt_angel=0.5` | 31.6 | 32.5 / 33.0 | 31.5 / 32.8 | 33.5 |
| `hunt_angel=1` | 31.6 | 32.6 / 33.3 | 31.9 / 32.4 | 33.4 |
| `hunt=0.5,hunt_angel=1` | 32.5 | 31.6 / 33.6 | 31.9 / 32.3 | 33.7 |

No lone +x seat is over an even 32.5; with `hunt_angel` the lone plain seat is
0.9 to 1.2 over it, under two standard errors each.

**F. The battle model refitted** (at the user's word, without waiting for a
laptop commit): 417,764 setups from 30,000 `model` games, each fought eight
times by the fast battle player of 0aadb58 (3,342,112 battles), one setup in
ten held out. Class shares 1.588 and 74.1%; the regression refitted 1.026 and
83.5%; the network (2 x 64) 0.920 and 84.8%. The shipped network was not
scored on these battles. The generated file names the date, the battles and
the commit in its heading, and is on branch `refit` (95df08e), not on `main`;
it builds and the tests pass. No whole-game trial of it has been run.

**The shipped model on the same held-out battles** (`train/battle_score.py
train/data/battles/fast8.tsv.npz FILE.inc ...`; 334,216 battles, the one
setup in ten the fit holds out; the script's forward pass is held to each
file's own check rows, and gives the refit the 0.9198 the fit printed):

| Model | 8-class log-loss | Result accuracy |
|---|---|---|
| Shipped (`main`, fitted at fb4c0c2) | 0.9628 +- 0.0017 | 83.7% |
| Refit (branch `refit`, 95df08e) | 0.9198 +- 0.0017 | 84.8% |

The shipped model is 0.043 worse in log-loss and 1.1 points in accuracy: more
than the 0.01 the queue names.

**The refit in whole games** (`battle_model=1` as +x; build 40b59bb;
`results/E014-refit.log`, 6,000 games a line-up, +- 0.6 a seat;
`results/E014-refit-model.log`, stopped by `tools/trial.sh` as behind after
15,000 of 20,000 games, +- 0.38, the second line-up not played):

| Base player | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `ai+r+h` (the refit inside the rollouts) | 32.6 | 31.8 / 33.0 | 32.8 / 32.9 | 31.9 |
| `model+r` (the refit in every estimate) | 31.0 | 33.0 / 33.6 | not played | |

On the real player every seat is within one standard error of an even 32.5.
On the quick player the lone +x seat is 1.5 under it, four standard errors.

**G. The Angel rule with reach over two turns** (`results/E014-reach2-angel.log`;
build 566d0b9, 6,000 games a line-up, +- 0.6 a seat):

| +x setting | Lone +x | Two plain | Pair of +x | Lone plain |
|---|---|---|---|---|
| `angel_into=0.2,reach2=0.5` | 31.1 | 32.8 / 33.3 | 32.1 / 31.3 | 33.9 |

The lone +x seat is 1.4 under an even 32.5 and the lone plain seat 1.4 over it,
each 2.3 standard errors.

## 9. Reach over two turns (`reach2`, off)

The blocker (3), the Angel as bait (6) and a trap all came to nothing because an enemy's reach
was its next roll only. `reach2`: the chance an enemy comes onto a land counts this share of
the chance that it does so the move after, having first gone (or stayed) where that is
likeliest. It enters the risk to every legion (so also `angel_into`), and `block` counts what
the enemy could muster in two moves. Nobody else is taken to move in between. No cost in time
(160 planner games: 53 s with, 57 s without).

Planner's scores, Tower 200 (the two Centaurs; staying is 0):

| Setting | Attack on 6 | Marsh | Brush |
|---|---|---|---|
| none | 20.1 | 0.7 | 0.0 |
| `reach2=1` | 17.5 | -2.4 | -10.6 |
| `angel_into=0.2` | 20.1 | 0.7 | 0.0 |
| `angel_into=0.2,reach2=0.5` | 2.6 | -0.9 | -6.2 |
| `angel_into=0.2,reach2=1` | 1.9 | -2.4 | -10.6 |

With it the Brush and the Marsh are worse than staying, and the Angel rule at last sees the
legion of three as a target: the attack that needs the Angel falls to little more than staying.
The user's caution: an Angel in danger can mostly be summoned away in time, so the rule may
still be wrong to refuse it; the whole-game trials say.

Tower 100 as a blocker: no change. `block=1` is worth 2.5 to staying with and without
`reach2`, against 21.5 for the move to the Swamp at 142 (a muster); the standard player moves
the legion in 12 turns of 12 at `block` 1 and 3. By this measure the Tower shuts Red's legion in
41 off very little, in one move or two. The position played out (plan, item B) says whether
holding is better all the same.

**In whole games (laptop, 14 December)**, `reach2` in the risk to every legion:

| Setting, player | Lone +x | Pair of +x | Lone plain | Games a line-up |
|---|---|---|---|---|
| `reach2=0.5`, planner alone | 25.5 | 27.3 / 28.6 | 42.4 | 2,000 (± 1.05) |
| `reach2=1`, planner alone | 19.4 | | | 2,000 |
| `reach2=0.5`, `ai+r+h` | 29.5 | 32.5 / 33.1 | 32.3 | 1,000 (± 1.5) |

Far behind for the planner, two standard errors behind as the lone seat of the full player: a
legion that fears what may come in two moves gives up too much. So `reach2` no longer enters
the general risk (the Brush and Marsh rows of the table above are that form's, now gone); it
is kept in `angel_into` and `block` alone, where it changes nothing unless one of them is on.

## 10. After the third block (14 December, laptop)

- **The two defaults hold**: the old behaviour is behind as +x, both off most (29.9).
- **The Angel rule, `reach2` and `hunt_angel` are deleted.** `angel_into` was ahead at no share
  (31.6 / 32.2 / 32.6) and behind with `reach2` (31.1); `hunt_angel` 31.6 at both weights. Whether to
  summon is left to the battle and the lookahead. `block` keeps its one-move form, off.
- **Tower 200 between AIs: the attack that needs the Angel is the best turn** (33.9 against 27.3
  for holding, 30.5 for the Brush), so the planner's 20.1 for it was right and the caution about
  the Angel in a legion of three is not borne out by this AI's play. The standard player, which
  mostly holds (33 of 48), and the strong one, which mostly takes the Brush (31 of 48) and never
  attacks, both miss it: a benchmark position.
- **Tower 100 and the flee in 36: level** between AIs, whichever way.
- **`hunt=0.5` is level** (32.6) on top of `titan_dent`: nothing yet gains from a thinned Titan's legion.
- **The refit** (branch `refit`) is not measured against the shipped model; queued.
