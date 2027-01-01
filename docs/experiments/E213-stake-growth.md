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

(the big machine's numbers)

## Verdict

(open)
