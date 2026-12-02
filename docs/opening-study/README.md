# Opening study — state on 2026-12-01, and where to resume

Question (three parts): the best starting split; when to take the mulligan;
what to do with a first-turn 6. Then encode the answers as the AI's opening
policy, randomised between near-equal options so that opponents cannot read
it once legion contents are hidden. Nothing here has been encoded yet: the
AI still starts with Titan + 2 Centaurs + Ogre, never takes the mulligan, and
treats a 6 like any other roll.

## Method

Every player marked `+o` in `game_sim` draws its opening at random
(`MasterAiConfig::opening`): one of the seven splits, a mulligan rule (reroll
or keep, independently for each first roll), and a plan for a first-turn 6.
`--opening-log` writes one row per player: Tower, which Towers are taken,
what it did on its first turn, the network's estimate of its standing after 4
and 8 rounds, and whether it won. Because the choices are drawn at random,
differences between rows of `train/opening_analysis.py`'s tables are the
effect of the choice. All of it is perfect-information play.

Two kinds of player were used: the one-turn planner (`model+l+o`, fast: 250
games a second) and the lookahead player (`model+r+o`, about 3 games a second
on 16 cores). **They disagree on the split, so the planner tables alone must
not be encoded.**

## Findings so far (3 players; 33.3% is level)

Tables in this directory: `planner_3p_400k_games.txt` (planner, 400,000
games), `lookahead_3p_80k_games.txt` (lookahead, 80,000 games in two runs of
40,000, seeds 41 and 42; the second run also logs what becomes of each
legion), `six_planner_3p_400k_games.txt` (a first-turn 6, below), and
`planner_3p_focused_partial.txt` (an earlier partial run, splits 0 and 5
only, AI-chosen teleports).

**Split.** T: = with the Titan, A: = with the Angel. Win %, 3 players.

| Split | Planner (±0.1) | Lookahead (±0.3) |
|---|---|---|
| T:CCG A:GOO (gargoyles split, pairs kept) | 37.8 | 35.5 |
| T:GOO A:CCG (gargoyles split, pairs kept) | 37.8 | 35.2 |
| T:COO A:CGG (gargoyles with Angel) | 29.4 | 34.2 |
| T:CCO A:GGO (gargoyles with Angel; the AI's current split) | 29.9 | 33.8 |
| T:CGG A:COO (gargoyles with Titan) | 32.5 | 31.8 |
| T:GGO A:CCO (gargoyles with Titan) | 32.5 | 31.4 |
| T:CGO A:CGO | 33.5 | 31.5 |

- **Settled: split the gargoyles and keep the Centaur pair and the Ogre pair
  whole.** Best for both players, and the two ways of doing it (Titan with
  the Centaurs or with the Ogres) are level (35.5 and 35.2, difference
  within one standard error), so the policy can draw between them.
- **Gargoyles with the Angel: second best for the lookahead player, not
  level with the best.** The partial run's 35.3 was luck: over 80,000 games
  it is 1.3 to 1.7 points behind (four to five standard errors). The planner
  rates it far worse (8 points behind) because it leaves the Titan's legion
  weak - it musters nothing on turn 1 about 31% of the time against 12% for
  the best splits, and in planner games the Titan falls by round 16 33% of
  the time against 26%. The lookahead player keeps that legion out of harm's
  way (Titan fallen by round 16: 35% against 34%), so it loses little. The
  network's standing after 8 rounds badly underrates it (s8 27% against a
  34% win rate): it reads a weak Titan legion as a weak position.
- **Why gargoyles with the Titan does poorly although the Titan musters a
  Cyclops on turn 1 55% of the time:** the Titan's legion is fine - after 8
  rounds it is the strongest of any split (worth 102 against 100 for the
  best split; lookahead run), and the Titan falls no more often. What lags
  is everything else the player has: the worth of its other legions after
  4 rounds is 104-105 against 113-114, and after 8 rounds 165-166 against
  185-186. The likely reason (not measured directly): a lone Gargoyle
  gives the Angel's legion a third muster line (a second Gargoyle in Brush
  or Jungle, then a Cyclops); with both in the Titan's legion only that
  legion has it. Same picture for the planner (other legions 180-182 against 203
  after 8 rounds).
- Colossus (`variants/Default/DefaultHint.java`) mostly puts both gargoyles
  with the Titan - the option that does worst here. Its fallback code mixes
  "CMU" (gargoyles together) and "MIT" (split) by Tower.
- Moving first matters more than any split: Tower 600 wins 41.9% with the
  best split and Tower 100 34.4% (planner). A neighbour at the next Tower up
  costs about 6 points; one at the next Tower down about 3 fewer.
- **4+ players not yet run.** The user's point: with four or more the centre
  is crowded and the choice becomes contesting it or circling the edge to
  build jungle stacks, so the split may well differ. Run and record per
  player count; do not carry the 3-player answer over.

**Mulligan** (win% keeping the first roll / rolling again):

| First roll | Planner, random 6-plans | Planner, good splits + better 6-plans | Lookahead, partial (±1.1) |
|---|---|---|---|
| 1 | 38.0 / 33.3 | 37.4 / 33.4 | 38.4 / 34.4 |
| 2 | 29.3 / 33.6 | 27.0 / 33.6 | 29.9 / 33.5 |
| 3 | 32.3 / 33.3 | 31.7 / 33.2 | 32.9 / 32.9 |
| 4 | 33.2 / 33.0 | 34.0 / 33.8 | 33.2 / 34.3 |
| 5 | 33.6 / 33.4 | 32.5 / 33.0 | 31.4 / 33.5 |
| 6 | 34.1 / 33.0 | 36.9 / 33.5 | 33.0 / 32.7 |

Reroll a 2, always (+4 to +6 points). A 1 is the best first roll: keep it.
3 leans to rerolling (+1 to +1.5 for the planner), 4 and 5 are near level.
Colossus rerolls 2 and 5. The value of rerolling rises with how well a 6 is
then played, so settle the 6 first and re-measure 3, 4 and 5 under the final
policy.

**A first-turn 6.** Measured with `game_sim --o-first-six`: one player a
game has its first roll made a 6 and draws its plan for it (splits 0 and 5
only, no mulligan). Planner 400,000 games (±0.2), lookahead 40,000 (±0.5 to
0.8). Tables: `six_planner_3p_400k_games.txt`, `six_lookahead_3p_40k_games.txt`.

| Plan | Planner | Lookahead |
|---|---|---|
| No teleport | 34.6 | 35.7 |
| Titan's legion to a Tower (musters a Warlock), Tower at random | 41.1 | 40.2 |
| - to a Tower nobody started in | 41.6 | 40.4 |
| - to a Tower that is some player's home | 36.7 | 37.3 |
| the same, AI chooses the Tower | 40.9 | 39.2 |
| Titan's legion to another land at random | 28.8 | 31.0 |
| - where it musters a Lion (Titan with the Centaurs) | 37.1 | 40.5±2.0 |
| - where it musters a Troll (Titan with the Ogres) | 36.3 | 37.2±1.9 |
| - where it musters nothing | 24.3 | 27.6 |
| Titan's legion to a land the AI chooses | 37.4 | 35.8 |

- **Settled for 3 players: teleport the Titan's legion to a Tower nobody
  started in and muster a Warlock.** About 5 points over not teleporting
  for both players, at every home Tower, and whatever the neighbours (6
  plans by neighbour in the tables: Titan to a Tower is first in all four
  neighbour cases for both players).
- **The inner-ring idea, tested land by land per home Tower: no land beats
  the Towers.** The best lands are where the Titan's legion musters its next
  creature up (a Lion in Plains with the Centaur pair, a Troll in Marsh with
  the Ogre pair); they come to 36-40%, at best level with an empty Tower
  for the lookahead player (40.5±2.0 for a Lion) and 4-5 points behind for
  the planner. The innermost lands (1000-6000, Mountains and Tundra) are
  the worst destinations on the board (20-26%): nothing to muster there
  and every enemy can reach them. The AI's own choice of land (37.4 / 35.8)
  is the planner's pick, and the lookahead player's is no better.
- Left to choose the Tower, the planner picks an empty one 92% of the time,
  but the lookahead player picks a home Tower more often than chance (26%
  against 19%) and loses a point by it. The policy chooses among the empty Towers at random.
- Caveat already noted by the user: this is with every legion's contents
  visible. With hidden contents the Warlock teleport announces where the
  Titan is.

## To resume

1. Rebuild (`cmake --preset release && cmake --build build/release -j`).
   Data is not in git (`train/data/` is ignored); regenerate it. On 16 cores
   the planner run took 27 minutes and the lookahead run would have taken
   about 110.
2. ~~Lookahead confirmation of the split~~ - done (80,000 games; table above).
   On a 192-core machine the lookahead player plays about 36 games a second
   and the planner about 1,900.
3. ~~Titan-teleport destinations by home Tower~~ - done (above).
4. 4, 5 and 6 players (planner first, then lookahead):

       build/release/game_sim --players model+l+o,model+l+o,model+l+o,model+l+o --games 150000 \
           --opening-log train/data/opening_planner_4p.tsv

   Note the standing network was trained on 3-player games, so `s8` is less
   trustworthy there; use the win column.
5. Re-measure the mulligan under the chosen split and 6 policy
   (`--o-splits`, `--o-six` fix those arms; the mulligan stays random).
6. Encode: an opening policy in `ai/master_ai.cpp` used when
   `Opening` fields are -1 - per player count and Tower, a weighted draw
   between the near-equal splits (which also randomises whether the Titan is
   with the Centaurs or the Ogres), the mulligan rule, and the 6 plan with a
   weighted second choice. Then check the policy against the current AI
   (`game_sim --players model+r+x,model+r,model+r`) and write it up as
   DESIGN.md section 6.6.
