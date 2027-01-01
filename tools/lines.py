#!/usr/bin/env python3
"""The line yardstick from saved games, in the units of game_sim's "lines:" summary: moves into the inner ring per 100
movement phases and movement-phase musters a seat a game, the person's seats against the AI's.

    python3 tools/lines.py tests/games/*.behemoth
"""
import collections
import sys

import routes as R
import routes_tables as T

INNER = ('Tundra', 'Mountains')
rows = T.records([R.Replay(g).run() for g in R.distinct_games(sys.argv[1:])])
for side in T.SIDES:
    rs = [r for r in rows if r['side'] == side]
    seats = len({r['player_key'] for r in rs})
    phases = len({(r['player_key'], r['turn']) for r in rs})
    entries = sum(r['moved'] and R.TERRAIN[r['to']] in INNER and R.TERRAIN[r['land']] not in INNER for r in rs)
    mu = collections.Counter(r['mustered'] for r in rs if r['mustered'])
    print('%-6s %d seats, %d phases: %.1f moves into the inner ring per 100 phases; musters a seat:' % (side, seats, phases, 100.0 * entries / max(1, phases)),
          ' '.join('%s %.2f' % (c, n / seats) for c, n in sorted(mu.items())))
