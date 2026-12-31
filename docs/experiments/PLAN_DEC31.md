# The plan from 31 December

Where the masterboard AI goes from here, why, and what is dropped. It replaces the ordered list in
[OVERVIEW.md](OVERVIEW.md) section 8 as the working order; that section stays as the record. Revised the same day
after an outside review; what the review changed is marked **(review)**.

> **Continued in [PLAN_SEARCH.md](PLAN_SEARCH.md)** (1 January): the mover's own next decision searched.

## State, 31 December (evening)

| Step | State | Result |
|---|---|---|
| 1. `plan_quiet` (E199) | **Failed, deleted** | Behind in all four forms: lone `+x` seat 24.4, 23.0, 22.8, 26.4 against 32.5 even. The `+x` seat was first out in about 39% of games (plain seats 27 to 34%). No one part (gate, muster, centre scale) is to blame. |
| 2. Four-way play-ons | **Built** | `CONT=settings` in `tools/flagged_playon.sh`. Its first use, on E199, was withdrawn with step 1; E201 uses it. |
| 3. Whole-turn candidates | **Titan screen built, queued (E201, third machine)** | Laptop funnel, 12 games: 631 whole-turn decisions, a strong enemy in reach of the Titan's legion in 90, a screening pair offered in 19, chosen in 2. E201 forces the offered pair (`screen_turn=2`) and plays it on, to tell "good but not selected" from "not good". Blocker and hunter: not built, waits on E201. |
| 4. Stored roles, a refitted judge | **Not started** | Has lost the evidence it needed from step 1; now depends on E201 alone. |

What step 1 changed in the reasoning: the plan's moves agreed with a person's saved moves more often than the AI's
(74% against 65%, finding 3 below) and the games still lost by 8 points. **Agreement with saved games is not a gate
for strength any more**, and "the information is there, what is missing is commitment" has lost its cleanest test:
the plan committed, and lost. What is left of the hypothesis is the tactical half (step 3).

Other results since the plan was written:

- **E197** the attack margins with `doubt_alt` as a default: -0.9 +- 1.5 over both seed sets. Level; they stay a
  GUI-player rule. So the week's one clear position-test gain (E194, +3.7 +- 1.7) did not show in games.
- **E187c** `muster_threat` from positions: -4.5 +- 1.75 over 48. Behind, deleted.
- **E177b** `route_entry=0.5`: -0.7 +- 2.1 on seed 9, +1.75 +- 1.5 over both. Level; in the GUI's player only.
- **E181** the turtle style: lone seat 28.3 +- 1.5, margin -5.6 +- 2.1. A weaker player, not a second opponent; the
  rusher is running.
- **Battle side (outside this plan):** the exposed Titan of the turn-43 save is unexplained - snipe, the danger
  weight and its cut-off, the joint kill charge and a simulated rush all leave the round-2 answer unchanged. The
  simulated rush (`battle_tree_rush`, E202) is in a game trial on the second machine: Titan deaths 13% -> 4% in the
  battle that inspired it, 25.8% -> 23.3% on fresh battles against the AI attacker, level against the lab rusher.

**Next:** read E201; if forced screens pay, fix selection, and build blocker and hunter; if they do not, step 3 ends
and the open question is the judge (what it cannot see two turns out), not the candidates. Read E202 and E190.

## Where we are

Between E160 and E198 about thirty rules and credits were tried. Three paid: the battle write-off (E166), the split
hold thresholds (E169) and the attack margins made to act (`doubt_alt`, E194, +3.7 +- 1.7). Nearly everything else was
level. Three findings explain most of that:

1. **A value that is only added to the lookahead's comparison does not move the AI** (E183, E185, E186: the credit
   changed few moves, and a credit large enough to act lost games: `route_credit=0.1`, -4.7 +- 1.5).
2. **The AI does not follow a plan through.** The lookahead simulates one more player-turn (`horizon = 1`), which is
   the next opponent's, then asks the judge. **(review)** So the mover's own next turn is never simulated, whatever
   the simulated players are told to do: changing the rollout players changes the opponent's reply, not the mover's
   follow-up. A move whose point is two turns away is valued by the judge alone (E133, E172, E113).
3. **The empty-board plan knows something the AI does not** (E198): its best move is a person's quiet move 74% of the
   time and the AI's 65%; where the two differ it sides with the person two to one. **(review)** Those numbers are
   in-sample: 36 settings were compared on the same 30 games and the best reported. The setting is frozen at
   (centre line 1.5, discount 0.9, six musters); any further claim about agreement is made on games held out whole.

Working hypothesis: **the information is there; what is missing is commitment** - the plan deciding the move, the
muster and the continuation, and whole-turn candidates the search cannot reach one legion at a time. The caution
against it is finding 1.

## The steps

### 1. E199: the empty-board growth policy for quiet moves (`plan_quiet`)

**(review) What it tests, exactly.** Not "commitment" in general: one implementation of it.

- A legion under seven with **no attack on offer** takes the plan's best free move, unless a risk heuristic refuses.
- `plan_muster=1`: its muster is then the plan's own pick for that land (without it the muster rule may abandon the
  line the move was valued by).
- Not enforced: the plan's "stay"; the plan's assumed split at seven. A legion with any attack on offer, even a bad
  one, is left to the lookahead.
- It never overrides a whole turn the search has accepted and is carrying out (fixed 31 December: it could).
- **The risk gate is a heuristic, not a probability**: strength ratio, not the battle estimator; reach from the board
  before the move (a legion that leaves may still seem to block); enemies taken as independent though a player's
  legions share a roll; the legion's strength before its muster. `plan_risk=1` (never refused) is a diagnostic of the
  gate, not a clean test of commitment.

**Test:** game trial, both line-ups, usual seeds then seed 9: (a) risk 0.25; (b) risk 0.25 with `plan_muster=1`;
(c) risk 1; (d) risk 0.25, `plan_muster=1`, centre line at its fitted values (`plan_line=1`).
Cost: none measured - six games ran in 128 s with it against 236 s without (the override saves a search).

**Reading it (review).** A level or negative result rejects *this movement policy*, and says which part by the four
variants (gate, muster, centre scale). It does **not** stop step 3: quiet growth and tactical cooperation are
different problems. Ahead by two errors over both seed sets: confirm at twice the games, then enforce "stay".
With the result record, from the logs where they give it: musters by creature for the `+x` and plain seats (do the
intended Minotaurs, Warbears, Behemoths actually arrive), and the Titan's legion separately if the log has it.

### 2. Play-ons that separate the move from its continuation (tooling)

**(review) Not small, and not `--first`**: that option plays its moves at once, before any opponent or roll. What is
needed is the four-way comparison from mined positions:

| First move | Mover's continuation |
|---|---|
| Baseline | Baseline |
| Proposed | Baseline |
| Baseline | Plan-aware |
| Proposed | Plan-aware |

"Plan-aware" is a policy, not a script: the mover's seat plays on with the setting under test while opponents and dice
run normally, so a branch where the plan becomes impossible is played, not dropped. It needs the play-on to give one
seat a different configuration from the others. This separates a better first move, a better continuation, and a
setup that only pays with its continuation - the explanation offered for every level play-on so far.

### 3. Whole-turn candidates (independent of step 1)

The turn search adds one changed legion a round, so a combination whose first half looks worse alone never becomes
the turn in hand. Two generators put such turns straight into the finalists, as `doubt_alt` did with one candidate:

- **Titan screen** (first): an enemy legion that beats the Titan's legion is within one or two rolls: a cheap legion
  onto a land it must pass, the Titan's legion moving away.
- **Blocker and hunter**: a cheap legion onto an enemy legion's exit, a strong one coming within strike.

**(review) Measured as a funnel, not by one stopping number:** offered -> legal -> survives the screening rollouts ->
selected -> executed (both moves made) -> followed through -> outcome. A few valid generated turns are guaranteed
full evaluation so they cannot all vanish in screening. Read:

- seldom selected but good when forced: the fault is screening, the judge or the continuation;
- often selected and bad when played: the generator;
- selected and not followed through: execution.

A block must be checked against the movement rules: does it remove the routes that matter? E172's blocked Titan
walked away in 69% of games and destroyed the blocker whenever it attacked it.

### 4. Only on evidence from 1 to 3

Stored roles, the plan's "stay" and split, and a judge refitted on games played with plans - chosen by which stage of
the funnel is the bottleneck.

## What is dropped, and how firmly

- More scalar credits or charges in the lookahead's comparison (four level, one behind).
- More scalar caution about the Titan beyond E190's floor.
- **(review)** A blanket charge for the remnant of a costly win: not without evidence of a specific conditional
  error. E180 found the judge calibrated by material kept, but its most depleted Titan bucket was 20 attacks
  (+- 9.7 points), and it did not look at remnants left in reach of a strong third player.
- Tuning the plan's discount, horizon or creature values further.
- Another judge generation by the present recipe.

**(review) "Level" is not "disproven".** A level result ends the funding of that implementation at that size. Each
experiment file states the smallest gain worth having, and its verdict says "inconclusive" or "small enough to stop".

## The trials

| Trial | Machine | State | Result or reason |
|---|---|---|---|
| E199 `plan_quiet` | First, second | Decided | Behind by about 8 points; deleted |
| E197 margins as a default | First | Decided | Level, -0.9 +- 1.5 |
| E187c `muster_threat` | Second | Decided | Behind, -4.5 +- 1.75; deleted |
| E177b `route_entry` seed 9 | Third | Decided | Level, +1.75 +- 1.5 over both seed sets |
| E181 styles | First | Running | Turtle -5.6 +- 2.1; rusher running |
| E202 `battle_tree_rush` | Second | Running | Battle screen about two errors on one of two suites |
| E190 `titan_floor` 60%, 75% | Third | Running or next | On in the GUI's player unmeasured |
| **E201 `screen_turn`** | Third, after E190 | Queued | **Step 3** |
| E195 `battle_tree_leaf` | Third | Later | No bearing on this plan |
| E196 `muster_skip`, `hopeless_any` | First | Last | Housekeeping for two GUI rules |

## How each result is read

As in the root CLAUDE.md: a game trial needs two standard errors over two seed sets and a confirmation at twice the
games before a default changes; a position test a mean beyond two errors over at least 32 spread positions.
Agreement with a person's moves is a reason to test, never a result.
