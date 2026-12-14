#!/usr/bin/env python3
"""A setting scored on positions, not whole games (E012): on each position the
player with the settings makes the turn a few times, and each turn it makes is
worth the mover's share of wins when that turn is played out to the end by
ai+r. A turn's worth is played out once and kept in CACHE (a JSON file; the
two turns noted in a mined position start it), so later settings mostly cost
only the turns. Prints one line: the mean worth over the positions.

    tools/screen.py CACHE.json "joint=0" tests/positions/mined-planner-big/*.behemoth
    tools/screen.py CACHE.json "joint=0,ground=0.3" ...       (compare the two lines; -v lists every position)
    SCREEN_OPTS="--strong" SCREEN_GAMES=500 SCREEN_SAMPLES=8 SCREEN_JOBS=4   (defaults but for SCREEN_OPTS, which is empty)

ponytail: moves in another order count as the same turn (the key sorts them); a
worth is one playout's estimate, kept for good, so its error is the same for every setting.
"""
import collections, concurrent.futures, json, math, os, re, subprocess, sys, threading

verbose = "-v" in sys.argv
args = [a for a in sys.argv[1:] if a != "-v"]
cache_path, settings, files = args[0], args[1], args[2:]
GAMES, SAMPLES, JOBS = (int(os.environ.get("SCREEN_" + k, d)) for k, d in (("GAMES", 500), ("SAMPLES", 8), ("JOBS", 4)))
OPTS = os.environ.get("SCREEN_OPTS", "").split()
cache = json.load(open(cache_path)) if os.path.exists(cache_path) else {}
lock = threading.Lock()
key = lambda name, turn: name + "|" + "; ".join(sorted(turn.split("; ")))

def score(path):
    text = open(path).read()
    name = os.path.basename(path).removesuffix(".behemoth")
    mover = re.search(r"^game .*mover=(\w+)", text, re.M).group(1)
    seats = re.findall(r"^player (\w+)", text, re.M)
    sim = lambda player: ["build/release/game_sim", "--players", ",".join([player] * len(seats)), "--from", path]
    noted = re.search(r"^# mined.* wins ([\d.]+)% after the shallow turn, ([\d.]+)% .*\n# shallow: (.*)\n# deep: (.*)\n", text, re.M)
    if noted:
        with lock:
            cache.setdefault(key(name, noted.group(3)), float(noted.group(1)))
            cache.setdefault(key(name, noted.group(4)), float(noted.group(2)))
    shown = subprocess.run(sim("ai+r+x") + ["--show-turn", "--games", str(SAMPLES)] + OPTS + ["--x", settings], capture_output=True, text=True).stdout
    turns = collections.Counter(t for t in re.findall(r"^turn: (.*)$", shown, re.M) if t)
    if not turns:
        return name, None, 0
    total = fresh = 0
    for turn, n in turns.items():
        k = key(name, turn)
        if k not in cache:
            out = subprocess.run(sim("ai+r") + ["--games", str(GAMES), "--first", turn], capture_output=True, text=True)
            wins = re.findall(r"wins\s+([\d.]+)%", out.stdout)
            if len(wins) != len(seats):
                sys.exit(f"{path}: {out.stderr or out.stdout}")
            with lock:
                cache[k] = float(wins[seats.index(mover)])
                json.dump(cache, open(cache_path + ".tmp", "w"), indent=0, sort_keys=True)
                os.replace(cache_path + ".tmp", cache_path)
            fresh += 1
        total += n * cache[k]
    return name, total / sum(turns.values()), fresh

with concurrent.futures.ThreadPoolExecutor(JOBS) as pool:
    rows = [r for r in pool.map(score, files) if r[1] is not None]
if verbose:
    for name, worth, fresh in rows:
        print(f"{name:<10} {worth:5.1f}")
worths = [r[1] for r in rows]
mean = sum(worths) / len(worths)
print(f"{settings:<50} {mean:6.2f}  over {len(worths)} positions, {sum(r[2] for r in rows)} turns played out anew")
