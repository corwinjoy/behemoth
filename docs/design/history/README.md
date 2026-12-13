# Design history

How the design came about: the original plan (written before any code,
early December 2026) and, under each heading, what was built, every trial
made on the way and its numbers, kept or not. Read
[../README.md](../README.md) for what the program is now; read these for
why, and before trying something, to see whether it has been tried.

| File | Covers | Lines |
|---|---|---|
| [1-5-foundations.md](1-5-foundations.md) | Goals, lessons from Colossus, the shape of the problem, architecture, engine (§1 to §5) | 163 |
| [6.2-battle-ai.md](6.2-battle-ai.md) | The battle player (§6, §6.1, §6.2) | 137 |
| [6.3-battle-estimator.md](6.3-battle-estimator.md) | Battle estimator, model, stakes, formations, battle lab (§6.3, §6.3a, §6.3b) | 379 |
| [6.4-masterboard.md](6.4-masterboard.md) | The masterboard player: planner and lookahead (§6.4) | 353 |
| [6.5-evaluation.md](6.5-evaluation.md) | Judging a position: standing and the networks (§6.5) | 175 |
| [6.6-openings.md](6.6-openings.md) | Openings (§6.6) | 69 |
| [6.7-hidden-information.md](6.7-hidden-information.md) | Hidden information, fleeing, battles in rollouts, Titan safety (§6.7) | 321 |
| [6.8-6.9-several-players.md](6.8-6.9-several-players.md) | Collaboration and early risk (§6.8, §6.9) | 73 |
| [7-12-gui-tooling-plan.md](7-12-gui-tooling-plan.md) | GUI, tooling, testing, legal, the original plan (§7 to §12) | 115 |

- Section numbers are the same as in the design overview, so "DESIGN 6.4"
  in a code comment or a commit means §6.4: the description in
  `../README.md`, the evidence in `6.4-masterboard.md`.
- Text outside the "as built" and dated paragraphs is the plan as first
  written, left as it was even where the program went another way (ONNX,
  `view()`, events, max-n search). The overview says what was done
  instead.
- Trials from 12 December 2026 on are recorded in
  [../../experiments/](../../experiments/README.md), which also indexes
  the ones here.
