# E184: a hunt credit inside the lookahead's comparison

The user, 29 December: "I had a strong Titan stack and wanted to go hunt things for points. It would be good if we had
some kind of hunt logic for strong legions (instead of always splitting them)." In that day's game (turn 9 of the
person's, move 328) the Titan's seven moved from 125 to 121, beside an enemy legion; on the next turn it rolled the 6,
attacked 117 with seven and the defender fled. The lookahead rates the approach -39 ± 7 thousandths against leaving the
seven where it is, because played on by this AI the attack is not made.

Looked up first: `hunt` (E003, a credit for standing where the next roll reaches an enemy Titan: +1.0, level) and
`prospect` (hunting recruiters: level). Both are terms of the move ranking, which does not steer the real player
(E183). So hunting has not been tested at the decision.

`hunt_credit` (off by default; `MasterAi::costly`): in the lookahead's comparison, a move that is not itself an attack
is credited `hunt_credit` x (the expected prize from the land moved to, less from the land left), where the expected
prize is, over every enemy legion the mover's legion is favoured to beat (chance over 0.6): the rolls of six that
reach it / 6 x that chance x its points. The prey is taken to stay where it is.

Check on the saved game (`game_sim --review FILE --strong --rollouts 16 --x hunt_credit=K`): at 0.001, 0.003 and 0.01
the lookahead moves the Titan's seven 125 -> 121 at move 328, as the person did; at 0 it leaves it. With the default
hold-to-strike rule (`split_strike`, prize 20) the chain is then: approach, stay seven, attack when the roll comes.

## Test

It changes moves wherever a strong legion stands near a weaker one, and its point is the turn after, so a game trial
with the setting on throughout for the `+x` seats:

    d=train/data/diverge/E184; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "hunt_credit=0.002" --diverge $d --games 400 --seed 3   # count, stage, median turn
    TRIAL_CHUNKS=2 tools/trial.sh E184-h2 "hunt_credit=0.002" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E184-h2-s9 "hunt_credit=0.002" 1000 ai+r+h --seed 9

About 2.5 hours a trial, 5 in all. Also record, if the logs give it, attacks made and won per game by the `+x` and
the plain seats, and points scored: the credit is working if the `+x` seats attack more and win those attacks.

What the result means: ahead by two errors over the two seed sets, confirm at twice the games and try 0.001 and
0.004; level, the approach does not pay among these players (record the attack counts before deleting); behind,
delete.

## Results

### Big run (first machine)

Build 321d5b8 (native, link-time optimisation), 192 threads, started 21:54 UTC on 29 December.

**Mining** (`--diverge`, 400 games, seed 3): `hunt_credit=0.002` differs from the default in 399 of 400 games: 391
at Move, 7 at Split, 1 at Flee; median turn 12 (3 to 29). 64 seconds.

**Trials**, 1,000 games a line-up, two parts each. Even is about 32.5; one share is ± 1.49, a margin ± 2.1.

| Trial | Line-up | Wins by seat | Lone seat's share | Seconds a game | Mean length |
|---|---|---|---|---|---|
| `E184-h2`, usual seeds | `+x,plain,plain` | 29.0 / 34.9 / 33.4 | 29.0 (the `hunt_credit` seat) | 4.8 | 70 to 71 |
| | `+x,+x,plain` | 29.9 / 31.9 / 35.3 | 35.3 (the plain seat) | 4.9 | 69 to 72 |
| `E184-h2-s9`, `--seed 9` | (running) | | | | |

Usual seeds: margin **-6.3 ± 2.1** (29.0 against 35.3). The trial played in full (parts of 2,301, 2,455, 2,486 and
2,392 seconds; 9,645 seconds in all).

Other figures the log gives for the usual seeds, first line-up: the `hunt_credit` seat was first out in 39.4% and
36.6% of the two parts' games, the plain seats in 28.8% to 33.2%. Whole-turn decisions changed by the lookahead:
one legion's move 0.53 to 0.54 a decision, a legion held 0.38.

**Not available:** attacks made and won and points scored by seat. `trial.sh`'s log does not record them (it gives
wins, when a seat was put out, and first out), so those columns are not filled.

