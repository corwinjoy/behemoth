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
