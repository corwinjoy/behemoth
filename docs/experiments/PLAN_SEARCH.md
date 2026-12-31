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

## Steps

### 1. `follow`: the mover's own next movement searched in the rollout (E203)

A setting, off by default. With it, the rollout runs through the other players' turns to the mover's next turn and
decides that movement by the reply search; then the judge. Variants, to separate the parts:

| Arm | Rollout runs to | Searched turns |
|---|---|---|
| A (default) | after the next opponent | that opponent |
| B | after the mover's next turn | the next opponent only (the rest by policy) |
| C | after the mover's next turn | every opponent, the mover's by policy |
| D | after the mover's next turn | every opponent and the mover |

D against C is the hypothesis. B and C are expected behind (E150, E041): if D is also behind by as much, the cause is
the depth (dice, the judge at that point), not the follow-up, and the tree is not built.

- **Show it acts:** `--diverge` with the setting; 0 lines at its default.
- **Cost first:** six games at `--rollouts 8` on the laptop for seconds a game of each arm. The reply made a game
  about three times dearer before E153's savings; two more searched turns after two more rolls will hit the memo less.
  If D is beyond four times the default, cut `reply_rollouts` for the further turns before queuing.
- **Test:** a game trial (it alters most decisions), both line-ups, 1,000 games, usual seeds then seed 9, with a
  reference trial for time. Not at equal time at first: a diagnostic of whether the signal exists. If D is ahead, the
  second trial is D against the default given the same seconds in rollouts.
- **Smallest gain worth having:** 3 points at up to twice the time.

### 2. Mechanism checks, in `tests/positions/cases.txt`

Three cases, built by hand, that D must get right and A must not: a move that pays only with its follow-up (a pair
moving to an entry land and going in), a hold at seven that attacks next turn, a different roll needing a different
follow-up. They show capability, not strength.

### 3. Only if step 1 pays

- Position tests with the four-way play-on (`CONT=`), now with a continuation that exists.
- Joint candidates at the root together with `follow` (the proposal's arm D), using E201's generator if it paid.
- More visits where they matter: the tree, or simply more `reply_rollouts` at the mover's turn.
- The hidden-information check: the same trial with the inner searches blind to unseen legions.

### 4. If step 1 fails

Stop search architecture. The remaining suspect is then measured, not guessed: where the judge's standing at a
position disagrees with play-ons from it (by kind of position), and the battle model's error on the attacks the AI
makes. No more rules or credits meanwhile.

## What goes on beside it

E201 (Titan screen), E202 (simulated rush in battles), E190 (`titan_floor`), E181's rusher: read as they land.
Nothing else is queued behind them.
