# The plan from 1 January: search our own next decision

Follows [PLAN_DEC31.md](PLAN_DEC31.md), whose step 1 failed (E199). Written in answer to an outside proposal for a
closed-loop Monte Carlo tree over whole turns. The proposal's hypothesis is adopted; its build order is not.

## The hypothesis

The lookahead plays one more player-turn (the next opponent's, with its move searched: `reply = 1`) and asks the
judge. **The mover's own next decision is never searched, and has never been.** What is on record:

| Tried | Result | What it does not cover |
|---|---|---|
| Lookahead two or three turns deep, the turns played by the weak planner (E015, E041, E051) | -4.7 to -12.9 | The extra turns were policy play, not searched |
| `horizon=2, reply=2`: both opponents' replies searched (E150) | behind | Stops before the mover's own turn |
| The next opponent's reply searched (E149 to E153) | **+4.2 to +4.9, +9.2 with two players** | The one case where a decision inside the simulation was searched, and the largest gain of the month |
| A plan followed without search (E199) | -8 | - |
| More joint candidates at the root (E002 level beyond its +2.5, E052) | level | No searched follow-up to make the first half pay |

So "search the decision inside the simulation" has paid once and "play further by policy" has always lost. The
untested cell is the mover's own follow-up, searched on the board and roll that actually arise.

## Where this differs from the proposal

1. **No tree first.** At 64 rollouts a candidate, a tree over (our turn, two opponents' turns, six rolls, our turn)
   gets a handful of visits at the node that matters. The same hypothesis is tested by what `reply` already does,
   extended to the mover's own turn: a small search (`reply_rollouts`) at that turn, memoised by position. It is a
   change to one condition in `MasterAi::rollout`. A tree with progressive widening is built only if this shows a
   signal that more visits would sharpen.
2. **Hidden information is recorded as a known bias, not fixed first.** The inner searches already see the imagined
   world (`hidden = false`), and the reply gain was measured with that leak. It flatters every searched seat alike.
   An information-set search is weeks of work against a second-order error; it waits on a result that needs it.
3. **Per-player values exist.** The judge returns each player's standing and the reply is chosen by the replying
   player's own. Nothing to build.
4. **Joint proposals wait on E201.** That trial is the forced test of one coordinated generator. A general joint
   sampler (the proposal's arms B and D) is not built until E201 says a coordinated turn pays when forced.
5. **The judge stays**, as the proposal says. The risk it names is the real one: more search finds the judge's errors
   (thin Titan legions, E156) as readily as good moves.

## Adversarial review (1 January) and what it changed

Four faults in the first draft of the steps, found by reading E149 to E153 again:

1. **The depth penalty is larger than the gain a searched turn has ever bought, and it is unexplained.** E150, three
   players, 16 rollouts: `horizon=2` -7.0 +- 2.1; `horizon=2,reply=2` -4.7 +- 2.1; `reply=1` at the same size +2.5.
   Searching the second turn recovered about 2.3 of the 7 points lost by looking at it. The mover's own turn is a
   third turn (E041: three turns against one, -12.9). On those numbers the full form (every turn searched to the
   mover's own) lands near -5 to -10 against the default. A trial of it against the default would very likely read
   "behind" and say nothing about the follow-up.
2. **The cost was wrong by an order of magnitude.** The reply is affordable because a candidate's reply positions
   differ only by one roll: about 6 searches serve 64 rollouts. After two more players' rolls and battles nearly
   every rollout reaches the mover's turn in a position of its own: about ten times the searches a turn, two more
   turns. Three players: roughly 15 to 20 times a game, 40 to 50 machine-hours a trial.
3. **The reply's gain may not transfer to the mover's own turn.** The reply shows a refutation - an attack walked
   into - which the judge cannot see. The mover's follow-up is an opportunity, which the judge partly sees already
   (reach, battle estimates) and which the real AI searches anyway when the turn comes. The expected gain is smaller.
4. **"If it fails, stop search architecture" over-concluded**, as the December plan did before its review: one
   implementation on four inner rollouts does not show that.

Still standing: the cell is untested, and it is cheap to test **in two players**, where the mover's next turn is the
second turn, not the third, the positions repeat (36 pairs of rolls for 64 rollouts) and a game is 38 player-turns.
The judge is told how many turns until each player moves, so the leaf being at another point of the round is not
by itself the cause of the penalty.

**Verdict of the review: the hypothesis stays, with a low prior (perhaps one in four that it nets a gain). The order
changes: explain the depth penalty first, in two players, mostly with settings that exist.**

## Steps

### 0. Why does looking a turn further lose? (E203; no new code for the first two rows)

Two players, 64 rollouts, `reply=1`, 2,000 games each way, about half an hour a row:

| Row | Setting | Asks |
|---|---|---|
| a | `horizon=2` | The penalty in two players with today's player: the mover's own next turn by policy |
| b | `horizon=2,rollouts=256` (both seats on 256) | Does the penalty shrink with samples? Then it is dice noise |
| c | `horizon=2,follow=1` | The hypothesis: that turn searched (the one new setting) |
| d | c at 256 rollouts | The two together |

Reading:

- a level or ahead: there is no penalty in two players; go to c at once.
- b recovers most of a: noise. Deeper search is viable only with variance reduction (more shared dice, more
  rollouts on the finalists); `follow` is worth its cost only after that.
- c recovers most of a, b does not: weak play at depth is the cause, and the hypothesis holds: step 1.
- neither recovers it: the judge is worse at positions a turn further on, or play at depth is wrong in ways four
  rollouts do not fix. No tree. Measure the judge against play-ons by depth instead (step 4).

`follow`: in `MasterAi::rollout`, the reply search also decides the mover's own movement when its turn comes
within the horizon. Off by default; shown to act by `--diverge`; a six-game pilot for seconds a game before queuing.

### 1. Three players, only on a gain in step 0

`horizon=3,reply=3,follow=1` **head to head against the same without `follow`** (`--base-x`), so the follow-up is
measured apart from the depth; then against the default at equal seconds. Cut cost first: the search at the further
turns on fewer rollouts, or only on the finalists of `choose_turn`. Smallest gain worth having: 3 points at up to
twice the time.

### 2. Mechanism cases, with step 1

Three hand-built positions in `tests/positions/cases.txt` that the searched follow-up must get right and the default
must not: a pair moving to an entry land and going in, a move that sets up an attack next turn, a roll that needs a
different follow-up. Capability, not strength.

### 3. Only if step 1 pays

- Four-way play-ons (`CONT=`) with a continuation that now exists.
- Joint candidates at the root together with `follow`, using E201's generator if it paid.
- More visits where they matter: a tree, or more rollouts at the mover's turn.
- The hidden-information check: the inner searches blind to unseen legions.

### 4. If step 0 says the judge

**Step 0 said it, 31 December (E203):** a -6.05, a2 -4.85, c (`follow`) -3.3, b (256 rollouts) -5.8, each ± 2.2.
Not noise, and not mended by searching the mover's next move; `follow` is deleted and steps 1 to 3 are closed.
E205 mines where the two-turn player chooses differently.

Where the judge's standing disagrees with play-ons from the same position, by depth and by kind of position, and
the battle model's error on the attacks the AI makes. A failed `follow` on four inner rollouts is "this
implementation at this size", not "search is finished".

## What goes on beside it

E201 (Titan screen), E202 (simulated rush in battles), E190 (`titan_floor`), E181's rusher: read as they land.
Nothing else is queued behind them.
