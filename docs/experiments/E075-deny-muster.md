# E075 — denying the defender's muster

**Question (from play, 17 December).** Does the battle AI try to stop the defender mustering in
round 4, and how does it score that muster?

**As it is.** Only through the playouts: they are played under the rules, so a placement after which
the set is broken by round 3 scores better because the creature never comes, and one that comes and
is killed adds its points. The one-move evaluation, which builds the placements and picks every
strike, has no term for it: a strike at the creature that makes up the number is worth what a
strike at any creature of that worth is.

**Measured (laptop).** Jungle, three Trolls, two Rangers, two Lions on three Cyclops and two Ogres;
three Cyclops muster a Behemoth. 100 battles each, deep defender:

| attacker | defender reinforced | attacker wins |
|---|---|---|
| deep, muster possible | 54% | 65% |
| deep, no muster to be had | 0% | 88% |
| one-move (fast), muster possible | 95% | 15% |
| deep, `deny=0.5` | 37% | 74% |
| deep, `deny=1` | 40% | 71% |

In rounds 1 to 3 of 16 battles the deep attacker struck at Cyclops 76 times and at Ogres 77 with
the muster to be had, 59 and 52 without: more strikes (it hurries), the same aim.

**Setting.** `BattleWeights::deny` (`--xw deny=`, in games `--x battle_deny=`), off at 0: a kill that
leaves the defender unable to muster in round 4 is also worth that share of the creature denied.
One battle, 100 fights a line: suggestive, not shown.

## Big run

Second machine, 17 December, build `facf904`, 192 threads. In games: `tools/trial.sh`, three
players, `ai+r+h`, 6,000 games a line-up. A share is ± 0.61 (even is about 32.5); the margin is the
lone new seat's share less the lone old seat's, ± 0.86.

| setting | lone new seat | lone old seat | margin | seconds |
|---|---|---|---|---|
| `battle_deny=0.5` | 34.0 | 32.5 | +1.6 | 837 |
| `battle_deny=1` | 33.5 | 31.4 | +2.0 | 828 |

0.5 is level (1.8 standard errors); 1 is at 2.4. The two are level with each other.

In battles alone (1,800 each way round over 300 scenarios, 12 s), `deny=0.5` is **behind**: -1.4%
wins ± 0.4, -11.7 outcome score ± 3.3. `deny=1` was not asked for there. The battles alone have no
stakes; in the games the battle players are told what each creature is worth to the game.

Logs: `results/E075-deny-05.log`, `E075-deny-10.log`, `E075-battles.log`.

## Verdict (17 December, laptop)

Not on. In games both strengths lean ahead (+1.6, +2.0; together about +1.8 +- 0.61), but in
battles alone 0.5 is behind by 3.5 standard errors (-1.4% of battles). The two disagree, and the
games' margin is of the size a second run has halved before (E067, E068). A confirmation in games at
12,000 and a smaller weight are queued as E076.
