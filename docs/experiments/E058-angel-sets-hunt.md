# E058 - the Angel by the judge, sets in battle, the hunt again

**Asked** (17 December): the user's ideas of judging when to summon an Angel and of targeting
key musters were each tried as a rule (E003, E014) and dropped. The judge has since taken over
the split, the flight and most of the lookahead. Three settings, all off:

- `summon_judge=1`. The Angel is summoned only if the judge prefers the game with it moved to
  the attacking legion, and from the legion it prefers to take it from. It replaces the height
  rule for the Titan's legion (`titan_keeps`). The judge does not know a battle is on, so what
  the Angel does for the battle itself is not weighed; the battle player still chooses whether
  to call for one.
- `stake_sets=1`. A creature's stake in a battle is how far the judge's standing moves if it
  dies. With this it is no less than its share of the move if all of its kind in the legion
  die: the second Warbear is worth what the pair is, not what one more creature is.
- `prospect` (restored as E003 had it) and `hunt` (kept, off): the planner's credit for
  standing within a roll of an enemy Titan, or of a short legion with a ladder ahead of it.

Laptop: all four build, pass the tests and play 96 games. Trials: BIG_MACHINE.md, E058.

## Big run

Second machine, 17 December, build `80f2c6f`, 192 threads; `tools/trial.sh`, three players, 6,000
games a line-up, `ai+r+h`. A share is ± 0.61 at 6,000 games (even is about 32.5); the margin is the
lone new seat's share less the lone old seat's, ± 0.86.

| setting | lone new seat | lone old seat | margin | games a line-up | seconds |
|---|---|---|---|---|---|
| `summon_judge=1` | 28.3 ± 1.21 | - | - | 1,500 (stopped: behind) | 104 |
| `stake_sets=1` | 34.0 | 32.1 | +1.9 | 6,000 | 837 |
| `summon_judge=1,stake_sets=1` | 30.1 ± 0.70 | - | - | 4,500 (stopped: behind) | 309 |
| `hunt=0.5` | 33.4 | 31.7 | +1.7 | 6,000 | 837 |
| `prospect=0.5` | 31.8 | 33.2 | -1.5 | 6,000 | 825 |
| `hunt=0.5,prospect=0.5` | 32.7 | 32.1 | +0.6 | 6,000 | 823 |

`summon_judge=1` is behind, alone and with the sets. `stake_sets=1` has a margin of 2.2 standard
errors, the largest of the six trials; its lone old seat alone (32.1) is level. `hunt`,
`prospect` and the two together are level (1.9, 1.7 and 0.7 standard errors).

Logs: `results/E058-*.log`.

## Verdict (17 December, laptop)

- `summon_judge` is behind (28.3 alone, 30.1 with the sets) and is **removed**. The judge sees
  where the Angel sits on the board and not the battle it is called into; vetoing summons on that
  costs battles. The "Titan's legion keeps five" rule stays.
- `prospect` is level again (31.8 / 33.2 alone, 32.7 / 32.1 with the hunt), as in E003, and is
  **removed** again.
- `stake_sets=1` (+1.9, 2.2 standard errors) and `hunt=0.5` (+1.7, 1.9) are the two that might be
  real; one in six trials reaching two standard errors is also what chance gives. Both go to a
  12,000-game confirmation (E061) before anything is turned on.
