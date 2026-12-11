# Behemoth — design and plan

Status: draft for discussion. Nothing here is built yet.
Rules reference: [rules/RULES.md](rules/RULES.md).

## 1. Goals

1. A fast, self-contained **rules engine** that can be copied, searched and
   simulated millions of times: both the masterboard game and the tactical
   battle.
2. A strong **AI**: search with a hand-written evaluation first, a learned
   evaluation (AlphaZero-style) later.
3. A separate **GUI**, portable across Ubuntu and Windows, with a credible
   route to Android.

Non-goals for v1: network multiplayer, game variants, negotiated battle
settlements, a lobby/web server. Each is a large chunk of Colossus and none is
needed to reach goals 1–3.

## 2. What Colossus teaches

Source studied: https://github.com/cleka/colossus-titan (≈130k lines of Java,
GPLv2, 1997–2016 active).

| Colossus | Consequence there | Decision here |
|---|---|---|
| Rules spread over `game`, `server`, `client` (≈45k lines) | No single place that *is* the rules | One engine library is the only owner of rules |
| Client keeps its own mirror of game state, synced by ~125 hand-written text messages | Stale-state and sync bugs, four edits per protocol change | GUI holds **no** game state; it renders a view the engine produces |
| AI lives inside the client and evaluates by mutating live state | No copyable state → no real search, not thread-safe (`ParallelEvaluatorAI`: "DON'T USE") | State is a plain value type: copy it, search the copy |
| Battle AI is 1-ply: score placements statically, never model the reply; 30 s timer | Weak tactics | Real search with opponent replies and dice as chance nodes |
| Battle outcome estimate is a point ratio ("really dumb estimator") | Poor attack/flee decisions on the masterboard | Battle-outcome estimator is a first-class component (§6.3) |
| Everything goes over sockets, even local play; threads everywhere | Deadlocks, races, a full rewrite to NIO | In-process calls. Network is a later, optional transport over the same action/event types |
| 26 variants: string lookups for creatures/terrain, special cases leaking into AI | Abstraction tax on every rule | Standard game only. Data lives in tables, not in `if`s, so a variant is possible later — but no variant machinery now |

Colossus remains valuable as (a) the source of the static data and (b) a
reference oracle to settle rules questions.

## 3. The shape of the problem (read this before "minimax + AlphaZero")

Titan is not chess-shaped, and that drives the design:

- **Chance.** One movement die per turn; many strike dice in battle.
  → Search needs explicit *chance nodes* (expectiminimax, or MCTS with chance
  nodes). The engine must never roll dice itself.
- **Hidden information.** Legion contents are secret until revealed.
  → The engine holds the truth; players and AIs get a per-player *view*. A
  search over the true state is cheating. Titan leaks information steadily
  (musters, battles, teleports), so tracking what is known plus sampling the
  rest is a workable approximation.
- **2–6 players.** Minimax is only sound for two, and the 2-player game is a
  distorted version of Titan, so the masterboard AI targets **3 players**.
  → Values are a per-player vector everywhere; master-level search is max-n
  or MCTS (each player maximises their own component), not alpha-beta.
  → A battle has two sides but is **not zero-sum** in a 3+ player game: both
  can bleed to the benefit of the players watching. What each side wants out
  of a battle is therefore supplied by the caller (§6.3), not hard-wired.
- **Huge compound moves.** A masterboard turn is "split some legions, then
  move any subset of up to 12+ legions"; a battle maneuver is "place up to 7
  creatures". The joint branching factor is astronomical.
  → The engine exposes *small sequential actions* (move one legion, move one
  creature). Search groups or prunes them as it sees fit.
- **A game inside a game.** A master-level search cannot afford to play out
  every hypothetical battle.
  → Battle is a separate state type with its own search; the master search
  uses a cheap battle-outcome *estimator*.

AlphaZero as published assumes none of these. What transfers is the core
loop — search guided by a value/policy network, trained on self-play — and
that is what goal 2 means here. The battle (two players, perfect information,
dice) is the easy, well-posed half and comes first.

## 4. Architecture

```
            ┌────────────────────────── one process ──────────────────────────┐
            │                                                                 │
  GUI  ─────┤  view(player) ◄──┐                    ┌──► AI (worker thread)   │
 (Godot)    │  legal_actions ◄─┤   engine (C++)     │    search on a *copy*   │
            │  apply(action) ──┤   pure rules,      ├──► returns one action   │
            │  events        ◄─┘   no I/O, no RNG   │                         │
            │                         ▲             │                         │
            │              static data tables       └──► NN inference (later) │
            └─────────────────────────────────────────────────────────────────┘

  Offline:  self-play binary (C++) ──samples──► training (Python/PyTorch) ──► .onnx
```

Three layers, strict one-way dependencies: `engine` ← `ai` ← front ends
(CLI, GUI, self-play). The engine depends on nothing but the standard library.

## 5. Engine

### 5.1 Static data

Creature stats, native-hazard flags, stack counts, the 96-land board graph
with signs, muster trees and the eleven 27-hex battle maps are **immutable
tables compiled into the binary**.

- Source: a one-off script converts Colossus' `variants/Default/*.xml` into a
  generated C++ header of `constexpr` arrays (see §10 on licensing).
- Derived tables are precomputed once at startup: for every (land, die roll)
  the set of reachable (destination, entry side) pairs ignoring occupancy;
  tower-teleport reach; per battle map, hex adjacency, movement costs per
  creature class, and line-of-fire for all 27×27 hex pairs. Masterboard move
  generation then becomes table lookup plus occupancy checks.
- Creatures, lands, terrains and hexes are small integer enums/indices.
  No strings in the engine.

### 5.2 State

Plain, trivially copyable structs with fixed-size arrays — no heap, no
pointers, so a copy is a `memcpy` and search can make millions.

- `GameState`: players (score, tower, markers left, alive), legions (fixed
  pool; owner, land, creature counts, moved / mustered / entry-side flags),
  caretaker counts, whose turn, phase, movement roll, pending engagements,
  and per-legion *public knowledge* (which creatures every player has seen).
- `BattleState`: terrain, round, phase, active side, up to 16 units (type,
  hex, hits, moved/struck flags), summon/reinforce bookkeeping.
  Self-contained: a battle can be created, searched and played to the end
  without a `GameState`. The master game holds at most one active battle.

### 5.3 One state machine, three functions

```cpp
ActionList legal_actions(const State&);      // who must act is part of State
void       apply(State&, Action);            // deterministic
View       view(const State&, PlayerId);     // what that player may know
```

- **Every decision is an action**, including the ones Colossus handles with
  dialogs: flee?, concede, summon which angel from where, take the angel or
  the muster, which creatures to reveal.
- **Dice are actions too.** When the state is waiting on dice,
  `legal_actions` returns the possible outcomes with their probabilities and
  the "player to act" is `Chance`. A real game samples one; a search
  enumerates them; a replay or a network peer just supplies the recorded one.
  This single choice gives determinism, reproducible bugs, save/load as an
  action log, and chance nodes for free.
- A strike's chance outcome is the **hit count** (binomial in dice and strike
  number), not individual dice — at most 19 outcomes, with exact
  probabilities.
- Actions are atomic and sequential: `Split`, `DoneSplitting`, `Mulligan`,
  `MoveLegion(legion, land, entry side, teleport)`, `DoneMoving`,
  `PickEngagement`, `Flee`/`Fight`/`Concede`, `MoveUnit(unit, hex)`,
  `DoneManeuver`, `Strike(unit, target, declared strike number)`,
  `CarryOver`, `Summon`, `Reinforce`, `AcquireAngel`, `Muster`, `Pass`.
- `apply` appends **events** (what happened, and who is allowed to see it) to
  a log. The GUI animates from events; the hidden-information tracker and
  replays consume the same stream.
- `apply` asserts legality in debug builds and trusts the caller in release.
  Front ends only ever submit actions taken from `legal_actions`.

### 5.4 Hidden information

- `view(state, player)` masks other players' legions down to public knowledge.
- Public knowledge is maintained by the engine from reveal events, including
  the inference that a split's two halves jointly contain what the parent was
  known to contain (Colossus' `PredictSplits`, but in one place).
- `determinize(view, rng)` fills the unknowns with a random assignment
  consistent with everything known, yielding a full `GameState` an AI can
  search.

### 5.5 Deliberately left out

Negotiation, undo inside the engine (the GUI can keep the previous state —
it is a value), variants, timers, networking, save-file formats beyond
"seed + action log".

## 6. AI

Built in stages; each stage is playable and is the baseline the next must
beat in self-play.

### 6.1 Stage 0 — random and greedy players
Uniform-random legal play. Its real job is testing: millions of random games
with invariant checks (§8).

### 6.2 Stage 1 — battle search
Two sides, perfect information, dice. Each side maximises its own value
under the caller's outcome scorer (§6.3). Code: `ai/battle_ai.*`.

**Strike phases.** Slain creatures still strike back in the same phase, so
one side's strikes never remove the other side's: the two sides' strikes are
separate problems, linked only by what the second side knows. Each is solved
on its own:

- *Forced strikes first.* A creature with a single possible target and no
  carry-over option has no decision to make, so it strikes first and its
  result informs the rest. This is the best order, not a shortcut.
- *Choice strikes by tree.* Which target, whether to accept a harder strike
  number (or fewer dice) so that excess hits can carry to a key unit, and
  where the excess goes, are searched as a real tree: decisions for the
  striker, exact hit-count probabilities at the dice. Hit counts that lead to
  the same position are folded together.
- Leaves are valued by the scorer if the battle is over, otherwise by
  material: units standing, wounds discounted, credit for kills.
- The root tries every unit's strikes; below it only one unit's are tried.
  Trying every order of the remaining strikes cost most of the run time and
  made no measurable difference in paired play.

**Maneuver phases.** A maneuver is a joint placement of up to seven
creatures, searched as a whole rather than move by move.

- *One-ply planner ("fast").* Creatures are placed one at a time on the hex
  that evaluates best given the others so far; several move orders are tried
  (who moves first decides who is in whose way) and the best final position
  wins. Legality and pathing come from the engine by actually applying the
  moves. About 1-2 ms per battle.
- *Deep planner ("deep").* One-ply plans are generated in several styles
  (neutral, pressing forward, holding back, keeping away) to get genuinely
  different placements. The best twelve are each judged by sixteen complete
  battles played out from them - both sides one-ply, shallow strike search,
  the same dice for every candidate - and the best mean outcome wins.
  0.1-0.3 s per battle. What was tried and measured (paired play, same dice,
  sides swapped; edge in battles won over the one-ply player on the sampled
  suite):

  | Deep planner's judge of a candidate | Edge over one-ply |
  |---|---|
  | Static evaluation after the opponent's best one-ply reply | +3.3% |
  | Playouts to the end, 24 per candidate | +6.0% |
  | Playouts, plus the wider variety of candidate styles | +8.7% |

  More playouts per candidate and more candidates of the same style added
  little; variety of candidates is what the playouts need.
- Entry order is part of the problem: on several maps a slow legion cannot
  all fit on its entry side (Desert over sand admits only three skill-2
  non-natives), so the planner must send fast or native creatures deep first.

**Evaluation** of an unfinished position (hand-set weights, to be tuned on
the ladder): material; the expected result of the coming strike phase using
real strike numbers and hazard bonuses; a proxy for what the enemy can reach
after its next move; elevation and native ground; and the clock — the
attacker's survivors are discounted by how likely it is to run out of
rounds, which makes a late attacker trade freely and a defender stall.

**Keeping the Titan.** Two further terms, both about the Titan alone:

- *Danger*: the hits it should expect in the next exchange from every enemy
  in contact or really able to get there (around its guards, not just within
  range) - including, for a defender, the Angel the attacker has yet to
  summon, on the hexes it could reach the turn it arrives.
- *Exposure* (a defending Titan only): the hits it would take if every open
  hex beside it held one of the enemy's hardest hitters, the unsummoned
  Angel among them, against the hits it has left. Reach is ignored. This is
  what makes a weak Titan sit in a corner with its guards beside it while
  the enemy is strong, and lets it out as the enemy dies.

The second closed a hole the masterboard AI had learned to exploit. An Angel
flies over the guards, and beside a power-6 Titan it gets two strike phases
before anything can be done about it: twelve dice needing six hits, 61%. Five
weak creatures attacking a strong seven-high Titan legion won 4% of the
time without an Angel on call and 51% with one. Nothing
short of denying the hex helps. Measured: attackers' wins against a
defending Titan on the sampled suite, one-ply play, 41% -> 18%; the deep
player, paired, +10% of those battles; on a suite of weak attackers with an
Angel to summon, the attacker's wins against the deep player 60% -> 25%.
The weight is far above the Titan's nominal worth because lower ones lost
more Titans (41% without, 31% at 600, 19% at 2500); and the term is not
applied to an attacking Titan, where it lost 6% of battles to the clock.
What remains is mostly honest: when the attacker with its Angel is the
stronger side, the guards die and the Titan with them.

**Tuning the evaluation weights** (December 2026). The eight weights are
`BattleWeights` in the config; `battle_lab --compare --xw` gives one player
other weights, and `--setups` plays the battles of real games (recorded by
`game_sim --record-battles`, 338,000 of them from light-player games).
One weight at a time, one-ply players, 3,000 such battles each way (outcome
score, standard error about 1):

| Weight (was) | Effect |
|---|---|
| `threat` (0.35) | lower better, down to 0: +17 |
| `healthy` (0.6) | lower better, down to 0: +10 |
| `titan_danger` (600) | best near 300: +3 |
| `titan_exposure` (3000) | higher slightly better: +1 |
| `kill_points`, `elevation`, `native_ground`, `depth` | nothing within noise, 0 to 2x |

Together, `healthy` 0 and `threat` 0 gave +24 on held-out battles - and in
whole games (one seat, 9,000 games against a default seat and a planner)
lost by 4.0 points. Without `threat` the player keeps more material but
stops looking at what the enemy can reach next, and in a game, where the
legions are worth more than their material, that costs. The battle test
proposes; only games decide. In games: `healthy` 0 with `threat` 0.2, +3.3
open and +3.5 hidden; `threat` 0.2 alone +1.7; `healthy` 0 alone +4.4 open
and +2.8 hidden. Adopted: `healthy` = 0 - a unit is worth its remaining
health, with no share kept whatever its wounds. One visible effect: a weak
attacker with an Angel to summon now commits against a strong Titan legion
instead of waiting out the clock (99% time losses before), and wins about
one in ten; the defender's guard is unchanged.

Correction: those game trials gave the +x seat its weights only in part. The
playouts' players were built with the default weights, and on choosing they
reset the thread's weights to the default, so the rest of that move was
judged by the default too: the +x seat ranked its candidates with the trial
weights and did everything else with the default. (The battle-lab sweeps
were clean: the fast player has no playouts.) Fixed; rerun cleanly, three
equal seats (`model+r`), 9,000 games each, one seat's share +- 0.5:
`healthy` 0.6 alone against two at 0 won 30.8% against 32.7% and 33.7%; two
at 0.6 won 31.9% and 31.6% against 34.3% for the one at 0. `healthy` = 0
stands. The `threat` results above were hybrids too and are unconfirmed.

Still open: the playout policy is the one-ply player, so the deep planner
inherits its blind spots; a concede action; tuning the weights in games
directly rather than through the battle test.

### 6.3 Battle-outcome estimator (the battle AI's public face)

This is the interface the masterboard search — and the battle lab, and the
tests — use. It is specified now because it shapes the battle AI.

```cpp
struct BattleSetup {                 // as implemented in engine/battle.h
    Terrain   terrain;
    EntrySide attacker_side;         // fixed for Tower; attacker's choice on titan teleport
    std::vector<Creature> attacker, defender;
    int       attacker_score, defender_score;   // → titan power, angel thresholds
    bool      summon_angel, summon_archangel;   // available to the attacker
    uint32_t  reinforcements;        // creatures the defender may muster in round 4
    // M3 adds: caretaker stock, to limit angels acquired after the battle
};

struct BattleOutcome {
    Result result;                   // attacker wins / defender wins / mutual / time loss
    Legion attacker_left, defender_left;   // survivors, incl. summoned, reinforced, acquired
    int    attacker_points, defender_points;
    bool   summoned;                 // the donor legion elsewhere lost its angel
    bool   attacker_titan_dead, defender_titan_dead;
};

struct SideValues { double attacker, defender; };
using OutcomeScorer = SideValues (*)(const BattleOutcome&, const BattleSetup&);

struct Weighted { BattleOutcome outcome; double probability; };

std::vector<Weighted> estimate_battle(const BattleSetup&, OutcomeScorer,
                                      int max_outcomes, Budget);
```

- **`OutcomeScorer`** says what each side is trying to achieve; both the
  battle AI's play and the reduction of the result are driven by it.
  Default: own surviving power × skill plus points gained, minus the
  opponent's — zero-sum, titan death scored as a large loss. The master AI
  will later pass something richer (keep the recruiters, keep the titan
  legion's shape, value of the angel). Returning a value *per side* is what
  allows non-zero-sum battles.
- **Result**: `max_outcomes = 1` gives a single expected outcome (the modal
  one); a small number gives a coarse discretisation. Method: play the battle
  N times, AI against AI with sampled dice; group identical outcomes; keep
  the most frequent `max_outcomes` and fold each remaining one into the kept
  outcome nearest in scorer value.
- Whether the defender reinforces and the winner takes an angel is decided
  inside the battle (derived from legion, terrain, scores and stock), so the
  survivors lists are what the master game would actually see.
- Cached by setup.
- **Learned estimator.** In practice the set of legion match-ups that occur
  is small compared with what is possible, and the deep planner is too slow
  to run inside the masterboard search. So the estimator the master AI
  actually calls is a model fitted to battles played offline by the deep
  planner: inputs are the `BattleSetup`, output the outcome distribution.
  Same signature; the simulation-backed version stays as its training-data
  generator and as ground truth for checking it. This moves the first
  machine-learning work forward from M8 to M3.
- **Which battles to simulate.** `tools/legion_sim` plays two players from
  fixed opening legions on the real masterboard — rolls, signs, tower
  teleports, mustering, splitting — with nobody fighting, and records every
  legion standing each turn together with its terrain. Each legion chooses
  where to go and what to muster by looking a few turns ahead for the
  highest expected total legion value, so the choice depends on where it
  lands (a Lion and two Centaurs take a third Centaur on the Plains next to
  Woods, a Lion elsewhere). A few hundred compositions cover 80% of the
  legions seen in any stage of the first 16 turns, so the common cases can be
  simulated densely. With no fighting there are no acquired angels, no
  losses and no Titan growth: it is a starting distribution, to be replaced
  by legions from real self-play once the masterboard game exists.
- **Sampling match-ups.** Battles between legions of similar strength are
  where the outcome is uncertain and the play matters, so that is where most
  of the simulation budget goes. A much stronger legion beating a weak one
  with few losses is easy to predict and needs only sparse coverage. The
  model must also extrapolate: the legions it meets in play will rarely
  match a simulated one exactly, so its inputs describe a legion by its
  creatures and their properties, not by an identity, and it is tested on
  compositions held out of the training set.
- **First fit** (`train/battle_model.py`, 100,000 battles played by the deep
  planner). The model describes each creature by its properties (power,
  skill, flying, rangestrike, natives) together with the terrain, and a
  legion as the sum of its creatures; nothing in it is indexed by creature
  identity. It predicts the result and, per creature type, the share that
  survives.

  | Tested on | Strength ratio only | Identity-based net | Property-based net |
  |---|---|---|---|
  | Legion compositions never trained on | 72.2% | 79.6% | 79.6% |
  | Battles with a Warbear, none in training | 71.2% | 71.5% | 79.4% |
  | Battles with a Gorgon, none in training | 75.7% | 69.3% | 81.9% |
  | Battles with a Minotaur, none in training | 69.9% | 69.2% | 78.0% |
  | Battles with a Troll, none in training | 70.0% | 66.9% | 77.7% |

  Accuracy is for the four-way result; repeat plays of the same match-up
  agree 74% of the time, which puts the ceiling the dice allow at roughly
  84%. Predicted win probabilities are well calibrated, and the mean error
  on a creature type's survival share is 0.22 (0.37 for predicting the
  average). The property-based design is what extrapolates: on a creature
  it has never seen it loses almost nothing, where a network that knows
  creatures only by identity falls back to the strength-ratio level.
  Caveats: the best training epoch was chosen on the test set; summoned
  angels and reinforcements are not yet predicted as survivors; the data
  covers turns 1-12 with no acquired angels or grown Titans; and the model is
  only as good as the AI that played the battles.
- **Revised plan (December 2026).** After the speed work a one-ply battle
  takes 1-2 ms, and a masterboard search tree is expected to contain on the
  order of a hundred distinct line-ups. So the master AI will first use
  playouts directly: N one-ply battles per line-up, cached by setup, with
  the fitted model as an instant first estimate on a cache miss if needed.
  The model's remaining work (survivor distribution, export to C++, other
  model families such as regression on a low-dimensional projection of the
  pieces) waits until M6 shows what is actually needed. Any regenerated
  data should be checked for coverage of every terrain: natives at home and
  the Tower's defender have large advantages the model must reproduce.
- **Model families compared (December 2026)**, on 500,000 battles played by
  the one-ply AI, three in ten of them moved to a random terrain so that
  every land and creatures away from home are covered
  (`train/battle_families.py`). Accuracy on the four-way result; repeat plays
  of one match-up agree 72% of the time, which caps accuracy near 83%.

  | Model | Held-out compositions | Unseen Warbear | Unseen Gorgon |
  |---|---|---|---|
  | Strength ratio | 71.1% | 71.5% | 74.2% |
  | Logistic regression on creature counts | 77.8% | 69.8% | 65.2% |
  | Boosted trees on creature counts | 77.5% | 70.7% | 69.8% |
  | Logistic regression on projected legions | 78.0% | 78.7% | 80.2% |
  | The same, properties reduced to 6 principal factors | 77.3% | 78.1% | 80.0% |
  | Boosted trees on projected legions | 78.0% | 79.7% | 81.4% |
  | Set network (PyTorch) | 78.9% | 80.3% | - |

  "Projected" means each legion is reduced to the sums of its creatures'
  properties (power, skill, flying, rangestrike, natives...) plus the points
  that are native to this land. Every model that sees creatures this way
  extrapolates to a creature it never met; every model that knows them by
  identity falls back to the strength ratio or below. The plain regression
  is within a point of the network, so that is what the engine uses.
  The models follow the land: Lions attacking Cyclops and Gargoyles are
  given 36% on Plains and 18% in Brush, 64% in the Desert; the attacker's
  overall rate is 39% against a Tower and 51-58% elsewhere, predicted within
  three points on every terrain.
- **In the engine** (`ai/battle_model`), until December 2026: the projected
  regression, fitted to eight outcome classes - attacker or defender wins
  keeping little, some or most of its legion's value; mutual; time loss -
  and exported as a table of 3,000 coefficients. Mean error on the share of
  value the winner keeps: 0.17 for the attacker and 0.14 for the defender,
  half that of predicting the average.
- **Fitted to the battles of real games** (December 2026, `train/battle_net.py`).
  The sampled match-ups are not the battles the game brings about: who
  attacks whom is chosen, and lopsided fights are common. `game_sim
  --record-battles` wrote the setup of every battle in 30,000 planner games
  (360,000 battles); `battle_gen --setups` played each eight times with the
  one-ply battle AI, the one games use. On one setup in ten, held out:

  | Model | 8-class log-loss | Result accuracy |
  |---|---|---|
  | Class shares only | 1.716 | 66.8% |
  | The shipped regression (fitted to sampled match-ups) | 1.529 | 73.6% |
  | The same regression refitted to these battles | 1.106 | 81.0% |
  | Network, projected legions + creature counts, 2 x 64 | **0.975** | **83.1%** |
  | Network with the regression's products too, 2 x 256 | 0.961 | 83.4% |

  Most of the gain is the data, the rest the network: the counts let it
  know a creature by name as well as by its properties, which the earlier
  hold-out-a-creature test argued against but which costs nothing when
  every creature is in the data. The small network is what the engine uses
  (`ai/battle_net_generated.inc`, 7,000 floats, a forward pass in C++; a
  test holds it to the Python network's answers). In play it settles the
  rollouts' battles and answers the planner: a lookahead seat with it
  against one with the regression and a planner, 9,000 games each, won
  46.9% to 41.6% with contents open and 46.5% to 39.8% hidden (+5.3 and
  +6.7, standard error about 1.0). The regression is gone.

  Then refitted with the battles of 12,000 lookahead games (129,000
  setups) added. Those are closer fights - the class shares alone get 51%
  of results right, against 67% for planner battles - and the planner-fitted
  network already did nearly as well on them as one fitted to them: on
  held-out lookahead battles, log-loss 1.119 fitted to planner battles,
  1.124 to lookahead ones alone, 1.110 to both. A wider network (2 x 256)
  fitted to both got 1.084 and 78.8% against 77.8%, but in play, against the
  shipped one, 9,000 games: 44.1% to 44.9% open, 43.3% to 43.0% hidden - no
  gain, for 1.3 times the time per game. Not adopted. The forward pass was
  rewritten input-major, skipping zero inputs (same answers; whole games
  17% faster).

  When the default battle player became the light deep player (§6.4), the
  network was refitted to battles it fought: 30,000 planner games' setups
  (338,000), each played four times by it. On held-out battles of that
  kind, log-loss 1.087 and 79.7% against the shipped network's 1.145 and
  78.5%. In play, against the shipped one, 9,000 games: 42.4% to 44.5% open,
  41.4% to 43.5% hidden - worse, by 2.1 points (pooled standard error about
  0.7). Not adopted. Twice now a better fit to the battles has not made a
  better player, once at a real cost: what the rollouts need from the model
  is not simply the outcome of the battle as it will be fought. A guess, not
  measured: a model that thinks attacks go somewhat worse than they do keeps
  the rollout policy from throwing legions away, as with the learned move
  scorer (simulation balancing, above).

  Measured, and wrong. The shipped network's attacker-win logits lowered by
  b (everywhere the AI consults it: rollout battles and the planner), one
  seat against a default lookahead and a planner, 9,000 games a value:
  b = -0.5: -3.8; +0.25: -1.7; +0.5: -3.1; +1.0: -8.2. The unbiased model is
  best, either way. So the shipped network sits where play wants it, and
  the refit's loss is not a matter of overall optimism about attacking -
  more likely of which battles it gets right or wrong. Not pursued further;
  the knob was removed.
- **Model against playouts in the master AI** (`game_sim --players
  model,ai,ai`): with the model as its only estimator the AI wins 28% of
  3-player games against two copies using sixteen playouts per line-up
  (33% would be level), and plays about seventeen times faster. So: the
  model for breadth in a search, playouts for the line-ups that decide it.
- Flee and concede-before-battle are the caller's decisions: compare
  `estimate_battle` against the fixed flee/concede outcomes.

**Stakes: what the battle is played for (as built).** A battle fought for
power x skill wastes what the masterboard knows: which creatures a player
needs and which it can spare. So when a battle starts inside a game the
masterboard AI hands the battle AI a *stake* for every unit
(`BattleAi::set_stakes`): how far the acting player's own standing (§6.5)
moves if that creature dies - a difference of two evaluations of the whole
position, one with the creature and one without. The battle AI then uses
stakes wherever it used power x skill: what a strike is worth, what is
threatened, who gets the good ground, and what the survivors of a finished
battle come to.

What was measured (three-player games, one-turn planners, 18,000 games a
row unless said; 33.3% is level):

| One player's stakes, against two players with... | Share won |
|---|---|
| Any stakes at all, against none (Titan at its old fixed 1,000) | 35% |
| Titan's stake fixed at its value + 25, 50 or 75, against one derived from standing (80-170) | 35.5% |
| the same at + 200 / + 400 | 33.8% / 31.5% |
| Creature stakes from the position network (§6.5), against the linear estimate's; Titans equal | 33.2% |
| Creature stakes from the future-worth network, against the linear estimate's | 33.2% |
| Creature stakes scrambled at random (0.2 to 1.8 times power x skill), against the linear estimate's | 30.8% |

Read together: stakes matter - scramble them and 2.5 points go - but every
sensible way of setting the creatures' stakes plays the same, and what was
worth having was the Titan's. A Titan valued in battle at a thousand makes
its legion timid; the danger and exposure terms of §6.2 already look after
it, and beyond them it is worth about three ordinary creatures. So the
Titan's stake is a measured constant (`MasterAiConfig::titan_stake`), and
the creatures' come from standing, from the acting player's own point of
view: in a game of three that values an enemy creature's death at about
half one's own, since the bystander gains too.

The network does produce the stakes one would hope for - three Lions at 5
each beside a Ranger at 49; two Ogres at 8 beside a Troll at 37 - where the
linear estimate values a creature almost exactly by its strength. They do
not yet win more games. The likeliest reason is the games: between these
AIs one lasts about 24 rounds and is decided by battles and Titan kills, so
a creature kept for what it will muster rarely pays in time. Expect this
to change as the masterboard play gets longer-sighted; the plumbing is in
place for it.

**A defender that waits for its reinforcement.** From a game: two Gargoyles
in the Jungle stayed in the far corner; the attacker (a Cyclops and two
Gargoyles) kept its distance for three rounds and let them muster a Cyclops in
round 4. The deep planner allowed that in half its battles (13 of 20 light, 10
of 20 deep; the one-ply player 3 of 20): in its playouts the attacker always
charges on the next turn, so waiting never looks worse - and the next turn it
plans again and waits again. While the defender may still muster (rounds 1 to
3) and none of its creatures has come further than one hex from its own edge,
the attacker's candidates are now also scored by the one-ply ranking, which
closes (twice the difference in one-ply value, per playout). The muster then
happens in 2 of 20 and the attacker wins 18 (from 13); against defenders that
come out nothing changes (-1.5 +- 1.6 of outcome score over 208 sampled battles
with a reinforcement, 24 each way). It is a test (`test_battle_ai.cpp`).

The same holds with nothing to muster. From another game: two Ogres in a
Swamp stayed on A1 and B1, and the attacker's two Ogres had struck no blow by
round 5 (first blow after round 3 in 16 battles of 20 for the deep player, 12
for the light one) - though a battle that runs out of time is the attacker's
loss. The lean on the one-ply ranking now applies in every round and whether
or not the defender can muster, whenever the defender keeps to its edge: first
blow after round 3 in 0 of 20 (deep) and 6 of 20 (light). Against defenders
that come out the wins are unchanged and the outcome score is -3.2 +- 1.8
(1800 battles each way of `tests/scenarios/battles.txt`). What is missing
underneath is unchanged: the planner looks one maneuver ahead and its playouts
have both sides close at once, so neither the cost of waiting to the attacker
nor the worth of it to the defender shows in them.

Tried for the defender, and not kept: a lean towards keeping to its own edge
with its creatures side by side (unless the attacker has two or more
rangestrikers), scored like the attacker's lean. Against the deep attacker
over the same suite, 3000 battles each way: +0.6 +- 0.7 of outcome score at a
weight of 12 points per hex, -1.5 +- 1.1 at 40. A blanket preference does not
pay against an attacker that comes on properly; where to stand so that the
attacker must arrive one at a time is a matter of the ground, which only a
search that plays the attacker's reply would find.

**Choke points** (`ai/formations.h`). That search, in two parts. First the
ground is read for positions: for the creatures a side has and the enemies it
faces, every set of hexes it can take up in the maneuver is judged by who can
come to strike it and how the blows would go - the enemy creatures that can
reach each hex beside it at all (a bog shuts out all but its natives, a cliff
cannot be struck across), filling those hexes one each where they do best;
then one round of strikes with the engine's own dice and strike numbers (so
slopes, dunes, brambles and walls count as they do in play), each defender
striking once; plus two points for every round the enemy needs to arrive.
Nothing is tabulated by terrain: it follows from the map and the rules, for
any pairing. A beam search places the creatures strongest first
(`battle_lab --formations "<scenario>"` prints the result).

Second, the deep defender weighs holding such a position against its other
plans, in the only way that shows what waiting is worth: for these plans the
playouts' defender stands where the plan put it (it musters, and brings its
creatures on, and no more), while the attacker comes on. The planner chooses
afresh each round, so the position is left when coming out looks better. Two
guards, both measured: only positions that have the better of that exchange
of blows are offered (two Lions in a Desert against three have none, and
standing still there cost 10% of wins), and a holding plan must beat the rest
by six points a playout, since the playouts' attacker arrives one creature at
a time and flatters it. On ten small defences with a muster to wait for
(1500 battles each way, the deep player with and without): +1.8% +- 0.4 of
wins and +2.5 +- 0.5 of outcome score; in the Swamp battle this came from
(Ogre, Troll, Troll with a Troll to muster, against Ogre, Ogre, Troll and an
Angel) +10% +- 2.5; on the suite of large battles level (+0.2% +- 0.2). It is
part of `BattleAiConfig::deep()` only (`positions`): the defender's maneuvers
take up to 2.4 times as long. The GUI's hint says when the plan is to hold,
and rings the hexes the position can be struck from.

By ground (`battle_lab --positions-trial --compare`, 150 battles each way a
scenario, small defences with a muster): in the Tower the analysis puts the
defenders on the upper levels, where every blow at them comes up a wall, and
holding there gains in each of three scenarios (+2.5% +- 1.2, +1.3 +- 0.9,
+1.2 +- 1.1 of wins); in the Mountains with natives defending it finds
positions with the exchange well in hand (+5 to +11 points a round) but
holding them changes nothing measurable (-0.2 +- 0.2, -0.5 +- 0.7): the deep
player already fights from the slopes; in the Tundra one scenario of two has
no position with the better of the exchange and the other gains in outcome
score only (+5.8 +- 1.6, wins level).

### 6.3a Battle lab

A mode for setting up arbitrary battles, needed to develop and judge the
battle AI long before the masterboard exists. First as a CLI tool, later as a
screen in the GUI; both just build a `BattleSetup` or a mid-battle
`BattleState`.

- **Setup**: terrain, entry side, both legions, scores, summon, stock, seed —
  or a full position (units on hexes, hits, round, side to move).
- **Modes**: human vs AI, AI vs AI step-by-step with the search's reasoning
  shown, and batch (N battles → outcome table, i.e. `estimate_battle`).
- **Scenario files**: one battle per line in a plain text format, e.g.
  `mountains bottom A[300]: titan lion lion minotaur | D[120]: troll troll ranger ranger | summon=angel`
  so suites live in the repo and are diffable.

### 6.3b Judging the battle AI

Colossus has no battle-AI tests. What it does have is rules tests worth
porting as oracles: `LOSTest` (nine line-of-fire scenarios taken from Bruno
Wolff's published rules clarifications) and `CarryTest` (dice, strike numbers
and carry targets under hazards). Its save files give a few realistic legion
match-ups. The AI tests are ours to write:

1. **Tactical puzzles** — a position, the side to move, and the set of
   acceptable moves. Starting list:
   - a kill on the enemy titan is available this strike phase: take it;
   - declare a higher strike number to carry over into a second target;
   - choose the rangestrike target that removes a striker before it strikes;
   - do not step a damaged titan into contact with two attackers;
   - defender ahead on the clock stalls for time loss; attacker behind on the
     clock must close;
   - natives take the hazard hexes (bramble, dune tops, slopes), non-natives
     stay out of drift;
   - entry order that does not block one's own later creatures;
   - leave a hex free for the round-4 reinforcement / the summoned angel;
   - summon now versus hold the angel in its legion (via the scorer).
2. **Sanity properties** over batches — adding a creature to a side never
   lowers its win rate beyond noise; a clearly stronger legion wins a clear
   majority; the tower defender does better than the same legion in plains.
3. **Scenario suite** — a fixed few hundred match-ups across all eleven
   terrains and early/mid/late-game legions (hand-picked first, later sampled
   from self-play games).
4. **Ladder** — every AI version plays the previous one and the fixed
   baselines (random, greedy 1-ply Colossus-style) over the suite with common
   random numbers; a version is kept only if it wins the ladder.
5. **Human review** in the battle lab. An experienced player spotting a
   blunder turns it into a new puzzle in (1).

### 6.4 Stage 3 — masterboard search (3 players)
- Max-n with chance nodes over the movement roll, shallow depth (own turn +
  the next players' replies), with per-legion moves ordered and pruned by a
  heuristic and a bounded search over combinations (the branch-and-bound idea
  from `RationalAI`). Engagements are resolved through `estimate_battle`.
- Evaluation: per-legion value, muster potential (what each legion can reach
  and recruit over the next rolls), exposure (probability an enemy legion
  that beats it can reach it), titan safety, score/angel thresholds, markers.
- Hidden information: v1 lets the AI **see everything** (cheating, labelled
  as such) to get the search right first; then switch to averaging over a
  handful of determinizations.

**As built (`ai/master_ai`).** A one-turn planner, and on top of it
lookahead by rollouts. The planner first:

- *Moves.* Every legal move of every legion is scored against that legion
  staying put: the worth of what it could muster there; for an attack, the
  estimator's expected change in both legions, points, and the chance of
  either Titan dying (losing one's own is costed as the game, a long shot at
  another's is discounted); minus exposure — for each enemy legion that
  would probably win, the share of its six rolls that reach the land. The
  best positive move is taken, one at a time, until none is left.
- *Battle estimator* (`ai/estimator`): sixteen one-ply playouts per line-up,
  cached; a 3-player game asks for about 60 line-ups.
- *Splits*: only a full legion splits, shedding its two cheapest creatures,
  by preference a matched pair. *Musters*: the most valuable creature on
  offer. *Flee*: when the estimator says standing costs more than the half
  points. Never concedes; summons only in battle.
- Measured with `tools/game_sim`: wins about 89% of 3-player games against
  two players that move at random (all battles played by the battle AI);
  AI-only games last about 19 rounds.

*Lookahead* (`MasterAiConfig::rollouts`). The planner only proposes. Its
best twelve moves (six until the measurement below), and ending the move, are each played on for a few
player-turns (three, since the network of §6.5 became the judge; six
before), sixteen times: every player follows the planner, and each
battle is settled at once by a draw from the outcome model's eight classes
(the loser destroyed, the winner losing creatures at random down to the
share its class stands for). The mover's *standing* at the end - a fitted
estimate of its chance of winning, §6.5 - is averaged, and the best move is
made. This is rollout policy improvement, not a tree search: one decision
deep, then the planner's policy for everyone. It is the cheap version of
the max-n search above, and it needs no hand-made notion of exposure, tempo
or blocking - enemies simply turn up in the rollouts.

Three things made it work. Each figure is the lookahead player's share of
600 three-player games against two one-turn planners (33% is level):

| Change | Before | After |
|---|---|---|
| A move replaces the planner's choice only if it is better by more than one standard error of the paired difference (six turns ahead, 8 rollouts) | 41% | 64% |
| Every roll and every battle draws from a random stream named by its turn and land, so that candidates face the same luck everywhere else (three turns ahead) | 46% | 51% |
| Fitted standing instead of share of creature worth | 57% | 64% |
| 16 rollouts instead of 8 | 64% | 68% |
| The position network of §6.5 as judge, three turns ahead, instead of the linear estimate at six (head to head, 8 rollouts) | 36% | 50% |

Without the first, the choice among six candidates was mostly noise, and
some candidates are bad: looking further ahead played *worse* (46% at three
turns, 34% at six, 22% at nine). With it, six turns beats three, and nine
(55%) is again too noisy for eight rollouts. A stricter threshold (two
standard errors, 60%) and a laxer one (half, 54%) both lose to one.

Against two one-turn planners that estimate battles by playouts - the
stronger opponent, since the fitted model is the weaker estimator (a
model-only planner wins 30% against two of them) - the lookahead player
wins 56% of 450 games.

*Twelve candidates instead of six* (`--x candidates=12`). The 12-candidate
player's share against a 6-candidate lookahead and a planner, 10,000
three-player games per row (seed 8); the difference's standard error is
about 0.9 points:

| Rollouts | 12 candidates | 6 candidates | Difference |
|---|---|---|---|
| 8 (control: both six) | 42.6 | 43.2 | −0.6 |
| 8 | 43.0 | 42.0 | +1.0 |
| 8, doubt 1.5 | 43.8 | 41.3 | +2.5 |
| 8, doubt 2 | 43.5 | 42.0 | +1.5 |
| 12 | 44.3 | 41.9 | +2.4 |
| 16 | 45.4 | 41.6 | +3.8 |
| 32 | 45.1 | 42.7 | +2.4 |

At 8 rollouts the extra candidates are within noise. From 12 rollouts on
they help: about +2.9 ± 0.5 points pooled. A stricter doubt at 8 rollouts
looks better, but only by about one standard error over doubt 1.
Twelve is now the default: it costs about a quarter more time per turn
(often fewer than twelve moves are worth trying).

*Looking further ahead* (`--x horizon=`), against a three-turn lookahead
and a planner, 6,000 games per row (difference's standard error about 1.2):

| Rollouts | Horizon | Further | Three turns | Difference |
|---|---|---|---|---|
| 16 | 6 | 42.5 | 44.4 | −1.9 |
| 32 | 6 | 46.5 | 42.7 | +3.8 |
| 32 | 9 | 42.4 | 46.0 | −3.6 |

Depth pays only when there are rollouts enough to average out its noise:
six turns loses at 16 rollouts and wins at 32, and nine loses even at 32.
Longer play-outs are noisier because every roll and battle compounds, and
the paired doubt threshold then keeps the planner's move more often. So
the missing long-term play (blocking, holding the centre) is not simply a
matter of looking further with this rollout policy; the cheaper levers are
more candidates and a better judge at a short horizon.

*Depth and rollouts again, after the speed work (December 2026).* Each
setting against the default lookahead (three turns, 16 rollouts) and a
planner, 9,000 three-player games a cell (the difference's standard error
is about 1.0); below it, the cost in processor time per player-turn:

| Turns ahead | 16 rollouts | 32 | 64 |
|---|---|---|---|
| 3 | (default; 70 ms) | +5.2 (148 ms) | +6.4 (269 ms) |
| 4 | −0.3 (86 ms) | +4.3 (179 ms) | **+8.9** (376 ms) |
| 6 | −5.2 (127 ms) | +2.4 (265 ms) | +6.1 (523 ms) |
| 9 | | | +3.2 (761 ms) |

The same story as before, with numbers to spare now: depth needs rollouts
to pay for its noise. Four turns ahead is worth having from 64 rollouts on,
and six and nine are still noisier than they are wise. Doubling rollouts at
three turns is the best buy for the time (+5.2 for twice the cost). For
self-play, where a million turns are played, the default stays three and 16;
for play against people, where half a second a turn is nothing,
`MasterAiConfig::strong()` is four turns, and the GUI uses it.

Rollouts for `strong()`, measured again in December 2026 with every seat
on the full `strong()` settings (`game_sim --strong`: four turns, deep
battles, flee choices fought out, hidden contents). One seat at the count
shown played two at 64, over 1,500 three-player games (±1.2):

| Rollouts | That seat | The two at 64 |
|---|---|---|
| 32 | 29.0 | 35.1 / 33.2 |
| 128 | **36.4** | 31.6 / 30.3 |
| 256 | 35.3 | 30.5 / 32.2 |

Two seats at 128 against one at 64 won 34.0 and 33.1 to 30.6. So
`strong()` now runs 128 rollouts; 256 buys nothing more. At 64, a move decision
in 21 positions from self-play took 0.49 s on average and 1.21 s at worst;
at 128, about twice that.

*Who fights the battles matters more than any of that.* One seat whose real
battles are fought by the deep battle player (§6.2) instead of the one-ply
player, everything else the default lookahead, against a default lookahead
and a planner, 9,000 games: 64.6% to 28.6% with contents open, 63.8% to
27.1% hidden - about +36 points, four times the best depth setting. Every
seat fighting deep costs 2.25 times the processor time per game (a real
battle is a few hundred decisions, each now planned by playouts).
`strong()` fights its battles deep.

Cheaper deep players, the same test at 4,500 games a setting (standard
error about 1.5); cost is processor time per game with every seat using it,
against the one-ply player's:

| Playouts x candidates | Edge in games | Cost |
|---|---|---|
| 4 x 4 | +22.2 | 1.25 |
| 4 x 12 | +27.0 | 1.41 |
| 8 x 6 | +29.0 | 1.52 |
| 16 x 4 | +28.9 | 1.54 |
| 8 x 12 | +33.5 | 1.74 |
| 16 x 12 (deep) | +36.0 | about 2.3 |

Playouts and candidates trade about evenly, and every step buys less.
`BattleAiConfig::light()` (4 x 12) is now the masterboard AI's default:
three quarters of the gain for well under half the extra time.

Tried and dropped: choosing splits by rollout, from the best way of
shedding two or three creatures from any legion of five or more - no better
than the fixed rule (41.5% against 43.0%), probably because a split pays
off beyond the horizon.

*Better play inside the rollouts (December 2026).* Every player in a
rollout follows the one-turn planner. Four ways of changing that were
measured; none is kept (code in commit 3d16f75, reverted).

- *A learned move scorer.* `game_sim --record-moves` logged 1.37 million
  lookahead decisions from 6,000 games (three lookahead players, 16
  rollouts): for every candidate, 27 numbers about the move - the parts of
  the planner's score, the legion, the game, and what the move puts in reach
  (enemy worth it could attack next turn, enemies that could attack it) -
  and how much better than the planner's choice its rollouts came out. On
  average the planner's choice is the best candidate (the next-ranked move
  is 1.2 points of standing worse, ending the move 3.4); in about 16% of
  decisions some candidate is better by two standard errors. A small
  network (27-64-64-1) fitted to the differences picks moves worth +0.001
  of standing per decision over the planner's, on held-out decisions; more
  width or epochs did not move that. As a player on its own (no rollouts)
  it is clearly stronger: 38.7% of 6,000 games against two planners (+5.4 ±
  0.6). As the rollout policy, against a planner-rollout lookahead and a
  planner (16 rollouts, 12,000 games): 42.7% against 44.7%, −1.9 ± 0.9,
  and a quarter slower.
- *The network as a one-ply judge of moves*, the planner's attacks kept:
  8.8% as a player against two planners; 28.3% when it also stops where the
  planner stops. A position half-way through a turn, with musters and
  battles still to come, is not what the network was trained to judge.
- *Drawn moves*, weight exp(value / T) over the planner's best twelve and
  ending the move, the draws from the rollout's own streams so that
  candidates stay paired: T = 3 costs a player on its own nothing (32.8%),
  but as the rollout policy loses 4.0 ± 1.7 points (41.5% against 45.5%).
- *Other split rules*, played by the planner itself (12,000 games each
  against two planners on the rule): splitting a legion of six, 19.5%;
  shedding three from seven, 25.1%; both, 13.0%; splitting at five, 10.5%;
  never splitting, 2.5%. The rule (a seven sheds its cheapest pair) is
  well ahead of each.

What the rollout policy needs is not strength. A stronger policy for every
player in the rollouts, or a noisier one, judges the root's candidates
worse; the planner's errors seem to fall evenly on the candidates and
cancel in the paired differences, and the learned scorer's do not (in
Monte Carlo search this is known as simulation balancing). Better root
decisions now look likelier to come from elsewhere: more rollouts with
depth, or a search that reaches a second decision.

Cost: about 70 ms of processor time per player-turn at 16 rollouts, open
or hidden (December 2026, after the work below); a network evaluation of a
13-legion position is about 0.06 ms.

*Making the lookahead cheaper (December 2026).* Profiled with gprof (perf
is not open to users on the build machine) on three-player lookahead games
at 16 rollouts. At the start, a third of the time was the network and half
the one-turn planner inside the rollouts, and most of the planner's half
was one thing: for every candidate move, every enemy legion's six rolls
were walked again to see whether it could reach the destination. In order,
each checked by playing the same games move for move as before (the full
game logs compared) unless marked:

| Change | Processor time, open games |
|---|---|
| Before | 284 ms per player-turn |
| Each enemy's reach found once per decision for every land at once (`lands_entered`: the lands a move passes through or stops on, which is exactly where the legion could engage were the land an enemy's); Titan power once per legion, not per creature | 1.7x less |
| The network run with its matrices transposed, so that each input adds a column to all the outputs (the compiler vectorises that, and skips inputs a ReLU left at zero) | 1.2x |
| A cube instead of `pow(x, 3.0)`; move generation skips lands with no engagement; the exposure loop over enemy legions only | 1.2x |
| The part of a rollout before its first roll or battle - the rest of the mover's turn - played once per candidate instead of once per rollout (open games only: hidden ones imagine the unseen differently in each rollout) | 1.1x |
| *Racing* (`race`, changes play): after half and after three quarters of its rollouts, a candidate stops once its mean gain plus two standard errors is below the best so far; it could no longer be chosen except by luck | 1.3x |
| The planner works out once per decision each legion's worth, its best recruit on each terrain and the enemy on each land; move generation works out where legions stand once per call, and reuses whether each legion can move to decide whether the player may stop | 1.1x |
| The network keeps its answers in registers, 48 at a time, while the inputs add up, instead of loading and storing every answer for every input | 1.06x |
| After | 69.3 ms (hidden games: 225 to 72.4 ms) |

Racing, measured against the lookahead without it and a planner, 9,000
three-player games each: open games 43.8% against 43.6% (+0.2 ± 1.0);
hidden games 42.4% against 42.6%; at one standard error instead of two,
43.7% against 44.1%, for a little more speed. It is on, at two. Compiling
for the machine's own instruction set (AVX2, FMA) bought nothing.

Where the time goes now, roughly: the planner inside the rollouts a little
under half, the network a quarter, generating legal moves a seventh, the
battle model 5%.

*A GPU?* Not for the search as it is. Only the network could go to a GPU -
the planner and the rules are branchy, small-state code, one game per
thread - so the gain is bounded by the network's quarter of the time: 1.4x
at the very most, less the cost of sending positions over and waiting for
them, and the AI would then need a GPU and a GPU runtime to run at all. Nor does
batching help on the processor: a forward pass over many positions at
once, every legion of every position through each matrix together
(written and checked to give exactly the same answers), was no faster -
the network's matrices fit in the core's caches, so sharing them between
positions saves nothing; the time is the arithmetic and the loads and
stores around it, which keeping answers in registers addressed. Wider
vector instructions (AVX2 with FMA) make the network alone about 1.3x
faster and the whole player no faster. Where a GPU does pay is in training, as now, and in what a
better network could buy: a judge good enough to stop rollouts sooner (at
two turns instead of three it cost two points with this network, §6.5)
would make every rollout cheaper, and a much larger network is only
affordable in the search if it is batched.

Known weaknesses, in rough order: the lookahead is one decision deep, and
only for moves and fleeing; the split and muster rules are fixed recipes;
battles inside rollouts come from the fitted model, which is the weaker
estimator - the root's own attacks could be drawn from cached playouts
instead; and the AI still sees every legion's contents.

**How much the rollout policy matters (December 2026).** Inside the
rollouts every player moves by the one-turn planner. To see what a better
policy could be worth, one seat's rollout policy was made worse on purpose:
it took the planner's second-best move some of the time. One seat against
two, 3,000 games each (±0.9):

| Second-best move taken | Wins | Others |
|---|---|---|
| 20% of the time | 30.8 | 34.0 / 32.8 |
| 50% of the time | 27.5 | 34.6 / 35.6 |

That is about 13 points per unit of noise, so the policy's quality
matters. The cheapest improvement would be to reweight the planner's own
terms (recruit, danger where the legion ends up, danger staying, what an
attack keeps, points, enemy loss, the Titan terms, and a few it does not
use) so that it ranks moves as the lookahead does. `game_sim --record-moves`
writes, for every lookahead move decision, each candidate's terms and its
rollouts' gain over the planner's choice. `train/move_fit.py` regresses the
gains on the terms within each decision, with ridge shrinkage towards the
planner as it is, and measures on held-out games how much less the
top-scored candidate gained than the best one tried. Over 720,000
decisions from 3,000 hidden lookahead games, the planner as it is had
0.01325 and the best correction 0.01329; no correction did better.
Within the terms it already weighs, the planner's weighting is as good as
a linear refit can get. Nor did anything nonlinear on the same terms. A small network (two layers
of 64) scored 0.0145. The same network as a correction on top of the
planner's score scored 0.0140, and trained to pick each decision's best
candidate (softmax over the candidates) it scored 0.0148. The
disagreements are real: 85% of the spread of the gains is more than
rollout noise, and 5% of candidates beat the planner's choice by two
standard errors. But what they turn on is not in these terms.

A model that sees the board did no better. `--record-moves PREFIX` also
writes each decision's position (as `--record-net` does) and each
candidate's legion and destination. `train/move_net.py` scores a candidate
from the moving legion's token after the standing network's attention
(trained from scratch with the scorer), an embedding of the land it moves
to and the planner's terms, on top of the planner's score, trained to pick
each decision's best candidate. Over 718,000 decisions (3,000 hidden
lookahead games, one game in five held out), its held-out regret was
0.0149 to 0.0166 at the sharpest target. With softer targets and a slower
rate it was 0.0142 to 0.0150. The planner scored 0.0135. Every model
tried ranks the lookahead's candidates worse than the planner does, so
nothing was built into the rollouts. With this much data, the
lookahead's preferences are not learnable from the position: they
depend on the dice of the rollouts as much as on the board.

What did work is a better battle judgment inside the policy. The rollout
policy normally scores attacks with the fitted battle model, the
cheaper estimator. With `policy_playouts` it uses the player's own
playout estimator instead, the one the root uses. At 16 rollouts
(hidden, horizon 3), with the policy-playout seats marked:

| Line-up | Games | Policy playouts | Plain |
|---|---|---|---|
| One against two | 600 | 35.3 | 30.0 / 32.2 |
| One against two (second seed) | 1,500 | 34.5 | 31.5 / 31.5 |
| Two against one | 1,500 | 34.1 / 35.4 | 27.9 |

Pooled, the lone seat wins 34.7% over 2,100 games (±1.0), and the lone
plain seat loses 5.4 points (±1.2). The cost is five to seven times the
time per game: the policy now runs playouts for every attack it weighs.
Under `strong()` (128 rollouts, deep battles) a player-turn went from
0.3 s to 1.6 s on a heavily loaded machine. It pays there too, every seat
`strong()`, 1,500 games each (±1.2):

| Line-up | Policy playouts | Plain |
|---|---|---|
| One against two | 36.1 | 32.9 / 29.5 |
| Two against one | 34.0 / 33.5 | 30.7 |

So `strong()`, which the GUI plays, has it on. The library default stays
off: self-play trials would take five times as long.

The recording turned up a bug, now fixed. An attack whose estimate leaves
the attacker less than nothing (the Angel it summons is subtracted) had its
danger afterwards computed from a negative strength. That divided by zero
in the strength ratio and gave the move a score that was not a number, in
0.05% of candidates, so it sorted anywhere. Such an attack now has nothing
left to lose.

### 6.5 Stage 4 — learned evaluation
- Network: inputs are a set of legion tokens (owner, land, contents, flags)
  plus globals (scores, caretaker stock, phase, roll). Outputs a win
  probability **per player** and a policy over the factored actions. A
  separate, smaller network replaces the battle estimator.
- Search: MCTS with chance nodes, network at the leaves; training by
  self-play, replacing the hand-written evaluation.
- Pipeline: a C++ self-play binary writes samples; **Python/PyTorch trains**;
  the model is exported to **ONNX**; the engine side runs it with **ONNX
  Runtime** (C++ API, builds for Linux, Windows and Android). Batched
  inference across parallel self-play games.
- The game logic never needs to exist in Python. Python bindings (pybind11)
  are optional, for notebooks and analysis.

**First step taken (December 2026).** With the fitted battle model as the
estimator a complete 3-player game takes about 5 ms of processor time, so
self-play is cheap. The master AI's five hand-set weights were put through
a coordinate search by self-play (`game_sim --players model+x,model,model
--x caution=0.7`, 6,000 games a trial, a trial counting only if it won
clearly more than a third). They sit on a flat optimum: only a lower
weight on exposure helped, by about one point, and was adopted. More
strength has to come from structure - lookahead - not from these weights,
which is the argument for the search and the network above.

**Second step: a fitted standing estimate.** `game_sim --record` writes, for
every living player at every turn of a game, eleven numbers - the log of
its legions' worth, how many legions it has and how many can still grow,
its score, the worth of the Titan's legion and of its best legion, the mean
worth of a creature, angels, total height, and how far up the muster trees
its legions are (in legions with room, and in full ones) - and whether it
won. `train/standing_model.py` fits a linear score per player with a
softmax over the players alive (so eleven weights in all) and writes them
to `ai/standing_generated.inc`. On held-out games the winner's log-loss is
0.763, against 0.804 for share of creature worth and 0.920 for knowing
nothing. What it learned beyond worth: worth counts for about twice as much
as its share suggests (the leader wins more than proportionally), a strong
Titan legion and better creatures are good, and legion count by itself is
mildly bad. In the rollouts it is worth seven points of win rate over share
of worth (table in §6.4).

**Third step: a network over the whole position** (`ai/standing_net`,
`train/standing_net.py`). The linear estimate cannot tell three Centaurs
(a Warbear waiting for a wood) from any other 36 points, and knows nothing
of where anything stands. Muster-tree inputs were added to it and got
weights near zero (log-loss 0.7639 to 0.7634). Two networks were then
built; the second is the one in use.

*Summed legions.* Every legion is read by the same small network (61
inputs: its creatures, what it could muster where it stands right now, the
terrain, Titan power, height). The results are summed by player, and a
second network turns a player's sum, the other players' sum, its score,
legion count and turns until it moves into a score; softmax over the living
players is each one's chance of winning. Held-out log-loss 0.753 against
about 0.76 for the linear estimate - and in play, level with it, both as
the judge at the end of rollouts (42.7% against 42.0% head to head) and as
the source of stakes (§6.3). A variant trained on a nearer target, each
player's creature worth three rounds on, predicted the winner worse
(0.771) and also played level. The better fit bought nothing because the
sums lose what a position mostly is: who can reach whom.

*Legions that look at one another* (as built). The same legion tokens, then
two layers of attention between all the legions on the board before the
sum. Each pair's attention gets a learned bias from four facts: how many of
the six rolls would carry the first legion onto the second, the same the
other way, whether they share an owner, whether they are the same legion.
The reach counts come from the engine's own movement code, so the network
is told the board's geometry instead of having to learn the signs. Width
48, four heads, about 50,000 weights.

- Data: `game_sim --record-net` writes positions as fixed-size binary
  records (one turn in three) with each position's reach matrix. Training
  is PyTorch on the GPU, about ten minutes for 2.3 million positions. The
  weights are written as C++ tables and run by a hand-written forward pass
  that a test holds to the trained network's own answers. No ONNX runtime:
  at this size it would be a dependency for nothing.
- Fit: held-out log-loss 0.744 on the games the summed network scored
  0.753 on.
- Play, as the judge at the end of rollouts (600 three-player games a row,
  8 rollouts; one lookahead player of each kind and a plain planner):

  | Network's horizon | Network judge | Linear judge, same horizon |
  |---|---|---|
  | 6 turns | 43.7% | 40.7% |
  | 3 turns | 46.8% | 38.3% |

  | Network's horizon | Network judge | Linear judge at 6 turns (the old default) |
  |---|---|---|
  | 2 turns | 47.8% | 36.5% |
  | 3 turns | 49.7% | 36.3% |
  | 4 turns | 47.2% | 36.7% |

  A judge that sees threats is worth most when the simulation stops early,
  before the threats have played out; and stopping early is cheaper and
  less noisy. Network judge at three turns is now the default.
- As the source of stakes it is still level with the linear estimate
  (33.2%): the plateau of §6.3 stands.

*One round of self-improvement.* The network-guided player then played
10,000 games against itself (38 minutes on 16 cores), the network was
retrained with those and 4,000 earlier lookahead games weighted up
alongside the 100,000 planner games, and tested again: 49.0% against the
old default over 1,200 games, where the network before the round had 49.7%
over 600. No gain from one round at this size; the lookahead games are
harder to predict (log-loss 0.78 on them against 0.74 on planner games),
which is what better-matched play looks like. The retrained network is the
one shipped. With it and 16 rollouts the lookahead player wins 70% of games
against two one-turn planners.

*Retrained on current play (December 2026).* After the opening policy
(§6.6) and twelve candidates (§6.4), the network was retrained from fresh
games: 100,000 planner games and 20,000 lookahead games (8 rollouts),
the lookahead games counted twice. A second network was trained the same
way on 20,000 lookahead games in which every player was hidden (§6.7),
and a third on both. Each, judging for one lookahead player against two
with the old network (6,000 three-player games, 8 rollouts, level 33.3,
±0.6):

| Trained on | In hidden games | In open games |
|---|---|---|
| Open games | 35.7 | 37.0 |
| Hidden games | 35.9 | 35.9 |
| Both | 35.9 | 35.2 |

All three gain two to four points, and each as much in the kind of game it
was not trained on: what helps is fresh games of the current players, not
anything about hidden contents (the network judges a drawn position, which
is a whole one either way). The one trained on open games is the built-in
network now (held-out log-loss 0.771). Against it head to head in hidden games (6,000
each), the one trained on both won 32.5% and the one trained on hidden
games 31.9%: no better. `game_sim --net FILE` with players
marked `+n` sets a network saved by `standing_net.py --save` against the
built-in one.

*The caretaker's stacks (December 2026).* Stacks do run out in self-play.
Over 1,000 lookahead games, the share ending with the stack empty was
Rangers 60%, Cyclops 37%, Gorgons 27%, Gargoyles 25%, Trolls 16% and
Lions 15%. Three ways of letting the AI see this were measured in both
line-ups (3,000 games each, ±0.9) and none held; all are removed.

- A muster's worth raised by how far up the muster trees it takes the
  legion, as far as the stacks allow. Much worse: at weight 0.5 the seat
  won 26.9% against 35.5%, and at 1.0 it won 14.1%. The piece values
  already price in that progress, so counting it again overrides them.
- A muster's worth lowered only by the progress that empty stacks no
  longer allow, so it scores as before while every stack is full. Level
  at weights 1 and 2: 32.8 and 31.8 one against two, with the plain seat
  at 33.5 and 33.2 two against one.
- The share left of each stack as 24 more inputs to every legion in this
  network. It was trained beside one without them on the same fresh games
  (100,000 planner games, and 20,000 lookahead games counted twice).
  Held-out log-loss was 0.7670 with the stacks and 0.7672 without. Against
  the built-in network the version with stacks won 31.9% one against two,
  and the version without won 33.5%. Neither passes the keep rule: 1.6
  points is below 2 standard errors, and the stacks add nothing.

*Retrained again on the current players (December 2026), after
`sampled_battles` and `belief_draws`.* There were 20,000 open and 20,000
hidden games of the lookahead player with estimated battles (8
rollouts), with 100,000 fresh planner games. One lookahead seat with each
network against two with the built-in one (3,000 games, ±0.9):

| Trained on | Wins | Built-in seats |
|---|---|---|
| Open games, counted twice | 32.0 | 33.3 / 32.4 |
| Open and hidden games | 33.1 | 33.0 / 31.4 |
| Both, counted twice, and the earlier perfect-information games | 32.3 | 34.2 / 31.3 |

None is better: fresh games of today's players no longer improve the
judge, and the built-in network stays.

Still open here: the network is trained to predict the winner of games
between particular players, so it inherits their habits; it sees every
legion's contents; and rollouts remain one decision deep - a policy output
on the same network, to replace the one-turn planner inside the rollouts,
is the step after this.

### 6.6 Openings
The starting split, the mulligan and the use of a first-turn 6 were
measured by drawing them at random for every player and tabulating who won
(`game_sim` players marked `+o`, `--opening-log`, `--o-first-six`,
`train/opening_analysis.py`, `train/mulligan_table.py`), with the one-turn
planner and with the lookahead player, at 3 to 6 players: over two
million games in all, all perfect-information. The tables, the method and
the commands are in [opening-study/README.md](opening-study/README.md).
What came out, and is now the AI's opening (`opening_policy` in
`ai/master_ai.cpp`, used for whatever `MasterAiConfig::opening` leaves
unforced):

- **Split.** Split the two Gargoyles between the legions and keep the
  Centaur pair and the Ogre pair whole; whether the Titan takes the
  Centaurs or the Ogres makes no difference, so it is drawn at random. Both
  Gargoyles with the Titan - Colossus' usual choice - is among the worst:
  the Titan's legion musters well, but the other legion grows slowly. Both
  Gargoyles with the Angel (the AI's old opening) leaves a weak Titan
  legion: the planner loses it and rates the split worst by eight points,
  the lookahead player keeps it out of harm's way, and with four or more
  players does as well with it as with the gargoyles split (drawing among
  all four was tried and gained nothing measurable, so it was dropped).
- **A first-turn 6.** Teleport the Titan's legion to a Tower nobody started
  in and muster a Warlock: 3.4 to 7 points over not teleporting at every
  player count, Tower and neighbour arrangement. Tested land by land, no
  other destination does better; the inner ring is the worst. This is not
  randomised: a teleport shows the lord that makes it, and only a Titan
  musters a Warlock, so no alternative would hide the Titan.
- **Mulligan.** Roll again on a 2 (+2.4 to +4.8 points) and a 3, on a 5
  with three players and a 4 with more; keep a 1 and a 6. Rerolling pays
  more once the 6 is used well, which is why these were measured last,
  under the rest of the policy.
- Neighbours (whether the next Towers round the board are taken) changed
  nothing. Only the mulligan depends on the number of players.

Against players on the old opening, the policy wins 36.1% of 3-player games
(level 33.3, 20,000 games, lookahead), 26.1% of 4-player (level 25), 20.9%
of 5-player (level 20) and 17.4% of 6-player (level 16.7, 42,000 games);
the one-turn planner gains ten points (43.0% of 3-player games). The gain
shrinks with more players because the old split is level there for the
lookahead player and with six no Tower is empty. The GUI's AI plays the
policy (it is the default).

`MasterAiConfig::policy_opening = false` (`game_sim` players marked `+0`)
keeps the old opening for comparison.

*A first-turn 6 when contents are hidden* (§6.7). Teleporting the Titan to
muster a Warlock tells everyone where the Titan is. Measured with every
player hidden (`+h`) and, for comparison, with everyone seeing all: one
player a game has its first roll made a 6 and draws its plan; 40,000
three-player games each (lookahead, 4 rollouts, splits 0 and 5, no
mulligan, same seeds):

| Plan | Everyone sees all | Everyone hidden |
|---|---|---|
| No teleport | 34.5 ± 0.5 | 33.3 ± 0.5 |
| Titan's legion to a Tower at random | 39.1 ± 0.6 | 37.1 ± 0.5 |
| - to a Tower nobody started in (the policy) | 39.1 ± 0.5 | 37.3 ± 0.5 |
| - to a Tower the AI chooses | 39.3 ± 0.5 | 36.4 ± 0.5 |
| Angel's legion to a Tower | 34.7 ± 0.5 | 34.6 ± 0.5 |

The Warlock still pays: four points over not teleporting when contents are
hidden, against four and a half when they are not. Giving the Titan away
costs at most a point or so (the difference of differences, −0.6, is
within its standard error of about 1). The opening stands. These players
do not set out to hunt a Titan they know the place of, or to hide their
own, so a stronger hidden-information player may value the secret more.
Still open: with hidden contents a mixed split may be worth something of
its own.

### 6.7 Hidden information
In the real game a player sees the heights of other legions and only what
the rules show of their contents. `ai/legion_info` (`LegionTracker`, after
Colossus' `PredictSplits`) keeps, for one observer, what it can know of
every legion; a `MasterAi` with `hidden = true` (`game_sim` players marked
`+h`) decides each turn on one position drawn from it.

*What the rules show.* A muster shows the creature that qualified it and
what is mustered (where there is a choice, the AI assumes the least telling
recruiter is shown, the same rule the GUI uses); a teleport shows the lord;
acquired and summoned angels are public; a battle shows both legions whole
at the start and the survivors at the end, musters included. Heights are
public. A split shows nothing of who went where. A legion that flees or
concedes before battle is seen only by the two players involved.

*What the tracker keeps.* For each legion and creature, the fewest it can
hold and the most. Beyond the bounds it uses one fact a split cannot hide:
the creatures in a player's legions that have not been seen whole since
their last split add up to a known total - what the player started with,
plus every public gain, less every public loss, less what the legions seen
since hold. So seeing one legion tells about the others; with two left
unseen, seeing one gives the other exactly. A private reveal (flee or
concede to someone else) makes that total unknown to the onlookers; the
two players involved keep it. A draw from the tracker first spreads the
pooled creatures over the unseen legions within their bounds and heights,
lords first, preferring legions without one. Across whole AI games an
onlooker knows 39% of legions exactly at the start of a turn; a test holds
the true contents inside the bounds throughout and checks that hidden
players play complete games legally.

*Does hiding contents change the game?* The question was whether perfect
information makes games short - Titans easy to hunt - and so hides the
value of long-term play. Three-player lookahead games (8 rollouts, 6,000
games each, same seeds):

| | Everyone sees all | Everyone hidden |
|---|---|---|
| Mean length, player-turns | 62.5 ± 0.4 | 60.5 ± 0.4 |
| Median length | 58 | 57 |
| Titan deaths per game | 2.00 | 2.00 |
| Median player-turn of a Titan's death | 48 | 47 |

Hidden games are not longer; if anything slightly shorter. The tracker
knows a good deal (heights, musters and battles give away most of it), and
these players do nothing to hide anything - no feints, no keeping the Titan
in a legion others have never seen. So with this play, perfect information
is not why games are short, nor why the AI lacks long-term plans.

*What seeing everything is worth.* One hidden player against two that see
all wins 29.3% (level 33.3, ±0.6): about four points. With a draw for every rollout
and the retrained network (§6.5) it wins 30.3%: three points. Where they
go is not in the battles: in 3,000 such games (4 rollouts) the hidden
player and the open ones attack as often (3.56 and 3.51 a game), win as
many of their attacks (56%), are attacked as often, hold or flee alike, and
lose their Titans as often attacking (0.155, 0.153) and defending (0.114,
0.111). The cost is spread thin over where legions go and what they muster.

*One draw a turn, or one a rollout.* At first the hidden player drew one
position a turn and decided on it as if it were true. Giving each rollout
a draw of its own (rollout k of every candidate imagines the unseen the
same way, so the comparison stays paired; a candidate is the mover's own
act and changes nothing the draw fills in) averages over what it does not
know, at no extra cost. One such player against two that draw once a turn,
all hidden: 33.8% at 8 rollouts (6,000 games, ±0.6), 34.8% at 16 (18,000
games, ±0.35) - one and a half points where there are rollouts enough to
average. It is the default (`MasterAiConfig::redraw`).

*Split habits: better guesses, no better play.* Two ways of weighing the
draws by how players split were tried (commit 90b5bc4, then removed):
favouring fillings that keep like creatures together (a factor e^habit for
each creature beyond the first of its kind in a legion, one of eight draws
taken by those weights), and believing, in a share `trust` of draws, that
a legion seen splitting from a known parent is what a sensible split would
leave - the smaller part the least valuable creatures, a matched pair
before a broken one, no lord. Against AI players, who split exactly that
way, the draws became much better:

| Draws | Hidden legions drawn exactly right | Creatures misplaced per legion |
|---|---|---|
| As before | 16.6% | 1.19 |
| habit 2 | 22.6% | 1.17 |
| trust 0.5 | 44.7% | 0.80 |
| trust 0.8 | 57.2% | 0.63 |
| trust 0.8, habit 2 | 61.5% | 0.59 |

But the player did not win more: with trust 0.8 and habit 2, one hidden
player against two plain hidden ones won 33.3% over 18,000 games (16
rollouts; level 33.3), and with trust 0.8 alone 33.8% over 6,000. With a
fresh draw for every rollout the player already averages over what it
does not know, and nothing it does depends on telling one hidden legion's
contents more sharply - it neither hunts a hidden Titan nor hides its own.
The four points that seeing all is worth must lie elsewhere. Better split
guesses become worth having once play values information.

The GUI is where the better guesses are used: it shows opponents' legions as
this tracker has them - what has been seen, and for the rest the creatures
most often there over 48 draws with trust 0.8 and habit 2, marked as guesses.
The players themselves still draw with neither (`sample`'s defaults).

*Lords go with the bulk.* Every draw places a player's unseen Titan and Angels
in its tallest legions without one. Before, any hidden legion was as likely
to hold one as another, a pair as likely as a stack of six: in a game from
the GUI (three players, turn 12) the draws had Red's Titan in a pair with a
Centaur and its Angel in a pair with a Troll, so the stack of five that
really held the Angel and three Trolls looked like Ogres and Trolls alone,
or like the Titan lightly kept, and Green's Titan legion went in. Replayed
from the game's record (`game_sim --explain FILE --at N`, docs/SAVE_FORMAT.md)
with lords in the tallest legions, the draws are right and the move is
declined. Not measured in self-play.

*The Titan's legion attacks only when it is surely worth it* (`titan_doubt`,
2 for the GUI's player, 0 elsewhere). The lookahead measures every candidate
against the planner's own choice, which another must beat by `doubt`
standard errors - so an attack the planner proposed stood unless staying was
clearly better. With three or more players in, an attack by the Titan's own
legion is now never that choice: it is measured against the best other move
and must beat it by `titan_doubt` standard errors, because winning still
leaves the Titan's legion thin, slow to muster and open to the others. In
the game above, were Red's Titan really in the stack of five, the attack is
still made (+0.09 to +0.12 of standing at the GUI's depth, 2 errors or
more); an even one no longer is. Not measured in self-play:
`game_sim --x titan_doubt=2`.

*The estimate's defender may stand back.* The quick players behind a battle
estimate always come out to fight. In a game from the GUI (turn 18) Angel,
three Centaurs and a Cyclops were sent at a Titan with six others in the
Brush on an estimate of 48% to win (58% as the GUI's 12 playouts had it).
Played by the deep player on both sides the attacker wins 6.5% of 200, the
defender 18%, and 72% end in a time loss, which costs the attacker its
legion: the defender has only to keep away. Against the deep defender the
quick attacker wins 2%; it is the defender's care that matters (the deep
attacker beats the quick defender 44% to 24%). So the estimate is now also
played with a defender that stands where it came on (`hold`), and the
defender takes whichever way leaves it better off (`BattleEstimator`'s
`may_hold`; on for the GUI, `game_sim --hold-estimate`). Here that gives the
attacker 0%; in five other attacks tried, lopsided to even, the defender
prefers to fight and the estimate does not change. Twice the playouts for
an estimate (none where the attacker wins under 10% or over 95% as it is).
The battles a lookahead fights out for the turn in hand (`attack_battle`,
`flee_battle` 1) follow the estimate: where it found standing back the
better way, their quick defender stands back too. Not measured in self-play.

For the GUI an estimate's playouts are shared among all the cores (the same
answer), and the movement hint is worked out on a thread of its own: the
roll and the moves show at once and the suggestion follows (from a cold
cache 1.9 s in the position above, where it had blocked the window for 6.9).

Not yet: any play that values keeping things hidden; the GUI's AI players still see every legion.

**Fleeing.** The AI stood with a pair of Centaurs against six creatures (a
snapshot from a game; `game_sim --explain` prints the numbers behind a flee
decision). The two players of an engagement examine each other's legions
before the defender decides (rule 9.1), but the hidden player's tracker only
showed them once the battle began, so it weighed the fight against a guess at
the attacker; it now sees them at the engagement. The estimate was also on a
knife-edge there: its quick attacker lost 12 of 98 to the Centaurs, where the
real battle player loses 2 to 7. Replaying a hopeless defence with the real
battle player before standing (`flee_playouts`) was tried and is off: the seat
without it won 37.3% of 900 three-player games against 31.4% and 28.9% with
it, and after the battle evaluation's `healthy = 0` change the quick estimate
no longer loses anything to the Centaurs (98 of 98), so the case is right
without it.

Under trial (`flee_battle`, off; `tools/played_battle_trial.sh`): the planner's formula
flees or stands on win chance and value left, and only a stand is put to the
lookahead, whose battles are drawn from the outcome model - so nothing weighs
what the battle leaves behind. From a game: Ogre, Troll, Troll in a Swamp
against Ogre, Ogre, Troll with an Angel to summon. The quick estimate has the
attacker winning every time and the formula flees; but a win leaves the
attacker a remnant with its Angel in it, and the battle AI defending wins 22
to 40%. With `flee_battle` the lookahead decides either way, and each rollout
fights the battle at hand (1: quick players, 2: the player's own battle AI)
and plays on from that position. On the snapshot, mode 2 stands on all five
seeds and mode 1 flees on all five. That code replaces `flee_playouts`.

Measured (`tools/played_battle_trial.sh 3000`, three hidden lookahead players, 16
rollouts; one seat's share has a standard error of 0.9 points):

| mode | one +x against two plain | two +x against one plain |
|---|---|---|
| 1 (quick players) | +x 35.4%, plain 31.8% and 30.6% | +x 33.1% and 35.6%, plain 28.2% |
| 2 (battle AI) | +x 35.1%, plain 31.0% and 31.5% | +x 32.7% and 36.4%, plain 28.5% |

Both pass (the +x seat 2 standard errors or more ahead alone, the plain seat
behind when alone). Self-play shows only that a rule wins, so each choice
was also judged on its own: `game_sim --record-flee` keeps every flee choice
met in play, and `--flee-eval` puts each to 128 paired rollouts that fight
the battle out and play on (`MasterAi::fight_gain`, the expected standing of
fighting less that of fleeing), then scores each rule by what it gives up.
759 choices from 60 hidden three-player games; loss per choice in
thousandths of standing (the defender's chance of winning), under three
references - the battle AI to 3 player-turns, the quick players to 3, the
battle AI to 6:

| rule | fights | loss (AI, 3) | loss (quick, 3) | loss (AI, 6) |
|---|---|---|---|---|
| formula alone | 35% | 11.3 +- 1.1 | 11.5 +- 1.2 | 12.2 +- 1.2 |
| flee_battle=0 (formula, then the lookahead on a stand) | 33% | 11.4 | 11.6 | 12.5 |
| flee_battle=1 | 59% | 3.0 +- 0.4 | 2.3 +- 0.4 | 3.9 +- 0.5 |
| flee_battle=2 | 59% | 1.8 +- 0.3 | 2.2 +- 0.3 | 2.8 +- 0.4 |

Fighting was clearly (2 standard errors) better in about 430 of the 759 and
fleeing in about 125; where the quick estimate gives the attacker more than
95% (491 choices) fighting was still better in about 280. A hopeless defence
gives the attacker the full points instead of half, but what it costs the
attacker counts for more: by the standing network, 12 more points to the
attacker cost the defender 1.5 thousandths, and one Gargoyle lost by the
attacker gains it 23. The formula gives up too easily.

Mode 2 is not the default yet: the test "the lookahead player flees a
hopeless defence, and stands in an even one" (`tests/test_game.cpp`) has two
Ogres against Cyclops, two Gargoyles, two Lions and a Centaur, and mode 2
stands there on every seed. By the reference it is right to (fighting +24 to
+26 thousandths, +- 2, under every reference), but the test is left as it is
until that is decided. `MasterAiConfig::strong()` (the GUI's players and its
hint) has mode 2, with 16 rollouts and the light battle player at a flee
choice: with its own 64 rollouts and the deep player a choice took 13 s on
average and up to 58 s; so, about 1 s and at most 4.

**Attacks with an Angel to summon.** From a game: Ogre, Ogre, Troll was sent
against Ogre, Ogre, Troll, Troll in a Swamp, the planner scoring the attack
49 against 23 for a safe move to a muster. Two things were wrong. The
playout estimate counted the summoned Angel in what the attacker "has left":
alive, a gain of 24 that was only moved from another legion; dead, no loss at
all. `estimate_battle` now takes a summoned Angel's value off the attacker's
remainder (the attack scores 33). And the lookahead could not tell the two
moves apart (-1 +- 6 thousandths), because its battles are drawn from the
outcome model, which knows nothing of where the Angel ends up. Under trial
(`attack_battle`, off, same script): the battles its rollouts come to in the
turn in hand are fought, as for `flee_battle`. On the snapshot the safe move
is then ahead by 30 +- 7 (quick players) and 27 +- 7 (the battle AI), and is
chosen.

Measured, and dropped as too costly: `attack_battle=2` against plain seats
(1,500 three-player hidden games, 16 rollouts) won 35.3% against 30.7% and
31.4% - but a game took about 20 times as long (8,339 s for 1,500 games on
the whole machine), since every candidate move fights its battles in every
rollout. The two-against-one run was stopped unfinished.
Fighting only the battles with a Titan in them (`attack_titans`, December
2026, removed), with every other battle replayed or drawn as usual, took
31,508 s for 3,000 games on a third of a loaded machine (plain games: about
1,700 s) and gained nothing: one seat against two, 3,000
games, won 32.7% against 32.7% and 32.4%.

**Replayed battles (`sampled_battles`, on).** The same information without
playing anything: the estimator already plays every battle the planner
considers 16 times (quick players) to score it, and now keeps how 8 of those
playouts ended (`BattleSample`: every unit, alive or not, the arrivals
included). A battle a rollout comes to whose setup the estimator has played
is settled as one of them ended (`replay_battle`): these survivors, the
Angel summoned and taken from a legion that has one, the reinforcement
mustered, the points. Other battles are still drawn from the outcome model.
About one rollout battle in five is replayed - the turn in hand's - at no
measurable cost (544 s for 3,000 games on half the machine). Three hidden
lookahead players, 3,000 games each (one share +- 0.9): one with it won
34.9% against 30.8% and 32.1%; two with it won 33.4% and 33.0% against 31.4%.
Adopted. It does nothing for a player whose estimator is the model
(`playouts = 0`), which has no playouts to keep. Memory: about 1 KB per
setup estimated.

Estimating the other rollout battles too (`estimate_turns`, December 2026,
removed): a battle in the first K player-turns of a rollout that the
estimator had not played was played by it there and then (16 playouts,
cached), and replayed like the rest. One seat against two (3,000 games,
±0.9):

| K | Wins | Others |
|---|---|---|
| 1 (the turn in hand) | 32.5 | 32.2 / 33.0 |
| 3 (the round: the replies) | 33.7, again 32.3 | 32.6 / 31.1, 34.5 / 30.9 |
| 6 | 32.8 | 32.9 / 31.8 |

It also cost 30% more time at K = 3. The outcome model's draws are good
enough for the battles the player does not choose. Whatever
`attack_battle` gained (above) did not come from settling more battles by
playouts.

**Titan safety, measured.** Playing it, the AI sends its Titan's legion into
danger and wins battles that leave it crippled and easy prey. `game_sim` now
prints, for each player, how often it was put out and when, how often first,
and how often in a battle its own Titan's legion began or within a round after
one (`--dump-titan-deaths DIR` writes the position before each such attack).
Three hidden lookahead players: put out in about 67% of games (one of the
three wins), at player-turn 50 on average; in its Titan's own attack in about
8%, within a round after one in about 11%. Tried, each one seat against two
plain, 3,000 games (one share +- 0.9):

| change | its seat | plain seats |
|---|---|---|
| exposure by the battle model, Titan legions (`danger=1`) | 33.3%, again 31.8% | 33.0/31.2, 34.0/32.1 |
| exposure by the battle model, every legion (`danger=2`) | 31.5% | 31.9/34.2 |
| after an attack, exposure of each remnant the playouts left (`remnant_risk`) | 32.9% | 32.3/31.8 |
| other battles drawn like played ones: Angel 73%, reinforcement 22%, losses by kind (`fuzzy_battles`) | 34.8%, again 32.2% | 30.2/32.5, 33.3/32.1 |

None held (the second run of each is a fresh seed; `fuzzy_battles` two
against one: 32.0/33.2 against 32.5, then 32.5/33.9 against 31.5, about +1
pooled); all removed. In none did the Titan death rates move. Of 11 positions where a
player was put out within a round after its Titan attacked, the lookahead
seeing every legion would not have made that attack in 8 - but the hidden
player's draws of unseen legions are not biased (72.7 drawn against 72.3
actual, 5.2 off on average), so that is the noise of single decisions as
much as belief. Adopted: `belief_draws` = 8 (hidden: the planner judges an
attack over that many draws of what the defender may hold, not the one draw
the turn is decided on). One seat with it: 33.4% against 32.5 and 31.5, again
34.0% against 32.0 and 31.7 (+1.8 pooled over 6,000 games, one share +- 0.6);
two seats with it: 32.7 and 33.1 against 31.9, again 33.2 and 31.4 against
32.7 (the plain seat 32.3 against 32.6 pooled). Its seats were put out within
a round after their own Titan's attack in 10.4% of games against 11.8% for the
plain seats, in every run. About 7% more time.

Nor more caution, measured the same way: the cost of losing one's own Titan
(`titan`) 3,000 or 6,000 instead of 1,500, 32.3% and 32.6% (plain 33.7/31.6,
33.8/31.7); `caution` 1.0 or 1.4 instead of 0.7, 32.3% and 31.1% (plain
33.4/31.7, 34.5/32.0). The death rates did not move either. Nor does it pay
in self-play to chase a crippled Titan harder - the planner counts a Titan
kill by its chance squared (`titan_kill` x p^2), which hardly chases an
uncertain one, and a person does chase it: p^1 32.0% (plain 32.2/33.6);
`titan_kill` 1,000 33.5% (33.2/31.2); both 31.7% (33.4/33.0); p^1 with 1,500
30.7% (34.6/32.5). So self-play gives no lever on this: every player is the
same AI, and what a careful human punishes it does not. Positions from games
against a person are the way on (`game_sim --explain` on a GUI snapshot).

### 6.8 Collaboration
With four or more players, once one runs away with the lead - a Titan
killed, a run of good musters - the others' best chance is to gang up on
it, and to stop fighting each other, which only helps the leader.

*Tried: damage weighed by threat.* The planner weighed every loss it could
inflict on an enemy by that enemy's share of the chance that someone else
wins, to a power `gang` (and, in a second form, only once one enemy's share
reached `gang_lead` times the average). Since the rollouts play the planner
for everyone, the lookahead player then also expects the others to gang up.
Four-player games, one such player against plain ones (level 25):

| Player | Setting | Games | Its share |
|---|---|---|---|
| Planner | gang 0.5 / 1 / 2 | 40,000 each | 25.3 / 25.5 / 23.9 (±0.2) |
| Planner, one plain among three gang 1 | - | 40,000 | the plain one 24.0, the others 24.7 |
| Planner | gang 1 / 2 / 2, from a lead of 1.5 / 1.5 / 2 | 40,000 each | 25.1 / 24.0 / 24.5 |
| Lookahead (8 rollouts) | gang 1 | 6,000 | 24.3 (±0.55) |
| Lookahead, one plain among three gang 1 | - | 6,000 | the plain one 24.0, the others 24.6 |
| Lookahead | gang 1 from a lead of 1.5 | 6,000 | 24.4 |
| Lookahead, five players (level 20) | gang 1 | 6,000 | 19.8 (±0.5) |

A point at most for the planner, nothing for the lookahead player; the
code was removed.

*Why: the lookahead already does it.* The judge at the end of the rollouts
is each player's chance of winning, a softmax over all of them: cutting
down the leader raises one's own chance more than cutting down a
straggler. Counting attacks in four-player games, an attack goes to the
enemy with the best standing:

| Player | All attacks | With a runaway leader (1.5 times the average) |
|---|---|---|
| Planner | 46.5% | 48.9% |
| Planner, gang 1 | 51.3% | 56.2% |
| Lookahead, 4 rollouts | 49.4% | 54.2% |
| Chance (one enemy in the number alive) | 41.5% | 41% |

The lookahead player picks on a runaway leader almost as much as the
planner told to. What it does not do is anything that needs agreement:
truces, or leaving another player alone in exchange for the same.

### 6.9 Early risk
The idea: with three players an early attack cripples the attacker too and
the third player gains, so early on a legion can risk exposure for a key
muster, and should itself avoid real fights (small stacks that flee apart).
Two planner settings, off by default: for the first `bold_rounds` rounds (or
while no enemy legion is worth `bold_worth`) exposure counts only the share
`bold`; for the first `peace_rounds` the attacker's own expected losses in a
fought battle count `peace` times over. Measured, none helps. One trial
player (lookahead, 8 rollouts) against two current ones, three players;
level is about 32.7%:

| Trial player | Games | Wins |
|---|---|---|
| Titan-loss cost 750 all game (from 1500) | 1200 | 33.3% |
| Titan-loss cost 400 all game | 1200 | 31.6% |
| Caution 0.35 all game (from 0.7) | 1200 | 32.5% |
| Bold 5 rounds, 25% of exposure | 1200 | 32.2% |
| Bold 5 rounds, exposure ignored | 2000 | 32.8% |
| Bold 10 rounds, exposure ignored | 2000 | 31.4% |
| Bold 10 rounds, 25% | 2000 | 31.7% |
| Bold while no enemy legion is worth 140, exposure ignored | 2000 | 31.1% |
| Own losses x4 for 10 rounds | 2000 | 31.4% |
| Bold (ignored) and own losses x4, 5 rounds | 2000 | 32.6% |

How much the settings change play (`game_sim --differ --x ...`: movement
decisions where the planner's first choice differs): 25% of exposure, 2-6%
of decisions in rounds 1-5; exposure ignored, 10-22%; own losses x2, under
1% - the planner seldom picks a real fight that early anyway. The
opponents here are the cautious player itself, which seldom punishes
exposure, so boldness had its best case. Not tried: opponents that attack
early, and four or more players.

## 7. GUI

The GUI is a thin client of §5.3: draw the `view`, offer `legal_actions` as
clickable/tappable choices, animate `events`. It contains no rules, which
also means it can be replaced without touching the engine.

**Recommendation: Godot 4**, with the UI in GDScript and the engine + AI
linked in as a C++ GDExtension.

| Option | Linux/Windows | Android | Engine integration | Notes |
|---|---|---|---|---|
| **Godot 4 + GDExtension** | export templates | export templates (extension built with the NDK) | direct C++ | Built for 2D boards, sprites, touch, animation. MIT. A second small language (GDScript) |
| Qt 6 / QML | yes | yes, but the fiddliest of the four | direct C++ | One language end to end. LGPL obligations; app-like rather than game-like |
| Web UI (TypeScript) + engine as WASM | any browser | any browser, or wrapped | Emscripten | Zero install. AI is slower and threading/NN inference are constrained in the browser |
| Flutter + `dart:ffi` | yes | best-in-class | C ABI wrapper needed | Great mobile UX; weakest fit for a game board |
| SDL / Dear ImGui | yes | poor | direct C++ | Fine for a debug viewer only |

Before any GUI exists, a **text CLI** (print the board, list legal actions,
pick by number) covers development and is all the AI work needs.

Art: placeholder counters (name, power-skill, colour) drawn by the GUI. The
original counter art and board graphics are copyrighted and are not used.

## 8. Language and tooling

**Engine and AI: C++20.** For this project it is a sound choice, not merely
a familiar one: the state design is plain structs and tables (little
lifetime complexity for Rust to protect against), ONNX Runtime and LibTorch
are native C++ libraries, and both leading GUI options link C++ directly.

Rust was the serious alternative: nicer cross-platform builds (`cargo`,
`cargo-ndk`) and safer threading, at the cost of DL libraries being bindings
over the same C++ code and of the author's fluency. Not worth switching for.

- Build: CMake with presets; one configuration that works with GCC/Clang on
  Ubuntu and MSVC on Windows. CI on GitHub Actions for both from the first
  commit of code, so Windows never rots.
- Tests: doctest (single header). No other engine dependencies.
- Warnings as errors; ASan/UBSan build in CI; the random-game fuzzer runs
  under sanitizers.

### Repository layout

```
docs/            DESIGN.md, rules/RULES.md
data/            convert_colossus.py (Colossus XML -> engine/data_generated.inc; inputs not committed)
engine/          rules, state, static tables       (library, no deps)
ai/              search, evaluation, estimator     (library, depends on engine)
tools/           cli (play in a terminal), selfplay, bench
tests/
gui/             Godot project + GDExtension glue  (later)
train/           PyTorch training                  (later)
```

## 9. Testing

- **Data validation**: 96 lands; every sign has a legal counterpart;
  Block/Arch/Arrow pairing as the rules require; each battle map has 27 hexes
  and hexside hazards agree from both sides; creature values match the chart.
- **Rule tests**: each numbered rule in RULES.md that carries a behaviour gets
  at least one test named after its section; rulebook examples (the
  Ogre/Lion/Centaur strike and carry-over, the mountain muster chain) are
  transcribed directly.
- **Random-game fuzzing with invariants**: creature conservation (board +
  caretaker + dead = initial), ≤ 7 per legion, one legion per land outside
  engagements, every game terminates, `apply` only ever sees actions from
  `legal_actions`, replaying a (seed, action log) reproduces the same state.
- **Oracle checks against Colossus** for the two table-heavy areas:
  masterboard reachability per (land, roll), and battle line-of-fire.
- **Benchmarks** tracked from M1: state copies/s, random battle playouts/s,
  random full games/s.

## 10. Legal

- The rulebook PDF and its verbatim text are not committed (git-ignored).
  RULES.md is an own-words restatement — game mechanics are not
  copyrightable, the rulebook's wording is.
- "Titan" is a trademark; the project name stays "Behemoth" and the original
  art is not used.
- The repository is **GPL-2.0-only**, matching Colossus (whose sources say
  "GPL v2" with no "or later" clause). Static data is machine-converted from
  Colossus' XML files, and its rules tests may be ported.

## 11. Plan

Each milestone ends with something runnable and a stated exit test.

| # | Milestone | Contents | Done when |
|---|---|---|---|
| M0 | Skeleton + data | CMake, CI (Linux + Windows), converter script, generated tables, data-validation tests | CI green on both OSes; validation tests pass |
| M1 | Battle engine + battle lab | `BattleState`, maneuver, strike, carry-over, rangestrike + line of fire, hazards, time loss, summon, reinforce, angel acquisition; battle lab CLI (§6.3a) with ASCII hex map and scenario files; random battle fuzzer | Rule tests for RULES §8 pass, including the ported Colossus `LOSTest`/`CarryTest` cases; 1M random battles clean under sanitizers; playouts/s recorded; a human can play a custom battle against the random player |
| M2 | Battle AI, to a good level | Baselines (random, greedy 1-ply); search of §6.2 driven by the outcome scorer; puzzle suite, scenario suite and ladder (§6.3b). Iterated until it stops improving | Passes the puzzle suite; wins the ladder against the greedy baseline by a clear margin; holds up to human review in the battle lab |
| M3 ✔ | Battle estimator | `estimate_battle` (§6.3): batch playouts with the deep planner, outcome grouping and reduction, cache; then a model fitted to those results for fast lookup | Stable outcome tables for the scenario suite; the fitted model reproduces held-out simulated match-ups within a stated error; sanity properties pass |
| M4 ✔ | Masterboard engine | Full game for 2–6 players: splits, movement + signs + teleports, engagements, mustering, scoring, angels, titan death, elimination; `view`, events, public-knowledge tracking; CLI full game | Rule tests for RULES §2–7, 9 pass; 100k random full games terminate with invariants intact; reachability matches Colossus |
| M5 (v1) | GUI v1 (desktop) | Godot project, GDExtension glue, battle lab screen, masterboard + battle screens, hot-seat play, battle AI as opponent | A full hot-seat game playable on Ubuntu and Windows |
| M6 (v2) | Master AI (3 players) | Masterboard search (§6.4) using the estimator, with a richer outcome scorer | A complete 3-player game against two AIs is playable; it beats the random/greedy baselines; subjective check against Colossus' AI |
| M7 | Android | NDK build of the extension, touch layout | Installs and plays a full game on a phone |
| M8 (begun) | Learned evaluation | Self-play binary, training script, ONNX inference; battle-outcome net first, then the 3-player master net | Net-guided AI beats the M6 AI head-to-head |
| later | Maybe | Honest hidden-information play, 4–6 player AI tuning, network play, negotiation | — |

Battle comes before the masterboard because it is self-contained, it is where
the rules are densest (hazards, line of fire), and it is the half of the game
where search is well-posed. The battle AI is taken to a good level (M2) and
wrapped as the estimator (M3) before any masterboard work, since the master
AI is only as good as its battle predictions.

Only the battle-lab *screen* of M5 could usefully move earlier (after M1), if
judging the AI from an ASCII hex map proves too painful.

## 12. Open decisions

1. **GUI stack** — Godot recommended (§7); not needed until M5, and the
   engine API does not depend on the answer.
2. **Default outcome scorer** — zero-sum material difference to start
   (§6.3). The richer, non-zero-sum scorer is designed with the master AI.
