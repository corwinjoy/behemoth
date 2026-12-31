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

### Second machine

Build `d5004bb`, tests passed, a six-game check of `battle_tree_rush=1` at `--rollouts 8` ran clean, `TRIAL_CHUNKS=2`,
1,000 games a line-up. Numbers only.

| Run | Line-up | Wins by seat (%) | Lone seat | s a game (wall, by part) | Mean length |
|---|---|---|---|---|---|
| `E202-ref` (`battle_tree_rush=0`), usual seeds | `+x,plain,plain` | 29.9 / 35.0 / 31.9 | `+x` 29.9 | 4.8, 4.6 | 73, 69 player-turns |
| | `+x,+x,plain` | 29.5 / 35.2 / 33.0 | plain 33.0 | 5.2, 5.3 | 71, 74 |
| `E202-rush` (`battle_tree_rush=1`), usual seeds | `+x,plain,plain` | 31.1 / 34.4 / 31.0 | `+x` 31.1 | 5.3, 6.2 | 74, 73 |
| | `+x,+x,plain` | 31.4 / 32.7 / 32.8 | plain 32.8 | 5.5, 6.7 | 72, 72 |
| `E202-rush-s9`, seed 9 | `+x,plain,plain` | 29.4 / 34.3 / 33.3 | `+x` 29.4 | 4.4 | 71 |
| | `+x,+x,plain` | 31.9 / 31.1 / 33.7 | plain 33.7 | 4.7 | 73 |

`E202-ref`: margin **-3.1 +- 2.1** between two players that should be the same (the setting at its default value), and
the first seat low in both line-ups (29.9, 29.5), not high. 9,979 s in all. For the laptop: either this is what the
trial's noise looks like at 1,000 games a line-up, or `battle_tree_rush=0` is not exactly the default player; a
`--diverge` run at `battle_tree_rush=0` would tell.

The logs give wins, put out, first out and length by kind of player, not how often a Titan's legion was put out.

`E202-rush`: margin **-1.7 +- 2.1** (31.1 less 32.8). 11,906 s in all against the reference's 9,979 s, **19% more
time** (by part 2,671, 3,119, 2,770, 3,334 s against 2,421, 2,320, 2,594, 2,634 s); the battle line-ups estimated are
about the same (8.4 million against 8.1 million). One reference only, so the time difference carries the usual
part-to-part scatter. Not behind by `trial.sh`'s rule, so `E202-rush-s9` (seed 9) started at 12:45 UTC.

`E202-rush-s9`: margin **-4.3 +- 2.1** (29.4 less 33.7); each line-up one part of 1,000 games, 9,064 s in all (no
reference of that shape was run, so its time compares with nothing here).

The two seed sets together: lone `+x` 30.25, lone plain 33.25, **-3.0 +- 1.5**. For scale, the reference above
(the setting at 0) gave -3.1 +- 2.1 on the usual seeds.

## Verdict

**Behind, and dearer; deleted (laptop, 31 December).** -1.7 +- 2.1 on the usual seeds, -4.3 +- 2.1 on seed 9,
**-3.0 +- 1.5** over both, at 19% more time. The reference (-3.1 +- 2.1 between two identical players:
`battle_tree_rush=0` is exactly the default, the key only sets the flag) shows how wide 1,000 games a line-up
scatters, so "behind" is not sure; "no gain at a fifth more time" is, and that is enough. The battle screens said as
much: level against the lab's rusher, about two errors against the AI attacker, and the whole of the gain in the one
battle that inspired it (E106's lesson again). The exposed Titan of the turn-43 save stays unexplained; what is left
untried is where the Titan enters in the first round (`titan_hexes`). That is not queued: PLAN_SEARCH.md funds no
more rules until E203 reads.

