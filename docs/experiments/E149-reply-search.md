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
