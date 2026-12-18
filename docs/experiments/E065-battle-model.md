# E065 — the E064 battle model in games

**Question.** E064's refit of the battle model predicts held-out battles 0.045 log-loss better than
the built-in one. Does a seat that uses it in its rollouts (`battle_model=1`) win more games?

**Set-up.** Second machine, 17 December, branch `selfplay`, build `e38ec3b`, 192 threads;
`tools/trial.sh`, three players, `ai+r+h`, 12,000 games a line-up.

## Big run

A share is ± 0.43 (even is about 32.5); the margin is the lone new seat's share less the lone old
seat's, ± 0.61.

| setting | lone new seat | lone old seat | margin | seconds |
|---|---|---|---|---|
| `battle_model=1` | 32.2 | 31.9 | +0.3 | 1,473 |

Level, as the refit of 14 December was (E037: 32.4 / 32.7).

Log: `results/E065-battle-model.log`.

## Verdict (17 December, laptop)

Level (32.2 / 31.9), as the 14 December refit was. A battle model that predicts battles 0.045
log-loss better is worth nothing measurable in the rollouts, twice over, so the built-in model
stays and the rollouts' battle model is not where strength is to be found. The refit stays as what
`battle_model=1` selects.
