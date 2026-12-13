# Design history: Goals, lessons from Colossus, the shape of the problem, architecture, engine (§1 to §5)

Part of the [design history](README.md): the plan as first written and, under it, what was
built and every trial with its numbers. What the program is now: [../README.md](../README.md).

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
