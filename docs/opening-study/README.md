# Opening study (December 2026)

Question (three parts): the best starting split; when to take the mulligan;
what to do with a first-turn 6. The answers are now the AI's opening
(`opening_policy` in `ai/master_ai.cpp`, DESIGN.md 6.6), randomised between
near-equal options so that opponents cannot read it once legion contents
are hidden. The policy and how it was checked are at the end.

## Conclusion

Three rules, the same at every player count except one detail of the
mulligan:

1. **Split:** one Gargoyle in each legion, the Centaur pair and the Ogre pair
   kept whole; the Titan takes the Centaur pair from Towers 100, 300, 500
   and 600, and either pair at random from 200 and 400 (from 15 December:
   by home Tower, docs/experiments/E018-split-thread.md).
2. **Mulligan:** roll again on a 2 or a 3, and on a 5 with three players or
   a 4 with more. Keep a 1 or a 6.
3. **A first-turn 6:** the Titan's legion teleports to a Tower nobody started
   in (any Tower if there is none) and musters a Warlock.
   This holds when legion contents are hidden, though the teleport shows
   where the Titan is: +4.0 points over not teleporting, against +4.6 when
   everyone sees all (DESIGN.md 6.6).

Against the old opening it gains 2.8 points of win rate with three players,
falling to 0.7 with six, and ten points for the one-turn planner. The rest
of this file is the evidence.

## Method

Every player marked `+o` in `game_sim` draws its opening at random
(`MasterAiConfig::opening`): one of the seven splits, a mulligan rule (reroll
or keep, independently for each first roll), and a plan for a first-turn 6.
`--opening-log` writes one row per player: Tower, which Towers are taken,
what it did on its first turn, the network's estimate of its standing after 4
and 8 rounds, the Titan's legion and the player's other legions after 4 and 8
rounds, when its Titan fell, and whether it won. Because the choices are
drawn at random, differences between rows of `train/opening_analysis.py`'s
tables are the effect of the choice. `--o-first-six` makes one player's
first roll a 6 (six times the data for the 6 question). All of it is
perfect-information play.

Two kinds of player were used: the one-turn planner (`model+l+o`) and the
lookahead player (`model+r+o`, 4 rollouts), which is what the GUI plays.
On a 192-core machine the planner plays about 1,900 three-player games a
second and the lookahead player about 36. **They disagree on the split, so
the lookahead tables decide.** With 4-6 players use the win column, not
`s8`: the standing network was trained on 3-player games.

The board does not turn onto itself (no rotation maps every land to one of
the same terrain), so results by land are per home Tower and cannot be
pooled across Towers.

## Three players (33.3% is level)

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
| T:CCO A:GGO (gargoyles with Angel; the AI's old split) | 29.9 | 33.8 |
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

**Mulligan, before the 6 was settled** (win% keeping the first roll /
rolling again; the final measurement, under the policy, is further down):

| First roll | Planner, random 6-plans | Planner, good splits + better 6-plans | Lookahead, partial (±1.1) |
|---|---|---|---|
| 1 | 38.0 / 33.3 | 37.4 / 33.4 | 38.4 / 34.4 |
| 2 | 29.3 / 33.6 | 27.0 / 33.6 | 29.9 / 33.5 |
| 3 | 32.3 / 33.3 | 31.7 / 33.2 | 32.9 / 32.9 |
| 4 | 33.2 / 33.0 | 34.0 / 33.8 | 33.2 / 34.3 |
| 5 | 33.6 / 33.4 | 32.5 / 33.0 | 31.4 / 33.5 |
| 6 | 34.1 / 33.0 | 36.9 / 33.5 | 33.0 / 32.7 |

Reroll a 2, always (+4 to +6 points). A 1 is the best first roll: keep it.
Colossus rerolls 2 and 5. The value of rerolling rises with how well a 6 is
then played, which is why 3, 4 and 5 were measured again under the policy.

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
- With hidden contents the Warlock teleport announces where the Titan is,
  and nothing can disguise it: a teleport shows the lord that makes it, and
  only a legion with the Titan can muster a Warlock. So the 6 is not
  randomised.

## Four, five and six players

Planner 150,000 games each (`planner_Np_150k_games.txt`,
`six_planner_Np_150k_games.txt`), lookahead 20,000 each
(`lookahead_Np_20k_games.txt`, `six_lookahead_Np_20k_games.txt`).

**Split** (win %; level is 25, 20 and 16.7; planner ±0.1, lookahead ±0.3-0.4):

| Split | Planner 4 / 5 / 6 | Lookahead 4 / 5 / 6 |
|---|---|---|
| T:CCG A:GOO (gargoyles split, pairs kept) | 28.4 / 22.6 / 18.6 | 27.1 / 21.1 / 17.0 |
| T:GOO A:CCG (gargoyles split, pairs kept) | 28.3 / 22.5 / 18.7 | 25.5 / 20.8 / 17.4 |
| T:COO A:CGG (gargoyles with Angel) | 21.9 / 17.6 / 14.6 | 26.7 / 21.5 / 17.9 |
| T:CCO A:GGO (gargoyles with Angel) | 22.0 / 17.5 / 14.7 | 26.0 / 20.9 / 18.3 |
| T:CGG A:COO (gargoyles with Titan) | 24.5 / 19.9 / 16.9 | 24.0 / 19.2 / 15.9 |
| T:GGO A:CCO (gargoyles with Titan) | 24.8 / 20.2 / 16.9 | 23.2 / 18.9 / 15.5 |
| T:CGO A:CGO | 25.0 / 19.7 / 16.2 | 22.6 / 17.7 / 14.6 |

- **The answer does change with more players, for the lookahead player.**
  With four or more, both gargoyles with the Angel is level with splitting
  them (and at six players slightly ahead, 18.3 and 17.9 against 17.0 and
  17.4, about two standard errors). With three it was 1.5 points behind.
  The planner, which cannot keep a weak Titan legion out of trouble, still
  rates it worst by far. Drawing among all four for the lookahead AI at 4-6
  players was tried: averaged over the draw it gains 0.0 (4 players), 0.1
  (5) and 0.4 (6) points over the two-way draw - within the noise - and
  needs a branch on whether the AI looks ahead, so it was removed. One
  split rule serves every player count and both players.
- Gargoyles with the Titan and one of each in both legions stay poor at
  every player count, for both players.
- **Neighbours** (split tables by neighbour in the files; 6 plans by
  neighbour below): the same group of splits leads whether or not the next
  Towers are taken; the differences inside the group move about within
  their standard errors and show no pattern. Nothing in the policy depends
  on neighbours.

**A first-turn 6** (win %, 4 / 5 / 6 players):

| Plan | Planner | Lookahead (±0.6-0.7) |
|---|---|---|
| No teleport | 25.4 / 19.6 / 15.7 | 26.9 / 21.2 / 16.8 |
| Titan's legion to a Tower at random | 31.7 / 26.4 / 19.2 | 30.9 / 24.5 / 20.2 |
| - to a Tower nobody started in | | 31.4 / 26.4 / (none) |
| - to a Tower that is some player's home | | 27.2 / 23.2 / 20.2 |
| Titan's legion to a land the AI chooses | 28.3 / 22.7 / 18.8 | 26.0 / 19.2 / 16.1 |
| Titan's legion to its best-muster land | | 25.3 / 20.4 / 16.5 |
| Angel's legion to a Tower | 25.0 / 19.8 / 15.7 | |

- Titan to a Tower is best at every player count and in every neighbour
  case, for both players: +3.4 to +7 over not teleporting. Where a Tower
  nobody started in exists (4 and 5 players) it is the better one; with six
  every Tower is a home and a home Tower still gains 3.4 points.
- For the lookahead player no land is better than not teleporting at 4-6
  players: going to the best-muster land (plan 10, tried and removed) or
  the AI's own pick puts the Titan where the crowd is.

## The mulligan, under the policy

Measured with the split and the 6 fixed to the policy's (`--o-six 9`;
`--o-splits 0,5` for three players and `0,1,4,5` for more, the four-way
split then under trial - level, as above), the mulligan drawn at
random. Lookahead, 40,000 games for three players and 20,000 for 4-6
(`mulligan_lookahead_under_policy.txt`, `train/mulligan_table.py`). Gain in
win % from rolling again:

| First roll | 3 players | 4 players | 5 players | 6 players |
|---|---|---|---|---|
| 1 | -2.4±0.7 | -2.2±0.8 | -1.4±0.6 | -1.2±0.5 |
| 2 | +4.8±0.7 | +4.8±0.7 | +2.9±0.6 | +2.4±0.5 |
| 3 | +2.2±0.7 | +2.5±0.8 | -0.4±0.6 | +1.1±0.5 |
| 4 | +0.0±0.7 | +0.9±0.8 | +1.7±0.6 | +0.6±0.5 |
| 5 | +2.3±0.7 | +0.3±0.8 | +0.5±0.6 | -0.8±0.5 |
| 6 | -5.2±0.7 | -5.2±0.8 | -3.9±0.6 | -2.7±0.5 |

With the 6 played well, a 6 is worth 3 to 5 points to keep, and so a
second chance at one is worth more than before: the AI now rolls again on
a 2 and a 3 always, on a 5 with three players (two runs agree: +2.3 here,
+2.1 in the first lookahead run) and on a 4 with more (+1.1±0.4 pooled over
4-6 players; a 5 pools to about 0 there). A 1 and a 6 are kept.

## The policy

`opening_policy(players, lookahead, rng)`, used for every decision that
`MasterAiConfig::opening` leaves at -1:

- Split: the gargoyles split and the Centaur and Ogre pairs whole, the
  Titan with either pair at random.
- Mulligan: roll again on 2 and 3, and on 5 with three players or 4 with
  more (the one thing that depends on the player count; leaving it out
  would cost about 0.2-0.4 points).
- A first-turn 6: the Titan's legion teleports to a Tower nobody started in
  (at random among them; any Tower when every Tower is a home) and musters
  a Warlock.

`MasterAiConfig::policy_opening = false` (`game_sim` players marked `+0`)
plays the opening the AI had before: Titan with two Centaurs and an Ogre, no
mulligan, a 6 like any other roll.

**Checked against the old opening** (one player on the policy against the
rest on the old opening, seats rotating; win % with standard error, "level"
is a fair share; the old-opening players' own average is lower than level
because of draws):

| Players | Games | Policy | Level | Gain | Old-opening players' average |
|---|---|---|---|---|---|
| 3, lookahead | 20,000 | 36.1±0.34 | 33.3 | +2.8 | 31.2 |
| 4, lookahead | 12,000 | 26.1±0.40 | 25.0 | +1.1 | 24.1 |
| 5, lookahead | 12,000 | 20.9±0.37 | 20.0 | +0.9 | 19.3 |
| 6, lookahead | 42,000 | 17.4±0.19 | 16.7 | +0.7 | 16.1 |
| 3, planner | 100,000 | 43.0±0.16 | 33.3 | +9.7 | 27.9 |

    game_sim --players model+r,model+r+0,model+r+0 --games 20000 --rollouts 4 --seed 101

The gain shrinks with more players, as the tables predict: the old split
(both gargoyles with the Angel) is level for the lookahead player from four
players on, and with six there is no empty Tower for the 6. The planner
gains most because the old split was its worst. The GUI's AI uses the
default configuration, so it plays the policy.

## Reproducing

Everything above from a fresh checkout (data goes to the ignored
`train/data/`):

    cmake --preset release && cmake --build build/release -j
    G=build/release/game_sim; A="train/.venv/bin/python train/opening_analysis.py"
    # the split, 3 players (two runs, seeds 41 and 42)
    $G --players model+r+o,model+r+o,model+r+o --games 40000 --rollouts 4 --seed 41 --opening-log train/data/opening_lookahead.tsv
    $A train/data/opening_lookahead.tsv train/data/opening_lookahead2.tsv
    # a first-turn 6, land by land
    $G --players model+r+o,model+r+o,model+r+o --games 40000 --rollouts 4 --seed 43 --o-first-six \
        --o-six 0,1,2,5,6 --o-splits 0,5 --o-mulligans 0 --opening-log train/data/six_lookahead_3p.tsv
    $A train/data/six_lookahead_3p.tsv --first-six
    # 4-6 players: the same with more players (planner: model+l+o)
    # the mulligan under the policy
    $G --players model+r+o,model+r+o,model+r+o --games 40000 --rollouts 4 --o-splits 0,5 --o-six 9 \
        --opening-log train/data/mulligan_lookahead_3p.tsv
    train/.venv/bin/python train/mulligan_table.py train/data/mulligan_lookahead_3p.tsv
