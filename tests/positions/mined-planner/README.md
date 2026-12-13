Positions from E012 (docs/experiments/E012-mined-positions.md): three-player
midgame positions where the planner alone and the standard lookahead make
different turns. Each was found at 300 games a side and played out again at
3,000 (docs/experiments/results/E012-verify-planner.log).

Labelled (`want:` / `avoid:`, the deciding move isolated at 600 games): g0,
g19, g2, g40 (the two moves that help of the four the lookahead leaves
unmade), g43. Real but not labelled: g5 (+6.8), g36 (+4.5). g1 was chance (+1.0).

    tools/bench.py 16 -- tests/positions/*/*.behemoth
