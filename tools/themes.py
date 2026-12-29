#!/usr/bin/env python3
"""E182: what legions of each theme do, the person's seats against the AI's, from saved games.

    python3 tools/themes.py tests/games/*.behemoth

A theme is read from what a legion holds (the user's list, 29 December), first match wins:
  centre  a Warbear, Minotaur, Giant, Dragon or Colossus: headed for the centre
  stomp   3+ Rangers, 3+ Gorgons or 2+ Unicorns: musters more of itself, then attacks
  hydra   a Griffon or Wyvern, or 3 Lions or 3 Trolls: circles the Desert / Swamp
  jungle  a Behemoth or Serpent: circles the outside
  pair    two Trolls or two Lions (a centre creature next)
  cyclops two or more Cyclops (Gorgon or a third Cyclops next)
  early   nothing above
One row per legion per movement phase of its owner (tools/routes.py's replay). Prints markdown.
"""
import collections
import sys
import os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import routes as R
import routes_tables as T

THEMES = ('centre', 'stomp', 'hydra', 'jungle', 'pair', 'cyclops', 'early')
HOME = {'centre': ('Tundra', 'Mountains'), 'hydra': ('Desert', 'Swamp'), 'jungle': ('Jungle',), 'cyclops': ('Brush', 'Jungle'),
        'pair': ('Tundra', 'Mountains'), 'stomp': (), 'early': ()}


def theme(c):
    if any(c[x] for x in ('Warbear', 'Minotaur', 'Giant', 'Dragon', 'Colossus')): return 'centre'
    if c['Ranger'] >= 3 or c['Gorgon'] >= 3 or c['Unicorn'] >= 2: return 'stomp'
    if c['Griffon'] or c['Wyvern'] or c['Lion'] >= 3 or c['Troll'] >= 3: return 'hydra'
    if c['Behemoth'] or c['Serpent']: return 'jungle'
    if c['Troll'] >= 2 or c['Lion'] >= 2: return 'pair'
    if c['Cyclops'] >= 2: return 'cyclops'
    return 'early'


def top(counter, n, k=3):
    return ', '.join('%s %s' % (x, T.pct(v, n)) for x, v in counter.most_common(k)) or '-'


def main():
    games = R.distinct_games(sys.argv[1:])
    rows = T.records([R.Replay(g).run() for g in games])
    for r in rows: r['theme'] = theme(r['c'])
    print('%d games, %d legion-phases.\n' % (len(games), len(rows)))

    head = ['Theme', 'Side', 'Legion-phases', 'Titan in it', 'Stayed', 'Attacked', 'Mustered', 'Mustered what', 'Ended on', 'Ring it ended on']
    body = []
    for th in THEMES:
        for side in T.SIDES:
            rs = [r for r in rows if r['theme'] == th and r['side'] == side]
            n = len(rs)
            if not n: continue
            mu = collections.Counter(r['mustered'] for r in rs if r['mustered'])
            body.append([th, side, str(n), T.pct(sum(r['titan'] for r in rs), n), T.pct(sum(not r['moved'] for r in rs), n),
                         T.pct(sum(r['kind'] == 'attack' for r in rs), n), T.pct(sum(mu.values()), n), top(mu, sum(mu.values())),
                         top(collections.Counter(R.TERRAIN[r['to']] for r in rs if r['moved']), sum(r['moved'] for r in rs)),
                         top(collections.Counter(R.ring(r['to']) for r in rs), n, 4)])
    print('### 1. By theme\n')
    print(T.table(head, body))

    # 2. When the roll offers the theme's own land (free of enemies), is it taken? And a like-for-like muster for stomp.
    print('\n### 2. The theme\'s own land, when the roll offers it free of enemies\n')
    body = []
    for th in ('centre', 'pair', 'hydra', 'jungle', 'cyclops'):
        for side in T.SIDES:
            rs = [r for r in rows if r['theme'] == th and r['side'] == side and r['height'] < 7 and R.TERRAIN[r['land']] not in HOME[th]
                  and any(k != 'attack' and R.TERRAIN[l] in HOME[th] for l, k in r['opts'].items())]
            took = sum(R.TERRAIN[r['to']] in HOME[th] for r in rs)
            body.append([th, '/'.join(HOME[th]), side, T.cell(took, len(rs))])
    print(T.table(['Theme', 'Land', 'Side', 'Went there'], body))

    print('\n### 3. Stomp legions: what they muster, and whom they attack\n')
    body = []
    for side in T.SIDES:
        rs = [r for r in rows if r['theme'] == 'stomp' and r['side'] == side]
        mu = [r for r in rs if r['mustered']]
        like = sum(r['c'][r['mustered']] >= 2 for r in mu)
        att = [r for r in rs if r['kind'] == 'attack']
        body.append([side, str(len(rs)), T.cell(len(mu), len(rs)), T.cell(like, len(mu)), T.cell(len(att), len(rs)),
                     T.pct(sum(r['height'] >= 6 for r in att), len(att))])
    print(T.table(['Side', 'Legion-phases', 'Mustered', 'Of those, a creature it held two or more of', 'Attacked', 'Of the attacks, six or seven high'], body))

    print('\n### 4. Hydra legions on a Desert or Swamp: by roll\n')
    body = []
    for side in T.SIDES:
        rs = [r for r in rows if r['theme'] == 'hydra' and r['side'] == side and R.TERRAIN[r['land']] in HOME['hydra']]
        cells = []
        for roll in range(1, 7):
            rr = [r for r in rs if r['roll'] == roll]
            cells.append(T.cell(sum(not r['moved'] or R.TERRAIN[r['to']] in HOME['hydra'] for r in rr), len(rr)))
        body.append([side, str(len(rs))] + cells)
    print(T.table(['Side', 'Legion-phases', 'Stayed or ended on one again: roll 1', '2', '3', '4', '5', '6'], body))

    print('\n### 5. Attacks by theme: how tall the attacker\n')
    body = []
    for th in THEMES:
        for side in T.SIDES:
            rs = [r for r in rows if r['theme'] == th and r['side'] == side and r['kind'] == 'attack']
            if not rs: continue
            h = collections.Counter(T.hbucket(r['height']) for r in rs)
            body.append([th, side, str(len(rs))] + [T.pct(h[b], len(rs)) for b in ('1-3', '4-5', '6', '7')])
    print(T.table(['Theme', 'Side', 'Attacks', 'Height 1-3', '4-5', '6', '7'], body))


if __name__ == '__main__':
    main()
