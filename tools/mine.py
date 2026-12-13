#!/usr/bin/env python3
"""Tricky positions, found by the AI itself (E012). For each position (written by
`game_sim --mine DIR`: a movement phase, the roll made) a shallow player and a
deep one each make the turn a few times. Where the turn each makes most often
is one the other never makes, both turns are played out to the end and the
mover's share of wins compared. A wide gap is a position the shallow player
gets wrong (or the deep one): a candidate for tests/positions, copied to OUT
with both turns in its notes.

    build/release/game_sim --players ai+r,ai+r,ai+r --games 200 --mine DIR
    tools/mine.py GAMES OUT POSITION.behemoth ...
    MINE_SHALLOW=ai tools/mine.py ...   (the shallow player is the planner alone: where the lookahead overrules it)
    tools/mine.py 3000 OUT2 OUT/*.behemoth  (positions found before: their two noted turns played out again, to verify)
    MINE_X=decisive=1 tools/mine.py ... (the "deep" player is the standard one with these --x settings: where a setting changes the turn)
    MINE_OPTS="--strong --rollouts 128 --horizon 4" MINE_X=... (both players make their turns with these game_sim options; the playouts stay ai+r)
"""
import collections, math, os, re, subprocess, sys

PLANNER = os.environ.get("MINE_SHALLOW") == "ai"  # then the deep player is the standard lookahead
TRIAL = os.environ.get("MINE_X")
OPTS = os.environ.get("MINE_OPTS", "").split()
SHALLOW, DEEP, SAMPLES, WIDE = [], ["--x", TRIAL] if TRIAL else [] if PLANNER else ["--rollouts", "64", "--horizon", "4"], 4, 8.0
games, out, files = int(sys.argv[1]), sys.argv[2], sys.argv[3:]
os.makedirs(out, exist_ok=True)
print(f"position   mover  shallow  deep   deep - shallow (+- error), points of the mover's share of wins; {games} games each", flush=True)
for path in files:
    text = open(path).read()
    mover = re.search(r"^game .*mover=(\w+)", text, re.M).group(1)
    seats = re.findall(r"^player (\w+)", text, re.M)
    sim = ["build/release/game_sim", "--players", ",".join(["ai+r"] * len(seats)), "--from", path]

    def turns(options, player="ai+r"):
        run = sim[:2] + [",".join([player] * len(seats))] + sim[3:]
        shown = subprocess.run(run + ["--show-turn", "--games", str(SAMPLES)] + options + OPTS, capture_output=True, text=True).stdout
        return collections.Counter(re.findall(r"^turn: (.*)$", shown, re.M))

    def share(first):
        shown = subprocess.run(sim + ["--games", str(games), "--first", first], capture_output=True, text=True)
        wins = re.findall(r"wins\s+([\d.]+)%", shown.stdout)
        if len(wins) != len(seats):
            sys.exit(f"{path}: {shown.stderr or shown.stdout}")
        return float(wins[seats.index(mover)])

    noted = re.search(r"^# shallow: (.*)\n# deep: (.*)\n", text, re.M)  # found before: the same two turns, played out again
    if noted:
        text = re.sub(r"^# (mined|shallow|deep).*\n", "", text, flags=re.M)
        shallow, deep = collections.Counter([noted.group(1)]), collections.Counter([noted.group(2)])
    else:
        shallow, deep = turns(SHALLOW, "ai" if PLANNER else "ai+r"), turns(DEEP, "ai+r+x" if TRIAL else "ai+r")
    name = os.path.basename(path).removesuffix(".behemoth")
    if not shallow or not deep:
        sys.exit(f"{path}: no turn shown")
    a, b = shallow.most_common(1)[0][0], deep.most_common(1)[0][0]
    if not noted and (a in deep or b in shallow or not a or not b):
        print(f"{name:<10} {mover:<6} the same turn", flush=True)
        continue
    sa, sb = share(a), share(b)
    error = math.sqrt((sa * (100 - sa) + sb * (100 - sb)) / games)
    wide = abs(sb - sa) > max(WIDE, 2 * error)
    print(f"{name:<10} {mover:<6} {sa:5.1f}  {sb:5.1f}   {sb - sa:+5.1f} +- {error:.1f}{'  **' if wide else ''}", flush=True)
    if wide:
        open(os.path.join(out, name + ".behemoth"), "w").write(
            f"# mined (E012): {mover} wins {sa:.1f}% after the shallow turn, {sb:.1f}% after the deep one ({games} games each)\n"
            f"# shallow: {a}\n# deep: {b}\n" + text)
