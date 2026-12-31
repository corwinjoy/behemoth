# The AI so far: what was tried, what worked, and what is left

29 December 2026. A reading of every experiment file (E001 to E173), the ledger in
[README.md](README.md), the strategy lists in [STRATEGY_IDEAS.md](STRATEGY_IDEAS.md) and the reviews of
saved games. Numbers are quoted from the experiment files; where a file gives no verdict this says so.
How to run the next experiment is in [/CLAUDE.md](../../CLAUDE.md).

Shares are percent of games won by a seat in three-player self-play. Even is about 32.5 (2 to 3% of
games are drawn). "Margin" is the lone new seat's share less the lone old seat's.

## 1. The short version

- **What made the player strong was search and a learned judge, not rules.** Six changes account for
  nearly all the measured strength (section 3). Each changed what the player can see or search.
- **Rules taken from strategy guides and from the user's own play mostly test level or behind in
  self-play.** About sixty were tried. Fewer than ten held up, and most of those are small.
- **Self-play cannot punish what a person punishes.** The judge and the battle model are calibrated on
  the AI's own games (E102, E108, E148). A person still wins, and the measured gaps are in plans held
  over several turns, not in single moves (section 6).
- **Many trials were too small for the effect they looked for.** A game trial of 1,000 games a line-up
  resolves about 2 points; most rules are worth less than 1. Results of +1.5 to +2 on the usual seeds
  vanished on a second seed set at least six times. The method that replaced them, playing both
  choices on from positions where a rule changes the decision, is in section 7 and in the guide.

## 2. What the player is now

| Part | What it does | Came from |
|---|---|---|
| Planner | Hand-written scoring of moves, musters, splits, attacks and flight; proposes candidates | history, E004, E019 to E023 |
| Lookahead | Chooses a whole turn among the planner's candidates by rollouts one turn ahead, 64 rollouts, with the opponents' next move searched (`reply=1`) | E002, E041, E149 to E153 |
| Judge | A network fitted to 300,000 self-play games (`gen2.net`) that values the position at the end of a rollout | E027, E028, E053 |
| Battle estimate | Quick playouts of a battle, or a fitted outcome model inside rollouts | E044, E121, E125 |
| Battle player | Tree search four maneuvers deep (six for the defender) on expected hits, with a kill-risk charge, gang-up replies, real reach, and the Titan's first hex chosen by real-dice playouts | E080, E084 to E090, E116 |
| Stakes | What each creature is worth to the game, passed from the masterboard to the battle | E061, E074, E166 |

Two players exist. The **trial player** is the default in `game_sim`. The **GUI's player**
(`MasterAiConfig::strong()`) adds settings that tested level but that the user judges better against a
person: `titan_doubt=2`, `titan_core`, `points = enemy_loss = 0.35`, `lost_doubt=3`, `hopeless_any`,
`split_each`, `split_doubt=3`, `muster_rule=1`, `muster_skip`, `centre_rung=2`, `prey_doubt=1`,
`hold_doubt=3`. The two have drifted apart; section 8 lists which of these still lack evidence.

## 3. What worked, and why

Ordered by size. All are three-player margins unless noted.

| Change | Gain | Why it worked | Where |
|---|---|---|---|
| Fitted judge, split by lookahead, 64 rollouts together against the old default | +11 to +13 | The three below, combined | E031 |
| Battle placements by tree search (four maneuvers, expected hits) | +10.2 ± 1.2 | The playout player charged; the tree sees the exchange that follows a placement | E084 |
| Judge refitted on the current player's own games (`gen2`) | +7.0 ± 0.6 | Games of the player it judges for count for more than four times as many older ones | E053 |
| Lookahead one turn deep instead of three | 38.8 against 25.9 (+12.9) | The judge knows more than three turns of weak play add, and the play adds noise | E041 |
| Real reach in the battle threat | +4.9 ± 0.9 | The threat was a distance guess; now it is where each enemy can really strike | E080 |
| Searched reply for the opponents inside rollouts | +4.2 to +4.9 on fresh seeds (+9.2 with two players) | The rollout no longer assumes the opponent plays the weak planner's move | E149 to E153 |
| 64 rollouts instead of 16 | +3.8 ± 1.1 on fresh seeds | Sampling of dice and hidden legions; flattens after 64 at one turn | E035, E051, E151 |
| First fitted judge against the hand evaluation | +3 to +5 | "The recipe and the games, not the self-play loop" | E027, E028 |
| Split chosen by the lookahead | margin about 9 | One decision handed to search where ten hand rules had been level or behind | E029, E030 |
| Battle stakes blended with plain points (`stake_mix=0.5`) | +3.2 ± 0.6 | A less timid attacker | E069, E074 |
| Kill-risk charge in the tree (`tree_risk=0.5`) | +3.2 | Stops placements that win the exchange on average and lose a creature often | E086 |
| Defender searches six maneuvers | +2.9 | The defender left the walls on round 2 to strike first; four maneuvers did not show what followed | E090 |
| Gang-up replies in the tree | +2.1, +2.6, +2.8 | Three trials agree | E085 to E088 |
| Whole-turn candidates, chosen over rounds | +2.5 | Holding a legion and choosing the turn whole | E002 |
| `mobility`, corrected `ground` | +3 to +4 together | Small positional terms that stay useful under the judge | E019 to E023 |
| Rollout players hold a seven beside a weaker enemy (`split_holds`) | +2.2 | The imagined opponent's seven is feared as a seven | E062 |
| Go down fighting (`battle_wounds=0.3`) | +2.0 ± 0.6 | A doomed side hid in a corner and was shot | E066 |
| Battle estimate refitted on the current fighters | +1.9 ± 0.9 | The old model was barely above the material prior where a Titan defends | E121, E125 |
| Titan's opening hex by real-dice playouts over four hexes | +1.7 ± 0.6 | The search's mean dice misjudge near-even races round the Titan; playouts bypass it | E114 to E116 |
| Battle stake no less than a creature's share of its set (`stake_sets`) | +1.7 ± 0.5 | Confirmed on a second run | E058, E061 |
| Ganging up in placements (`focus`) | about +3.5 | First battle change to pay in games since the deep player | E047 |
| Battles fought in rollouts, not drawn from the model (`attack_battle`) | +3.4 | Better picture of what an attack leaves | E044 |
| `titan_dent=2` (damage to a Titan legion counts double in the flee decision) | about +3 | Standing against a Titan's legion pays more than its points | E014 |
| Titan's opening pair by home Tower | +0.3 a seat | 80,000 games; too small for a normal trial | E018, E020 |

**The pattern.** Every large gain changed what the player sees (real reach, the reply, the fighters'
actual results) or handed a decision to search with a good judge (the split, the whole turn, the Titan's
hex). None came from a weight.

## 4. What did not work, and why

### 4.1 Rules for splitting

| Rule | Result | Where |
|---|---|---|
| Split a six, or shed three of a kind | 4 to 6 points behind; later level | E010, E070 |
| A seven waits until some roll musters (`split_waits`) | 31.4, lone plain 35.2: behind | E017 |
| No split while an enemy in reach beats the five (`split_calm`, `split_threat`) | 29.4; 26.8 to 30.2: behind | E018, E129 |
| Split only if clearly ahead (`split_sure`) | −3.0 at two errors | E062 |
| Lookahead player holds a seven to attack (`split_holds` above 1) | 29.8 to 30.1: behind | E133 |
| A seven stays whole to stand (`split_stand=0.6`, with and without `split_rolls=2`) | −5.9 ± 1.9 and −7.4 ± 2.2 over 32 positions | E169 |
| Hold to strike with no minimum prize | about 3 points worse than never holding, or than holding only for a prize of 20 | E169 |

**Why.** Holding a seven loses a muster every turn it is held. The AI then does not make the attack
the hold was for, or makes it a turn late with five. Every rule that holds a seven back loses in
proportion to how often it fires. The one form that survives is narrow: hold only when an enemy worth
taking is within a roll (`split_prize=20`), and even that is not yet shown to beat never holding (E173).

### 4.2 Rules for mustering

| Rule | Result | Where |
|---|---|---|
| Third Cyclops before a Gorgon | 32.0: level | E016 |
| Weigh a muster by what it leads to (`muster_potential`) | 23.5 to 26.5: far behind | E124 |
| The same, only against dead ends (Gorgon, Ranger) | 27.4 to 29.8: behind | E126 |
| Third Lion, Troll or Cyclops when nothing threatens | +0.8 to −1.4: level | E127 |
| Musters valued several turns ahead (`muster_future`) | +1.1, +0.1: level | E120 |
| The top of a line valued above its points | level in the planner, −10 as a judge input | E132 |
| Trips to the centre when the roll offers the next creature | +0.8, −1.0: level | E137 |
| Pick by battle value and discounted growth (`muster_pick`) | 4 turns −0.7; 8 turns −3.4 | E157 |
| The user's muster rules (`muster_rule=1`) | 33.0 against 30.7: level, leaning ahead | E167 |

**Why.** Rangestrikers now are worth more to this player than a set later, because it does not carry
the set through: it does not steer that legion to the land where the next rung is mustered. The saved
games show the size of that gap: a person enters the centre 11.0 times per 100 turns, the AI 3.1
(E137). Until movement follows the plan, a longer muster plan costs strength.

### 4.3 Caution, and the Titan

| Change | Result | Where |
|---|---|---|
| Fear what may come in two moves (`reach2`) | 25.5: far behind | E014 |
| More doubt before a move (`doubt=2`) | 27.4 to 30.7: behind, three times | E012, E032, E051 |
| Own Titan staked higher (`titan_own`, `titan_stake` 100 to 1000) | 27.6 to 29.6: behind | E091, E093 |
| Doubt before a Titan attack (`titan_doubt=2`) | +2.1 at 3,000 games, −0.2 at 6,000: level | E091, E092, E109 |
| A flat margin before any attack (`attack_doubt`) | +0.8, −0.5, −1.4: level | E119 |
| Lower weight on points and enemy losses | +1.7 usual seeds, −0.1 on seed 9: level | E135 |
| Less weight on exposure (`caution`) | −0.2 to +0.8: level | E117 |
| Titan-core scoring with an Angel deduction | −2.4; without the deduction +0.3 | E130 |
| An attack the estimate calls lost must clearly pay (`lost_doubt=3`) | +2.1 ± 1.2: not proven | E160 |

**Why.** Valuing the Titan more makes the player timid everywhere, and in self-play "nothing punishes
boldness" (E108). The reckless attacks a person sees are particular ones where the battle estimate is
wrong (62% estimated, 19% fought out, E119), which a uniform margin does not single out. Refitting the
estimate on the current fighters (E125) is what addressed them.

### 4.4 More of the same search

| Change | Result | Where |
|---|---|---|
| Lookahead two or three turns deep | −4.7 to −7.0, at every test | E015, E051, E150 |
| Wider candidate sets, more joint rounds | level | E041, E052 |
| Battle tree deeper or wider | +1.9% of battles for twice the cost; 250 to 800 times for both | E104 |
| Real-dice lines, leaf playouts, random root placements | level or behind | E105, E106, E112 |
| Nested planning playouts | +0.8 to +2.0% of battles at many times the cost | E047 |

**Why.** The limit is how leaves are scored and which replies are considered, not how much is seen.
The weak rollout player adds noise faster than it adds information.

### 4.5 Refitting, and learned evaluators

| Change | Result | Where |
|---|---|---|
| Third, fourth and fifth generation of the judge | −0.2, −1.9, −1.0 | E057, E073, E089 |
| Self-play loops for the judge | never promoted a network that held | E027, E138, E145 |
| New judge inputs (future musters, the top of a line) | −9.7 to −10.2 at 20,000 games | E131, E132 |
| Deeper or longer-trained judges | level | E034, E037 |
| Battle model refits before E121 | level in games, twice | E037, E065 |
| Learned leaf evaluator for battles | "plays as material does" | E100 |
| Creature values fitted from 200,000 designed battles | log-loss 0.39 against 0.51, games −0.8 ± 0.6 | E142, E143 |

**Why.** The judge is calibrated in every slice on its own players' games (E148): there is nothing left
for the same recipe to learn from the same kind of game. Better fit did not mean better play at any
point. The planner only ranks candidates; the judge makes the final choice, so better creature values
in the planner seldom move the chosen turn (E132).

### 4.6 Battle ideas

Standing off, postures, a reserve, denying the round-4 muster, a hunter attacker, always entering the
Titan at the back, a sealed corner, holding for some rounds: all level or behind (E047, E054, E075,
E076, E078, E083, E099, E107, E114, E168). The stated reason in most: what a person does is a plan held
over several rounds, and a one-turn placement does not express it. Single-weight sweeps of the battle
evaluation (16 settings) and of the planner (19 settings) found flat tops (E043, E048).

### 4.7 Hidden information

Seeing every enemy legion is worth +1.2 ± 1.1 (E171). Better guessing of hidden legions cannot gain
more than that.

## 5. Against the strategy guides

Sources: desJardins's guidelines, a commented two-player game, three BoardGameGeek threads and Wilbur's
articles ([STRATEGY_IDEAS.md](STRATEGY_IDEAS.md), ideas 1 to 37).

**Where the AI agrees, and it is measured:** split only at seven and never 4-3 (E010); Gargoyles apart
in the opening (E013); the higher creature before a third Tower creature; do not summon the Angel out
of the Titan's legion (E014); flee what cannot be won unless the damage matters (`titan_dent`);
strength now over recruiting potential (E006, E126).

**Guide rules tried and found level or behind for this player:** teleport risk, conceding to a full
attacker, the third Cyclops, what a legion feeds its taker, a seven that waits, the Angel line, the
400 line, standing alone, split by rung, declining a muster, recruiting to a plan, native ground in
the risk, attack more (E016 to E018, E026, E124, E126, E135). Ten rules from three sources, each sound
for a person, and none moves this player. The files' own reading: the lookahead already sees most of
what a one-turn rule encodes, and the rest needs follow-through the AI does not have.

**Guide ideas that need more than a term, still open, by likely size:**

| Idea | What the guides say | State | Why it may matter |
|---|---|---|---|
| Plans the AI carries through (33) | Build the Titan's legion; climb one line; go to the centre and come back | Rollout players given trusted rules: `muster_inner` level at 43% more time (E170). Steering not built | The largest measured gap between person and AI (section 6) |
| Blockers and denial (6, 31, 34) | Two-high split-offs on the lands an enemy needs; stand between an enemy and its target | One position level, −1.5 ± 1.8 (E172); credit not built | The AI neither follows a block up nor holds against one |
| Forcing the issue (8) | When behind, take the even Titan fight; chase the weak Titan of a leader | `decisive` passed the benchmark and lost games; `hunt` +1.0, level | Late-game conversions |
| The Angel's move (5, 9) | What a summons does to donor and recipient | Not built; E015 found the lookahead right about what happens and wrong about its worth | The judge does not value a thinned Titan legion |
| Battle timing (10) | Hold a round, then come on together; hang back for the round-4 muster | Every one-turn form failed | The person's battle edge is in defence (E107) |
| Styles (36) | Test against a turtle, a Titan-rusher and a blocker | Not built | Every trial so far is a mirror |

## 6. Where a person still beats it

Measured from the user's saved games, not from impression.

| Gap | Evidence | Where |
|---|---|---|
| Battles, mostly defending | The person won 30 of 56 where the AI expected 25.1; defending 32% against 20% | E103, E107 |
| Not in single placements or strikes | 74% of the person's placements were not among the AI's candidates, yet fought on they are +0.8 ± 1.2; strikes −0.4 ± 1.0 | E101, E107, E168 |
| Trips to the centre | Person 11.0 per 100 turns, AI 3.1; the AI is offered a fifth as many because it seldom holds the pair | E137 |
| Turns with no muster | AI 24% of turns with a Lion, Troll or Cyclops on offer, person 10% | E137 |
| Staying put | The lookahead adds stays the planner alone would not make (17.0% against 10.5%; person 7.7%) | E140 |
| Reckless attacks | The AI's attacks win 71% by its own fights, the person's 82%; 6 of 41 under a quarter | E123 |
| Splits before an attack | Two flagged splits were missed because the hold rule looks one roll ahead | 29 December review |
| Thin Titan legions | The judge underrates them in two-player games by 16 to 18 points | E156 |

**The common thread.** When the person's single turns are played on by the AI they come out level
(−0.7 ± 0.8 over 109 turns, E122; −0.55 ± 0.94 over 57, E113). The lookahead rates the person behind
in 313 of 380 differing turns in games the person won (E147). So the edge is not in any one move. It
is in a plan carried over several turns and rounds, which the play-on throws away by handing the
position back to the AI.

**What this means for testing.** A play-on with the AI in every seat measures a move "as this AI
continues it". It cannot show the worth of a block, a hold or a centre trip whose point is the next
two turns. Either the follow-through is built first and tested with it, or the test must force the
follow-up moves as well (section 7).

## 7. What the method taught

Detailed rules are in [/CLAUDE.md](../../CLAUDE.md). The findings behind them:

- **Seed and seat effects are as big as the effects looked for.** The usual seeds favour the first
  seat by about 1.5 points. Margins of +1.5 to +2.3 on them fell to level on seed 9 for `points`,
  `titan_dent`, `prey_doubt` and `rollouts=64` (+7.0 to +3.8) (E135, E136, E150, E151).
- **Single runs at two errors halve on confirmation.** `titan_dent=4`, `split_three`, `battle_deny`,
  `hunt`, `titan_doubt` (E056, E068, E076, E061, E092). Real effects held: `stake_sets`, `stake_mix`.
- **A setting must be shown to act.** `reply=2` equalled `reply=1` (E149); two battle settings measured
  nothing because the feature under them was off on every trial seat (E081, E082).
- **Bundles hide a bad part.** `titan_core` was −2.4 until an ablation found the Angel deduction (E130).
- **Fit statistics, benchmarks and battle suites do not predict games.** The 55-position benchmark
  moved the wrong way on the largest gain (E031); the tree lost battles in the lab and won games by
  +10 (E084); a refit with better log-loss was level twice (E065).
- **Small samples mislead in both directions.** 72 battles gave +6.2%, 240 gave +0.4% (E105). Laptop
  runs of 500 to 1,000 games gave the wrong sign several times (E051, E059).
- **Cost was misjudged repeatedly.** A game of the current player costs about 750 thread-seconds;
  blocks were queued that would have taken 85 to 200 hours (E167) and 60 hours (E156).
- **Position tests are the right tool for rules that fire rarely.** Mining where a rule changes the
  decision and playing both on gave −5.9 ± 1.9 for a rule the game trial left at −0.8 ± 3.3 (E159,
  E169). Their limits: the first positions mined are the earliest turns, and the AI plays on.

**Adopted 29 December:** `split_each=1,split_doubt=3` is the default for every player: +5.7 ± 2.0 over 32 positions
(E169) and +3.2 ± 1.5 over 48 on other seeds across the whole game (E175), +4.1 ± 1.2 together. E161's 500-game trial
had −4.4 ± 3.0; the position tests are the stronger evidence. Its cost in time has not been measured.

### 7.1 Three lessons of 30 December

- **The doubt margins often do nothing.** Every "doubt" rule (`titan_doubt`, `prey_doubt`, `lost_doubt`, `hold_doubt`)
  asks a marked move to beat the alternative by N of the lookahead's standard errors. On shared dice that error is
  often exactly 0, and when every finalist turn contains the marked attack there is no alternative to measure against.
  A fixed floor had to remove the candidate outright to act at all (E190). So the level results of E091, E092, E128 and
  E160 are partly results about a margin that was not applied. E194 tests the margins made real (`doubt_alt`,
  `doubt_floor`).
- **Planning uncontested growth better is not the lever.** Three forms came out level: the growth credit (E185,
  +1.55 ± 1.5), the same by dynamic programming over the board (E186, +1.8 ± 1.5), and the shed pair counted as still
  mustering (E189, -1.0 ± 1.7 over positions). The plan is for a legion left alone.
- **A check read the wrong way round cost a machine half a day** (E187): `playon.txt` is
  `game|the setting's line|the default's line`. The setting took the weakest creature every time and the laptop's
  check called that the stronger one.

## 8. Remaining high-impact items

**The working order from 31 December is [PLAN_DEC31.md](PLAN_DEC31.md)**: the plan decides quiet moves (E199), play-ons that
force the follow-up, whole-turn candidates; and which queued trials are still worth running. What follows is the record.

**Read this first (29 December, E183).** A term in the move ranking (the ground term, `rank_moves`) does not steer the
real player: the lookahead decides among the ranked candidates by its rollouts and the judge. `route_entry` at 16
times its weight moved legions toward the centre +0.045 a turn against the default's +0.037 and a person's +0.051; a
credit of 0.03 in the lookahead's own comparison (`route_credit`, the per-candidate charge of `best_position`) gave
+0.052. Any rule meant to change where the real player goes belongs in that comparison or in an override
(`centre_rung`), and must be shown to change the behaviour on saved positions (`--review-centre`) before a game
trial. Rules tested only through the ranking (E120's steering, E177) were not tested.

**The growth count's seven: done, level (E189, 30 December; see 7.1).** As first written:  `muster_future`, `muster_ahead` and `planned_growth` all take a legion
that reaches seven to lose its two cheapest creatures and what only they could muster. A snapshot (turn 33, a Lion
over a second Minotaur so that a Ranger was "saved") showed the artefact; `muster_skip` now refuses the filler (it
had let it through: the Titan's worth there was 0). The count itself still has the flaw: replace "the two cheapest
are lost" by "the pair whose loss costs growth least is split off", then reread E185 and E186.

**State on 29 December.** Item 4: the two-turn hold is behind (E179, -1.8 ± 1.8) and deleted; the one-roll hold stays,
not shown to pay (E173, E178). Item 2: the judge is calibrated after costly wins (E180 part A), so a charge is not
expected to pay. Item 1: E183 (routes to the centre) and E182 (the Jungle line, centre legions that muster instead of
attacking; from the theme tables of `tools/themes.py`) are running. Item 5: styles as weight sets, E181. Item 6: the
reach and ground loops, a further 22% (579 s to 449 s for six games).

Ordered by what the record says is most likely to pay.

1. **Follow-through for plans.** Give the lookahead's players, and the mover's own later turns, the
   plan a move starts: go to the centre and return, climb the line a legion is on, attack with the
   seven that was held. This is the gap under sections 4.1, 4.2 and 6, and nothing tested so far
   addresses it. Test with forced follow-up, not a bare play-on.
2. **What the position after a costly win is worth.** The lookahead rates the flagged attack on 21
   as 30 ± 7 thousandths ahead (E160); the judge underrates thin Titan legions (E156) and does not
   charge a thinned one (E015). A judge input or a remnant charge, tested from mined attack positions.
3. **Battle defence over several rounds.** The person's battle edge is defending (E107). Options not
   yet tried: a held formation as a multi-round plan rather than a placement; `tree_leaf` in games.
4. **A two-turn horizon for the hold-to-strike rule**, or dropping the hold altogether, after E173.
   **Blocking comes back here** (the user, 29 December). E172 found a blocker beside an enemy Titan level
   (-1.5 +- 1.8) because the AI never made the attack the block prepared (0 of 192 games) and the
   blocked Titan walked away in 69%. Once legions follow routes, a block has something to deny: the
   lands a route needs on its likely rolls. Revisit the denial credit (idea 34) then, tested with the
   routes on in every seat.
5. **Scripted opponents** (turtle, Titan-rusher, blocker) as standing test partners, so a rule that
   only pays against a person's style can be measured at all.
6. **Speed.** Compiler flags, the reach cache and move tables took a six-game run from 91 s to 64 s
   (29 December). A faster screen for masterboard rules is being validated. Every point of speed is
   a point of resolution.

**Settings on in the GUI's player without evidence, to confirm or delete:** `hopeless_any` (−1.9 ± 2.1),
`lost_doubt=3` (+2.1 ± 1.2 and
contradicted by E158), `muster_skip` (never played), `hold_doubt=3` (−1.2), `centre_rung=2` (−1.0),
`prey_doubt=1` (+0.7 ± 0.6), `titan_split`, `titan_tower` (E077, never trialled).

**Not worth more work on the present evidence:** another judge generation by the same recipe; scalar
caution about the Titan; deeper or wider search of the same kind; better guessing of hidden legions;
creature values in the planner.
