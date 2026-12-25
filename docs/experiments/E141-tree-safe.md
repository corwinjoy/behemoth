# E141 — the side well ahead does not gamble its creatures (`battle_tree_safe`, `--x-tree-safe`)

## Big run (battles only)

Second machine (192 threads), 25 December 2026, 05:09 to 07:47 UTC, build `87c109e` (tests passed).
No verdict.

    SUITE=tests/scenarios/SET.txt tools/titan_defence.sh E141-SET-safeV 200 --game-stakes 50 --x-titan-back 16 --x-tree-safe V

as queued, for the sets `titan-defence`, `titan-rush` and `outmatched` and V = 0, 3, 6: every battle
fought 200 times, the game's tree player attacking and the same player with the option defending.
Each run was capped at three hours on this machine (not in the block); none came near it.

| Set | Battles | V | Titan dead (the script's last line) | Attacker wins, mean | Defender's creatures lost, mean | Wall time |
|---|---|---|---|---|---|---|
| titan-defence | 24 | 0 | 23.1% | 18.6% | 3.25 | 1,345 s |
| titan-defence | 24 | 3 | 22.8% | 18.5% | 3.22 | 1,322 s |
| titan-defence | 24 | 6 | 22.8% | 19.0% | 3.20 | 1,199 s |
| titan-rush | 7 | 0 | 34.3% | 21.9% | 1.72 | 1,459 s |
| titan-rush | 7 | 3 | 33.3% | 21.0% | 1.72 | 1,426 s |
| titan-rush | 7 | 6 | 33.1% | 21.7% | 1.72 | 1,579 s |
| outmatched | 10 | 0 | no Titan defends | 98.2% | 3.56 | 359 s |
| outmatched | 10 | 3 | no Titan defends | 98.7% | 3.56 | 356 s |
| outmatched | 10 | 6 | no Titan defends | 98.1% | 3.56 | 358 s |

"Attacker wins, mean" is the mean of the battles' lines, worked out here; the script prints only the
Titan and creature means. A share over 200 fights has a standard error of up to 3.5 points a battle.

**The outmatched runs:** `tools/titan_defence.sh` wrote every battle's line and then stopped with an
error in its closing `awk` (it divides by the number of battles with a Titan defending, which is
none in `outmatched.txt`), so those three logs have no "mean over" line; the means above are from
their ten lines each. In that set the defender is the outmatched side, so the option (which acts
while a side holds twice the other's worth) has little to act on for the `+x` player.

The Tower battle of the 24 December snapshot (the last of `titan-defence.txt`; Titan, Guardian,
Ranger and three Warlocks against a Guardian, three Ogres and two Trolls):

| V | Attacker wins | Defender's creatures lost | Died, of those that fought |
|---|---|---|---|
| 0 | 0.0% | 1.73 | Guardian 24%, Ranger 40%, Titan 0%, Warlock 30% |
| 3 | 1.0% | 1.86 | Guardian 24%, Ranger 52%, Titan 2%, Warlock 30% |
| 6 | 1.0% | 1.90 | Guardian 26%, Ranger 54%, Titan 1%, Warlock 30% |

The Warlocks die as often at every V (30%); the Ranger dies more often with the option (40%, 52%,
54%; each +- about 3.5).

The logs are `results/E141-{defence,rush,outmatched}-safe{0,3,6}.log`, each ending with its wall time.
