# E064 — the battle model refitted under the corrected muster rule

**Question.** The built-in battle model was fitted to battles in which the defender's round-4
muster counted creatures already dead (fixed in `16391c2`). How well does it predict battles under
the fixed rule, and how much better is a refit to them?

**Set-up.** Second machine, 17 December, branch `selfplay`, build `0f53644`, 192 threads and one
GPU. The block's three commands: 30,000 three-player games by `model` seats gave 394,902 battle
setups (226 s); each was fought 8 times by `--player fast`, 3,159,216 battles (about 1 min); the fit
is the header's (20 epochs, 2 layers of 64, no products), on nine setups in ten (about 1 min).

**The file.** `train/battle_net.py` has no option for where `--export` writes: always
`ai/battle_net_generated.inc` beside its own folder. So an unmodified copy of `train/` was run from a
scratch folder with `--export 1`, and the model it wrote there is saved as
`results/E064/battle_net_e064.inc`. Nothing under `ai/` or `train/` was touched. The script does not
score the built-in model either: `results/E064/score_inc.py` does that, reading the `.inc` files. It
reproduces each file's own check rows to 2e-7 and the script's figures for the refit.

## Big run

On the held-out battles, one setup in ten (315,928 battles of 39,491 setups; standard errors by
setup):

| model | 8-class log-loss | four-way accuracy | log-loss less the built-in's |
|---|---|---|---|
| built in (`ai/battle_net_generated.inc`) | 0.8914 ± 0.0036 | 86.17% ± 0.12 | |
| refit of 14 December (`ai/battle_net_refit.inc`, old rule) | 0.8505 ± 0.0034 | 87.21% ± 0.11 | -0.0409 ± 0.0009 |
| **this refit** | **0.8464 ± 0.0034** | **87.30% ± 0.11** | **-0.0450 ± 0.0009** |
| logistic regression, fitted on the same battles | 0.9388 | 86.2% | |
| class shares only | 1.4809 | 79.4% | |

The middle line was not asked for; it is there because it separates the rule from the rest. The
refit of 14 December was fitted to old-rule battles of a later battle AI than the built-in
model's, and has nine tenths of this refit's gain over the built-in model. In whole games it was
level (E037, `battle_model=1`: 32.4 / 32.7).

The results over all the new battles: the attacker wins 79.3%, the defender 13.1%, mutual 2.9%,
time loss 4.7%.

The refit has not been played in games. The battles are on the second machine only
(`train/data/battles/setups-e064.tsv`, `fast8-e064.tsv`).

Log: `results/E064-battle-refit.log`.

## Verdict (17 December, laptop)

The refit is better on battles it has not seen (0.8464 against 0.8914), and nine tenths of that is
the newer battle AI, not the rule. It replaces the 14 December refit as what `battle_model=1`
selects; whether it becomes the built-in model waits on games (E065), since the last refit's
better log-loss was worth nothing there.
