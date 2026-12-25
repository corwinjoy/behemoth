# E140 — a legion left where it is must beat the turn in hand by more (`hold_doubt`)

## Where the AI's missed musters come from (24 and 25 December, laptop)

E137's saved-game count found the AI's legions mustering nothing far more often than a person's.
`game_sim --review-centre FILE --strong --rollouts 16` now also replays each movement phase of a saved
game with the player given, seeing every legion ("N" rows beside the "U" rows of the turn as played),
so a person's turn and the AI's are compared on the same positions. The 20 seats a person played in
the 20 games of `saves/` (not committed); a legion-turn counts when the roll offers it a muster on a
land free of enemies. Per cent of such legion-turns where the legion **stayed where it was** / moved
to a land with no muster:

| Best creature on offer | Legion-turns | Person | Planner alone (`--rollouts 0`) | Today's player, 16 rollouts | `hold_doubt=2` | `hold_doubt=3` | `hold_doubt=100` |
|---|---|---|---|---|---|---|---|
| Gargoyle, Centaur, Ogre | 146 | 17.1 / 5.5 | 22.6 / 5.5 | 30.8 / 8.9 | 28.1 / 8.2 | 27.4 / 8.2 | 20.5 / 8.2 |
| Lion, Troll, Cyclops | 637 | 7.7 / 2.0 | 10.5 / 2.4 | 17.0 / 4.7 | 15.7 / 5.2 | 13.8 / 5.2 | 7.8 / 6.3 |
| Ranger, Gorgon | 240 | 10.0 / 2.1 | 10.0 / 0.8 | 15.8 / 1.7 | 15.4 / 2.1 | 15.0 / 2.5 | 10.8 / 2.5 |
| Anything above | 371 | 7.3 / 1.9 | 9.2 / 1.6 | 15.4 / 4.0 | 13.2 / 4.6 | 11.6 / 4.9 | 7.8 / 5.1 |

Planner alone with `caution=0.3`: 8.5 / 1.4 on the Lion row; with `caution=0`: 6.1 / 0.8.

- The planner stays about as often as the person. **The lookahead adds the staying**: the whole-turn
  search (`choose_turn`) tries each moving legion held back, and "nothing moves", against the turn in
  hand, and takes any that beats it by `doubt` (1) standard error.
- It is not mostly noise: asking 3 standard errors removes under half of the extra stays. The
  rollouts and the judging network rate the stay higher by a wide margin. Whether they are right is
  what the games must say; the network learned from the AI's own games (E132).
- `hold_doubt=100` never holds a legion back on the lookahead's word; it stays as often as the person.
- `stop_doubt` (E012, level, deleted) was the same idea for the old move-by-move lookahead and never
  reached whole turns ("changes no turn" there).

## Queued (second machine, after E139)

    tools/trial.sh E140-hold3 "hold_doubt=3" 6000 ai+r+h
    tools/trial.sh E140-hold100 "hold_doubt=100" 6000 ai+r+h

## Big run

Second machine (192 threads), 25 December 2026, 03:37 to 05:07 UTC, build `a137639` (tests passed).
`tools/trial.sh NAME "x=..." 6000 ai+r+h` as queued, on the usual seeds. No verdict.

`E140-hold3` played both line-ups in full. `E140-hold100` was stopped by `tools/trial.sh` as behind
after 3,000 games of its first line-up; its second line-up was not played, so it has no margin. Even
is 32.5; a share is +- 0.61 at 6,000 games and +- 0.86 at 3,000; the margin is +- 0.86.

| `+x` setting | Games a line-up | Lone `+x` seat | The two plain seats | Lone plain seat (two `+x`) | Margin | Mean length, player-turns | Seconds a part of 1,500 |
|---|---|---|---|---|---|---|---|
| `hold_doubt=3` | 6,000 / 6,000 | 32.4 | 33.3 / 31.0 | 33.6 | -1.2 +- 0.86 | 65 to 68 | 510 to 555 |
| `hold_doubt=100` | 3,000 / 0 | 29.6 | 33.0 / 34.2 | not played | none | 65 to 66 | 515 to 541 |

`hold_doubt=3` is 1.3 standard errors behind (level). `hold_doubt=100` as the lone `+x` seat is 3.4
standard errors below even.

Wins by seat for `hold_doubt=3`, per cent: `+x`, plain, plain 32.4 / 33.3 / 31.0; `+x`, `+x`, plain
32.3 / 31.1 / 33.6. The second seat falls by 2.2 when it takes the setting and the third rises by 2.6.

E135, E136 and E139 found margins of 1.5 to 1.7 on the usual seeds that did not repeat on
`--seed 9`; `hold_doubt=3`'s -1.2 is within that. `hold_doubt=100`'s lone seat is 2.9 below even.

The logs are `results/E140-hold3.log` and `results/E140-hold100.log`.

## Verdict (laptop, 25 December)

`hold_doubt=100` (the lookahead never holds a legion back) is behind: 29.6 as the lone seat after 3,000
games, 3.4 standard errors under even. `hold_doubt=3` is level (-1.2 +- 0.86). **Not the default.**
Against the AI's own play the legions the lookahead holds back are held back rightly, by and large:
the staying a person does not do is not, in self-play, a mistake. Whether it is one against a person
self-play cannot say. The setting is kept for the GUI's player at 3 (it was 100 for a few hours on 25
December), to be tried in play; it goes if the user finds nothing in it.
