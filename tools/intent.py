#!/usr/bin/env python3
"""E215: do a person's legions pass up a muster now for a better one soon, and does it pay? From saved games.

    python3 tools/intent.py tests/games/*.behemoth

A legion-phase "passed up" when a land its roll offered (no attack) gave a muster worth more (power x skill) than what
it took. "Paid" when the same legion then mustered something worth more than the best it passed, within 2 or 3 of
its owner's turns. The control is the same question after the best on offer was taken. Prints markdown.
"""
import collections, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import routes as R
import routes_tables as T


def main():
    rows = T.records([R.Replay(g).run() for g in R.distinct_games(sys.argv[1:])])
    legs = T.by_legion(rows)
    stat = collections.defaultdict(collections.Counter)
    what = collections.defaultdict(collections.Counter)
    for rs in legs.values():
        for i, r in enumerate(rs):
            if r['height'] >= 7: continue
            offers = [T.offer(r['c'], R.TERRAIN[l], r['stock'], r['height']) for l, k in r['opts'].items() if k != 'attack']
            best = max((R.points(o) for o in offers if o), default=0)
            if not best: continue
            took = R.points(r['mustered']) if r['mustered'] else 0
            if r['kind'] == 'attack': continue  # an attack instead of a muster is another question
            key = (r['side'], 'took best' if took >= best else 'took less' if took else 'took nothing, moved' if r['moved'] else 'took nothing, stayed')
            s = stat[key]
            s['n'] += 1
            for w in (2, 3):
                later = [x['mustered'] for x in rs[i + 1:i + 1 + w] if x['mustered'] and R.points(x['mustered']) > best]
                s['paid%d' % w] += bool(later)
                if w == 3 and later and took < best:
                    what[r['side']]['%s for %s' % (max((o for o in offers if o), key=R.points), later[0])] += 1
            s['gone'] += len(rs) <= i + 1  # the legion's last phase on record: destroyed, merged or the game's end
    body = [[side, k, str(s['n']), T.pct(s['paid2'], s['n']), T.pct(s['paid3'], s['n']), T.pct(s['gone'], s['n'])]
            for (side, k), s in sorted(stat.items())]
    print(T.table(['Side', 'With a muster on offer', 'Legion-phases', 'Then a better muster within 2 turns', 'within 3', 'Legion\'s last phase'], body))
    for side in T.SIDES:
        n = sum(what[side].values())
        print('\n%s, passed and paid within 3 (%d): ' % (side, n) + ', '.join('%s %d' % kv for kv in what[side].most_common(12)))


if __name__ == '__main__':
    main()
