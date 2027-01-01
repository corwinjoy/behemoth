# E211: the Titan's death by its chance, in games

1 January 2027. From [E208](E208-titan-hunt.md): `titan_kill` kept Titans alive in the battle screen at no cost in wins
when attacking, and with a small cost when defending against the AI.

## Question

What does it do in games? The trial is a mirror, which does not hunt Titans, so the gain a person would see cannot
show here; the question is what the caution costs (`titan_stake` raised to 100 to 1,000 was behind, E091, E093).

## Test

`--diverge` first, to show it acts: `build/release/game_sim --players ai+r+h,ai+r+h,ai+r+h --x "battle_titan_kill=1000" --diverge /tmp/e211 --games 100 --seed 3`
(record how many differ and the median turn), then

    TRIAL_CHUNKS=2 tools/trial.sh E211-titan-kill "battle_titan_kill=1000" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E211-titan-kill-s9 "battle_titan_kill=1000" 1000 ai+r+h --seed 9

About 2.5 hours each.

## What would mean what

Over both seed sets (margin ± 1.5): level or ahead, it goes into the default battle player. Behind by two errors or
more, it is the E091 result again: the caution costs self-play games, and whether the GUI's player has it is the user's
call, on Titan deaths against a person.

## Results

### Big run (first machine)

Build 0cf95de (`ctest` passed).

The `--diverge` check as written (100 games, `--seed 3`; the directory was this session's scratch directory, not
`/tmp/e211`): **0 of 100 games differ**, so there is no median turn; the 100 games played to the end in 1,111 s
(`docs/experiments/results/E211-diverge.log`). Because that shows nothing either way, a fixed-seed run with and
without the setting was made before the trials (24 games, every seat `+x`, `--seed 3 --rollouts 8`): wins by seat
12.5 / 41.7 / 37.5 and mean length 70 without, 25.0 / 37.5 / 29.2 and mean length 75 with
`battle_titan_kill=1000`. The games differ, so the setting acts; the trials were started at 05:00 UTC on 1 January.

`+x` is `battle_titan_kill=1000` against the default player, 1,000 games a line-up in two parts; even is about 32.5,
a share ± 1.49, a margin ± 2.1.

| Trial | Line-up | Wins by seat | Lone seat's share | Seconds a game | Mean length |
|---|---|---|---|---|---|
| usual seeds | `+x,plain,plain` | 32.6 / 33.7 / 30.5 | 32.6 (`+x`) | 6.2 | 71, 71 |
| usual seeds | `+x,+x,plain` | 31.9 / 30.6 / 34.0 | 34.0 (plain) | 6.1 | 71, 72 |
| `--seed 9` | `+x,plain,plain` | 34.0 / 31.5 / 32.2 | 34.0 (`+x`) | 4.4 | 71 |
| `--seed 9` | `+x,+x,plain` | 32.6 / 31.0 / 33.6 | 33.6 (plain) | 5.2 | 70 |

Margins: usual seeds -1.4 ± 2.1 (05:00 to 08:25 UTC, played in full; E210's 24 battle runs shared the machine for
all of it, so its seconds a game are not comparable with other trials'); `--seed 9` +0.4 ± 2.1 (08:25 to 11:05 UTC, each
line-up one run of 1,000, the machine to itself); the two seed sets together -0.5 ± 1.5.

(the big machine's numbers)

## Verdict

**Level in mirror games; off for the trial player, on in the GUI's player** (1 January; the rule of
docs/BATTLE_AI_REVIEW.md: kept if the suites show fewer dead Titans and the mirror shows no cost). `battle_titan_kill=1000`: usual seeds -1.4 +- 2.1, seed 9 +0.4 +- 2.1, together
-0.5 +- 1.5. The fewer dead Titans of the battle sets (E208) do not show as games, as with E114.
