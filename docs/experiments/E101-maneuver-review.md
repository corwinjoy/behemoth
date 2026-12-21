# E101 — a person's maneuvers against the tree search's (21 December, laptop)

**Question.** Where the person out-plays the battle AI, is the person's placement missing from the
search's candidates, or is it there and valued too low?

**Tool.** `game_sim --maneuvers FILE.behemoth`: every maneuver a person made in a saved game's
battles. The game's tree search plans the same maneuver; printed are the number of candidates,
whether the person's placement was one, its value by the search beside the search's best, and -
where they differ by more than 5 - both placements fought on to the end 16 times by the game's
battle player on both sides, with dice. No stakes (creatures at their points).

**Result, the eight games in `saves/` (195 maneuvers).**

- 144 of 195 (74%) of the person's placements were not among the candidates (median 12 candidates).
- The search valued the person's placement lower by more than 5 in 119, higher in 16.
- Fought on (135 that differ), person's less search's: margin +0.8 +- 1.2, wins +1.5% +- 1.2;
  the person's better in 68, worse in 65. Level.
- Where the search valued the person's lower by more than 50 (49): margin +5.8 +- 2.4 for the
  person's. Where it valued the person's higher (16): +3.5 +- 2.3, wins +6.9% +- 3.4.
- Marsh 140 (16 December game): the person's ahead in all four maneuvers that differ (16 fights each).

**Reading.** One placement of the person's, with the AI playing on from it, is worth what the
search's own is: the person's edge is not in single placements the search lacks. The search's
values do not tell the two apart - a placement it puts 50 points behind is, fought on, slightly
ahead - so its differences between candidates of this size are mostly noise, which is also why a
network taught its outcomes (E100) plays as material does.
