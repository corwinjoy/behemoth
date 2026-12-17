# E066 — a side that cannot win goes down fighting

**From play (16 December).** A defender's last Cyclops, attacked by Gorgons that stood back and
shot, kept away and was shot dead without striking a blow. Seen in several battles against
rangestrikers.

**Reproduced (laptop).** `battle_lab --attacker shy` is a new attacker that stands back and shoots
and never closes; `--stakes A,D` tells the battle players each creature is worth A (attacker) or
D (defender) times its points to the game, as a real game does. Lone Cyclops against three
Gorgons (Plains) and against three Gorgons and a Behemoth (Brush), 10 battles each:

| defender | never struck a blow |
|---|---|
| as it is, no stakes | 4 of 10 (Plains), 4 of 10 (Brush) |
| as it is, its creature worth 5 times its points | 10 of 10, 10 of 10 |
| with `wounds=0.3`, the same stakes | 2 of 10, 3 of 10 |

**Why.** Every placement the planner considers is built by an evaluation that will not walk a
creature into a blow it does not survive, and the more the creature is worth to the game the less
it will: with much at stake the charge is never even a candidate (two candidates, run and stay,
both -69.0 in the playouts). Rangestrikes in the enemy's turn are not in that evaluation, so the
corner looks safe.

**Setting.** `BattleWeights::wounds` (`--xw wounds=`, in games `--x battle_wounds=`), off at 0. With
it (a) one more candidate placement in which each creature goes where it can do most harm now,
whatever becomes of it, and (b) in a playout's score, that share of the value of the hits left on
the enemy's survivors, which breaks the tie between ways of losing in favour of the one that
fought. Wounds heal after a battle, so the credit is small by design.

**Not this.** Counting rangestrikers as a threat everywhere (tried first) made the Cyclops run
further. Rangers cannot stand off a Cyclops on open ground: their range is four hexes counting both
ends, exactly what a Cyclops covers to reach them; against two Rangers the lone Cyclops does close
and strike (0 of 10 never struck), and loses.

## Laptop check (17 December)

Against the standard battle AI on the sampled suite, 600 battles each way round: `wounds=0.3`
-0.8% of battles (s.e. 0.7), outcome +4.7 (s.e. 6.8); `wounds=0.1` -0.8% (0.7), +2.8 (6.7). Level
in battles without stakes, as expected of a change that mostly acts when the battle is lost; the
games (E066 on the big machines) are where stakes are in play.

## Big run

Second machine, 17 December, build `6578b20`, 192 threads. In games: `tools/trial.sh`, three
players, `ai+r+h`, 6,000 games a line-up. A share is ± 0.61 (even is about 32.5); the margin is the
lone new seat's share less the lone old seat's, ± 0.86.

| setting | lone new seat | lone old seat | margin | seconds |
|---|---|---|---|---|
| `battle_wounds=0.1` | 33.6 | 31.8 | +1.9 | 807 |
| `battle_wounds=0.3` | 34.1 | 31.9 | +2.2 | 801 |

The margins are 2.2 and 2.5 standard errors; the two settings are level with each other.

In battles alone (1,800 each way round over 300 scenarios, 12 s), `wounds=0.3`: -0.3% wins ± 0.4,
+7.7 outcome score ± 4.2: level.

Logs: `results/E066-wounds-01.log`, `E066-wounds-03.log`, `E066-battles.log`.

## Verdict (17 December, laptop)

On at 0.3. Two settings, each ahead by about two standard errors (+1.9, +2.2) and level with each
other; together 12,000 games a line-up, about +2.0 +- 0.61. Level in battles alone, as on the
laptop: the gain is in games, where creatures have stakes and the planner would not send one in.
Same-play check passed (8 fixed games, the new default against `battle_wounds=0.3` on the old binary).
