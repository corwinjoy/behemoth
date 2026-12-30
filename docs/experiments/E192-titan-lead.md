# E192: the Titan's own attacks need a chance at least the player's standing (`titan_lead`)

**The user, 29 December:** "A player should look at their overall creature strength across all legions. If they are
well ahead they do not need to take a risk attacking directly with their Titan and can outmuster / attack with other
legions to win. So it should weigh odds of winning via outmustering / indirect attacks vs win rate when attacking
directly with Titan."

**The rule.** Losing the Titan loses the game. So an attack by the Titan's legion with chance p of winning the battle
pays only if p x (standing after the win) >= (standing now); the standing after is at most 1, so p must be at least
the standing now. `titan_lead=k`: with three or more players in, the Titan's legion makes no attack the battle
estimate gives less than k x the mover's standing by the judge, unless it has no other move. It combines with E190's
fixed floor (`titan_floor`): the higher of the two applies. A player at 30% of the game may still gamble at 30%; a
player at 70% needs 70%.

On record: E190 (the fixed floor, queued), E091 and E092 (Titan-attack margins by the lookahead's error, level),
E141 (the side well ahead does not gamble its creatures, in battle). The doubt margins are known to act rarely
(see E190's file), which is why this removes the candidate instead.

## Laptop checks

Build and unit tests pass, the decision cases print nothing new. `titan_lead=0`: 0 of 24 quick games differ
(`--rollouts 8`). `titan_lead=1`: 16 of 24 differ, at Move, in the Titan legion's own moves and the turn's other moves
with them. At that rate it would qualify as a game trial too; the position test comes first because it is cheaper.

## Test (a position test; about 2 hours a value)

    d=train/data/diverge/E192-1; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "titan_lead=1" --diverge $d --games 400 --seed 3
    D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E192-1 30 --threads 6

Report the count that differed, by stage, the median turn, the mean with its error, and the positions beyond 14
either way.

**What would mean what.** Beyond two errors ahead: default. Level: a setting for the GUI's player if the user wants
it. Behind: deleted.

## Results

Second machine, build `ddbf534`, tests passed. Numbers only.

| Measure | `titan_lead=1` |
|---|---|
| Games of 400 that differed | 280 (Move 271, Split 7, Flee 2) |
| Median turn of those | 23 (3 to 90) |
| Positions played on (`MAX=48 SPREAD=1`, 30 games each way) | 48, all at Move, median turn 21 (4 to 74) |
| Mean difference, the setting's line less the default's | **-0.07 +- 1.57** (error from the positions' spread) |
| Positions ahead / behind by more than 14 | 5 / 1 |

Mining took 2,300 s, the play-ons 6,517 s. Log: `results/E192-1.log`. The usual limit holds: the AI plays every seat
after the first move.

## Verdict

**Level** (30 December): -0.07 +- 1.57 over 48 positions, 5 ahead and 1 behind by more than 14; the setting changed
280 of 400 games (271 at Move), median turn 23. It acts often and changes nothing measurable, like the scalar
cautions about the Titan before it (OVERVIEW section 8, "not worth more work"). `titan_lead` is deleted. The fixed
floor (`titan_floor`, E190) is a separate setting and is still to be measured.
