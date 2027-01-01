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
as many Unicorns, Serpents, Giants and Dragons. **The lookahead player follows lines less than the planner it is built
on** (6.7 against 11.1 inner-ring moves; Unicorns 0.10 against 0.66) **and its games are a quarter shorter** (18
movement phases a seat against 24). So the search, not only the planner, steers away from lines, and shorter games
are part of it.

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

(none yet)

## Verdict

(open)
