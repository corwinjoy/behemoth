# E047 — the form of the battle player: three ideas from the literature

Branch `selfplay`. The queue entry is in `BIG_MACHINE.md`.

E038 and E043 say the battle player's budget and its weights are not what limit it. A search of
what is written on placing many units at once (Churchill and Buro's Portfolio Greedy Search,
2013; Justesen and others' Online Evolutionary Planning, 2018; Moraes and Lelis's asymmetric
abstractions, 2018; the battle code of Colossus and of Wesnoth) gave these to try first:

1. go over a finished placement again, one creature at a time, with the others where they
   ended up (the hill-climbing that PGS and OEP have in common);
2. stop each playout after a round or two and score the position (OEP found one-turn rollouts
   best);
3. have the playouts played by something better than the one-ply player (what a learned
   evaluation would amount to) - here, as a diagnostic, by players that plan by playouts of
   their own.

## First looks (laptop, 16 December)

The deep player with the change against the deep player without, 600 battles each way round
over the 300 battles of `tests/scenarios/sampled.txt` (`battle_lab --batch 2 --compare`); the
edge is the changed player's.

| Change | Edge in wins, % | s.e. | Edge in outcome score | s.e. |
|---|---|---|---|---|
| placements gone over once more | -0.1 | 0.8 | -5.7 | 7.6 |
| placements gone over three times more | 0.0 | 0.8 | -2.7 | 7.7 |
| playouts stop after 1 round | -1.7 | 0.9 | -29.8 | 8.6 |
| playouts stop after 2 rounds | -0.3 | 0.9 | -4.2 | 7.8 |
| playouts stop after 3 rounds | -0.9 | 0.9 | -12.9 | 8.6 |
| playouts played by planning players (`--x-nested 1`), both with 4 outer playouts | +1.5 | 0.9 | +12.6 | 9.0 |

Going over the placements changes nothing and short playouts are level or behind: both removed
from the code. Playouts by planning players are on the ahead side at many times the cost; the
big machine measures that one properly (it is a ceiling for a learned evaluation, not a player).

The one-ply player is 8.7% of battles behind the deep one (E038) and nothing tried since is
worth 2%: on battles taken from games, most are decided by who meets whom.

## A person's battles against the playouts (laptop, 16 December)

`game_sim --battles FILE.behemoth` (new) sets every battle of a saved game against 64 playouts
of it by the deep battle player on both sides. The margin is the value the attacker has left
less the defender's, from the person's side. The person's ten battles in `saves/Ethan1.behemoth`
(Blue):

| Move | Battle | Played | Playouts | Playouts as good |
|---|---|---|---|---|
| 195 | Red Cyclops, Gargoyle x2 on Blue the same | -18 | -1 +- 22 | 89% |
| 492 | Blue Titan, Minotaur x2, Ranger x3, Unicorn on Red Angel, Cyclops x3, Gorgon x2 | 56 | 32 +- 34 | 34% |
| 572 | Red Troll x3 on Blue Titan, Angel x2, Minotaur, Ranger | 92 | 93 +- 12 | 67% |
| 640 | Blue Guardian, Ranger x4 on Red Centaur x3 | 88 | 76 +- 9 | 28% |
| 789 | Blue Angel, Guardian, Ranger x4 on Red Gargoyle x3, Gorgon x4 | 0 | 32 +- 35 | 89% |
| 860 | Red Gargoyle, Gorgon x3, Ranger on Blue Angel, Guardian | -64 | -56 +- 10 | 86% |
| 920 | Blue Dragon x2, Minotaur x2, Ogre, Troll on Red Cyclops x2 | 98 | 107 +- 8 | 100% |
| 1124 | Red Cyclops x2, Gargoyle, Gorgon x2 on Blue Guardian, Lion x3, Warbear x2 | -30 | -30 +- 20 | 53% |
| 1268 | Red Titan, Cyclops x2, Gorgon x3 on Blue Guardian, Ranger x3, Wyvern | -8 | -63 +- 22 | 3% |
| 1386 | Red Cyclops x2, Gorgon x2 on Blue Lion x3, Minotaur x2, Ranger | -12 | -18 +- 24 | 42% |

(The played margin is taken one action before the battle's end, so the last creature killed
still counts.) In nine of ten the person is inside what the battle player does with the same
creatures. The tenth is a defence against a Titan's legion (as the Marsh battle of 14 December
was, E036): the person lost but killed both Cyclops and all three Gorgons, 90 of the legion's
122; the deep defender kills 59 on average. The person stood back for a round and then came
on together, two creatures to each of the forward enemies.

That battle 200 times in `battle_lab`, deep attacker, value the attacker loses: deep defender
59.4; without fear of what the enemy reaches (`--xw threat=0`) 49.0; one-ply defender 52.4;
100 times with 4 playouts: 57.8, and with playouts by planning players (`--x-nested 1`, `2`)
55.0 and 58.4. Nothing tried finds what the person did - or the person had the dice: it is one
battle.

## Ganging up (laptop, 16 December)

What the person did in 134 was to bring two creatures to each forward enemy. The greedy
placements send each creature where it likes best; `focus` (off) adds one placement for each
enemy creature on the field, built so that as many as can be strike that one (each that can
counts W times the target's worth while the placement is built; the playouts then judge it
like any other). 600 battles each way against the deep player as it is:

| W | Edge in wins, % | s.e. | Edge in outcome score | s.e. |
|---|---|---|---|---|
| 0.3 | +1.1 | 0.5 | +9.8 | 5.0 |
| 1 | +1.1 | 0.6 | +9.0 | 5.7 |

Two standard errors on both measures, for about a fifth more time. On the 134 battle itself
the defender does no better with it (the attacker loses 58.3 with W = 0.3, 59.4 without, 200
battles each). The big machine measures it properly and in whole games (E050).

## Big run: playouts by planning players (first machine, 16 December)

192 threads, 16:31 to 16:34, binary built at ac81303 (tests passed);
`battle_lab --compare --suite tests/scenarios/sampled.txt --attacker deep+x --defender deep`
over 300 scenarios, both players with the same `--samples`. The edge is the `+x` player's.
No run came near the hour and a half, so no `--batch` was lowered. Log
`results/E047-nested.log`.

| Run | Battles each way | Edge in wins, % | s.e. | Edge in outcome score | s.e. | Seconds |
|---|---|---|---|---|---|---|
| `--samples 4 --x-nested 1` | 3,000 | +1.4 | 0.4 | +5.7 | 3.8 | 44 |
| `--samples 4 --x-nested 2` | 3,000 | +0.8 | 0.4 | +8.1 | 4.0 | 63 |
| `--samples 16 --x-nested 1` | 1,500 | +2.0 | 0.6 | +11.5 | 5.2 | 108 |

What it shows: playouts played by planning players are ahead in wins by 0.8 to 2.0 points (two
to three and a half standard errors) and in outcome score by one and a half to a little over
two standard errors; two inner playouts are no further ahead than one.

## Verdict (16 December, laptop)

Playouts played by planning players win 0.8 to 2.0% more battles, at many times the cost. That
is about the most a learned battle evaluation could bring, and it is too little to build one
for: `nested` is removed. Of the three ideas only ganging up (E050) is left.

## Most valuable creature first (laptop, 16 December)

The greedy placements are built in several creature orders: fastest first, most valuable
first, then random ones. Tried: most valuable first and then random orders (the fastest-first
order dropped), and most valuable first alone. 600 battles each way against the player as it is:

| Player | Value first, then random | Value first alone |
|---|---|---|
| deep | -0.2% +- 0.8 | -3.0% +- 0.9 |
| one-ply | +1.2% +- 0.8 | -1.1% +- 0.8 |

The value order is already one of the orders tried, and on its own it is worse: it is having
several orders that counts, not which is first. Not kept.

## Standing off (laptop, 16 December)

The user's way of fighting: whoever moves in chooses the fight. Against creatures that cannot
strike at range, stand where none can reach you next turn, then come on together where you
choose; it works best against slower attackers. `standoff` (off) adds that placement to the
candidates: each creature counts against the placement if an enemy could come to strike it next
turn, and for it if it could itself come to strike. 600 battles each way against the deep
player as it is:

| Added | Edge in wins, % | s.e. | Edge in outcome score | s.e. |
|---|---|---|---|---|
| standing off | +0.4 | 0.3 | +3.1 | 2.6 |
| standing off and ganging up (W = 0.3) | +1.8 | 0.6 | +12.4 | 5.2 |

Together they are three standard errors ahead, the most of anything tried on the battle
player. On the two battles of the user's own (134, and the Marsh in 36) the defender does no
better with them: there the attacker has Gorgons or Warlocks, which strike at range, so there
is nowhere to stand off. E054 measures both properly and in whole games.

## E050 big run: ganging up (first machine, 16 December)

192 threads, 17:41 to 18:13, binary built at 0aad8dc (`attack_battle=1` the default; tests
passed). Battles: `battle_lab --batch 20 --compare --suite tests/scenarios/sampled.txt
--attacker deep+x --defender deep`, 6,000 battles each way over 300 scenarios; the edge is the
`+x` player's. Log `results/E050-battles.log`.

| Run | Edge in wins, % | s.e. | Edge in outcome score | s.e. | Seconds |
|---|---|---|---|---|---|
| `--x-focus 0.1` | -0.1 | 0.1 | -0.0 | 0.9 | 36 |
| `--x-focus 0.3` | +0.6 | 0.2 | +4.3 | 1.3 | 36 |
| `--x-focus 1` | +1.2 | 0.2 | +8.4 | 1.6 | 36 |
| `--x-focus 3` | +1.3 | 0.2 | +10.2 | 1.7 | 37 |
| `--x-focus 0.3 --x-candidates 24` | +0.5 | 0.2 | +6.9 | 1.7 | 39 |
| `--samples 4 --x-focus 0.3` (the games' budget) | +0.7 | 0.2 | +4.3 | 1.2 | 11 |

Whole games, 6,000 a line-up, plain seats the default, each share ± 0.6, even 32.5:

| `+x` setting | Lone `+x` seat | Lone plain seat | Seconds a part of 1,500 |
|---|---|---|---|
| `battle_focus=0.3` | 34.1 | 30.7 | 104 to 114 |
| `battle_focus=1` | 34.4 | 30.4 | 100 to 112 |

No trial with every seat plain was run on this build; E049's `rank_once=1` trial, run straight
after on the same binary, took 100 to 105 seconds a part.

What it shows: in battles the edge grows with W to about 1 and is flat from there (+1.2 and
+1.3% wins, six standard errors; nothing at 0.1), and it is there at the games' budget of 4
playouts; in whole games both settings are ahead in both line-ups (+1.6 and +1.9 as the lone
`+x` seat, 2.6 and 3.1 standard errors; the lone plain seat -1.8 and -2.1, 3.0 and 3.4).

## Verdict on E050 (16 December, laptop)

**Ganging up is on** (`BattleAiConfig::focus = 1`): +1.2% of battles at W = 1, flat from there
to 3 and nothing at 0.1; in whole games ahead in both line-ups at both weights (34.1 / 30.7 at
0.3, 34.4 / 30.4 at 1). The first change to the battle player to pay in games since the deep
player itself. Standing off (E054) is now measured on top of it.

## E054 big run: standing off on top of ganging up (first machine, 16 December)

192 threads, 18:42 to 18:57, binary built at 886e2f2 (ganging up the default at W = 1 for both
players; `rank_once` not yet the default; tests passed). The trial log's header names 7ed045c,
a later commit that was pulled but not built. Battles: `battle_lab --batch 20 --compare --suite
tests/scenarios/sampled.txt --attacker deep+x --defender deep`, 6,000 battles each way over 300
scenarios; the edge is the `+x` player's. Log `results/E054-battles.log`.

| Run | Edge in wins, % | s.e. | Edge in outcome score | s.e. | Seconds |
|---|---|---|---|---|---|
| `--x-standoff 1` | -1.0 | 0.2 | -7.3 | 1.6 | 36 |
| `--x-standoff 1 --samples 4` (the games' budget) | -0.7 | 0.2 | -7.0 | 1.5 | 10 |

Whole games, 6,000 a line-up, plain seats the default, each share ± 0.6, even 32.5:

| `+x` setting | Lone `+x` seat | Lone plain seat | Seconds a part of 1,500 |
|---|---|---|---|
| `battle_standoff=1` | 33.1 | 31.1 | 106 to 112 |

What it shows: with ganging up already on, standing off is behind in battles on both measures
at both budgets (-1.0 and -0.7% wins, four to five standard errors), where the laptop's 600
battles had it ahead; in whole games it is +0.6 as the lone `+x` seat (level) and the lone
plain seat is -1.4 (2.3 standard errors).

## Verdict on E054 (16 December, laptop)

Weighed in every battle, standing off is behind on top of ganging up (-1.0% of battles +- 0.2,
and at the games' budget), though level in whole games (33.1 / 31.1). The laptop's +1.8 was
600 battles and mostly ganging up. The idea was for enemies that cannot strike at range, and
the placement was offered against all: `standoff=2` offers it only where no enemy has a
rangestrike (E055). If that is not ahead the setting goes.

## E055 big run: `standoff=2` (first machine, 16 December)

192 threads, 19:01 to 19:15, binary built at 79ced6b (tests passed). Battles as in E054, 6,000
each way over 300 scenarios; the edge is the `+x` player's. Log `results/E055-battles.log`.

**Read this first: on this build `standoff=2` is not what the queue meant.** The condition in
`ai/battle_ai.cpp` is `config_.standoff > (ranged ? 1 : 0)`: 2 passes it whether or not an
enemy strikes at range, so 2 offers the placement in every battle (what 1 did in E054), and it
is 1 that offers it only where no enemy strikes at range. The battle figures for 2 below are
E054's to the last digit. The code was not changed here (the big machine does not change the
AI). To see the intended setting, the two battle runs were made again with `--x-standoff 1` on
the same binary; that is not in the queue, it ran beside an E048 trial (so its seconds are not
given) and is in `results/E055-battles-level-1.log`. No whole-game trial of 1 was run.

| Run | Offers the placement | Edge in wins, % | s.e. | Edge in outcome score | s.e. | Seconds |
|---|---|---|---|---|---|---|
| `--x-standoff 2` | in every battle | -1.0 | 0.2 | -7.3 | 1.6 | 37 |
| `--x-standoff 2 --samples 4` | in every battle | -0.7 | 0.2 | -7.0 | 1.5 | 10 |
| `--x-standoff 1` | only where no enemy strikes at range | -1.0 | 0.2 | -8.0 | 1.6 | - |
| `--x-standoff 1 --samples 4` | only where no enemy strikes at range | -0.7 | 0.2 | -6.7 | 1.5 | - |

Whole games, 6,000 a line-up, plain seats the default, each share ± 0.6, even 32.5:

| `+x` setting | Lone `+x` seat | Lone plain seat | Seconds a part of 1,500 |
|---|---|---|---|
| `battle_standoff=2` (in every battle, as E054's 1) | 32.8 | 31.8 | 100 to 106 |

What it shows: the trial as queued repeated E054's setting on a build with `rank_once` on, and
is level in both line-ups (+0.3; the lone plain seat -0.7). In battles, offering the placement
only where no enemy strikes at range is behind by as much as offering it always (-1.0 and
-0.7% wins, four to five standard errors).

## Verdict on E055 (16 December, laptop)

The laptop wrote the condition the wrong way round, as the machine found; its extra run of the
intended setting settles it all the same. Offered only where no enemy strikes at range, the
stand-off placement is as far behind as offered everywhere (-1.0% of battles +- 0.2), so the
loss is in just the battles it was meant for. `standoff` is removed. What was built is a
placement by distance; the user's idea is also a matter of timing (hold a round, then come on
together), which a one-turn placement does not express.
