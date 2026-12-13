# Design history: GUI, tooling, testing, legal, the original plan (§7 to §12)

Part of the [design history](README.md): the plan as first written and, under it, what was
built and every trial with its numbers. What the program is now: [../README.md](../README.md).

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
