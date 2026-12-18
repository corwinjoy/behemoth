# E079 — The Dragon's volcano: why the AI defender leaves good ground (17 December, laptop)

**Question.** In the GUI lab's "The Dragon's volcano" (`mountains bottom A: giant warbear warbear troll troll
ranger ranger | D: dragon minotaur minotaur lion lion lion`) the person set up on high ground (Dragon D4 on
the volcano, Lions B4 C4 E3, Minotaurs C5 F2), then never moved, and left the attacker one Giant. The AI
defender huddles at its own edge (D5 E4 E5 F4 C5 D6), and each round would take the Dragon off the volcano.

**Results** (200 battles each, AI attacker; "survives" = defender wins + time loss):

| Defender | wins | time loss | survives | defender points |
|---|---|---|---|---|
| AI (deep) | 37 | 7 | 44 | 47.4 |
| person's set-up, then stands still | 10 | 47 | 57 | 12.8 |
| person's set-up, then the AI | 32.5 | 11 | 43.5 | 41.6 |
| AI, elevation 3 and native ground 6 | 37.5 | 19 | 56.5 | 48.0 |
| AI, defender's own ground x3 only | 35 | 14.5 | 49.5 | 44.8 |
| AI, defender's own ground x2 only | 28.5 | 10.5 | 39 | 36.5 |
| AI, holding a position not handicapped (0 for 6) | 29.5 | 9.5 | 39 | 37.8 |
| AI, handicap 3 | 32 | 8.5 | 40.5 | 41.0 |
| AI, 64 playouts a candidate for 16 | 37 | 10.5 | 47.5 | 47.4 |

Across the sets (`--compare`, deep+x against deep, 8 a scenario each way): elevation 3 / native 6
challenges -2.6 +- 2.9, battles -3.5 +- 1.8; 2 / 4 challenges -2.9 +- 2.6, battles -4.2 +- 1.9; defender-only
x3 -3.4 / +1.2, x2 -0.5 / +1.0; handicap 0 +1.0 / 0.0, 3 -1.0 / 0.0; outmatched level throughout. None kept.

**What was learned.**
- The formations the AI finds are good (four of the six best put the Dragon on D4); they lose in the plan
  chooser. Round-1 playout means for near-identical placements run from -127 to +36: sixteen playouts of a
  battle whose outcome varies by hundreds of points cannot rank a dozen candidates. Four times the playouts
  moved survival 44 to 47.5 only, so the noise is not the whole story: the playouts' one-ply players do not
  play the battle a waiting defender wins.
- Standing still survives more often but scores far fewer points (12.8 against 47.4): the AI's own play is
  not worse by its own measure, which counts points, and a time loss gives none. Whether a time loss (the
  attacker's legion gone, the defender's kept) is worth more to a game than the points is the masterboard's
  question, through the stakes.
- Kept: `battle_lab --defender human` (or attacker) now prints "AI would: ..." at each decision, so a person's
  (or Claude's) play can be set against the AI's move by move.

## Addendum (18 December, with `reach_threat` on)

100 battles each, `--seed 7`, AI attacker (survives = defender wins + time loss):

| defender | volcano survives | Marsh 140 survives |
|---|---|---|
| the AI as it is (200 battles) | 46.5% | 7% |
| the formation search's top formation, then the AI | 19% | 13% |
| the same formation, then stands still | 2% | 1% |
| (E079) the person's volcano set-up, then stands still | 57% | |

Standing still pays only from the right set-up. The formation search's top volcano formation puts the
Dragon on C5, off the volcano (its second has it on D4, as the person did), and it does far worse
than the AI's own deployment. In Marsh 140 the top formation helps the AI (13% against 7%). So the
volcano's gap is in the defender leaving (or never taking) its native high ground, not in a lack of
patience as such.
