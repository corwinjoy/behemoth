# Contributing to Behemoth

Behemoth is an implementation of the Titan board game: a rules engine, AI
players and a Godot front end. Fixes, rule corrections, AI experiments and
GUI work are all welcome.

## Getting started

    cmake --preset dev            # Debug + AddressSanitizer/UBSan
    cmake --build --preset dev
    ctest --preset dev

(`./build.sh --test` builds the release preset and the GUI and runs both
test suites in one go.) Needs CMake 3.24+, a C++20 compiler (GCC, Clang or MSVC) and git; nothing
else (doctest is downloaded for the tests). Use the `release` preset for
anything you time or measure. The GUI has its own build: see
[gui/README.md](gui/README.md). Training scripts need Python with `numpy`,
`scikit-learn` and `torch` (see [README.md](README.md)).

## Where things are

| | |
|---|---|
| `engine/` | Rules and state. No dependencies, no I/O, no randomness: dice are chance actions the caller picks |
| `ai/` | Players, on top of the engine |
| `tools/` | Command-line programs: `game_sim`, `battle_lab`, `battle_gen`, `legion_sim` |
| `tests/` | doctest, one file per area; `tests/scenarios/` are battle suites |
| `gui/` | Godot project; `gui/extension/` wraps engine and AI as one class |
| `train/` | PyTorch/scikit-learn fitting; writes the `*_generated.inc` tables |
| `docs/` | [design/](docs/design/README.md) (the design as built; `history/` has every earlier measurement), [experiments/](docs/experiments/README.md) (the plan and the record of trials), [AI.md](docs/AI.md) (how the AI plays), [rules/RULES.md](docs/rules/RULES.md), [SAVE_FORMAT.md](docs/SAVE_FORMAT.md) |

Read `docs/AI.md` before changing the AI and `docs/rules/RULES.md` before
changing the rules.

## Code

- C++20, no compiler extensions. Warnings are errors (`-Wall -Wextra
  -Wpedantic -Wconversion`, `/W4` on MSVC); the code must build on GCC and
  MSVC, and CI checks both.
- Follow the file you are in: four-space indent, `snake_case` functions,
  `CamelCase` types, `kConstants`, trailing `_` on members. Comments say
  why, in plain sentences.
- The engine stays dependency-free and deterministic. Anything random takes
  a seed or an `std::mt19937_64`; do not use the standard library's
  distributions or `std::shuffle` (they differ between platforms; see
  `uniform01` in `ai/battle_ai.h`).
- The GUI holds no rules. It draws the state, offers `legal_actions` and
  applies the one chosen. A rule belongs in `engine/`.
- No new dependencies in `engine/` or `ai/`. The networks run from
  generated tables by hand-written code for that reason.
- Do not edit `*_generated.inc` by hand. `engine/data_generated.inc` comes
  from `data/convert_colossus.py`, the others from the scripts in `train/`
  (commands in `README.md`).
- A deliberate shortcut with a known ceiling is marked `// ponytail:` with
  the ceiling and the way up.

## Tests

- A rule change comes with a test named after its section of `RULES.md`.
- A bug fix comes with the test that failed before it.
- Run `ctest --preset dev` (sanitizers) before pushing. For GUI changes
  also run the two headless checks in `gui/README.md`.

## Changing the AI

Playing strength is decided by games, not by argument. The rule used
throughout `docs/design/history/` and `docs/experiments/`:

1. Put the change behind a `MasterAiConfig` / `BattleAiConfig` field, off
   by default, so `game_sim --x name=value` (players marked `+x`) or
   `battle_lab --compare` can set it against the current player.
2. Play it both ways: one seat with the change against two without, and
   two with against one without, on the release build.

       build/release/game_sim --players model+r+x,model+r,model+r --games 3000 --x name=value
       build/release/game_sim --players model+r+x,model+r+x,model+r --games 3000 --x name=value

3. Keep it only if its seat is ahead by two standard errors alone and the
   plain seat is behind when alone. 3,000 three-player games give a
   standard error of about 0.9 points on one seat's share.
4. Write it up as an experiment in `docs/experiments/` (its README has
   the template and the ledger), with the command, the number of games
   and the error, whether it was kept or not. Negative results are kept
   on purpose: they are why the next idea is not tried twice. Code for a
   change that did not hold is removed.

A battle-AI change that wins battles can still lose games (`design/history`
§6.2): confirm it in `game_sim` before adopting it. For a single position,
`game_sim --explain FILE --at N` on a saved game shows what the AI saw and
how it scored each move.

## Legal

- The project is **GPL-2.0-only** (see `LICENSE`), as is Colossus, from
  which the static data and the artwork come. Contributions are accepted
  under the same licence.
- Do not commit the rulebook or its wording. `docs/rules/RULES.md` is a
  restatement in our own words; the verbatim text is git-ignored.
- Do not add the original game's art or use its name for the project. The
  artwork in `gui/assets/` is Colossus' (see `gui/assets/README.md`).
- Code ported from Colossus is fine (same licence): say so in the commit.

## Commits and pull requests

- One change per commit; the message says what changed and why, in a
  sentence or two, with the measurement if it is an AI change.
- Open a pull request against `main`. CI builds and tests on Ubuntu (Debug
  with sanitizers, and Release) and Windows (MSVC); it must be green.
- Keep `README.md`, `docs/AI.md` and `gui/README.md` in step with what you
  change.
