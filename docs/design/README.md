# Behemoth — design

What the program is and why it is shaped this way, as built (December
2026). How it got here, with every trial and its numbers, is in
[history/](history/README.md), one file per topic under the same section
numbers (table at the end). Other documents: [../AI.md](../AI.md) walks
through the AI's algorithms in detail;
[../experiments/](../experiments/README.md) is the plan and the record of
trials; [../rules/RULES.md](../rules/RULES.md) is the game.

## 1. Goals

1. A fast, self-contained **rules engine** for the whole game, masterboard
   and battle, that can be copied, searched and simulated millions of
   times.
2. A strong **AI**.
3. A separate **GUI**, portable across Ubuntu and Windows, with a route to
   Android.

Not goals: network play, variants, negotiated battle settlements, a lobby.

Where it stands: the engine plays the full game for 2 to 6 players; the
AI plays whole games and beats its own earlier versions by wide margins,
but loses to a good human player (experiments/E001); the GUI runs on
Linux, with Windows built but little tested and Android not begun.

## 2. What Colossus taught

[Colossus](https://github.com/cleka/colossus-titan) (130,000 lines of
Java, GPLv2) is the earlier open implementation. The decisions taken
against its example:

| In Colossus | Here |
|---|---|
| Rules spread over game, server and client | One engine library owns the rules |
| The client mirrors game state, synced by text messages | The GUI holds no rules and no state of its own: it draws the engine's state and offers its legal actions |
| The AI mutates live state, so cannot search | State is a plain value: copy it and search the copy |
| A one-ply battle AI; battle outcomes guessed from a point ratio | Battles are searched and played out; a battle-outcome estimator is a component in its own right (§6.3) |
| Sockets and threads even for local play | In-process calls |
| 26 variants, with string lookups and special cases | The standard game only, its data in tables |

Colossus remains the source of the static data and the artwork, and the
reference for rules questions.

## 3. The shape of the problem

Titan is not chess-shaped, and the design follows from how:

- **Chance.** One movement die a turn, many strike dice in a battle. The
  engine never rolls: a roll is an action taken by "chance", with its
  probability.
- **Hidden information.** Legion contents are secret until shown. The
  engine holds the truth; an AI that may not see it plays on positions
  drawn from what its player has seen (§6.7).
- **2 to 6 players.** A value is a number per player, never a single
  score. The AI is developed on three-player games.
- **Huge compound moves.** A turn moves any subset of a dozen legions; a
  battle maneuver places up to seven creatures. The engine exposes small
  sequential actions (move one legion, move one creature) and leaves the
  grouping to whoever searches.
- **A game inside a game.** The masterboard search cannot play out every
  battle it considers, so battles are a separate state with their own
  player, and the masterboard uses an estimate of how they end.
- **Not zero-sum, even in a battle.** With three players both sides of a
  battle can bleed to the third's gain. What each creature is worth in a
  battle is therefore handed in by the masterboard player (§6.3, stakes).

## 4. Architecture

```
            ┌──────────────────────── one process ─────────────────────────┐
  GUI  ─────┤  GameState      ◄──┐                  ┌──► AI (own thread)   │
 (Godot)    │  legal_actions  ◄──┤  engine (C++)    │    searches copies   │
            │  apply(action)  ───┤  rules only:     ├──► returns an action │
            │                    │  no I/O, no dice │                      │
            │                    └─ static tables   │                      │
            └──────────────────────────────────────────────────────────────┘

  Offline:  game_sim / battle_gen (C++) ──data──► train/*.py (PyTorch) ──► ai/*_generated.inc
```

Three layers with one-way dependencies: `engine` ← `ai` ← front ends (the
command-line tools and the GUI's extension). The engine depends on the
standard library only. The fitted models are compiled in as tables of
weights and run by hand-written code: no inference library at run time.

## 5. Engine

### 5.1 Static data

Creatures, the 96-land board with its signs, muster trees and the eleven
27-hex battle maps are immutable tables in the binary
(`engine/data_generated.inc`, converted once from Colossus' XML by
`data/convert_colossus.py`). Creatures, lands, terrains and hexes are
small integers; there are no strings in the engine. Movement on the
masterboard is worked out from the signs (`engine/masterboard.h`:
`legion_moves`, `lands_entered`, `tower_teleport_reach`).

### 5.2 State

Plain structs with fixed-size arrays: no heap, no pointers. A copy is a
`memcpy`, and the AI makes millions.

- `GameState` (`engine/game.h`): players (score, Tower, markers, alive),
  a fixed pool of legions (owner, land, creature counts, moved and
  mustered flags, entry side), the caretaker's stock, turn, stage, roll,
  the engagement in hand and its `BattleState`.
- `BattleState` (`engine/battle.h`): terrain, round, phase, side to act,
  up to sixteen units (type, hex, hits, flags), summon and reinforcement
  bookkeeping. It stands alone: a battle can be set up from a
  `BattleSetup`, searched and played to the end with no game around it.

### 5.3 One state machine

```cpp
void legal_actions(const GameState&, std::vector<GameAction>&);
int  to_act(const GameState&);            // a player, or kChance
double probability(const GameState&, const GameAction& chance_action);
void apply(GameState&, const GameAction&);
```

and the same four for `BattleState`.

- **Every decision is an action**: splits, each legion's move, which
  engagement next, flee or fight, each creature's move and strike, carry,
  summon, reinforce, acquire, muster. A turn is a sequence of them; the
  `Stage` says which kind is due.
- **Dice are actions**, taken by chance: a movement roll, or a strike's
  hit count with its exact binomial probability (not the individual
  dice). A real game samples one; a search may enumerate them; a replay
  supplies the recorded one. This is what makes games reproducible and
  save files a list of actions.
- Callers only ever apply actions that `legal_actions` returned.

A saved game is the starting position and every action since, in words
([SAVE_FORMAT.md](../SAVE_FORMAT.md), `engine/state_text.*`); loading plays
it over. The same text format describes a position written by hand.

### 5.4 Hidden information

The engine knows nothing of who has seen what: `GameState` is the truth.
What a player may know is rebuilt outside it by watching the actions
(`ai/legion_info`, §6.7), which is also how a loaded game gets it back.

### 5.5 Left out

Negotiation, variants, timers, networking, undo (the GUI keeps earlier
states: they are values).

## 6. AI

Everything here is described at more length, with file and function
names, in [../AI.md](../AI.md). The measurements behind each choice are
in [history/](history/README.md) under the same numbers.

### 6.1 Baselines

A uniformly random player, for testing the engine (millions of random
games with invariant checks) and as the floor in comparisons.

### 6.2 The battle player (`ai/battle_ai`)

Two sides, perfect information, dice.

- **Strikes.** Forced strikes first; strikes with a choice (target,
  whether to take a harder number so that excess hits carry, where the
  carry goes) are searched exactly, with the dice as chance nodes.
- **Maneuvers** are planned whole, not creature by creature.
  - *Fast*: creatures are placed one at a time on the hex that evaluates
    best given those already placed; several orders are tried.
  - *Light* and *deep*: such plans are made in several styles (pressing,
    holding back, keeping away), and the best twelve are each judged by
    playing the battle to its end 4 (light) or 16 (deep) times on the
    same dice, both sides fast. Deep also weighs holding a choke point
    (§6.3, formations).
- **Evaluation** of an unfinished battle, hand-weighted
  (`BattleWeights`): material by remaining health, the coming strikes,
  what the enemy can reach next, high and native ground, the clock (an
  attacker running out of rounds trades freely; a defender stalls), and
  two terms that keep a defending Titan in a corner behind its guards
  while the enemy is strong.
- A finished battle is valued by the stakes of the survivors and the
  points scored (§6.3).

The masterboard AI fights its real battles with the light player; the
GUI's opponents with the deep one, which is worth far more in games than
any masterboard setting.

### 6.3 Knowing how a battle will end

Three things answer "what happens if these two legions fight here":

- **The estimator** (`ai/estimator`): the battle is played 16 times by
  quick players and the results averaged: win chances, points, value
  left on each side, Titan deaths. Cached by setup. The defender may
  also be allowed to stand back and wait for the clock where that serves
  it better. The last positions of eight playouts are kept, so that a
  lookahead can continue from an actual ending.
- **The model** (`ai/battle_model`): a small network fitted to 360,000
  battles from real games, giving a distribution over eight outcome
  classes (who wins, keeping little, some or most; mutual; time loss).
  Instant; less accurate. Used where playouts are too slow: inside
  rollouts, and by the `model` players of `game_sim`.
- **Stakes**: before a real battle the masterboard player tells the
  battle player what each creature is worth, as the change in its
  owner's standing (§6.5) if that creature were gone. The Titan's stake
  is a measured constant.

**Formations** (`ai/formations`): for a side's creatures and the enemy it
faces, the positions where few can strike it at once and on bad terms,
worked out from the map and the rules of movement and striking rather
than from a table per terrain.

**Battle lab** (`tools/battle_lab`): any battle from one line of text, to
watch, play, run in batches, or to set two battle players against each
other on the same dice. `tests/scenarios/` holds suites of battles.

### 6.4 The masterboard player (`ai/master_ai`)

Two layers.

**The one-turn planner** scores every legal move of every legion, each
on its own, against that legion staying put: the creature it could
muster there; for an attack, the estimator's expected gains and losses,
points, and the chance of either Titan dying; less its exposure to each
enemy legion that could reach it and would probably win. It takes the
best move while any scores above zero. Splits and musters follow fixed
rules (a seven-high legion sheds its two cheapest creatures; muster the
most valuable on offer); fleeing follows a formula on the estimate.

**The lookahead** treats the planner as a proposer. The planner's best
twelve moves, and stopping, are each played on for three player-turns
sixteen times, every player following the planner and battles settled at
once (from the estimator's kept playouts, or drawn from the model); the
mover's standing at the end (§6.5) is averaged, every candidate facing
the same dice; and a candidate replaces the planner's choice only if it
is better by more than one standard error. This is rollout policy
improvement, one decision deep. It is not a tree search and it has no
plans: see [../AI.md](../AI.md) §8 for what follows from that, and
[../experiments/PLAN.md](../experiments/PLAN.md) for what is being done
about it.

`MasterAiConfig::strong()`, which the GUI plays, looks four turns ahead
with 128 rollouts, fights with the deep battle player, lets the lookahead
decide whether to flee by fighting the battle out, and has the rollouts'
players judge attacks by playouts.

### 6.5 Judging a position (`ai/standing_net`)

A player's *standing* is an estimate of its chance of winning. Each
legion is a token (its creatures, what it could muster where it stands,
the terrain); two layers of attention let legions look at one another,
steered by how many of the six rolls would carry one onto another;
tokens are summed by player, and a softmax over the players gives the
chances. About 50,000 weights, trained on the winners of self-play games
(`train/standing_net.py`). A linear estimate on eleven numbers
(`standing()`) is kept for comparison.

### 6.6 Openings

Measured over two million games and built in (`opening_policy`): the
Gargoyles are split between the two starting legions; a first roll of 2
or 3 (and 5 with three players, 4 with more) is rolled again; a
first-turn 6 teleports the Titan's legion to an empty Tower for a
Warlock. Tables in [opening-study/](../opening-study/README.md).

### 6.7 Hidden information (`ai/legion_info`)

`LegionTracker` keeps, for one player, what the rules have shown of every
other legion: bounds on each creature, and the total a player's unseen
legions must add up to. A hidden player decides on positions drawn from
that: one a turn for planning, eight for judging an attack, and one for
every rollout. Nothing in the AI yet values keeping a secret or finding
one out. In the GUI, the AI opponents play hidden.

### 6.8 Several opponents

Nothing special is built. Because standing is a chance of winning among
all the players, cutting down the leader already scores better than
cutting down a straggler, and the lookahead does pick on a runaway
leader. Truces and other agreements are beyond it.

### 6.9 Early risk

Settings for bolder early play and for avoiding early fights exist
(`bold_*`, `peace_*`) and are off: none helped.

## 7. GUI (`gui/`)

Godot 4, with the interface in GDScript and the engine and AI linked in
as one C++ extension class, `Behemoth` (`gui/extension/behemoth_gd.cpp`).
The scripts draw the state, offer the legal actions as things to click,
and apply the one chosen; they hold no rules, so the GUI could be
replaced without touching the engine. The AI runs on its own thread.

Godot was chosen over Qt/QML, a web front end over WebAssembly, Flutter
and SDL for being made for 2D boards and touch, exporting to Linux,
Windows and Android, and linking C++ directly. What the GUI offers is in
[gui/README.md](../../gui/README.md).

## 8. Language and tooling

C++20 for the engine and AI: the state is plain structs and tables, and
the GUI links C++ directly. Python (PyTorch, scikit-learn) only for
fitting models offline; the game logic does not exist in Python.

- CMake with presets (`dev`: Debug with sanitizers; `release`), GCC or
  Clang on Linux and MSVC on Windows, warnings as errors. CI builds and
  tests both on every push.
- doctest for tests; no other dependency in the engine or the AI.

```
engine/   rules, state, static tables          (library, no dependencies)
ai/       players, estimators, fitted models   (library, on engine)
tools/    game_sim, battle_lab, battle_gen, legion_sim, trial.sh
tests/    unit tests; scenarios/ (battles); games/ and positions/ (from play against people)
gui/      Godot project and the extension
train/    fitting scripts; write ai/*_generated.inc
data/     convert_colossus.py
docs/     design/ (this file, history/), AI.md, experiments/, rules/, and the rest
```

## 9. Testing

- **Data**: 96 lands, every sign with its counterpart, 27 hexes a map
  with hexside hazards agreeing from both sides, creature values as on
  the chart.
- **Rules**: tests named for the sections of RULES.md, with the
  rulebook's own examples; line-of-fire and carry cases ported from
  Colossus.
- **Random games with invariants**: creatures conserved, at most seven to
  a legion, every game ends, replaying a record gives the same state.
- **AI**: tactical cases for the battle player; whole games played
  legally by every kind of player, hidden ones included; the compiled
  networks held to the answers of the trained ones.
- **Strength** is not a unit test: a change is measured in games
  ([CONTRIBUTING.md](../../CONTRIBUTING.md)), and against positions from
  games with people (`tests/positions/`).

## 10. Legal

- GPL-2.0-only, as Colossus is; the static data and artwork come from
  it.
- The rulebook and its wording are not in the repository. RULES.md is a
  restatement: mechanics are not copyrightable, wording is.
- "Titan" is a trademark; the project is "Behemoth" and uses none of the
  original art.

## 11. Status

| Milestone | State |
|---|---|
| Engine: battle and masterboard, 2 to 6 players | done |
| Battle AI, battle lab, battle estimator and model | done; refinement continues |
| Masterboard AI for three players | done as a one-decision lookahead; multi-legion strategy is the open work ([experiments/PLAN.md](../experiments/PLAN.md)) |
| Learned evaluation | position network and battle model in use; no learned policy |
| Hidden-information play | plays from what it has seen; does not play *for* information |
| GUI, desktop | done on Linux; Windows to be checked ([RELEASING.md](../RELEASING.md)) |
| Android | not begun |
| Release binaries | outlined ([RELEASING.md](../RELEASING.md)) |
| Network play, negotiation, 4 to 6 player tuning | later, maybe |

## 12. Open questions

1. How to get plans that need several legions, and a sense of position,
   into the masterboard play: the subject of `experiments/PLAN.md`.
2. Whether the masterboard player should be measured mainly against
   itself (cheap, blind to what people punish) or against positions from
   human games (scarce).
3. Play that values information: hiding the Titan, scouting.
4. Whether a learned policy has any place, given that every one tried
   made the lookahead worse (`history/6.4-masterboard.md`).

## History, by section

| Section | History |
|---|---|
| Goals, lessons from Colossus, the shape of the problem, architecture, engine (§1 to §5) | [history/1-5-foundations.md](history/1-5-foundations.md) |
| The battle player (§6, §6.1, §6.2) | [history/6.2-battle-ai.md](history/6.2-battle-ai.md) |
| Battle estimator, model, stakes, formations, battle lab (§6.3, §6.3a, §6.3b) | [history/6.3-battle-estimator.md](history/6.3-battle-estimator.md) |
| The masterboard player: planner and lookahead (§6.4) | [history/6.4-masterboard.md](history/6.4-masterboard.md) |
| Judging a position: standing and the networks (§6.5) | [history/6.5-evaluation.md](history/6.5-evaluation.md) |
| Openings (§6.6) | [history/6.6-openings.md](history/6.6-openings.md) |
| Hidden information, fleeing, battles in rollouts, Titan safety (§6.7) | [history/6.7-hidden-information.md](history/6.7-hidden-information.md) |
| Collaboration and early risk (§6.8, §6.9) | [history/6.8-6.9-several-players.md](history/6.8-6.9-several-players.md) |
| GUI, tooling, testing, legal, the original plan (§7 to §12) | [history/7-12-gui-tooling-plan.md](history/7-12-gui-tooling-plan.md) |
