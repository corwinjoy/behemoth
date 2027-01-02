# E215: what a muster line is worth to this AI, and how far it follows one

Step 0 of the plan of 1 January (stored intent). No player code: two measurements that say where the fault is.

## The question

A person carries a muster line over many turns; the AI does not. Before building intent, two numbers:

1. **The yardstick.** How often does each player follow a line? This is what every later step must move.
2. **Asset value.** Hand the AI the line creature in place of what it took (a third Centaur for a Lion, a second
   Warbear for a Ranger). Is the position worth more *as the AI plays it on*?
   - Worth more: the AI can use a line asset and fails to choose it. The fault is selection (judge, muster pick).
   - Not worth more: the AI does not convert it. The fault is continuation, and intent (step 1) comes first.

Game length is recorded with both (the user, 1 January): short games, from Titans lost in rash attacks or poor
defence, would make any line look worthless.

## Tools

- `game_sim` now ends every run with a `lines:` row per seat type: moves into the inner ring (Tundra, Mountains) per
  100 movement phases, and musters a game by creature. The rows above it already give length and how seats go out.
- `tools/lines.py tests/games/*.behemoth`: the same for the saved games, the person's seats against the AI's.
- `tools/asset_value.sh`: the swap test. For each position in `D` in which a legion of six or fewer without the Titan
  fits a rule, the position is played on as it is and with one creature swapped, same seeds, and the owner's win share
  compared. Rules: `centaur3` (Lion to a third Centaur), `ogre3` (Troll to a third Ogre), `cyclops3` (Gorgon to a
  third Cyclops), `warbear2`, `minotaur2` (Ranger to the second), `behemoth2` (Gorgon to a second Behemoth).

## The yardstick so far (laptop, 1 January)

| Player | Games | Inner-ring moves per 100 phases | Warbear | Minotaur | Unicorn | Behemoth | Serpent | Giant | Dragon | Length |
|---|---|---|---|---|---|---|---|---|---|---|
| The person (saved games) | 30 seats | **23.9** | 1.73 | 2.70 | 2.20 | 1.83 | 0.77 | 0.40 | 0.37 | 23 phases a seat |
| The AI against the person | 59 seats | 8.0 | 0.41 | 0.75 | 0.15 | 0.47 | 0.05 | 0 | 0.05 | 20 phases a seat |
| Planner only, self-play | 48 | 11.1 | 1.33 | 1.17 | 0.66 | 0.99 | 0.36 | 0.10 | 0.05 | 72 player-turns (24 a seat) |
| Trial player, self-play | 16 | 6.7 | 0.71 | 0.77 | 0.10 | 0.81 | 0.12 | 0.06 | 0.06 | 53 player-turns (18 a seat) |

Musters are per seat per game. Small samples; the machine run below gives them at size.

Reading so far: the person enters the inner ring three times as often as either AI and musters three to twenty times
as many Unicorns, Serpents, Giants and Dragons.

**Corrected by the run at size (2 January, Results below):** the 16-game row above misled. Over 600 games the trial
player's games are as long as the planner's (71 against 69 player-turns, about 24 movement phases a seat, the same as
the person's 23) and its lines are about the same (9.0 against 10.0 inner-ring moves; Unicorn 0.37 against 0.51). So
the games are not shorter than a person's, and the lookahead does not follow lines much less than the planner: both
follow them far less than the person in games of the same length. About a tenth of games have a seat put out in its
Titan's own attack and another tenth within a round of one.

## Test (second machine; about 5 hours; pull and rebuild first)

    # the yardstick at size, with length and how seats go out (about 45 minutes together)
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --games 600 --seed 3 2>&1 | tail -12 | tee docs/experiments/results/E215-lines-trial.log
    build/release/game_sim --players ai,ai,ai --games 3000 --seed 3 2>&1 | tail -12 | tee docs/experiments/results/E215-lines-planner.log
    # the swap test on the positions mined for E214 (any mined directory of a few hundred positions will do)
    D=train/data/diverge/E214 MAX=16 P=32 tools/asset_value.sh E215-asset 30 --threads 6

The swap test plays up to 96 positions twice, 30 games each: about 4 hours by E214's play-on (48 positions in 1.9).
Record the three logs' numbers only.

## What would mean what

One position is +- 12; a rule's 16 positions +- 3; all 96 about +- 1.3.
- A rule's swap ahead by two errors: the AI gains from that asset when handed it. Its muster pick or judge is what
  keeps it from taking it: go to the judge (plan step 3) with intent.
- Level or behind: the asset is worth no more than the Lion or Ranger to this player. Intent must make it convert
  (plan step 1), and no muster rule alone can pay; E214b's -5 is then explained.
- Length: if the trial player's games stay near 18 phases a seat against the planner's 24 at size, measure intent
  at both, and look at how seats go out (the Titan's own attack, or attacked) before blaming the line.

## Results

Second machine, 1 to 2 January 2027, build `04f8515` (192 threads, ctest passed). Numbers only.

### The yardstick (`results/E215-lines-trial.log`, `results/E215-lines-planner.log`, `--seed 3`)

| Measure (mean of the three seats) | Trial player `ai+r+h` | Planner `ai` |
|---|---|---|
| Games, wall time | 600, 3300 s | 3000, 568 s |
| Mean length, player-turns | 71 | 69 |
| A seat put out at player-turn | 59 | 55 |
| Put out in its Titan's own attack, % of games | 10.3 | 8.5 |
| Put out within a round after one, % of games | 10.9 | 8.2 |
| Draws, % | 3.2 | 2.1 |
| Moves into the inner ring per 100 movement phases | 9.0 | 10.0 |
| Musters a game: Cyclops | 7.76 | 7.95 |
| Musters a game: Ranger | 7.58 | 7.56 |
| Musters a game: Troll | 5.33 | 6.13 |
| Musters a game: Lion | 5.27 | 5.83 |
| Musters a game: Gorgon | 4.73 | 5.85 |
| Musters a game: Gargoyle | 3.42 | 3.79 |
| Musters a game: Centaur | 1.94 | 1.89 |
| Musters a game: Warlock | 1.67 | 1.06 |
| Musters a game: Behemoth | 1.07 | 0.97 |
| Musters a game: Guardian | 1.05 | 1.48 |
| Musters a game: Ogre | 0.89 | 1.61 |
| Musters a game: Warbear | 0.87 | 1.08 |
| Musters a game: Minotaur | 0.85 | 1.07 |
| Musters a game: Unicorn | 0.37 | 0.51 |
| Musters a game: Wyvern | 0.34 | 0.50 |
| Musters a game: Griffon | 0.33 | 0.45 |
| Musters a game: Serpent | 0.31 | 0.28 |
| Musters a game: Hydra | 0.16 | 0.28 |
| Musters a game: Dragon | 0.07 | 0.08 |
| Musters a game: Giant | 0.05 | 0.07 |
| Musters a game: Colossus | 0.00 | 0.01 |

Each seat's own row is in the logs; the three seats of a player agree to within about 0.5 on every muster count.

### The swap test

`results/E215-asset.log`, 10,112 s: 95 positions from the 305 mined for E214 (`MAX=16` a rule; one rule found 15), each
played on 30 games as it is and 30 with the swap, the legion's owner's win share compared. The errors are the
script's, from the spread between positions.

| Rule | Swap | Positions | With the line creature less as it is | In errors |
|---|---|---|---|---|
| `warbear2` | a Ranger becomes a second Warbear | 16 | **+5.42 +- 2.53** | 2.1 |
| `behemoth2` | a Gorgon becomes a second Behemoth | 16 | +5.00 +- 2.71 | 1.8 |
| `cyclops3` | a Gorgon becomes a third Cyclops | 16 | +3.96 +- 2.47 | 1.6 |
| `ogre3` | a Troll becomes a third Ogre | 16 | +1.87 +- 2.34 | 0.8 |
| `minotaur2` | a Ranger becomes a second Minotaur | 15 | +0.45 +- 2.85 | 0.2 |
| `centaur3` | a Lion becomes a third Centaur | 16 | +0.19 +- 2.33 | 0.1 |
| **All** | | 95 | **+2.84 +- 1.03** | 2.8 |

The swaps are not like for like in strength: a Warbear or a Behemoth is a stronger creature than the Ranger or
Gorgon it replaces, while a third Centaur or Ogre is a weaker one than the Lion or Troll.

## Verdict

(open)
