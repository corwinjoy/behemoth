# E080 — the battle AI's threat from real reach

**Question.** `reach_threat=1`: the battle AI's threat for next turn is worked out from where each
enemy can really get to and what it would strike from there, one enemy to a hex. Is it better in
battles and in games?

**Set-up.** Second machine, 18 December, branch `selfplay`, build `b81c556`, 192 threads.

## Big run

In battles alone, each way round (`battle_lab --compare --attacker deep+x --defender deep --xw
reach_threat=1`):

| suite | battles each way | edge in wins | edge in outcome score | seconds |
|---|---|---|---|---|
| `sampled.txt`, `--batch 6` | 1,800 over 300 scenarios | +2.0% ± 0.5 | +12.5 ± 5.1 | 24 |
| `battles.txt`, `--batch 24` | 360 over 15 scenarios | +1.9% ± 1.4 | +23.8 ± 10.3 | 14 |

In games: `tools/trial.sh E080-reach "battle_reach_threat=1" 6000 ai+r+h`, three players. A share is
± 0.61 (even is about 32.5); the margin is the lone new seat's share less the lone old seat's,
± 0.86.

| setting | lone new seat | lone old seat | margin | seconds |
|---|---|---|---|---|
| `battle_reach_threat=1` | 35.0 | 30.1 | +4.9 | 975 |

Ahead in games by 5.7 standard errors, each line-up by 4 on its own; ahead on the sampled battles by
4; level on the large ones (1.4). The games took about a fifth longer than a trial of this size
without it (E075: 837 s).

Logs: `results/E080-battles.log`, `results/E080-reach.log`.

## Verdict (laptop)

**On.** Ahead in games by 5.7 standard errors, and ahead or level on every battle set (laptop:
challenges +1.3% ± 1.8, sampled +1.4% ± 0.9). It is set where the trial set it: the game player's
own battles (`MasterAiConfig::strong()`) and the GUI's battle player. The weight's default stays 0,
so the battle estimator, the flee rollouts and `battle_gen` are unchanged. Turning it on everywhere
also changed those, and broke two unit tests (a Titan-keeping battle and a flee choice). Checked: the
new default plays the same fixed-seed games as the old binary with `--x battle_reach_threat=1`.

The battle model needs no refit for this: it is fitted on `battle_gen --player fast` battles, and the
fast player is unchanged.

**Correction (E082).** The switch-on above reached only `strong()`; the trials' default player was
left without it until the fix recorded in E082's verdict.

**Caveat on the battle figures (found 18 December).** Until E083, `battle_lab`'s `deep+x` had `focus`
0 while `deep` had 1, unless `--x-focus` was given. The battle comparisons of E078 to E082 therefore
set the trial change plus no ganging-up plans against the plain player. E080's game trial is not
affected (it used `game_sim`).
