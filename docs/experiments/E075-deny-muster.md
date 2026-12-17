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
