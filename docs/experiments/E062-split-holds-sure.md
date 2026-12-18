# E062 — two split settings from a game

**Question.** From the game of 16 December: `split_holds=1` has a player without lookahead (the
rollouts' players) keep a full legion whole while a weaker enemy stands within a roll;
`split_sure=N` has the lookahead split only if splitting is ahead of not splitting by N standard
errors. Does either, or both, win more games?

**Set-up.** Second machine, 17 December, branch `selfplay`, build `8743896` (`stake_sets` still
off), 192 threads; `tools/trial.sh`, three players, `ai+r+h`, 6,000 games a line-up.

## Big run

A share is ± 0.61 (even is about 32.5); the margin is the lone new seat's share less the lone old
seat's, ± 0.86.

| setting | lone new seat | lone old seat | margin | seconds |
|---|---|---|---|---|
| `split_holds=1` | 32.8 | 30.6 | +2.2 | 811 |
| `split_sure=1` | 32.1 | 32.4 | -0.2 | 725 |
| `split_sure=2` | 30.8 | 33.8 | -3.0 | 705 |
| `split_holds=1,split_sure=1` | 33.6 | 31.2 | +2.4 | 731 |

`split_holds=1` is ahead by 2.6 standard errors, and with `split_sure=1` by 2.8; `split_sure=1` by
itself is level and `split_sure=2` is behind by 3.5. In both trials with `split_holds=1` most of
the margin is in the second line-up. The two differ by 0.2, level.

Logs: `results/E062-*.log`.

## Verdict (17 December, laptop)

- `split_holds` is **on by default** from 17 December: +2.2 alone and +2.4 beside `split_sure=1`
  (which is level by itself), two runs of 6,000 games a line-up, +- 0.86 each. The players the
  rollouts imagine no longer split a full legion that has a weaker enemy within a roll, so a seven
  next to one of ours is feared as a seven. As with `stake_sets`, the gain is where two seats have
  it; a lone seat with it is level.
- `split_sure` is **removed**: level at 1, behind at 2 (30.8 / 33.8). Asking the split to be
  clearly ahead costs more good splits than the noisy ones it stops; the split out of the Tower at
  3% standing stays as it is.
