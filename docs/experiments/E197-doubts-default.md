# E197: the three attack margins, made to act, as a default

E194 found that the attack margins of the GUI's player (`titan_doubt=2`, `prey_doubt=1`, `lost_doubt=3`) seldom acted:
when every finalist of the whole-turn search was a marked attack there was nothing to measure the margin against.
`doubt_alt=1` adds the best unmarked turn to the finalists. Head to head against the same margins without it:
**+3.69 +- 1.71 over 47 positions**, 372 of 400 games differing at a median turn of 16. It is on in the GUI's player
from 30 December.

That says the margins work better when they act. It does not say the margins beat no margins. Earlier trials of each
margin alone (E137, E139, E160: level or within the seat skew) measured them while they were mostly not acting. This
is the game trial of the acting margins against the default player, which the mining count allows (372 of 400).

It is a bundle of four settings on purpose: they are one rule (a margin on three kinds of attack, plus the fix that
makes it bite). If it is ahead, the three kinds are separated next; if level, nothing more is owed.

## Test (a game trial; 2.5 hours, 5 with seed 9)

    S="titan_doubt=2,prey_doubt=1,lost_doubt=3,doubt_alt=1"
    TRIAL_CHUNKS=2 tools/trial.sh E197-doubts "$S" 1000 ai+r+h
    TRIAL_CHUNKS=2 tools/trial.sh E197-doubts-s9 "$S" 1000 ai+r+h --seed 9

Record both line-ups by seat for each. Run seed 9 unless the first was stopped as behind.

**What would mean what.** Two errors ahead over both seed sets: a candidate for the default, confirmed at twice the
games and split into its three kinds. Level: the margins stay a GUI-player rule. Behind: tell the user, since the
GUI's player has them.

## Results

### Big run (first machine)

Build d5d634e, 30 and 31 December. `+x` is `titan_doubt=2,prey_doubt=1,lost_doubt=3,doubt_alt=1`; every seat
`ai+r+h`; 1,000 games a line-up in two parts (`TRIAL_CHUNKS=2`). Even is about 32.5; one share is ± 1.49, a margin
± 2.1.

| Seeds | Line-up | Wins by seat | Lone seat's share | Seconds a game | Mean length (player-turns) |
|---|---|---|---|---|---|
| usual | `+x,plain,plain` | 32.2 / 33.3 / 31.7 | 32.2 (the `+x` seat) | 5.2 | 72, 71 |
| usual | `+x,+x,plain` | 28.8 / 34.8 / 32.8 | 32.8 (the plain seat) | 5.2 | 74, 75 |
| `--seed 9` | `+x,plain,plain` | 33.4 / 31.0 / 33.0 | 33.4 (the `+x` seat) | 5.2 | 73 |
| `--seed 9` | `+x,+x,plain` | 32.7 / 29.7 / 34.6 | 34.6 (the plain seat) | 5.4 | 74 |

Usual seeds: margin -0.6 ± 2.1 (32.2 less 32.8). Not stopped early; played in full, 21:46 to 00:39 UTC.

Seed 9: margin -1.2 ± 2.1 (33.4 less 34.6). Each line-up one run of 1,000 games, 00:39 to 03:35 UTC, no failures.

The two seed sets together: -0.9 ± 1.5.

## Verdict

**Level (31 December): -0.9 +- 1.5 over the two seed sets** (-0.6 +- 2.1 usual seeds, -1.2 +- 2.1 seed 9). The acting
margins are not a gain as a default; they stay a rule of the GUI's player, where `doubt_alt` makes them better than
without it (E194). Small enough to stop: nothing more is owed here.
