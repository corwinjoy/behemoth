# E213: battle prices from the muster line

31 December 2026. The user's fight in 101: Red's Titan legion (two Centaurs, Gargoyle, Lion, Titan) on two Gargoyles.
The person stood and killed the Lion and the Gargoyle, each the only one of its line; the Centaurs, which had done
their mustering, stood behind. The masterboard's price of a creature for the battle player is half points, half the
judge's change, and the judge is close to a point count: a Gargoyle and a Centaur both come to 12.

## The setting

`stake_growth` (off; `--x stake_growth=1`; in the lab `--game-stakes 50 --growth 1`): a creature's price gains what its
legion's musters over the next three turns lose without it (`line_worth`, from `muster_ahead`). The hopeless-flee test
scales the attacker's loss by the same prices (the legion's mean: the estimate does not say which creature dies).

## Laptop: the one fight, 200 battles a row (deep players, both sides priced alike)

| growth | prices Cen / Gar / Lio | attacker lost | Cen dead | Gar dead | Lio dead |
|---|---|---|---|---|---|
| 0 | 12 / 12 / 15 | 0.55 | 8% | 32% | 8% |
| 1 | 12 / 17.4 / 19 | 0.80 | 20% | 19% | 20% |
| 2 | 12 / 22.8 / 23 | 0.78 | 20% | 20% | 18% |

The Gargoyle is led with less, the Centaurs more; but the defender is given the same prices and now hunts the Lion,
and more creatures die in all. One fight: an anecdote (CLAUDE.md). Not evidence either way.

## Test (a battle screen; about 1.5 hours on a big machine)

The standing suites, both players deep and priced alike, `--growth` 0, 1 and 2, 40 battles a scenario:

    L="build/release/battle_lab --seed 5 --game-stakes 50 --attacker deep --defender deep --batch 40"
    for suite in titan-defence titan-rush battles challenges outmatched sampled-titan sampled; do for g in 0 1 2; do
      $L --growth $g --suite tests/scenarios/$suite.txt 2>/dev/null > docs/experiments/results/E213-$suite-g$g.log &
    done; done; wait

Record per suite and weight: the "battles over", "attacker wins", "time loss", "creatures lost" and "dead, of" lines.

## What would mean what

A screen only. If first-of-a-line creatures die less and the win share holds: a game trial of `stake_growth=1`
(it acts in every battle). If deaths only move between kinds at equal or higher loss, as above: deleted.

## Results

### Big run (first machine)

Build 96bfd81 (tests passed). The command as written, the 21 runs at once, each on one core: 11:09 to 14:40 UTC
1 January (the five small suites by 11:33, `sampled-titan` by 12:55, `sampled` by 14:40), every run exit 0. A pilot of
two battles a scenario on `titan-rush` gave different outcomes at `--growth` 0 and 1. Logs:
`results/E213-SUITE-gN.log`.

| Suite | growth | Battles over | Attacker wins % | Defender wins % | Time loss % | Attacker's creatures lost (worth) | Defender's creatures lost |
|---|---|---|---|---|---|---|---|
| titan-defence | 0 | 1000 | 22.40 | 70.00 | 1.90 | 3.50 (57.1) | 3.58 |
| titan-defence | 1 | 1000 | 21.10 | 70.90 | 2.50 | 3.58 (58.4) | 3.60 |
| titan-defence | 2 | 1000 | 21.40 | 68.30 | 4.30 | 3.54 (57.9) | 3.69 |
| titan-rush | 0 | 280 | 18.57 | 69.64 | 2.50 | 3.64 (60.0) | 2.59 |
| titan-rush | 1 | 280 | 17.50 | 66.79 | 2.14 | 3.70 (61.2) | 2.84 |
| titan-rush | 2 | 280 | 16.43 | 65.00 | 6.79 | 3.61 (59.4) | 2.79 |
| battles | 0 | 600 | 61.33 | 29.33 | 2.67 | 4.03 (67.8) | 5.21 |
| battles | 1 | 600 | 62.17 | 27.67 | 3.33 | 4.00 (67.0) | 5.26 |
| battles | 2 | 600 | 59.50 | 27.33 | 5.00 | 4.14 (69.9) | 5.28 |
| challenges | 0 | 480 | 50.42 | 37.50 | 5.42 | 5.21 (82.9) | 4.69 |
| challenges | 1 | 480 | 50.83 | 37.29 | 4.17 | 5.32 (84.7) | 4.64 |
| challenges | 2 | 480 | 53.12 | 35.00 | 4.38 | 5.23 (83.0) | 4.72 |
| outmatched | 0 | 400 | 98.00 | 0.50 | 0.25 | 1.79 (28.1) | 3.56 |
| outmatched | 1 | 400 | 98.75 | 0.50 | 0.25 | 1.81 (28.5) | 3.55 |
| outmatched | 2 | 400 | 98.75 | 0.25 | 0.00 | 1.67 (26.4) | 3.55 |
| sampled-titan | 0 | 4280 | 43.60 | 43.18 | 7.50 | 4.11 (66.4) | 4.02 |
| sampled-titan | 1 | 4280 | 43.86 | 43.01 | 8.13 | 4.10 (66.1) | 4.03 |
| sampled-titan | 2 | 4280 | 43.29 | 42.99 | 7.97 | 4.07 (65.8) | 3.99 |
| sampled | 0 | 12000 | 46.88 | 44.13 | 4.14 | 3.51 (54.4) | 3.61 |
| sampled | 1 | 12000 | 47.63 | 43.54 | 4.33 | 3.49 (54.1) | 3.60 |
| sampled | 2 | 12000 | 47.12 | 43.85 | 4.41 | 3.48 (53.9) | 3.58 |

The "dead, of those that fought" lines:

    titan-defence g0: attacker dead, of those that fought: Ang 82% Cen 100% Cyc 79% Gar 91% Gor 86% Gua 100% Lio 93% Ogr 98% Ran 96% Tit 12% Tro 78% Wlk 70%
    titan-defence g0: defender dead, of those that fought: Cen 56% Cyc 32% Gar 69% Gia 0% Gua 25% Lio 47% Ogr 91% Ran 98% Tit 28% Wbr 95% Wlk 40%
    titan-defence g1: attacker dead, of those that fought: Ang 79% Cen 100% Cyc 82% Gar 94% Gor 88% Gua 100% Lio 96% Ogr 98% Ran 98% Tit 18% Tro 80% Wlk 65%
    titan-defence g1: defender dead, of those that fought: Cen 59% Cyc 33% Gar 67% Gia 0% Gua 10% Lio 46% Ogr 86% Ran 70% Tit 27% Wbr 92% Wlk 60%
    titan-defence g2: attacker dead, of those that fought: Ang 81% Cen 98% Cyc 81% Gar 92% Gor 85% Gua 100% Lio 96% Ogr 96% Ran 97% Tit 2% Tro 81% Wlk 60%
    titan-defence g2: defender dead, of those that fought: Cen 59% Cyc 33% Gar 71% Gia 50% Gua 18% Lio 47% Ogr 80% Ran 75% Tit 27% Wbr 96% Wlk 60%
    titan-rush g0: attacker dead, of those that fought: Ang 72% Lio 74% Ran 97% Tro 98%
    titan-rush g0: defender dead, of those that fought: Ang 80% Cyc 48% Gar 95% Gor 68% Lio 85% Ogr 70% Tit 28% Tro 60%
    titan-rush g1: attacker dead, of those that fought: Ang 77% Lio 78% Ran 98% Tro 97%
    titan-rush g1: defender dead, of those that fought: Ang 74% Cyc 51% Gar 95% Gor 79% Lio 98% Ogr 68% Tit 31% Tro 62%
    titan-rush g2: attacker dead, of those that fought: Ang 67% Lio 78% Ran 97% Tro 96%
    titan-rush g2: defender dead, of those that fought: Ang 78% Cyc 55% Gar 100% Gor 76% Lio 98% Ogr 49% Tit 28% Tro 58%
    battles g0: attacker dead, of those that fought: Ang 69% Arc 25% Beh 57% Cen 90% Col 52% Cyc 69% Dra 32% Gar 88% Gia 45% Gor 49% Gri 65% Lio 72% Min 62% Ogr 85% Ran 74% Ser 32% Tit 28% Tro 74% Uni 98% Wbr 79% Wyv 92%
    battles g0: defender dead, of those that fought: Ang 70% Cen 82% Col 82% Cyc 92% Gar 92% Gia 90% Gor 95% Gri 100% Gua 95% Hyd 100% Lio 91% Min 98% Ogr 79% Ran 89% Tit 50% Tro 95% Wbr 100% Wlk 78%
    battles g1: attacker dead, of those that fought: Ang 75% Arc 30% Beh 74% Cen 90% Col 38% Cyc 62% Dra 21% Gar 90% Gia 45% Gor 59% Gri 81% Lio 74% Min 54% Ogr 85% Ran 67% Ser 32% Tit 22% Tro 74% Uni 95% Wbr 81% Wyv 85%
    battles g1: defender dead, of those that fought: Ang 80% Cen 82% Col 82% Cyc 96% Gar 96% Gia 97% Gor 95% Gri 100% Gua 90% Hyd 100% Lio 92% Min 98% Ogr 75% Ran 92% Tit 45% Tro 96% Wbr 100% Wlk 76%
    battles g2: attacker dead, of those that fought: Ang 70% Arc 28% Beh 72% Cen 94% Col 40% Cyc 65% Dra 32% Gar 88% Gia 62% Gor 56% Gri 79% Lio 77% Min 66% Ogr 81% Ran 72% Ser 42% Tit 22% Tro 80% Uni 98% Wbr 76% Wyv 90%
    battles g2: defender dead, of those that fought: Ang 75% Cen 85% Col 98% Cyc 96% Gar 93% Gia 92% Gor 96% Gri 99% Gua 85% Hyd 100% Lio 93% Min 95% Ogr 79% Ran 90% Tit 36% Tro 95% Wbr 100% Wlk 86%
    challenges g0: attacker dead, of those that fought: Ang 68% Cen 88% Cyc 55% Gar 92% Gia 70% Gor 74% Gri 88% Lio 76% Min 79% Ogr 82% Ran 74% Tro 81% Wbr 97%
    challenges g0: defender dead, of those that fought: Beh 85% Cen 79% Cyc 91% Dra 65% Gar 92% Gia 65% Gor 81% Gri 78% Lio 80% Min 84% Ogr 82% Ran 89% Tit 66% Tro 75% Uni 74% Wbr 92% Wlk 60% Wyv 94%
    challenges g1: attacker dead, of those that fought: Ang 68% Cen 89% Cyc 58% Gar 92% Gia 75% Gor 78% Gri 85% Lio 79% Min 75% Ogr 79% Ran 74% Tro 86% Wbr 93%
    challenges g1: defender dead, of those that fought: Beh 85% Cen 81% Cyc 87% Dra 55% Gar 92% Gia 65% Gor 69% Gri 81% Lio 80% Min 81% Ogr 78% Ran 88% Tit 72% Tro 78% Uni 84% Wbr 93% Wlk 35% Wyv 92%
    challenges g2: attacker dead, of those that fought: Ang 72% Cen 89% Cyc 61% Gar 92% Gia 55% Gor 68% Gri 87% Lio 78% Min 76% Ogr 79% Ran 71% Tro 83% Wbr 95%
    challenges g2: defender dead, of those that fought: Beh 90% Cen 74% Cyc 94% Dra 70% Gar 92% Gia 72% Gor 86% Gri 85% Lio 82% Min 85% Ogr 76% Ran 89% Tit 69% Tro 79% Uni 78% Wbr 89% Wlk 50% Wyv 90%
    outmatched g0: attacker dead, of those that fought: Ang 50% Beh 75% Cen 39% Cyc 22% Gar 62% Gor 35% Gri 18% Lio 22% Min 41% Ogr 46% Ran 28% Tit 1% Tro 34% Uni 38% Wbr 26% Wlk 14%
    outmatched g0: defender dead, of those that fought: Cen 100% Cyc 100% Gar 100% Lio 100% Min 98% Ogr 100% Tro 100% Wbr 98% Wyv 100%
    outmatched g1: attacker dead, of those that fought: Ang 35% Beh 82% Cen 37% Cyc 26% Gar 70% Gor 42% Gri 20% Lio 20% Min 45% Ogr 42% Ran 21% Tit 1% Tro 36% Uni 40% Wbr 26% Wlk 16%
    outmatched g1: defender dead, of those that fought: Cen 100% Cyc 100% Gar 100% Lio 100% Min 95% Ogr 100% Tro 100% Wbr 100%
    outmatched g2: attacker dead, of those that fought: Ang 32% Beh 80% Cen 27% Cyc 26% Gar 64% Gor 32% Gri 25% Lio 21% Min 46% Ogr 44% Ran 20% Tit 2% Tro 28% Uni 45% Wbr 24% Wlk 6%
    outmatched g2: defender dead, of those that fought: Cen 100% Cyc 100% Gar 100% Lio 100% Min 99% Ogr 100% Tro 100% Wbr 100%
    sampled-titan g0: attacker dead, of those that fought: Ang 66% Cen 83% Cyc 66% Gar 86% Gor 62% Gua 70% Lio 79% Min 68% Ogr 71% Ran 65% Tit 42% Tro 61% Wbr 57% Wlk 51% Wyv 81%
    sampled-titan g0: defender dead, of those that fought: Ang 79% Beh 37% Cen 80% Cyc 59% Gar 82% Gor 70% Gua 52% Lio 78% Min 34% Ogr 72% Ran 82% Tit 48% Tro 67% Uni 34% Wbr 61% Wlk 61% Wyv 75%
    sampled-titan g1: attacker dead, of those that fought: Ang 67% Cen 84% Cyc 65% Gar 86% Gor 63% Gua 70% Lio 77% Min 65% Ogr 70% Ran 66% Tit 41% Tro 61% Wbr 51% Wlk 50% Wyv 89%
    sampled-titan g1: defender dead, of those that fought: Ang 78% Beh 32% Cen 82% Cyc 60% Gar 78% Gor 69% Gua 55% Lio 79% Min 28% Ogr 74% Ran 79% Tit 48% Tro 67% Uni 39% Wbr 60% Wlk 64% Wyv 72%
    sampled-titan g2: attacker dead, of those that fought: Ang 66% Cen 83% Cyc 64% Gar 87% Gor 60% Gua 72% Lio 77% Min 71% Ogr 69% Ran 65% Tit 42% Tro 60% Wbr 54% Wlk 52% Wyv 89%
    sampled-titan g2: defender dead, of those that fought: Ang 77% Beh 36% Cen 82% Cyc 58% Gar 80% Gor 69% Gua 57% Lio 81% Min 37% Ogr 74% Ran 75% Tit 47% Tro 62% Uni 38% Wbr 59% Wlk 64% Wyv 80%
    sampled g0: attacker dead, of those that fought: Ang 54% Beh 39% Cen 81% Cyc 64% Gar 82% Gor 61% Gua 70% Lio 74% Min 73% Ogr 74% Ran 69% Tit 41% Tro 69% Wbr 74% Wlk 52% Wyv 91%
    sampled g0: defender dead, of those that fought: Ang 74% Beh 24% Cen 82% Cyc 63% Gar 84% Gor 75% Gri 93% Gua 71% Lio 76% Min 42% Ogr 78% Ran 81% Tit 47% Tro 69% Uni 24% Wbr 66% Wlk 57% Wyv 61%
    sampled g1: attacker dead, of those that fought: Ang 53% Beh 41% Cen 78% Cyc 64% Gar 81% Gor 61% Gua 68% Lio 74% Min 75% Ogr 74% Ran 70% Tit 41% Tro 69% Wbr 77% Wlk 51% Wyv 88%
    sampled g1: defender dead, of those that fought: Ang 73% Beh 22% Cen 80% Cyc 63% Gar 82% Gor 73% Gri 91% Gua 70% Lio 76% Min 42% Ogr 79% Ran 79% Tit 46% Tro 73% Uni 19% Wbr 65% Wlk 62% Wyv 61%
    sampled g2: attacker dead, of those that fought: Ang 53% Beh 51% Cen 78% Cyc 63% Gar 80% Gor 60% Gua 72% Lio 74% Min 74% Ogr 73% Ran 70% Tit 42% Tro 70% Wbr 75% Wlk 50% Wyv 90%
    sampled g2: defender dead, of those that fought: Ang 74% Beh 28% Cen 80% Cyc 64% Gar 82% Gor 71% Gri 89% Gua 68% Lio 74% Min 40% Ogr 79% Ran 78% Tit 46% Tro 69% Uni 38% Wbr 66% Wlk 61% Wyv 54%

## Verdict

**Level, deleted** (1 January). By the rule above: over 12,000 sampled battles the attacker's wins are 46.9, 47.6, 47.1
at `--growth` 0, 1, 2 and the share of each kind of creature dead is within a point or two in every suite; the small
suites move both ways. Pricing a creature by its line did not make the battle player guard it.
