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
