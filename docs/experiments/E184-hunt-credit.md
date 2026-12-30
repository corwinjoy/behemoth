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
| `E184-h2-s9`, `--seed 9` | stopped after 20 minutes, no figures | | | | |

Usual seeds: margin **-6.3 ± 2.1** (29.0 against 35.3). The trial played in full (parts of 2,301, 2,455, 2,486 and
2,392 seconds; 9,645 seconds in all).

Other figures the log gives for the usual seeds, first line-up: the `hunt_credit` seat was first out in 39.4% and
36.6% of the two parts' games, the plain seats in 28.8% to 33.2%. Whole-turn decisions changed by the lookahead:
one legion's move 0.53 to 0.54 a decision, a legion held 0.38.

**The seed 9 repeat was stopped** by the first machine at 00:53 UTC on 30 December, before its first line-up ended:
the laptop's verdict below (e468d12) deleted this form and says the repeat changes nothing, and E185 was waiting.

**Not available:** attacks made and won and points scored by seat. `trial.sh`'s log does not record them (it gives
wins, when a seat was put out, and first out), so those columns are not filled.


## Verdict on the first form, and a second form (30 December)

For every legion, `hunt_credit=0.002` is **behind**: -6.3 ± 2.1 on the usual seeds, three errors, and its seat is
first out 38% against 31%. Weaker is no answer: at 0.0003 and 0.0005 the credit no longer gives the turn-9 approach
it was built for (0.001 is the least that does). That form is deleted; the seed 9 repeat already running on the
first machine is of it and changes nothing.

**Second form: sevens only** (same setting name, builds from this commit on). A seven cannot muster, so nearing
prey costs it no growth; that is the user's case, a strong stack kept whole to hunt. With the default hold-to-strike
rule the seven then stays whole within a roll of prey worth 20 points. Checks: the turn-9 approach is made at 0.001
and 0.002; `hunt_credit=0.002` differs in 9 of 12 quick games, 0 gives no lines; tests pass.

    d=train/data/diverge/E184b; mkdir -p $d
    build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "hunt_credit=0.002" --diverge $d --games 400 --seed 3
    # 300 or more differ with a median turn of 15 or under: the game trial
    TRIAL_CHUNKS=2 tools/trial.sh E184b-h2 "hunt_credit=0.002" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E184b-h2-s9 "hunt_credit=0.002" 1000 ai+r+h --seed 9
    # otherwise: the position test
    D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E184b-hunt7 30 --threads 6

Ahead by two errors (two seed sets, or 48 positions): confirm at twice the size. Level or behind: delete; a seven
that hunts does not pay among these players.

### Results, second form

Second machine, build `acdf098`, tests passed. No verdict.

Mining (`--x "hunt_credit=0.002" --diverge ... --games 400 --seed 3`, 299 s): **380 of 400 games differed**, median
turn 19 (9 to 61); Move 362, Split 16, Flee 2. The median turn is over 15, so by the rule above the position test was
run and not the game trial.

Position test (`D=$d MAX=48 P=32 SPREAD=1 tools/flagged_playon.sh E184b-hunt7 30 --threads 6`, 8,267 s;
`results/E184b-hunt7.log`): 48 positions, median turn 16 (9 to 61).

| Positions | Mean difference | Ahead / behind by more than 14 |
|---|---|---|
| All 48 | **+0.1 +- 1.7** | 5 / 5 |
| At Move (45) | +0.4 +- 1.7 | |
| At Split (2) | +1.7 +- 8.4 | |
| At Flee (1) | -13.4 | |

The difference is the mover's share of wins after the setting's line less after the default's, in points, with the
error from the positions' spread.

## Verdict, second form (30 December)

Level: +0.1 ± 1.7 over 48 positions (5 ahead, 5 behind). A seven that moves up on prey does not pay among these
players, and for every legion it loses (-6.3 ± 2.1). `hunt_credit` is deleted.
