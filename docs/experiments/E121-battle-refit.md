# E121 — the battle estimate refitted on battles as the game now fights them

## Big run

First machine (192 cores, 8 GPUs), 23–24 December. The battles were recorded and fought with the
build of cb8af37 (tests passed); the fit ran on one GPU (torch 2.15.0+cu132). No verdict.

**What ran.** The three queued commands, unchanged: `--record-battles` worked with `ai+r+h` seats
(no `model` seats needed), and `battle_gen --player game` ran in full, with no `--matchups` cut.
It took 3 h 37 min, over the three hours the block allowed: I did not look at its pace in time to cut it.

| Step | Result | Time |
|---|---|---|
| record, 6,000 games | 60,104 setups; a Titan defends in 16,118 (26.8%), attacks in 18,581 | 1,886 s |
| `battle_gen --plays 8 --player game` | 480,832 battles | 13,021 s |
| fit, 20 epochs, 2 x 64, `--products 0` | below | 37 s |

**Held-out battles** (48,088 battles of 6,011 setups; where a Titan defends, 13,168 of 1,646).
± is one standard error, by setup.

| Model | 8-class log-loss | Four-way accuracy | Titan defending: log-loss | Titan defending: accuracy |
|---|---|---|---|---|
| prior (material) | 1.6903 | 69.9% | 2.0107 | 52.3% |
| logistic refit | 1.1280 | 82.5% | — | — |
| built-in model (`ai/battle_net_generated.inc`) | 1.2913 ± 0.0120 | 76.74% ± 0.41% | 1.8399 ± 0.0261 | 56.61% ± 1.01% |
| refit network (E121) | 1.0866 ± 0.0087 | 83.18% ± 0.29% | 1.2861 ± 0.0155 | 77.27% ± 0.60% |
| refit less built-in | -0.2046 ± 0.0068 | | -0.5537 ± 0.0188 | |

The refit is better than the built-in model on these battles, most of all where a Titan defends,
where the built-in model is little better than the material prior.

**Files** (all under `results/E121/`): `battle_net_e121.inc` is the refit; `fit.log` the queued fit;
`score.log` the scores of the two `.inc` files; `record.log`, `battle_gen.log`, `times.log`.

**Run beyond the queued commands, as in E064:**

- The queued fit has no `--export` and so saves nothing. To save the refit I ran the same command
  again with `--export 1` from an unmodified copy of `train/` in a scratch folder
  (`BATTLE_COMMIT=cb8af37`), so nothing under `ai/` was written. Its printed figures are identical
  to the queued fit's (`fit-export.log`).
- The built-in model is scored by `results/E121/score_inc.py`, E064's script with one line added:
  with `TITAN=18` in the environment it keeps only the battles where a Titan defends. The refit's
  figures from it match the fit script's own (1.0866, 1.2861).

**What went wrong.** The machine went down at about 14:15 UTC on 23 December, a minute after
`battle_gen` finished and just as the fit started, and came back at 14:40. The fit was run again
at 00:35 on the 24th. The recorded battles were whole (480,832 lines, the count `battle_gen`
reported). The 360 files a `git pull` had just written were left empty; they were restored from
the repository (`git fsck` clean) and nothing else was lost.

## Verdict (24 December)

The refit predicts the game's battles much better than the built-in model, above all where a Titan
defends (accuracy 77.3% against 56.6%; the built-in model is barely above the material prior
there). It is built in as `ai/battle_net_refit.inc` (`battle_model=1`) and its game trial is
queued as E125; earlier refits were level in games (E037, E065), so the default waits for that.
