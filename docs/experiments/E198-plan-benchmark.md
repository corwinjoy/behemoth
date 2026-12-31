# E198: the empty-board plan benchmarked against a person's moves

The user, 30 December: a table by dynamic programming over the board, tuned by its discount (or horizon) until the
centre line dominates, then "look at moves under this approach vs what humans do". The planner of E186
(`planned_growth`: one legion alone, value of each land = mean over the six rolls of the best of staying, moving, or
moving and mustering) is that table for the whole legion at once, so it was used as it is, with three knobs: the
chance of living a turn (flat), the horizon in musters, and a scale on the centre line's creature values (Warbear,
Minotaur, Giant, Dragon, Colossus).

## Two Lions: the discount does not separate Minotaur from Ranger

`game_sim --plan-study "Lion Lion" --musters M --discount D`, value of arriving and mustering:

| Musters | Discount | Minotaur (Mountains) | Ranger or Lion (Plains) |
|---|---|---|---|
| 4 | 0.90 | 52 | 51 |
| 4 | 0.95 | 63 | 59 |
| 4 | 0.98 | 75 | 72 |
| 6 | 0.90 | 70 | 69 |
| 6 | 0.95 | 92 | 88 |
| 6 | 0.98 | 134 | 129 |

The Minotaur is always the pick, by 1 to 5 points. Taking the Ranger only delays the Minotaur, and a patient discount
makes the delay cheap. The lever on the gap is the creature values, not the discount.

## The benchmark (`game_sim --review-centre FILE --discount 0.95 --strong`, the "P" rows)

At every movement phase of the 30 saved games (two duplicates removed), every legion of a person's under seven high
with more than one free move, where neither the person nor the GUI's player (replaying the phase) attacked: the plan's
value of the best free move or of staying, of the person's move, and of the AI's. 1,690 decisions (351 by a Titan's
legion); the person and the AI end on different lands in 550. "Best" is within 0.5% of the plan's best value.

| Centre-line scale | Discount | Musters | Person's move is the plan's best | AI's move is | Where they differ: plan rates the person's higher / the AI's higher |
|---|---|---|---|---|---|
| 1.0 | 0.95 | 4 (E186's) | 69.5% | 64.0% | 287 / 180 |
| 1.0 | 0.90 | 6 | 72.8% | 67.6% | 294 / 191 |
| 1.5 | 0.90 | 6 | **74.0%** | 65.5% | 322 / 167 |
| 1.5 | 0.85 | 4 | 73.7% | 66.4% | 312 / 182 |
| 2.0 | 0.85 | 4 | 72.4% | 64.0% | 325 / 169 |
| 2.0 | 0.95 | 6 | 64.5% | 57.8% | 297 / 172 |

All 36 settings: the person 64.5 to 74.0%, the AI 57.8 to 67.6%; the person is ahead of the AI at every one, by 2 to 9
points. At 1.5 / 0.90 / 6 by kind of legion: a Titan's legion 81.8% against 68.9%, others 71.9% against 64.6%. The AI
ends on the person's land in 67.5% of the 1,690.

## Reading

- **The plan sides with the person about two to one where the person and the AI differ** (322 to 167 of 489 decided,
  66 +- 2%), at every setting. A plan that knows nothing of other legions predicts the person's quiet moves better
  than the AI's own choice does (74% against 67.5%).
- **Tuning moves it little**: 69.5% at E186's setting, 74.0% at the best. A lower chance of living (0.85 to 0.90), a
  longer horizon and the centre line at 1.5 times its fitted values fit best; 2.0 is past the best.
- **A quarter of the person's quiet moves are not the plan's best.** Those are where other legions matter (threat,
  blocks, attacks set up), which the plan does not see.
- This is agreement with a person, not strength (CLAUDE.md: self-play cannot punish what a person punishes, and the
  person is not the last word either). E186 put this plan into the lookahead as a credit and games were level
  (+1.8 +- 1.5); the credit there moved the AI's choice little (high creature 281 to 301 of 400; approach unchanged).

## Next

The plan as a credit was too weak to change the move. The test this result asks for is the plan deciding the quiet
moves outright: when no enemy legion can reach the legion or its destination, take the plan's best move; otherwise
the lookahead as now. That is an override (OVERVIEW section 8, first paragraph), shown first on the saved games to
raise the AI's 65% toward the person's 74%, then mined and played on as a position test.
