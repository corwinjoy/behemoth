# E149 — the lookahead searches the reply

## Why

Every gain on record came from search that models the opponent's reply: the battle tree in place of
playouts (E084, +10.2), the deeper defender (E090, +2.9). Values, weights and refits of the judge have
all come back level (E143 to E146; E064, E065, E089, E138, E145), and the judge is calibrated on its
own players' games (E148). On the masterboard the lookahead tries each candidate turn and then plays
everyone's following turns with the planner, which the lookahead itself beats. A candidate is so judged
against weak replies.

## What

`reply=N` (`MasterAi::rollout`): in a rollout, the movement phase of each of the next N player-turns that
is not the chooser's is decided by a lookahead of `reply_rollouts` (4) rollouts with no reply search of
its own. A position (the same candidate, dice and battles before it) is decided once a decision.
ponytail: only movement; the chooser's own next turn and the others' flee and muster choices stay the planner's.

## Laptop check (26 December)

Builds, tests pass; 16 games with `reply=1` on one seat play differently and take more than twice as long.

## Big run

### First machine: `E149-reply1` (three players, `reply=1`)

`reply=1` in the `+x` seats against the plain player, `ai+r+h`, 1,000 games a line-up in
parts of 250, build b65ad52, 10:16 to 12:04 UTC 26 Dec, 192 threads, no failures. Even is
about 32.5; each share is ± 1.49 and the margin ± 2.1.

| Line-up | Lone seat | Share | Seconds a part of 250 | Seconds a game | Mean length |
|---|---|---|---|---|---|
| `+x,plain,plain` | the `+x` seat | 33.3 | 546, 538, 432, 546 | 2.1 | 64 to 73 player-turns |
| `+x,+x,plain` | the plain seat | 30.8 | 788, 770, 1,488, 1,349 | 4.4 | 69 to 72 player-turns |

Margin +2.5 ± 2.1. Recent trials of the plain player's settings on this machine took about
0.33 to 0.45 seconds a game (500 to 680 a part of 1,500), with a mean length of 65 to 67.

### Second machine: two players with `reply=1`, three players with `reply=2`

Build b65ad52 (tests passed), 192 threads, 26 December 10:16 to 12:36 UTC, as queued; no failures.
No verdict.

**Two players, `reply=1`** (`results/E149-reply1-2p.log`), 1,000 games a line-up, one run each:

| Line-up | `+x` wins | Plain wins | Seconds | Seconds a game | Mean length |
|---|---|---|---|---|---|
| `+x`, plain | 52.6 | 44.3 | 939 | 0.94 | 37 player-turns |
| plain, `+x` | 53.4 | 43.4 | 961 | 0.96 | 39 player-turns |
| both | 53.0 | 43.9 | | | |

(The shares do not sum to 100: about 3% of games have no winner.) Over the 2,000 games the `+x`
player's wins less the plain player's are +9.2 +- 2.2 (the error of a per-game difference of
+1, 0 or -1), 4.2 standard errors; +8.3 in the first seat and +10.0 in the second. No plain
two-player run was made on this build for the seconds a game without `reply`.

**Three players, `reply=2`** (`results/E149-reply2.log`), 1,000 games a line-up in parts of 250.
Even is about 32.5; each share is +- 1.49 and the margin +- 2.1.

| Line-up | Lone seat | Share | Seconds a part of 250 | Seconds a game | Mean length |
|---|---|---|---|---|---|
| `+x,plain,plain` | the `+x` seat | 33.5 | 544, 532, 431, 546 | 2.1 | 64 to 73 player-turns |
| `+x,+x,plain` | the plain seat | 31.3 | 668, 1,022, 1,488, 1,234 | 4.4 | 68 to 71 player-turns |

Margin +2.2 +- 2.1. No part of 250 took over an hour (the longest 1,488 s).

**`reply=2` plays almost the same games as `reply=1`.** Its parts take the same seconds as the first
machine's `E149-reply1` on the same seeds (546, 538, 432, 546 there), its first part has the same
shares to the game (35.2 / 28.8 / 34.4 in both), and the other parts differ by a few games. A check
here on one seed (`--players ai+r+h+x,ai+r+h,ai+r+h --games 192 --seed 5`, same build):

| `+x` setting | Seconds | Battle line-ups estimated | Shares by seat |
|---|---|---|---|
| `reply=0` | 132 | 33,339 | 26.6 / 34.9 / 35.9 |
| `reply=1` | 315 | 133,552 | 34.9 / 31.2 / 30.7 |
| `reply=2` | 315 | 133,552 | 34.9 / 31.2 / 30.7 |

`reply=1` and `reply=2` are identical there. So `E149-reply2` is in effect a second sample of
`reply=1` on the same seeds, not a test of a second reply; the two three-player trials are not
independent (+2.5 and +2.2). In `ai/master_ai.cpp` the reply is searched only while
`s.turn <= last - config_.horizon + config_.reply`; whether a second reply's turn is ever inside the
rollout at the present horizon is for the laptop to say.

## Laptop timing and reading (26 December)

16 games, one `+x` seat of three, seed 5: plain 113 s; `reply=1` 432 s (3.8 times); `reply=1,reply_rollouts=2`
324 s (2.9 times). On the big machines `reply=1` is about 5 times the plain player's seconds a game.

`reply=2` equals `reply=1` because the rollouts run one player-turn deep (`horizon=1`): there is no second
reply inside them. So in three players only the next opponent's reply was searched (+2.5 +- 2.1, and +2.2 on
the same seeds), and in two players that one reply is the whole opposition (+9.2 +- 2.2). At `horizon=2` the
second reply does fire: 16 games took 141 s plain, 373 s with `reply=1`, over 500 s with `reply=2`.

Not decided: three players sit between the stop (+2) and go (+3) marks, two players are far over. E150 runs
both opponents' replies at `horizon=2`, with `horizon=2` alone and `rollouts=64` (the same compute spent on
rollouts) as controls.
