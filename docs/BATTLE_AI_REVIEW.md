# The battle AI: how it works, where it fails, and a plan

31 December 2026. Written after two games in which the AI's Titan was killed by a flier: an Angel
flown beside an attacking Titan (Marsh, land 36), and an Archangel summoned beside a defending one
(land 13). Both are in `saves/turn 73 2026-12-31T18-12-52.behemoth` (moves 1523 and 1793).

Code: `ai/battle_ai.cpp`, `ai/battle_ai.h`. Settings the game uses: `MasterAiConfig::battle` and
`MasterAiConfig::strong()` in `ai/master_ai.h`.

## 1. How it works

**One decision a maneuver.** At the start of its maneuver the player plans every move of the
maneuver at once (`plan_maneuver`), then plays the plan. Strikes are chosen one at a time
(`choose_strike`, searched two choices deep).

**Candidates.** A placement is built greedily, one creature at a time, each put on the hex the
one-ply evaluation likes best (`one_ply_plans`). Doing this in several creature orders and several
*styles* gives the candidates (`portfolio`): as the quick player would, charge, hang back, keep
away, gang up on the enemy's dearest creature, gang up on its nearest to death, and stand still.

**The one-ply evaluation** (`evaluate`) is a sum of hand-set terms:

| Term | What it sees | Weight |
|---|---|---|
| material | each side's creatures at their stakes | 1 |
| exchange | the strikes about to be made | 1 |
| position | height, native ground, depth, closing with the enemy | small |
| threat | what the enemy can reach and hit next turn | 0.35 |
| `titan_danger` | hits the Titan should expect next exchange from enemies that can reach it, a summoned Angel included, against hits left | 600 |
| `titan_exposure` | open hexes beside the **defender's** Titan, filled with the enemy's hardest hitters | 3000 |
| `snipe` (GUI only, 6) | rangestrikers free to shoot | |
| `clock_titan` (GUI only, 1) | the attacker's Titan danger counts for less as the clock runs down | |

**Choosing among candidates.** In games, a minimax search over whole placements (`tree_value`):
four maneuvers deep, six when defending, each side picking from its own portfolio. Every strike is
resolved by its **expected hits** (one line of dice, the mean). Leaves are scored by **material
alone**. `tree_risk = 0.5` adds a charge for each blow: the chance it kills where the mean only
wounds, times half the target's worth. The lab's `deep` player instead plays each candidate out 16
times on real dice.

**Special cases in round 1.** A Titan defending a Tower takes the centre. Otherwise the Titan's first
hex is chosen by 16 real-dice playouts among the search's own choice and the four hexes farthest
from the enemy's entry (`titan_back`). A defender sure to win writes its expected loss off its
cheapest creatures (`sunk`).

**What a creature is worth** (`Stakes`) comes from the masterboard AI. A Titan is worth its power
times skill **plus 50** (`titan_stake`): about 80 in a game. In the lab it is worth that plus 1,000.

## 2. Observed weaknesses

**W1. In a game the tree prices the Titan like a strong creature.** The tree's leaves are material,
and a Titan is about 80 of it. `titan_danger` and `titan_exposure` act only while candidates are
being built and ranked one ply deep; the search that makes the final choice does not contain them.
Losing the Titan ends the battle and loses the legion's survivors, but nothing in the battle's score
says it also loses every other legion the player has.

**W2. A kill that needs good dice is not in the search.** On the mean line two Angel strikes on a
power-7 Titan give 6 hits, so the Titan lives. On real dice 7 or more of 12 come up 39% of the time.
The only trace of that in the tree is the `tree_risk` charge: at most half of 80.

**W3. An attacking Titan has no exposure term at all.** It was removed because it lost 6% of battles
to the clock. The land 36 fight was an attacking Titan placed on D3 in round 1 with E2 open.

**W4. The imagined opponent does not hunt the Titan unless a style happens to.** Both sides choose
from the same portfolio. "Fly the Angel at the Titan and take the chance" is there only if the
gang-up-on-the-dearest style builds it, and on the mean line it fails, so the opponent in the tree
does not pick it. A rush reply added to the portfolio (E202) was −3.0 ± 1.5 in self-play games at
19% more time and was deleted.

**W5. Our tests do not punish it.** Replayed in the lab, the land 36 fight loses the Titan in 0 of 60
against the AI and 1 of 60 against the scripted Titan-rusher. A person killed it at the first try.
Those replays say nothing about the Titan's safety: neither opponent plays the person's line, which
is to **hold the flier back out of reach in round 1, then land it on an open hex beside the Titan**.
An Angel that lasts two exchanges there kills a power-7 Titan about two times in five. The `rush`
player sends the Angel forward at once, where it dies first. (The GUI's player may also differ from
the lab's, W6.)
In self-play the cautious Titan has only ever cost games: the Titan staked at 100 to 1,000 was
behind (27.6 to 29.6 against 32.5, E091, E093), and Titan at the back, a sealed corner and holding
for some rounds were level or behind. Every one of those was a mirror: no seat hunted Titans.

**W6. The GUI's battle player has two weights the trial player has not.** `clock_titan = 1` and `snipe = 6` went in on
30 December and were screened on wins, not on Titan deaths against a hunter. The complaint that
the AI had lost its Titan protectiveness came the next day. `clock_titan` lowers the danger to an
attacking Titan by design. This is a suspicion, not a finding; E208 tests it (`battle_lab --xw clock_titan=1,snipe=6`).

**W7. Summoned fliers.** In the land 13 fight the defending Titan stood on B4 with C5 open; the
Archangel was summoned onto C5 and struck with 9 dice. `titan_danger` does count a summons, but
only one ply deep (W1), and only if an entry hex is within the flier's range of the open hex.

**Still unexplained:** the exposed Titan in the turn-43 fight of the 30 December save.

## 3. The plan

The order matters: until the fault can be reproduced and scored, any fix is a guess, and the record
says guesses here lose self-play games.

**Step 0. Make it reproducible (half a day, laptop).**
- `battle_lab` options for the GUI's weights, so the lab plays the player the GUI plays.
- The two fights as scenarios, from the maneuver before the Titan was exposed
  (`game_sim --maneuvers` already rates a person's end position beside the AI's candidates).
- A **hunter** opponent that plays the person's line (the user, 31 December): fliers, and the
  summons, are kept out of the enemy's reach until a hex beside the Titan is open and in range;
  then they land there and strike the Titan until it or they are dead. Everything else plays as
  `deep`. The present `rush` throws everything forward in round 1 and found the kill in 1 of 60.
- A standing suite: Titan legions attacking and defending, against the hunter, with an Angel or
  Archangel to summon. Reported: Titan deaths, wins, time losses, each with counts.

**Step 1. Ablate `clock_titan` and `snipe` on that suite.** If either raises Titan deaths it comes
out of the GUI's player. An hour once step 0 exists.

**Step 2. Put the Titan's death in the search, by its chance.** At each node of the tree, work out
exactly (the dice are binomial; `at_least` is there) the chance that the enemies able to reach the
Titan this exchange, fliers and a summons included, kill it, and charge that chance times a
**Titan price of its own**, separate from the stakes. The masterboard sets the price: what the
player has on the board, not 80. For attacker and defender alike. This replaces `tree_risk` for the
Titan and the attacker's missing exposure term, and answers W1 to W3 and W7 in one place.

**Step 3. Give the search a guarded placement to choose.** One more candidate in the portfolio: the
Titan on the hex with fewest open sides a flier can land on, guards on those sides. A search can
only choose among what it is shown.

**Step 4. Let the imagined opponent hunt.** The hunter's move as one reply in the tree when the kill
chance is above the threshold. E202's rush was judged on the mean line, where it fails; judged by
step 2's chance it will not.

**Deciding.** Each step is kept if, on the suite against the hunter, Titan deaths fall by two
standard errors and wins do not fall by two. Then a game trial, **with a hunter in one seat**, since
a mirror cannot see the gain; and the usual mirror trial to measure what the caution costs. If the
mirror says −2 and the hunter trial says the Titan lives, which matters more is the user's call:
the GUI's opponent is a person.

**Not in the plan:** a deeper tree, real-dice sampling throughout, or a network for the leaves
(E100, E195: level or behind). The fault is a missing term and a missing opponent, not depth.

## 4. What the literature says (research run, 31 December)

A search of the published work, each claim checked by three adversarial readers. Coverage was
partial: nothing verified on Titan itself (Colossus), on AlphaZero-style learners, or on the
script searches of real-time strategy combat, and no source combines dice with moving a whole side
at once. Everything below is transfer from other games.

| Finding | Confidence | Source |
|---|---|---|
| Searching raw joint moves of several units is not viable; an abstracted move set (our portfolio) is the standard answer | high | Justesen et al., IEEE Trans. Games 2018 |
| Evolving the current turn's moves alone (Online Evolutionary Planning) does not look at the reply; it would keep the blindness | high | same |
| Sampling a move per unit by bandits (Naive sampling) helps only at large branching and is unreliable near 500 playouts a decision, which is our budget; at most a way to make candidates at the root | high | Ontanon, JAIR 2017 |
| The mean line should be chance nodes. A few sampled outcomes a node with Star pruning beat full enumeration at 200 ms a move in four dice games | high | Lanctot et al., IJCAI 2013 |
| Exact enumeration is affordable only selectively, and needs an evaluation with known bounds: exact for the critical events, sampled or mean elsewhere | high | Veness and Blair, CIG 2007 |
| Once a search averages over dice, the leaf must be on a win-probability scale, the Titan's death a loss. Material only ranks; averaged, it no longer picks the same line | medium | same |
| A 39% kill is not a tail event: a search with chance nodes and a win-probability leaf sees it. Risk-sensitive searches (CVaR, distributional) are single-agent, far over budget, and not the first fix | medium | arXiv 2102.05762, 2508.05441 |
| Strength in mirror self-play says nothing of exploitability, and patching one exploit leaves the class open (the Go exploit papers) | medium | arXiv 2211.00241, 2406.12843 |

**What it means for us.** The evidence is against a new family of algorithm and for replacing the
core of the one we have. The portfolio stays. What goes is the mean line and the material leaf:
1. **Chance nodes** in the tree: exact for any strike that can kill a Titan, the mean elsewhere.
2. **A leaf in chances of winning the game**, a dead Titan being a lost game, in place of material.
3. **The exploiting lines given to the imagined opponent** (the flier held back, then landed).
4. **A judge that is not a mirror**: the exploit suite and the hunter of section 3.

These are steps 0 to 4 of section 3 with one change of emphasis: step 2 there charged the Titan's
death as a price on material; the literature says to change the scale of the leaf itself. The cheap
first version is the same code (chance of death times what the player stands to lose); the full
version is a calibrated leaf, to be built only if the cheap one moves the suite.

**Open, and only an experiment will say:** how much depth survives chance nodes at our budget;
whether a scripted hunter is a fair stand-in for a person; and whether material is near enough
linear in the chance of winning that the leaf change matters little.

## 5. First step taken (31 December, evening)

The hunter, the two settings (`titan_kill`, `swoop`) and two suites of Titan fights are built and queued as
[E208](experiments/E208-titan-hunt.md). Pilot on the two game fights, 40 battles each: the defending Titan of land 13
dies in 12 of 40 against the hunter as the AI plays now, 3 of 40 with both settings.
