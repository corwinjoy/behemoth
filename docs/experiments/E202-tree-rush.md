# E202: the battle search also considers a rush at the Titan (`battle_tree_rush`)

**Question.** In the user's game of 30 December (Brush 134: Lion x4, Ranger and a summoned Angel against Red's Titan,
two Angels, a Griffon and two Rangers) the AI's Titan stood forward, its guards left it, and a Lion and the Angel on
the open hexes beside it killed it. Does the battle player guard its Titan better, and win more games, if every
simulated side's placements in the tree also include a rush: the Angel summoned, then each creature as near the
enemy Titan as it can go, whatever the one-ply evaluation makes of it?

**On record.** E095 (the kill-risk charge for all blows on a creature together): level in games (+0.3 +- 1.2),
deleted. E110: the lab's `rush` attacker. E114: the Titan entered at the back saved Titans and lost games. E085 to
E088: plans aimed at the enemy's most valuable creature, picked by the one-ply evaluation, +2 to +3 in games.

## What was ruled out first (the saved game, `--explain --at 1014` and `--at 1039 --strong`, 8 seeds)

At 1039 (the start of Red's round-2 move) the default answers "Angel on C1 to C3" 5 times and "Titan on C2 to B4" 3.

| Setting | At 1039 |
|---|---|
| `battle_snipe=0` | the same |
| The danger share's cut-off at 2 and 3 (`danger_cap`, deleted) | the same |
| `battle_titan_danger` 1200, 2400 (default 600) | the same; at 0 the Angel leaves 8 of 8 |
| The joint charge of E095 restored (`tree_joint`, deleted again) | the Angel leaves 8 of 8: worse |
| `battle_tree_rush=1` | the same |

So the saved position's answer is not moved by any of them, the rush included.

## The battle that inspired it (300 fights a line; `--tree-all --x-tree 4 --x-tree-defend 6 --x-tree-risk 0.5`)

`brush left A: lion lion lion lion ranger | D[300]: titan angel angel griffon ranger ranger | summon=angel`

| Attacker | Defender | Attacker wins | Titan dead | Angels dead | Griffon dead |
|---|---|---|---|---|---|
| deep | deep | 9.3% | 13% | 9% | 9% |
| deep with the rush | deep | 7.3% | 9% | 10% | 11% |
| `rush` | deep | 4.3% | 7% | 8% | 7% |
| `rush` | deep with the rush | 1.0% | 3% | 31% | 49% |
| deep with the rush | deep with the rush | 1.0% | 4% | 36% | 41% |

## Fresh battles (`tools/titan_defence.sh`, 25 battles x 100 fights; the defender `+x`)

| Attacker | Titan dead, default | with `--x-tree-rush` | Attacker wins | Creatures lost |
|---|---|---|---|---|
| `rush` (`E200-snipe0`, `E202-rush-vs-rush`) | 15.2% | 15.7% | 10.4% -> 11.0% | 2.73 -> 2.79 |
| deep (`E202-base-vs-deep`, `E202-rush-vs-deep`) | 25.8% | 23.3% | 20.7% -> 18.2% | 3.21 -> 3.11 |

A share over 2,500 fights is +- 0.9, a difference +- 1.2: level against the rusher, two errors ahead against the AI
attacker. The gain on the inspiring battle (13% to 4%) did not carry to fresh ones (E105, E106).

## Acts

`--diverge` compares masterboard choices only and shows 0 of 12 for any battle setting. A fixed-seed run of 12 games
(`ai+r+h+x,ai+r+h,ai+r+h`, `--rollouts 8`, seed 3) gives seat wins 41.7 / 33.3 / 25.0 without and 25.0 / 41.7 / 33.3
with `battle_tree_rush=1`: play differs. Twelve games say nothing of strength or of time.

## Test (second machine; about 3 hours, 5.5 with seed 9)

    TRIAL_CHUNKS=2 tools/trial.sh E202-ref "battle_tree_rush=0" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E202-rush "battle_tree_rush=1" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E202-rush-s9 "battle_tree_rush=1" 1000 ai+r+h --seed 9   # unless stopped as behind

The reference is for the time: record seconds a game for both (the rush adds a placement to every node of the tree).
Record wins by seat for both line-ups, the margin, and how often each seat's Titan legion was put out if the log
gives it.

## What would mean what

A battle gain is a hypothesis about games (E084, E114). Ahead by two errors over both seed sets, at no more than a
tenth more time: confirm at twice the games. Level: deleted; the Titan's exposure in the user's game is then not
answered by what the tree's attacker considers, and the place to look is the first-round placement (`titan_hexes`).
Behind: deleted.

## Results

## Verdict
