#!/usr/bin/env python3
"""E174: how legions are routed over several turns, the person's seats against the AI's, from saved games.

    python3 tools/routes.py [--check] [--dump] tests/games/*.behemoth

Replays each saved game's record (the `moves` section) in Python: legion contents, splits, musters, battles (every
strike and hit is in the record), Angels, scores and the caretaker's stock. The masterboard (lands, signs, muster
trees) is read from engine/data_generated.inc and the movement and muster rules are a port of engine/masterboard.cpp
and the move rules of engine/game.cpp. Several files of one game (same first 60 moves) count once: the longest.

--check: replay only, and report every disagreement with the record (a move line's listed contents against the
tracked legion, a move outside the generated moves) and with the file's final snapshot (scores, stock, legions).
--dump: one line per legion per movement phase, for checking by hand.
Without either: the tables of docs/experiments/E174-routes.md, in markdown.
"""
import argparse
import collections
import hashlib
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# --- static data from the engine ---------------------------------------------------------------------------------


def load_data():
    text = open(os.path.join(ROOT, 'engine', 'data_generated.inc')).read()
    names = re.search(r'enum class Creature : std::uint8_t \{([^}]*)\}', text).group(1)
    creatures = [n.strip() for n in names.split(',') if n.strip()]
    info = {}
    for m in re.finditer(r'\{"(\w+)", (\d+), (\d+), (\d+), [^,]+(?:\|[^,]+)*, (\w+), (\w+), (\w+), (\w+), (\w+), (\w+), (\w+)\}', text):
        info[m.group(1)] = dict(power=int(m.group(2)), skill=int(m.group(3)), count=int(m.group(4)),
                                lord=m.group(9) == 'true', demilord=m.group(10) == 'true')
    terrains = ['Brush', 'Desert', 'Hills', 'Jungle', 'Marsh', 'Mountains', 'Plains', 'Swamp', 'Tower', 'Tundra', 'Woods']
    trees = {}
    block = text[text.index('kMusterTrees'):text.index('kLandCount')]
    for m in re.finditer(r'\{(\d+), \{(.*?)\}\},\s*// (\w+)', block):
        steps = re.findall(r'\{Creature::(\w+), (\d+)\}', m.group(2))
        trees[m.group(3)] = [(c, int(n)) for c, n in steps]
    lands = []
    for m in re.finditer(r'\{(\d+), Terrain::(\w+), (\d+), \d+, \d+, \{([-\d, ]+)\}, \{([^}]*)\}\}', text):
        nb = [int(x) for x in m.group(4).split(',')]
        ex = [g.strip().replace('Gate::', '') for g in m.group(5).split(',')]
        lands.append(dict(label=int(m.group(1)), terrain=m.group(2), side=int(m.group(3)), nb=nb, ex=ex))
    assert len(lands) == 96 and len(creatures) == 24 and len(info) == 24, (len(lands), len(creatures), len(info))
    return creatures, info, trees, lands


CREATURES, INFO, TREES, LANDS = load_data()


def load_drift():
    text = open(os.path.join(ROOT, 'engine', 'data_generated.inc')).read()
    labels = re.findall(r'"([A-F]\d)"', text[text.index('kBattleHexLabel'):text.index('kBattleHexXY')])
    tundra = text[text.index('{  // Tundra'):]
    row = re.search(r'\{(HexTerrain::[^}]*)\}', tundra).group(1).split(',')
    drift = {labels[k] for k, t in enumerate(row) if 'Drift' in t}
    natives = {m.group(1) for m in re.finditer(r'\{"(\w+)", \d+, \d+, \d+, ([^,]*Drift[^,]*),', text)}
    return drift, natives


DRIFT, DRIFT_NATIVE = load_drift()
INDEX = {l['label']: i for i, l in enumerate(LANDS)}
TERRAIN = {l['label']: l['terrain'] for l in LANDS}
CENTRE = ('Tundra', 'Mountains')


def ring(label):
    if label >= 1000: return 'centre'
    if label >= 100 and label % 100 == 0: return 'tower'
    if label > 100: return 'inner'
    return 'outer'


def _trace(at, came_from, steps, path, out):
    l = LANDS[at]
    has_block = 'Block' in l['ex']
    led_on = False
    for k in range(6):
        g = l['ex'][k]
        if g == 'None': continue
        if came_from < 0:
            if has_block and g != 'Block': continue
        else:
            if g not in ('Arrow', 'Arrows'): continue
            if l['nb'][k] == came_from: continue
        nxt = l['nb'][k]
        q = path + [nxt]
        led_on = True
        if steps == 1: out.append(q)
        else: _trace(nxt, at, steps - 1, q, out)
    if not led_on and path: out.append(path)


PATHS = {}


def paths(frm, roll):
    key = (frm, roll)
    if key not in PATHS:
        out = []
        _trace(frm, -1, roll, [], out)
        PATHS[key] = out
    return PATHS[key]


def legion_moves(frm, roll, enemy, closed):
    """Port of masterboard.cpp legion_moves: (ends, engagements) as sets of land indices."""
    ends, eng = set(), set()
    for p in paths(frm, roll):
        for i, n in enumerate(p):
            if n in closed: break
            if n in enemy:
                eng.add(n)
                break
            if i + 1 == roll: ends.add(n)
    return ends, eng


def lands_entered(frm, roll, enemy):
    """Port of masterboard.cpp lands_entered: every land a move of exactly `roll` passes through or stops on (a path
    stops at a land in `enemy`)."""
    out = set()
    for p in paths(frm, roll):
        for n in p:
            out.add(n)
            if n in enemy: break
    return out


def tower_reach(tower):
    seen = {tower}
    frontier = {tower}
    for _ in range(6):
        nxt = set()
        for i in frontier:
            for n in LANDS[i]['nb']:
                if n >= 0 and n not in seen: nxt.add(n)
        seen |= nxt
        frontier = nxt
    seen |= {i for i, l in enumerate(LANDS) if l['terrain'] == 'Tower'}
    seen.discard(tower)
    return seen


def muster_options(legion, terrain, stock):
    """Port of masterboard.cpp muster_options: the set of creature names."""
    opts = set()
    if terrain == 'Tower':
        opts = {'Centaur', 'Gargoyle', 'Ogre'}
        if legion['Titan'] or legion['Warlock']: opts.add('Warlock')
        if any(n >= 3 and not INFO[c]['lord'] for c, n in legion.items()) or legion['Guardian']: opts.add('Guardian')
    else:
        tree = TREES[terrain]
        higher = False
        for i in range(len(tree) - 1, -1, -1):
            c = tree[i][0]
            higher = higher or legion[c] > 0
            up = i > 0 and legion[tree[i - 1][0]] >= tree[i][1]
            if higher or up: opts.add(c)
    return {c for c in opts if stock[c] > 0}


def points(c, score=0):
    p = 6 + score // 100 if c == 'Titan' else INFO[c]['power']
    return p * INFO[c]['skill']


def best_of(opts):
    """The muster a legion would most want: the highest power x skill (the Titan's own table has none)."""
    return max(opts, key=lambda c: (points(c), c)) if opts else None


# --- the record ----------------------------------------------------------------------------------------------------

PLAYER = r'(Red|Blue|Green|Black|Brown|Gold)'
CRE = '(' + '|'.join(CREATURES) + ')'
RX = dict(
    legion=re.compile(r'^' + PLAYER + r' (\d+) \(([^)]*)\): (.*)$'),
    move=re.compile(r'^(Move|Teleport) to (\d+)(?:, attacking from (.*))?$'),
    split=re.compile(r'^Split off (.*)$'),
    initial=re.compile(r'^' + PLAYER + r': Titan with (.*)$'),
    roll=re.compile(r'^dice: Roll (\d)$'),
    hits=re.compile(r'^dice: (\d+) hits?$'),
    act=re.compile(r'^' + PLAYER + r': (.*)$'),
    muster=re.compile(r'^Muster an? (\w+) in (\d+)$'),
    resolve=re.compile(r'^Resolve the engagement in (\d+)$'),
    strike=re.compile(r'^(\w+) on ([A-F]\d) strikes (\w+) on ([A-F]\d): \d+ dice, \d\+$'),
    bmove=re.compile(r'^(\w+) on ([A-F]\d) to ([A-F]\d)$'),
    enter=re.compile(r'^(\w+) to ([A-F]\d)(?: #\d+)?$'),
    carry=re.compile(r'^Carry the excess to (\w+) on ([A-F]\d)$'),
    summon=re.compile(r'^Summon the (\w+) from (\d+)$'),
    reinforce=re.compile(r'^Reinforce with an? (\w+)$'),
    take=re.compile(r'^Take an? (\w+)$'),
)
START_LEGION = collections.Counter({'Titan': 1, 'Angel': 1, 'Centaur': 2, 'Gargoyle': 2, 'Ogre': 2})


def read_save(path):
    text = open(path).read()
    humans = re.search(r'^humans (.*)$', text, re.M)
    head, _, rec = text.partition('\nrecord\n')
    start, _, moves = rec.partition('\nmoves\n')
    lines = [re.sub(r'^\d+\. ', '', l) for l in moves.splitlines() if re.match(r'^\d+\. ', l)]
    players = [(m.group(1), int(m.group(2))) for m in re.finditer(r'^player (\w+) tower=(\d+)', start, re.M)]
    final = dict(scores={m.group(1): int(m.group(2)) for m in re.finditer(r'^player (\w+) tower=\d+ score=(\d+)', head, re.M)},
                 stock=dict((k, int(v)) for k, v in re.findall(r'(\w+)=(\d+)', (re.search(r'^stock (.*)$', head, re.M) or [None, ''])[1])),
                 legions=sorted((m.group(1), int(m.group(2)), ' '.join(sorted(w for w in m.group(3).split() if w in INFO))) for m in re.finditer(r'^legion (\w+) (\d+): (.*)$', head, re.M)),
                 stage=re.search(r'^game .*stage=(\w+)', head, re.M).group(1))
    return dict(path=path, humans=set(humans.group(1).split()) if humans else set(), players=players, lines=lines, final=final)


def distinct_games(paths_):
    best = {}
    for p in paths_:
        g = read_save(p)
        key = hashlib.md5('\n'.join(g['lines'][:60]).encode()).hexdigest()
        if key not in best or len(g['lines']) > len(best[key]['lines']): best[key] = g
    return sorted(best.values(), key=lambda g: g['path'])


class Legion:
    _next = 0

    def __init__(self, owner, land, creatures):
        Legion._next += 1
        self.uid = Legion._next
        self.owner, self.land, self.c = owner, land, collections.Counter(creatures)

    def height(self): return sum(self.c.values())

    def key(self): return ' '.join(sorted(self.c.elements()))

    def __repr__(self): return '%s %d (%s)' % (self.owner, self.land, self.key())


class Replay:
    """Walks one game's record. `phases` collects, for every movement phase, the legions before it and what each did."""

    def __init__(self, game, check=False):
        self.g, self.check = game, check
        self.legions = []
        self.score = {p: 0 for p, _ in game['players']}
        self.alive = {p: True for p, _ in game['players']}
        self.turns = {p: 0 for p, _ in game['players']}
        self.tower = dict(game['players'])
        self.stock = collections.Counter({c: INFO[c]['count'] for c in CREATURES})
        self.problems = []
        self.resyncs = 0  # move lines whose listed contents the replay had wrong (the record's are taken)
        self.phases = []
        self.phase = None

    def problem(self, i, msg):
        self.problems.append('%s line %d: %s' % (os.path.basename(self.g['path']), i + 1, msg))

    def find(self, owner, land, contents=None):
        cands = [l for l in self.legions if l.owner == owner and l.land == land]
        if contents is not None:
            exact = [l for l in cands if l.key() == ' '.join(sorted(contents))]
            if exact: return exact[0], True
        return (cands[0] if cands else None), False

    def enemy_at(self, land, owner):
        for l in self.legions:
            if l.land == land and l.owner != owner: return l
        return None

    def destroy(self, l, dying):
        if l.c['Titan']: dying.add(l.owner)
        for c, n in l.c.items():
            if (INFO[c]['lord'] or INFO[c]['demilord']) and c != 'Titan': self.stock[c] += n
        if l in self.legions: self.legions.remove(l)

    def value(self, l):
        return sum(n * points(c, self.score[l.owner]) for c, n in l.c.items())

    def eliminate(self, dying, defender_owner, mover):
        half = collections.Counter()
        for p in list(dying):
            slayer = defender_owner if p == mover else mover
            if slayer is None or slayer in dying: slayer = None
            for l in [l for l in self.legions if l.owner == p]:
                foe = self.enemy_at(l.land, p)
                receiver = foe.owner if foe else slayer
                if receiver: half[receiver] += self.value(l)
                self.destroy(l, set())
            self.alive[p] = False
        for p in self.score:
            if self.alive[p]: self.score[p] += half[p] // 2

    # moves the legion could make on `roll`, as in game.cpp add_moves: {land label: kind}, kind 'move', 'attack', 'teleport'
    def moves_for(self, l, roll, teleport_used=False):
        own = collections.Counter(INDEX[o.land] for o in self.legions if o.owner == l.owner)
        enemy = {INDEX[o.land] for o in self.legions if o.owner != l.owner}
        ownset = set(own)
        if own[INDEX[l.land]] == 1: ownset.discard(INDEX[l.land])
        ends, eng = legion_moves(INDEX[l.land], roll, enemy - ownset, enemy & ownset)
        ends -= ownset
        out = {LANDS[d]['label']: 'move' for d in ends}
        out.update({LANDS[d]['label']: 'attack' for d in eng})
        if roll == 6 and not teleport_used:
            allown = {INDEX[o.land] for o in self.legions if o.owner == l.owner}
            if TERRAIN[l.land] == 'Tower' and (l.c['Titan'] or l.c['Angel'] or l.c['Archangel']):
                for d in tower_reach(INDEX[l.land]) - enemy - allown: out.setdefault(LANDS[d]['label'], 'teleport')
            if l.c['Titan'] and self.score[l.owner] >= 400:
                for d in enemy - allown: out.setdefault(LANDS[d]['label'], 'teleport')
        return out

    def run(self):
        lines = self.g['lines']
        i = 0
        mover, roll, order = None, None, []
        while i < len(lines):
            s = lines[i]
            m = RX['initial'].match(s)
            if m:
                p, part = m.group(1), m.group(2).split()
                a = collections.Counter(['Titan'] + part)
                b = START_LEGION - a
                for c in (a + b).elements(): self.stock[c] -= 1
                self.legions += [Legion(p, self.tower[p], a), Legion(p, self.tower[p], b)]
                order.append(p)
                mover = order[0]
                i += 1
                continue
            m = RX['roll'].match(s)
            if m:
                roll = int(m.group(1))
                i = self.movement(i + 1, mover, roll)
                k = order.index(mover)
                for step in range(1, len(order) + 1):
                    nxt = order[(k + step) % len(order)]
                    if self.alive[nxt]: break
                mover = nxt
                continue
            m = RX['legion'].match(s)
            if m and RX['split'].match(m.group(4)):
                p, land, cont = m.group(1), int(m.group(2)), m.group(3).split()
                part = collections.Counter(RX['split'].match(m.group(4)).group(1).split())
                l, ok = self.find(p, land, cont)
                if not ok: self.problem(i, 'split from %s, tracked %s' % (s, l))
                if p != mover: self.problem(i, 'split by %s, expected mover %s' % (p, mover))
                if l:
                    l.c -= part
                    self.legions.append(Legion(p, land, part))
                i += 1
                continue
            m = RX['act'].match(s)
            if m:
                p, what = m.group(1), m.group(2)
                if what == 'Done splitting':
                    if p != mover: self.problem(i, 'Done splitting by %s, expected mover %s' % (p, mover))
                elif what == 'Mulligan: roll again':
                    pass
                else:
                    self.problem(i, 'unexpected outside a movement phase: ' + s)
                i += 1
                continue
            self.problem(i, 'unexpected line: ' + s)
            i += 1
        return self

    def movement(self, i, mover, roll):
        lines = self.g['lines']
        self.turns[mover] += 1
        ph = dict(player=mover, human=mover in self.g['humans'], turn=self.turns[mover], roll=roll, line=i,
                  legions=[(l.uid, l.land, collections.Counter(l.c), l.height()) for l in self.legions if l.owner == mover],
                  options={}, went={}, mustered={}, score=self.score[mover], stock=collections.Counter(self.stock),
                  occupied={l.land: l.owner for l in self.legions},
                  all=[(l.uid, l.owner, l.land, collections.Counter(l.c)) for l in self.legions])
        for l in self.legions:
            if l.owner == mover: ph['options'][l.uid] = self.moves_for(l, roll)
        self.phases.append(ph)
        teleport_used = False
        # masterboard moves
        while i < len(lines):
            s = lines[i]
            if RX['roll'].match(s):  # a mulligan: the roll again
                roll = ph['roll'] = int(RX['roll'].match(s).group(1))
                for l in self.legions:
                    if l.owner == mover: ph['options'][l.uid] = self.moves_for(l, roll)
                i += 1
                continue
            m = RX['legion'].match(s)
            if m and RX['move'].match(m.group(4)):
                p, land, cont = m.group(1), int(m.group(2)), m.group(3).split()
                mm = RX['move'].match(m.group(4))
                to, tele = int(mm.group(2)), mm.group(1) == 'Teleport'
                l, ok = self.find(p, land, cont)
                if not ok:
                    self.problem(i, 'record %s, tracked %s' % (s, l))
                    self.resyncs += 1
                    if l is None:
                        l = Legion(p, land, cont)
                        self.legions.append(l)
                    else:
                        l.c = collections.Counter(cont)
                if self.check:
                    opts = self.moves_for(l, roll, teleport_used)
                    if to not in opts: self.problem(i, 'move not generated: %s (roll %d; generated %s)' % (s, roll, sorted(opts)))
                ph['went'][l.uid] = (to, 'teleport' if tele else ('attack' if mm.group(3) else 'move'))
                teleport_used |= tele
                l.land = to
                i += 1
                continue
            m = RX['act'].match(s)
            if m and m.group(2) == 'Mulligan: roll again':
                i += 1
                continue
            if m and m.group(2) == 'Done moving':
                # split legions that never separated are one legion again (game.cpp DoneMoving)
                for l in [l for l in self.legions if l.owner == mover]:
                    if l not in self.legions: continue
                    for o in [o for o in self.legions if o is not l and o.owner == mover and o.land == l.land]:
                        l.c += o.c
                        self.legions.remove(o)
                        ph['merged'] = ph.get('merged', 0) + 1
                i += 1
                break
            self.problem(i, 'unexpected in a movement phase: ' + s)
            i += 1
        # engagements, then musters
        while i < len(lines):
            s = lines[i]
            m = RX['act'].match(s)
            if not m:
                if RX['roll'].match(s) or RX['legion'].match(s): break
                self.problem(i, 'unexpected after moving: ' + s)
                i += 1
                continue
            p, what = m.group(1), m.group(2)
            r = RX['resolve'].match(what)
            if r:
                i = self.engagement(i + 1, mover, int(r.group(1)))
                continue
            mu = RX['muster'].match(what)
            if mu:
                c, land = mu.group(1), int(mu.group(2))
                l, _ = self.find(p, land)
                if l is None: self.problem(i, 'muster into no legion: ' + s)
                else:
                    l.c[c] += 1
                    self.stock[c] -= 1
                    if p == mover: ph['mustered'][l.uid] = c
                i += 1
                continue
            if what == 'Done mustering':
                i += 1
                break
            if what in ('Done splitting',):  # the next player's turn (nothing to muster)
                break
            self.problem(i, 'unexpected after moving: ' + s)
            i += 1
        return i

    def engagement(self, i, mover, land):
        lines = self.g['lines']
        att = next((l for l in self.legions if l.owner == mover and l.land == land), None)
        dfn = self.enemy_at(land, mover)
        if att is None or dfn is None:
            self.problem(i - 1, 'engagement in %d without two legions' % land)
            return i
        dying = set()
        victor, pts, battle = None, 0, False
        while i < len(lines):
            m = RX['act'].match(lines[i])
            what = m.group(2) if m else ''
            if what in ('Fight', 'Stand and fight'):
                i += 1
                continue
            if what == 'Flee':
                pts = self.value(dfn) // 2
                self.destroy(dfn, dying)
                victor = att
                i += 1
                break
            if what == 'Concede':
                by_att = m.group(1) == mover and att in self.legions
                loser = att if by_att else dfn
                pts = self.value(loser)
                self.destroy(loser, dying)
                victor = dfn if by_att else att
                i += 1
                break
            battle = True
            break
        if battle:
            i, victor, pts = self.battle(i, mover, att, dfn, dying)
        if victor is not None: self.score[victor.owner] += pts
        # Angels taken, summoned after the battle, reinforcement mustered after it
        while i < len(lines):
            m = RX['act'].match(lines[i])
            what = m.group(2) if m else ''
            t = RX['take'].match(what)
            if t and victor is not None:
                victor.c[t.group(1)] += 1
                self.stock[t.group(1)] -= 1
                i += 1
                continue
            su = RX['summon'].match(what)
            if su and victor is not None:
                donor, _ = self.find(m.group(1), int(su.group(2)))
                if donor:
                    donor.c[su.group(1)] -= 1
                    donor.c += collections.Counter()
                    if donor.height() == 0: self.legions.remove(donor)
                victor.c[su.group(1)] += 1
                i += 1
                continue
            if what == 'Decline':
                i += 1
                continue
            mu = RX['muster'].match(what)
            if mu and victor is not None and victor is dfn and int(mu.group(2)) == land:
                victor.c[mu.group(1)] += 1
                self.stock[mu.group(1)] -= 1
                i += 1
                continue
            break
        if dying: self.eliminate(dying, dfn.owner, mover)
        return i

    def battle(self, i, mover, att, dfn, dying):
        lines = self.g['lines']
        side_of = {att.owner: 'A', dfn.owner: 'D'}
        units = []  # dicts: side, type, hex, hits, power, alive

        def add(side, c):
            owner = att.owner if side == 'A' else dfn.owner
            power = 6 + self.score[owner] // 100 if c == 'Titan' else INFO[c]['power']
            u = dict(side=side, type=c, hex=None, hits=0, power=power, alive=True, arrival=False)
            units.append(u)
            return u

        for c in att.c.elements(): add('A', c)
        for c in dfn.c.elements(): add('D', c)

        def at(side, c, hx):
            for u in units:
                if u['side'] == side and u['type'] == c and u['hex'] == hx: return u
            return None

        def purge():
            for u in units:
                if u['alive'] and u['hits'] >= u['power']:
                    u['alive'], u['hex'] = False, 'dead'

        def over():
            out = {}
            for side in 'AD':
                live = [u for u in units if u['side'] == side and u['alive']]
                titan_dead = any(u['type'] == 'Titan' and u['side'] == side and not u['alive'] for u in units)
                out[side] = not live or titan_dead
            return out

        target, excess = None, 0
        donor, arrival = None, None
        while i < len(lines):
            s = lines[i]
            h = RX['hits'].match(s)
            if h:
                n = int(h.group(1))
                if target is not None:
                    taken = min(n, target['power'] - target['hits'])
                    target['hits'] += taken
                    excess = n - taken
                i += 1
                continue
            m = RX['act'].match(s)
            if not m: break
            p, what = m.group(1), m.group(2)
            side = side_of.get(p)
            if side is None: break
            foe = 'D' if side == 'A' else 'A'
            st = RX['strike'].match(what)
            if st:
                target = at(foe, st.group(3), st.group(4))
                if target is None: self.problem(i, 'strike at no unit: ' + s)
                i += 1
                continue
            ca = RX['carry'].match(what)
            if ca:
                v = at(foe, ca.group(1), ca.group(2))
                if v is None: self.problem(i, 'carry to no unit: ' + s)
                else:
                    taken = min(excess, v['power'] - v['hits'])
                    v['hits'] += taken
                    excess -= taken
                i += 1
                continue
            bm = RX['bmove'].match(what)
            if bm:
                purge()
                u = at(side, bm.group(1), bm.group(2))
                if u is None: self.problem(i, 'battle move of no unit: ' + s)
                else: u['hex'] = bm.group(3)
                i += 1
                continue
            en = RX['enter'].match(what)
            if en:
                purge()
                u = next((u for u in units if u['side'] == side and u['type'] == en.group(1) and u['hex'] is None and u['alive']), None)
                if u is None: self.problem(i, 'entry of no unit: ' + s)
                else: u['hex'] = en.group(2)
                i += 1
                continue
            su = RX['summon'].match(what)
            if su:
                purge()
                if any(over().values()): break  # the battle is decided: a summon after it
                pass
            if su:
                donor, _ = self.find(p, int(su.group(2)))
                arrival = add('A', su.group(1))
                arrival['arrival'] = True
                i += 1
                continue
            re_ = RX['reinforce'].match(what)
            if re_:
                arrival = add('D', re_.group(1))
                arrival['arrival'] = True
                donor = None
                i += 1
                continue
            if what == 'Done moving':  # the end of a maneuver: battle.cpp DoneManeuver
                if arrival is not None:
                    if arrival['hex'] is None:  # never brought on: never summoned or mustered
                        units.remove(arrival)
                    elif arrival['side'] == 'A':
                        if donor:
                            donor.c[arrival['type']] -= 1
                            donor.c += collections.Counter()
                            if donor.height() == 0: self.legions.remove(donor)
                    else:
                        self.stock[arrival['type']] -= 1
                arrival = None
                for u in units:
                    if u['alive'] and u['side'] == side and u['hex'] is None: u['alive'] = False
                if not any(over().values()) and TERRAIN[att.land] == 'Tundra':
                    for u in units:
                        if u['alive'] and u['hex'] in DRIFT and u['type'] not in DRIFT_NATIVE:
                            u['hits'] = min(u['power'], u['hits'] + 1)
                i += 1
                continue
            if what in ('Done striking', 'No carry'):
                if what == 'Done striking': target = None
                i += 1
                continue
            break
        purge()
        gone = over()
        time_loss = not gone['A'] and not gone['D']
        if time_loss: gone['A'] = True  # time loss: the attacker is out, and nobody scores
        # survivors back into the legions
        for side, leg in (('A', att), ('D', dfn)):
            if gone[side]:
                leg.c += collections.Counter(u['type'] for u in units if u['side'] == side and u['arrival'])  # arrivals first (finish_battle)
                self.destroy(leg, dying)
                continue
            left = collections.Counter(u['type'] for u in units if u['side'] == side and u['alive'])
            for c, n in (leg.c + collections.Counter(u['type'] for u in units if u['side'] == side and u['arrival'])).items():
                if (INFO[c]['lord'] or INFO[c]['demilord']) and c != 'Titan': self.stock[c] += n - left[c]
            leg.c = left
        if gone['A'] == gone['D']: return i, None, 0
        if time_loss: return i, dfn, 0
        loser = 'A' if gone['A'] else 'D'
        owner = att.owner if loser == 'A' else dfn.owner
        pts = sum(points(u['type'], self.score[owner]) for u in units if u['side'] == loser and not u['alive'])
        return i, (dfn if gone['A'] else att), pts


def final_check(rp):
    f = rp.g['final']
    if f['stage'] in ('Battle', 'Flee', 'Acquire', 'Muster', 'Summon', 'Reinforce'):
        return ['%s: saved during %s, final state not compared' % (os.path.basename(rp.g['path']), f['stage'])]
    out = []
    for p, sc in f['scores'].items():
        if rp.score.get(p) != sc: out.append('%s: %s score %s, record says %d' % (os.path.basename(rp.g['path']), p, rp.score.get(p), sc))
    for c, n in f['stock'].items():
        if rp.stock[c] != n: out.append('%s: stock %s %d, record says %d' % (os.path.basename(rp.g['path']), c, rp.stock[c], n))
    mine = sorted((l.owner, l.land, l.key()) for l in rp.legions)
    if mine != f['legions']:
        out.append('%s: legions differ: tracked-only %s, saved-only %s' % (os.path.basename(rp.g['path']), sorted(set(mine) - set(f['legions'])), sorted(set(f['legions']) - set(mine))))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('files', nargs='+')
    ap.add_argument('--check', action='store_true')
    ap.add_argument('--dump', action='store_true')
    a = ap.parse_args()
    games = distinct_games(a.files)
    replays = []
    for g in games:
        rp = Replay(g, check=a.check).run()
        replays.append(rp)
        if a.check:
            for pr in rp.problems[:20]: print(pr)
            if len(rp.problems) > 20: print('... %d more' % (len(rp.problems) - 20))
            for pr in final_check(rp): print(pr)
            print('%s: %d phases, %d problems' % (os.path.basename(g['path']), len(rp.phases), len(rp.problems)))
    if a.check: return
    if a.dump:
        for rp in replays:
            for ph in rp.phases:
                for uid, land, c, ht in ph['legions']:
                    to = ph['went'].get(uid, (land, 'stay'))
                    print(os.path.basename(rp.g['path']), ph['player'], 'human' if ph['human'] else 'AI', ph['turn'], ph['roll'], uid, land,
                          ' '.join(sorted(c.elements())), '->', to[0], to[1], ph['mustered'].get(uid, '-'))
        return
    import routes_tables
    routes_tables.report(replays, games)


if __name__ == '__main__':
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    main()
