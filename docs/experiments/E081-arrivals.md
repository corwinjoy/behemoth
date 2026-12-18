# E081 — the threat also counts the Angel and the reinforcement still to come

**Question.** `reach_arrivals=1`: on top of `reach_threat` (now on), the threat for next turn also
counts the Angel the attacker can still summon and the best round-4 reinforcement the defender can
still muster. Is it better in battles and in games?

**Set-up.** Second machine, 18 December, branch `selfplay`, build `e7167c0` (the code of `0122b6b`),
192 threads.

## Big run

In battles alone, each way round (`battle_lab --compare --attacker deep+x --defender deep --xw
reach_threat=1,reach_arrivals=1`):

| suite | battles each way | edge in wins | edge in outcome score | seconds |
|---|---|---|---|---|
| `sampled.txt`, `--batch 6` | 1,800 over 300 scenarios | −0.3% ± 0.5 | −5.9 ± 4.3 | 47 |
| `battles.txt`, `--batch 24` | 360 over 15 scenarios | −2.0% ± 0.9 | −6.8 ± 4.9 | 18 |

In games: `tools/trial.sh E081-arrivals "battle_reach_arrivals=1" 6000 ai+r+h`, three players. A
share is ± 0.61 (even is about 32.5); the margin is the lone new seat's share less the lone old
seat's, ± 0.86.

| setting | lone new seat | lone old seat | margin | seconds |
|---|---|---|---|---|
| `battle_reach_arrivals=1` | 32.4 | 32.4 | 0.0 | 800 |

Level in games; level on the sampled battles (0.6 standard errors behind); behind on the large ones
by 2.2.

**The game trial hardly tests it.** The two line-ups gave almost the same figures chunk by chunk
(first chunk: 31.1 / 33.3 / 32.7 and 31.1 / 33.4 / 32.7), so a check was added: 1,500 games at
`--seed 1`, same build, with the setting on no seat, on the first seat, and on all three.

| seats with `battle_reach_arrivals=1` | wins by seat | battle line-ups estimated |
|---|---|---|
| none | 31.1 / 33.3 / 32.7 | 226,484 |
| first | 31.1 / 33.4 / 32.7 | 226,536 |
| all three | 31.1 / 33.3 / 32.7 | 226,513 |

The setting does act in games (the line-up counts differ), but it changes the winner in about one
game in 1,500. With the same seeds on both sides, the margin above is therefore near zero by
construction rather than a measurement to ± 0.86. In `battle_lab` it changes far more: there the
deep player is on both sides of every battle from the first round.

Logs: `results/E081-battles.log`, `results/E081-arrivals.log`.

## Verdict (laptop)

**Removed.** Level in games, level or behind in battles (laptop too: challenges +0.2% ± 1.3,
sampled −0.4% ± 0.9). The threat from real reach (E080) stays on; what is still to come does not
help it.

## Note from E082 (second machine)

The game line above measured nothing: `reach_threat` is off on every seat in `tools/trial.sh`'s games
(it is on only in `MasterAiConfig::strong()`, which `game_sim` uses only with `--strong`), so
`battle_reach_arrivals` had nothing to change. The checks are in `E082-gang.md`. The battle lines
stand.
