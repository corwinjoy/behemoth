"""E174's tables from tools/routes.py's replays: how legions are routed, the person's seats against the AI's.

Used by `python3 tools/routes.py tests/games/*.behemoth`; prints markdown.
"""
import collections
import math
import os
import statistics

import routes as R

LINE_PAIRS = [('Troll', 'Warbear'), ('Lion', 'Minotaur'), ('Warbear', 'Giant'), ('Minotaur', 'Dragon')]  # two of the first muster the second in the centre
HIGHER = ('Warbear', 'Minotaur', 'Giant', 'Dragon', 'Colossus')
SIDES = ('person', 'AI')


def pair_class(c):
    """What a legion holds toward the centre creatures: 'higher' (one of a centre creature: it musters the like or
    lesser there), 'TT' / 'LL' (two Trolls / Lions: a Warbear / Minotaur next), 'one' (one Troll or Lion), 'none'."""
    if any(c[x] for x in HIGHER): return 'higher'
    if c['Troll'] >= 2 and c['Lion'] >= 2: return 'TT+LL'
    if c['Troll'] >= 2: return 'TT'
    if c['Lion'] >= 2: return 'LL'
    if c['Troll'] or c['Lion']: return 'one'
    return 'none'


QUALIFIES = ('higher', 'TT+LL', 'TT', 'LL')


def jungle(c): return c['Cyclops'] >= 2 or c['Behemoth'] >= 1


def hbucket(h): return '1-3' if h <= 3 else '4-5' if h <= 5 else '6' if h == 6 else '7'


def records(replays):
    """One row per legion of the mover per movement phase."""
    rows = []
    for rp in replays:
        game = os.path.basename(rp.g['path'])
        for ph in rp.phases:
            for uid, land, c, ht in ph['legions']:
                to, kind = ph['went'].get(uid, (land, 'stay'))
                opts = ph['options'].get(uid, {})
                rows.append(dict(game=game, side='person' if ph['human'] else 'AI', player=ph['player'], uid=(game, uid), turn=ph['turn'],
                                 roll=ph['roll'], land=land, to=to, kind=kind, moved=kind != 'stay', c=c, height=ht, titan=c['Titan'] > 0,
                                 pc=pair_class(c), opts=opts, mustered=ph['mustered'].get(uid), stock=ph['stock'], occupied=ph['occupied'],
                                 score=ph['score'], player_key=(game, ph['player'])))
    return rows


def offer(c, terrain, stock, height):
    """The best creature (power x skill) a legion of these contents could muster on this terrain, or None."""
    if height >= 7: return None
    return R.best_of(R.muster_options(c, terrain, stock))


def pct(a, b): return '%.0f%%' % (100.0 * a / b) if b else '-'


def cell(a, b): return '%d / %d (%s)' % (a, b, pct(a, b)) if b else '0 / 0'


def table(head, rows):
    out = ['| ' + ' | '.join(head) + ' |', '|' + '---|' * len(head)]
    out += ['| ' + ' | '.join(str(x) for x in r) + ' |' for r in rows]
    return '\n'.join(out)


DIFFS = []  # (description, person a, person b, AI a, AI b) for table 6


def note_diff(what, pa, pb, aa, ab):
    DIFFS.append((what, pa, pb, aa, ab))


# --- table 1: routes ------------------------------------------------------------------------------------------------


def by_legion(rows):
    out = collections.defaultdict(list)
    for r in rows: out[r['uid']].append(r)
    for v in out.values(): v.sort(key=lambda r: r['turn'])
    return out


def window_route(ws):
    ends = [w['to'] for w in ws]
    stays = sum(1 for w in ws if not w['moved'])
    if any(R.ring(e) == 'centre' for e in ends) or any(R.ring(w['land']) == 'centre' for w in ws):
        return 'centre'
    if stays >= 2: return 'stayed'
    rings = {R.ring(e) for e in ends}
    if rings == {'outer'}: return 'outer'
    if rings <= {'inner', 'tower'}: return 'inner'
    return 'both rings'


ROUTES = ('centre', 'outer', 'inner', 'both rings', 'stayed')


def table1(rows, legions):
    out = ['## 1. Which legions take which route', '']
    out.append('Each legion\'s life is cut into stretches of three of its owner\'s turns in a row (a last, shorter stretch is '
               'dropped). A stretch is **centre** if the legion stands in or ends a move in the centre in it, **stayed** if it '
               'did not move on two or more of the three, **outer** if every end land is on the outer ring (1-42), **inner** if '
               'every one is on the inner ring or a Tower, **both rings** otherwise. Rows by what the legion held when the '
               'stretch began. Counts of stretches.')
    out.append('')
    tally = {s: collections.defaultdict(collections.Counter) for s in SIDES}
    for uid, rs in legions.items():
        # consecutive turns only: a stretch is three phases with turn numbers t, t+1, t+2
        k = 0
        while k + 3 <= len(rs):
            ws = rs[k:k + 3]
            if ws[2]['turn'] - ws[0]['turn'] != 2:
                k += 1
                continue
            first = ws[0]
            route = window_route(ws)
            side = first['side']
            for key in ('pair: ' + first['pc'], 'height ' + hbucket(first['height']), 'Titan' if first['titan'] else 'no Titan', 'all'):
                tally[side][key][route] += 1
            k += 3
    keys = ['pair: ' + p for p in ('higher', 'TT+LL', 'TT', 'LL', 'one', 'none')] + ['height ' + h for h in ('1-3', '4-5', '6', '7')] + ['Titan', 'no Titan', 'all']
    for side in SIDES:
        out.append('**%s**' % ('The person' if side == 'person' else 'The AI'))
        out.append('')
        body = []
        for key in keys:
            t = tally[side][key]
            n = sum(t.values())
            if not n: continue
            body.append([key, n] + ['%d (%s)' % (t[r], pct(t[r], n)) for r in ROUTES])
        out.append(table(['At the start', 'Stretches'] + list(ROUTES), body))
        out.append('')
    for key in ('pair: higher', 'pair: TT', 'pair: LL', 'pair: none', 'height 7', 'all'):
        for r in ('centre', 'stayed', 'outer'):
            note_diff('Table 1: stretches starting with %s that are "%s"' % (key, r), tally['person'][key][r], sum(tally['person'][key].values()),
                      tally['AI'][key][r], sum(tally['AI'][key].values()))

    # legions that come to hold a qualifying pair outside the centre: do they ever enter, and when
    out.append('**Legions with the pair (two Trolls, two Lions, or a centre creature already).** From the first of its '
               'turns on which a legion holds one, outside the centre: whether it later enters the centre, how many of its '
               'turns that took, and on how many of those turns the roll offered a way in (a free centre land among its '
               'moves) that it did not take. "Never" counts legions that had not entered when they died, merged or the '
               'game ended.')
    out.append('')
    body = []
    for side in SIDES:
        n = entered = 0
        waits, declined_before = [], []
        never_chances = []
        for uid, rs in legions.items():
            if rs[0]['side'] != side: continue
            start = next((k for k, r in enumerate(rs) if r['pc'] in QUALIFIES and R.ring(r['land']) != 'centre'), None)
            if start is None: continue
            n += 1
            chances = 0
            hit = None
            for r in rs[start:]:
                if R.ring(r['to']) == 'centre' and r['moved']:
                    hit = r
                    break
                if any(R.ring(l) == 'centre' and k != 'attack' for l, k in r['opts'].items()): chances += 1
            if hit:
                entered += 1
                waits.append(hit['turn'] - rs[start]['turn'])
                declined_before.append(chances)
            else:
                never_chances.append(chances)
        body.append([side, n, cell(entered, n), '%s' % (statistics.median(waits) if waits else '-'),
                     sum(declined_before), n - entered, sum(never_chances)])
        if side == 'person': p1 = (entered, n)
        else: note_diff('Table 1: legions with the pair that ever enter the centre', p1[0], p1[1], entered, n)
    out.append(table(['Side', 'Legions with the pair', 'Ever entered', 'Median turns to enter',
                      'Ways in not taken before entering', 'Never entered', 'Ways in not taken by those'], body))
    out.append('')
    return out


# --- table 2: rolls taken and declined ------------------------------------------------------------------------------


def table2(rows):
    out = ['## 2. Rolls taken and declined', '']
    out.append('**Could enter the centre on this roll** (a free centre land among the legion\'s moves; a centre land held by '
               'an enemy counts only as an attack, shown apart). Did it enter? By what it held.')
    out.append('')
    body = []
    for side in SIDES:
        for pc in ('higher', 'TT+LL', 'TT', 'LL', 'one', 'none', 'all'):
            n = took = att_n = att_took = 0
            for r in rows:
                if r['side'] != side or R.ring(r['land']) == 'centre': continue
                if pc != 'all' and r['pc'] != pc: continue
                free = any(R.ring(l) == 'centre' and k != 'attack' for l, k in r['opts'].items())
                attack = any(R.ring(l) == 'centre' and k == 'attack' for l, k in r['opts'].items())
                if free:
                    n += 1
                    took += R.ring(r['to']) == 'centre' and r['moved']
                elif attack:
                    att_n += 1
                    att_took += R.ring(r['to']) == 'centre' and r['moved']
            body.append([side, pc, cell(took, n), cell(att_took, att_n)])
    out.append(table(['Side', 'Held', 'Entered, when it could freely', 'Attacked into it, when only an attack led in'], body))
    out.append('')
    q = {s: [0, 0] for s in SIDES}
    for r in rows:
        if R.ring(r['land']) == 'centre' or r['pc'] not in QUALIFIES: continue
        if any(R.ring(l) == 'centre' and k != 'attack' for l, k in r['opts'].items()):
            q[r['side']][1] += 1
            q[r['side']][0] += R.ring(r['to']) == 'centre' and r['moved']
    note_diff('Table 2: with the pair, entered the centre when the roll let it', q['person'][0], q['person'][1], q['AI'][0], q['AI'][1])
    q = {s: [0, 0] for s in SIDES}
    for r in rows:
        if R.ring(r['land']) == 'centre' or r['pc'] != 'none': continue
        if any(R.ring(l) == 'centre' and k != 'attack' for l, k in r['opts'].items()):
            q[r['side']][1] += 1
            q[r['side']][0] += R.ring(r['to']) == 'centre' and r['moved']
    note_diff('Table 2: with no Troll or Lion, entered the centre when the roll let it', q['person'][0], q['person'][1], q['AI'][0], q['AI'][1])

    out.append('**A legion in the centre**, by roll: where it went. "In" is another centre land (or round to its own); '
               '"stayed" is no move. Each cell: count, and in brackets how many of them mustered there.')
    out.append('')
    places = ('stayed', 'in', 'inner', 'outer', 'tower')
    for side in SIDES:
        body = []
        tot = collections.Counter()
        for roll in range(1, 7):
            t, mus = collections.Counter(), collections.Counter()
            for r in rows:
                if r['side'] != side or R.ring(r['land']) != 'centre' or r['roll'] != roll: continue
                p = 'stayed' if not r['moved'] else {'centre': 'in'}.get(R.ring(r['to']), R.ring(r['to']))
                t[p] += 1
                mus[p] += r['mustered'] is not None
            tot += t
            body.append([roll, sum(t.values())] + ['%d (%d)' % (t[p], mus[p]) for p in places])
        body.append(['all', sum(tot.values())] + [str(tot[p]) for p in places])
        out.append('*%s*' % ('The person' if side == 'person' else 'The AI'))
        out.append('')
        out.append(table(['Roll', 'Legion-turns'] + list(places), body))
        out.append('')

    # every normal move out of a centre land ends on the outer ring: a roll of r on the land r-1 past the entry land
    out.append('**The centre rule tested.** On this board every normal move out of a centre land ends on the outer ring: '
               'a roll of r lands r-1 lands past the entry land the centre land opens on (a 1 back on the entry land, a 2 '
               'on a Woods, a 3 a Brush, a 4 a Hills, a 5 a Jungle, a 6 a Plains or Marsh); no move leads from one centre '
               'land to another. So a legion in the centre either stays or goes out. By roll, and by what the land the roll '
               'leads out to would muster for it: a centre creature or a Unicorn (Warbear, Minotaur, Giant, Dragon, '
               'Colossus, Unicorn), something else, or nothing (a 7-high legion is offered nothing). Legion-turns that went out / all; then how many of those '
               'that went out mustered there. Teleports and attacks out are counted as going out.')
    out.append('')
    for side in SIDES:
        body = []
        for roll in list(range(1, 7)) + ['all']:
            cells = []
            for cls in ('centre creature or Unicorn', 'other', 'nothing', 'no free way out'):
                n = went = mus = 0
                for r in rows:
                    if r['side'] != side or R.ring(r['land']) != 'centre' or (roll != 'all' and r['roll'] != roll): continue
                    exits = [l for l, k in moves_on(r, r['roll']).items() if k == 'move']
                    if not exits: c = 'no free way out'
                    else:
                        o = offer(r['c'], R.TERRAIN[exits[0]], r['stock'], r['height'])
                        c = 'nothing' if o is None else 'centre creature or Unicorn' if o in HIGHER + ('Unicorn',) else 'other'
                    if c != cls: continue
                    n += 1
                    went += r['moved']
                    mus += r['moved'] and r['mustered'] is not None
                cells.append('%d / %d, %d' % (went, n, mus) if n else '-')
            body.append([roll] + cells)
        out.append('*%s*' % ('The person' if side == 'person' else 'The AI'))
        out.append('')
        out.append(table(['Roll', 'Offers a centre creature or Unicorn', 'Offers another', 'Offers nothing', 'No free way out'], body))
        out.append('')
    for roll in (1, 2, 4):
        q = {}
        for side in SIDES:
            rs = [r for r in rows if r['side'] == side and R.ring(r['land']) == 'centre' and r['roll'] == roll]
            q[side] = (sum(r['moved'] for r in rs), len(rs))
        note_diff('Table 2: in the centre, went out on a %d' % roll, q['person'][0], q['person'][1], q['AI'][0], q['AI'][1])
    q = {}
    for side in SIDES:
        rs = [r for r in rows if r['side'] == side and R.ring(r['land']) == 'centre']
        q[side] = (sum(r['moved'] for r in rs), len(rs))
    note_diff('Table 2: in the centre, went out (any roll)', q['person'][0], q['person'][1], q['AI'][0], q['AI'][1])

    out.append('**To the outer ring from the centre:** the terrain landed on and what was mustered there.')
    out.append('')
    body = []
    for side in SIDES:
        t = collections.Counter()
        for r in rows:
            if r['side'] != side or R.ring(r['land']) != 'centre' or not r['moved'] or R.ring(r['to']) != 'outer': continue
            t[(R.TERRAIN[r['to']], r['mustered'] or 'nothing')] += 1
        for (terr, m), n in sorted(t.items(), key=lambda kv: (kv[0][0], -kv[1])):
            body.append([side, terr, m, n])
    out.append(table(['Side', 'Terrain', 'Mustered', 'Count'], body))
    out.append('')
    out.append('**Mustered in the centre** (after a move that ended in the centre), by what it held.')
    out.append('')
    body = []
    for side in SIDES:
        t = collections.Counter()
        for r in rows:
            if r['side'] != side or not r['moved'] or R.ring(r['to']) != 'centre': continue
            t[(r['pc'], r['mustered'] or 'nothing')] += 1
        for (pc, m), n in sorted(t.items(), key=lambda kv: (kv[0][0], -kv[1])):
            body.append([side, pc, m, n])
    out.append(table(['Side', 'Held', 'Mustered', 'Count'], body))
    out.append('')
    return out


# --- table 3: building the pair --------------------------------------------------------------------------------------


def table3(rows, legions):
    out = ['## 3. Building the pair', '']
    out.append('A legion with exactly one of the first creature of a pair (and not 7 high) whose moves on this roll reach a '
               'free land where the second can be mustered: what it mustered. "Other" is any other creature, mustered '
               'anywhere; "nothing" includes not moving. "Other worth more" counts the other musters that score more '
               '(power x skill) than the second of the pair.')
    out.append('')
    body = []
    for first, nxt in LINE_PAIRS:
        for side in SIDES:
            n = same = other = more = nothing = 0
            for r in rows:
                if r['side'] != side or r['c'][first] != 1 or r['height'] >= 7: continue
                can = any(k != 'attack' and first in R.muster_options(r['c'], R.TERRAIN[l], r['stock']) for l, k in r['opts'].items())
                if not can: continue
                n += 1
                m = r['mustered']
                if m == first: same += 1
                elif m is None: nothing += 1
                else:
                    other += 1
                    more += R.points(m) > R.points(first)
            body.append(['second %s (toward a %s)' % (first, nxt), side, n, cell(same, n), cell(other, n), more, cell(nothing, n)])
            if side == 'person': p = (same, n)
            else: note_diff('Table 3: mustered the second %s when on offer' % first, p[0], p[1], same, n)
    out.append(table(['Pair', 'Side', 'Chances', 'Took the second', 'Other', 'Other worth more', 'Nothing'], body))
    out.append('')
    out.append('Turns from a legion\'s first turn holding exactly one to its first holding two (legions that never got the '
               'second before they died, merged or the game ended are counted apart).')
    out.append('')
    body = []
    for first, nxt in LINE_PAIRS:
        for side in SIDES:
            waits, never = [], 0
            for uid, rs in legions.items():
                if rs[0]['side'] != side: continue
                k = next((k for k, r in enumerate(rs) if r['c'][first] == 1), None)
                if k is None: continue
                got = next((r for r in rs[k:] if r['c'][first] >= 2), None)
                if got: waits.append(got['turn'] - rs[k]['turn'])
                else: never += 1
            body.append([first, side, len(waits) + never, len(waits), statistics.median(waits) if waits else '-',
                         '%.1f' % statistics.mean(waits) if waits else '-', never])
    out.append(table(['First of the pair', 'Side', 'Legions with one', 'Got the second', 'Median turns', 'Mean turns', 'Never'], body))
    out.append('')
    return out


# --- table 4: outer circle ------------------------------------------------------------------------------------------


def table4(rows):
    out = ['## 4. Outer circle', '']
    out.append('Legions with two or more Cyclops or a Behemoth. Moves (legion-turns that moved) by the ring they ended on; '
               'the terrain of the lands they stopped on (moves and stays); what they mustered.')
    out.append('')
    body = []
    for side in SIDES:
        rs = [r for r in rows if r['side'] == side and jungle(r['c'])]
        mv = [r for r in rs if r['moved']]
        t = collections.Counter(R.ring(r['to']) for r in mv)
        body.append([side, len(rs), len(mv)] + ['%d (%s)' % (t[x], pct(t[x], len(mv))) for x in ('outer', 'inner', 'tower', 'centre')])
        if side == 'person': p = (t['outer'], len(mv))
        else: note_diff('Table 4: Jungle legions\' moves that end on the outer ring', p[0], p[1], t['outer'], len(mv))
    out.append(table(['Side', 'Legion-turns', 'Moves', 'Outer', 'Inner', 'Tower', 'Centre'], body))
    out.append('')
    body = []
    for side in SIDES:
        rs = [r for r in rows if r['side'] == side and jungle(r['c'])]
        t = collections.Counter(R.TERRAIN[r['to']] for r in rs)
        n = len(rs)
        body.append([side] + ['%d (%s)' % (t[x], pct(t[x], n)) for x in sorted(set(R.TERRAIN.values()))])
    out.append(table(['Side'] + sorted(set(R.TERRAIN.values())), body))
    out.append('')
    body = []
    for side in SIDES:
        rs = [r for r in rows if r['side'] == side and jungle(r['c']) and r['moved']]
        t = collections.Counter(r['mustered'] or 'nothing' for r in rs)
        body.append([side, ', '.join('%s %d' % kv for kv in t.most_common())])
    out.append(table(['Side', 'Mustered (over their moves)'], body))
    out.append('')
    return out


# --- table 5: staying -----------------------------------------------------------------------------------------------


def rolls_better(r, game_rows_occ):
    """On how many of the six rolls a move of this legion would reach a free land offering a better creature (power x
    skill) than its own land offers. The other legions as they stood at the start of the phase."""
    here = offer(r['c'], R.TERRAIN[r['land']], r['stock'], r['height'])
    here_pts = R.points(here) if here else 0
    n = 0
    for roll in range(1, 7):
        opts = moves_on(r, roll)
        best = 0
        for l, k in opts.items():
            if k == 'attack': continue
            o = offer(r['c'], R.TERRAIN[l], r['stock'], r['height'])
            if o: best = max(best, R.points(o))
        n += best > here_pts
    return here, n


def moves_on(r, roll):
    occ = r['occupied']
    enemy = {R.INDEX[l] for l, p in occ.items() if p != r['player']}
    own_lands = collections.Counter()
    for l, p in occ.items():
        if p == r['player']: own_lands[R.INDEX[l]] += 1
    own = set(own_lands)
    own.discard(R.INDEX[r['land']])  # (occupied keeps one owner per land: a split pair counts as one)
    ends, eng = R.legion_moves(R.INDEX[r['land']], roll, enemy - own, enemy & own)
    ends -= own
    out = {R.LANDS[d]['label']: 'move' for d in ends}
    out.update({R.LANDS[d]['label']: 'attack' for d in eng})
    return out


def table5(rows):
    out = ['## 5. Staying', '']
    out.append('Legion-turns of legions under 7 high, outside the centre and not in a Tower. "Own land offers" is the best '
               'creature the land it stands on would give it after a move there; "rolls better" is on how many of the six '
               'rolls a move would reach a free land offering a creature worth more (power x skill) than that (teleports '
               'left out; the other legions as they stood when the phase began). Stayed: no move that turn. Legion-turns with no '
               'move at all on the roll are left out.')
    out.append('')
    body = []
    agg = {s: collections.defaultdict(lambda: [0, 0]) for s in SIDES}
    this_roll = {s: collections.defaultdict(lambda: [0, 0]) for s in SIDES}
    forced = collections.Counter()
    for r in rows:
        if r['height'] >= 7 or R.ring(r['land']) in ('centre', 'tower'): continue
        if not r['opts']:
            forced[r['side']] += 1
            continue
        here, k = rolls_better(r, None)
        key = ('offers ' + (here or 'nothing'), k)
        agg[r['side']][key][0] += not r['moved']
        agg[r['side']][key][1] += 1
        # does this very roll offer something better than staying put would (the "hold" rule's test)?
        best_now = 0
        for l, kd in r['opts'].items():
            if kd == 'attack': continue
            o = offer(r['c'], R.TERRAIN[l], r['stock'], r['height'])
            if o: best_now = max(best_now, R.points(o))
        here_pts = R.points(here) if here else 0
        this_roll[r['side']][best_now > here_pts][0] += not r['moved']
        this_roll[r['side']][best_now > here_pts][1] += 1
    out.append('(Left out for having no move: %d of the person\'s, %d of the AI\'s.)' % (forced['person'], forced['AI']))
    out.append('')
    out.append('**Stayed, by how many of the six rolls would have mustered better** (all own-land offers together):')
    out.append('')
    body = []
    for k in range(7):
        row = [k]
        for side in SIDES:
            a = sum(v[0] for (o, kk), v in agg[side].items() if kk == k)
            b = sum(v[1] for (o, kk), v in agg[side].items() if kk == k)
            row.append(cell(a, b))
        body.append(row)
    out.append(table(['Rolls better', 'Person: stayed / legion-turns', 'AI: stayed / legion-turns'], body))
    out.append('')
    for k in (0, 1, 2, 3):
        pa = sum(v[0] for (o, kk), v in agg['person'].items() if kk == k)
        pb = sum(v[1] for (o, kk), v in agg['person'].items() if kk == k)
        aa = sum(v[0] for (o, kk), v in agg['AI'].items() if kk == k)
        ab = sum(v[1] for (o, kk), v in agg['AI'].items() if kk == k)
        note_diff('Table 5: stayed when %d of six rolls would muster better' % k, pa, pb, aa, ab)
    out.append('**The hold rule\'s test:** stayed, by whether this turn\'s roll reached a free land offering better than '
               'the own land.')
    out.append('')
    body = []
    for flag, name in ((True, 'this roll offers better'), (False, 'this roll does not')):
        body.append([name] + [cell(*this_roll[s][flag]) for s in SIDES])
        note_diff('Table 5: stayed when ' + name, this_roll['person'][flag][0], this_roll['person'][flag][1], this_roll['AI'][flag][0], this_roll['AI'][flag][1])
    out.append(table(['', 'Person: stayed', 'AI: stayed'], body))
    out.append('')
    out.append('**Stayed, by what the own land offers** (the most common offers; counts over every number of rolls better):')
    out.append('')
    offers = collections.Counter()
    for side in SIDES:
        for (o, k), v in agg[side].items(): offers[o] += v[1]
    body = []
    for o, _ in offers.most_common(12):
        row = [o]
        for side in SIDES:
            a = sum(v[0] for (oo, k), v in agg[side].items() if oo == o)
            b = sum(v[1] for (oo, k), v in agg[side].items() if oo == o)
            row.append(cell(a, b))
        body.append(row)
    out.append(table(['Own land', 'Person: stayed', 'AI: stayed'], body))
    out.append('')
    return out


# --- table 6 --------------------------------------------------------------------------------------------------------


def table6():
    out = ['## 6. Where the AI differs most', '']
    out.append('Every share in tables 1 to 5 and 7 that was set beside the other side\'s, ranked by the difference over its '
               'standard error (both sides at least 20 cases); the five largest. The error treats each legion-turn as '
               'independent, which it is not (the same legion and the same game recur): read it as a ranking, not a test.')
    out.append('')
    ranked = []
    for what, pa, pb, aa, ab in DIFFS:
        if pb < 20 or ab < 20: continue
        p, a = pa / pb, aa / ab
        se = math.sqrt(p * (1 - p) / pb + a * (1 - a) / ab) or 1e-9
        ranked.append((abs(p - a) / se, what, pa, pb, aa, ab, 100 * (p - a), 100 * se))
    ranked.sort(reverse=True)
    body = [[k + 1, w, cell(pa, pb), cell(aa, ab), '%+.0f +- %.0f' % (d, s)] for k, (_, w, pa, pb, aa, ab, d, s) in enumerate(ranked[:5])]
    out.append(table(['', 'Share', 'Person', 'AI', 'Person less AI, points'], body))
    out.append('')
    out.append('All the compared shares, by the same ranking:')
    out.append('')
    body = [[w, cell(pa, pb), cell(aa, ab), '%+.0f +- %.0f' % (d, s)] for _, w, pa, pb, aa, ab, d, s in ranked]
    out.append(table(['Share', 'Person', 'AI', 'Person less AI, points'], body))
    out.append('')
    return out


def report(replays, games):
    rows = records(replays)
    legions = by_legion(rows)
    seats = collections.Counter('person' if p in g['humans'] else 'AI' for g in games for p, _ in g['players'])
    out = ['<!-- generated by: python3 tools/routes.py tests/games/*.behemoth -->', '']
    out.append('Games: %d (one file a game, the longest); seats: %d the person\'s, %d the AI\'s. Legion-turns (a legion of '
               'the mover in a movement phase): %d the person\'s, %d the AI\'s.' % (
                   len(games), seats['person'], seats['AI'], sum(r['side'] == 'person' for r in rows), sum(r['side'] == 'AI' for r in rows)))
    out.append('')
    for part in (table1(rows, legions), table2(rows), table3(rows, legions), table4(rows), table5(rows), table7(replays), table6()):
        out += part
    print('\n'.join(out))


# --- table 7: blocks and gifts in the centre ------------------------------------------------------------------------

ENTRY = {}  # entry land label -> the centre land directly ahead of it
for _l in R.TERRAIN:
    if R.ring(_l) == 'outer':
        _p = [p for p in R.paths(R.INDEX[_l], 1) if R.ring(R.LANDS[p[0]]['label']) == 'centre']
        if _p: ENTRY[_l] = R.LANDS[_p[0][0]]['label']


def value(c): return sum(n * R.points(x) for x, n in c.items())  # a Titan counted at power 6


def strength(enemy_c, own_c):
    e, o = value(enemy_c), value(own_c)
    if e > 1.5 * o: return 'enemy stronger (over 1.5x)'
    if e * 1.5 < o: return 'enemy weaker (under 2/3)'
    return 'about even'


def reaches(frm, to, blockers):
    """Whether a normal move from land `frm` on some roll passes through or stops on land `to` (lands in
    `blockers`, labels, stop a path)."""
    enemy = {R.INDEX[b] for b in blockers}
    return any(R.INDEX[to] in R.lands_entered(R.INDEX[frm], roll, enemy) for roll in range(1, 7))


def table7(replays):
    out = ['## 7. Blocks and gifts in the centre', '']
    out.append('The centre is a ring of six lands. A legion enters it only from the outer lands %s, and its first step is '
               'always onto the centre land directly ahead (%s); a longer roll carries it on round the ring one way or the '
               'other. So for a legion on an entry land "the land ahead" is that one centre land, and "further on" is '
               'a centre land on the path of this roll beyond it. A legion leaves the centre in one step, to the outer '
               'land r-1 past the entry land. Legion strength is power x skill summed (a Titan at power 6).' % (
                   ', '.join(str(l) for l in sorted(ENTRY)), ', '.join('%d: %d' % kv for kv in sorted(ENTRY.items()))))
    out.append('')

    # (a)
    did_names = ('entered', 'attacked in the centre', 'went another way', 'attacked elsewhere', 'stayed')
    tab = {s: collections.defaultdict(collections.Counter) for s in SIDES}
    strong = {s: collections.defaultdict(collections.Counter) for s in SIDES}
    exits = {s: collections.Counter() for s in SIDES}
    for rp in replays:
        for ph in rp.phases:
            side = 'person' if ph['human'] else 'AI'
            enemies = {land: c for uid, owner, land, c in ph['all'] if owner != ph['player']}
            for uid, land, c, ht in ph['legions']:
                to, kind = ph['went'].get(uid, (land, 'stay'))
                if R.ring(land) == 'centre':
                    ex = [l for l in moves_on_all(ph, land, ph['roll'], uid)]
                    held = [l for l in ex if l in enemies]
                    exits[side][('exit held' if held else 'exit free', 'went out' if kind != 'stay' else 'stayed')] += 1
                    continue
                if land not in ENTRY: continue
                cps = [[R.LANDS[d]['label'] for d in p] for p in R.paths(R.INDEX[land], ph['roll'])]
                cps = [p for p in cps if R.ring(p[0]) == 'centre']
                ahead = ENTRY[land]
                blocked = [any(l in enemies for l in p) for p in cps]
                if ahead in enemies: status = 'directly ahead held'
                elif cps and all(blocked): status = 'held further on, both ways'
                elif any(blocked): status = 'held further on, one way'
                else: status = 'free'
                if kind == 'stay': did = 'stayed'
                elif R.ring(to) == 'centre': did = 'attacked in the centre' if kind == 'attack' else 'entered'
                else: did = 'attacked elsewhere' if kind == 'attack' else 'went another way'
                groups = ['all', 'with the pair' if pair_class(c) in QUALIFIES else 'without', 'Titan' if c['Titan'] else 'no Titan']
                for gname in groups: tab[side][(gname, status)][did] += 1
                if status == 'directly ahead held':
                    e = enemies[ahead]
                    strong[side][strength(e, c)][did] += 1
                    strong[side]['enemy holds a Titan' if e['Titan'] else 'enemy without a Titan'][did] += 1
    out.append('**(a) The way in held.** Legions of the mover standing on an entry land, by what this turn\'s roll found '
               'on its paths into the centre, and what the legion did. Counts of legion-turns.')
    out.append('')
    statuses = ('free', 'held further on, one way', 'held further on, both ways', 'directly ahead held')
    for side in SIDES:
        body = []
        for gname in ('all', 'with the pair', 'without', 'Titan', 'no Titan'):
            for st in statuses:
                t = tab[side][(gname, st)]
                n = sum(t.values())
                if n: body.append([gname, st, n] + ['%d (%s)' % (t[d], pct(t[d], n)) for d in did_names])
        out.append('*%s*' % ('The person' if side == 'person' else 'The AI'))
        out.append('')
        out.append(table(['Legion', 'Paths in', 'Legion-turns'] + list(did_names), body))
        out.append('')
    for gname in ('with the pair', 'Titan'):
        for st in ('free', 'directly ahead held'):
            pa, pb = tab['person'][(gname, st)]['entered'], sum(tab['person'][(gname, st)].values())
            aa, ab = tab['AI'][(gname, st)]['entered'], sum(tab['AI'][(gname, st)].values())
            note_diff('Table 7a: on an entry land, %s, way in %s: entered' % (gname, st), pa, pb, aa, ab)
    out.append('When the land directly ahead was held: by the blocker\'s strength against the legion, and whether the '
               'blocker held a Titan.')
    out.append('')
    body = []
    for side in SIDES:
        for k in ('enemy stronger (over 1.5x)', 'about even', 'enemy weaker (under 2/3)', 'enemy holds a Titan', 'enemy without a Titan'):
            t = strong[side][k]
            n = sum(t.values())
            if n: body.append([side, k, n] + ['%d' % t[d] for d in did_names])
    out.append(table(['Side', 'Blocker', 'Legion-turns'] + list(did_names), body))
    out.append('')
    out.append('Legions in the centre: whether the land the roll led out to was held by an enemy, and whether the legion '
               'went out (attacking it, if held) or stayed.')
    out.append('')
    body = []
    for side in SIDES:
        for k in (('exit free', 'went out'), ('exit free', 'stayed'), ('exit held', 'went out'), ('exit held', 'stayed')):
            body.append([side, k[0], k[1], exits[side][k]])
    out.append(table(['Side', 'Land out', 'Did', 'Legion-turns'], body))
    out.append('')

    # (b)
    tb = {s: collections.Counter() for s in SIDES}
    hb = {s: collections.Counter() for s in SIDES}
    for rp in replays:
        for ph in rp.phases:
            side = 'person' if ph['human'] else 'AI'
            after = {}
            for uid, owner, land, c in ph['all']:
                after[uid] = (owner, ph['went'].get(uid, (land, None))[0], c)
            for uid, land, c, ht in ph['legions']:
                if uid not in ph['went']: continue
                to = ph['went'][uid][0]
                where = 'centre land' if R.ring(to) == 'centre' else 'entry land' if to in ENTRY else None
                if where is None: continue
                threat = False
                for euid, (owner, eland, ec) in after.items():
                    if owner == ph['player'] or pair_class(ec) not in QUALIFIES: continue
                    others = {l for u, (o, l, _) in after.items() if u != euid and l != to}
                    if reaches(eland, to, others): threat = True
                    if threat: break
                tb[side][(where, threat)] += 1
                if threat: hb[side][(where, hbucket(ht))] += 1
    out.append('**(b) Stepping into the way of an enemy with the pair.** Moves that end on a centre land or an entry '
               'land; of them, those onto a land that an enemy legion holding the pair (two Trolls, two Lions or a centre '
               'creature) could reach on some roll next turn, with the other legions where they stood after the move; and '
               'the height of the legions that did so.')
    out.append('')
    body = []
    for side in SIDES:
        for where in ('centre land', 'entry land'):
            n = tb[side][(where, True)] + tb[side][(where, False)]
            body.append([side, where, n, cell(tb[side][(where, True)], n)] + [hb[side][(where, h)] for h in ('1-3', '4-5', '6', '7')])
    out.append(table(['Side', 'Onto', 'Moves', 'In reach of an enemy with the pair', 'Height 1-3', '4-5', '6', '7'], body))
    out.append('')
    for where in ('centre land', 'entry land'):
        note_diff('Table 7b: moves onto a %s in reach of an enemy with the pair' % where, tb['person'][(where, True)],
                  tb['person'][(where, True)] + tb['person'][(where, False)], tb['AI'][(where, True)], tb['AI'][(where, True)] + tb['AI'][(where, False)])

    # (c)
    exposed = {s: collections.Counter() for s in SIDES}
    musters = {s: collections.Counter() for s in SIDES}
    leave = {s: collections.Counter() for s in SIDES}
    for rp in replays:
        humans = rp.g['humans']
        for ph in rp.phases:
            # an enemy turn: the mover's legions against small legions of others in the centre
            for uid, owner, land, c in ph['all']:
                if owner == ph['player'] or R.ring(land) != 'centre' or sum(c.values()) > 3: continue
                side = 'person' if owner in humans else 'AI'
                can = [mu for mu, l0, mc, mh in ph['legions'] if ph['options'].get(mu, {}).get(land) == 'attack']
                if not can: continue
                hit = [mu for mu in can if ph['went'].get(mu, (None, None)) == (land, 'attack')]
                exposed[side]['reachable'] += 1
                if hit:
                    exposed[side]['attacked'] += 1
                    musters[side][ph['mustered'].get(hit[0]) or 'nothing'] += 1
            # the owner's own turn: does it move such a legion out first?
            side = 'person' if ph['human'] else 'AI'
            for uid, land, c, ht in ph['legions']:
                if R.ring(land) != 'centre' or ht > 3: continue
                others = {l for u, o, l, _ in ph['all'] if l != land}
                threat = any(reaches(l, land, others - {l}) for u, o, l, ec in ph['all'] if o != ph['player'])
                leave[side][(threat, uid in ph['went'])] += 1
    out.append('**(c) A small legion left in the centre.** Legions of three or fewer standing on a centre land at the start '
               'of an enemy\'s turn in which one of that enemy\'s legions could attack it on the roll it got; how often it '
               'was attacked, and what the attacker mustered after. Sides are the small legion\'s owner.')
    out.append('')
    body = []
    for side in SIDES:
        body.append([side, exposed[side]['reachable'], cell(exposed[side]['attacked'], exposed[side]['reachable']),
                     ', '.join('%s %d' % kv for kv in musters[side].most_common()) or '-'])
    out.append(table(['Small legion\'s side', 'Could be attacked', 'Attacked', 'Attacker mustered'], body))
    out.append('')
    out.append('On the owner\'s own turn: small legions (three or fewer) in the centre, by whether an enemy legion could '
               'reach them on some roll next turn (the other legions as they stood), and whether the owner moved them.')
    out.append('')
    body = []
    for side in SIDES:
        for threat in (True, False):
            n = leave[side][(threat, True)] + leave[side][(threat, False)]
            body.append([side, 'in reach of an enemy' if threat else 'out of reach', n, cell(leave[side][(threat, True)], n)])
    out.append(table(['Side', 'Small legion', 'Legion-turns', 'Moved'], body))
    out.append('')
    note_diff('Table 7c: small legions in the centre in reach of an enemy, moved by the owner', leave['person'][(True, True)],
              leave['person'][(True, True)] + leave['person'][(True, False)], leave['AI'][(True, True)], leave['AI'][(True, True)] + leave['AI'][(True, False)])
    return out


def moves_on_all(ph, land, roll, uid):
    """Lands a normal move from `land` on `roll` ends on or stops at (an enemy), the phase's legions as blockers."""
    occ = {l for u, o, l, c in ph['all'] if o != ph['player']}
    ends, eng = R.legion_moves(R.INDEX[land], roll, {R.INDEX[l] for l in occ}, set())
    return {R.LANDS[d]['label'] for d in ends | eng}
