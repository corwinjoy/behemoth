#!/usr/bin/env python3
"""Labels mined positions for tools/bench.py (E012): which one move makes the
better of a position's two noted turns better?

    tools/label.py GAMES tests/positions/mined-planner-big/*.behemoth

A mined position notes two turns (`# shallow:`, `# deep:`). Both are played out
again (GAMES games each, ai+r, the player as it is now); if they still differ,
each legion that the better turn handles otherwise is tried alone: the worse
turn with that one legion as the better turn has it. The legion that carries at
least half the gap (and 2.5 standard errors) is the label:

    # want: ...     the better turn moves it there
    # avoid: ...    the better turn leaves it where it is

Every position gets a `# label:` note saying what was found, so a second run
skips it: stop it whenever you like (Ctrl-C, kill) and start it again later.
The widest noted gaps go first. GAME_SIM names another binary (a copy, so that
the build can change under a long run).
"""
import math, os, re, subprocess, sys

SIM = os.environ.get("GAME_SIM", "build/release/game_sim")
games, files = int(sys.argv[1]), sys.argv[2:]


def noted_gap(path):
    m = re.search(r"wins ([\d.]+)% after the shallow turn, ([\d.]+)%", open(path).read())
    return abs(float(m.group(1)) - float(m.group(2))) if m else 0


for path in sorted(files, key=noted_gap, reverse=True):
    text = open(path).read()
    noted = re.search(r"^# shallow: (.*)\n# deep: (.*)\n", text, re.M)
    if not noted or re.search(r"^# label:", text, re.M):
        continue
    name = os.path.basename(path).removesuffix(".behemoth")
    mover = re.search(r"^game .*mover=(\w+)", text, re.M).group(1)
    seats = re.findall(r"^player (\w+)", text.split("\ngame ")[1], re.M)

    def share(moves):  # the mover's share of wins after these moves; None if they cannot be made
        out = subprocess.run([SIM, "--players", ",".join(["ai+r"] * len(seats)), "--from", path, "--games", str(games),
                              "--first", "; ".join(moves + [mover + ": Done moving"])], capture_output=True, text=True)
        wins = re.findall(r"wins\s+([\d.]+)%", out.stdout)
        return float(wins[seats.index(mover)]) if len(wins) == len(seats) else None

    def error(a, b):
        return math.sqrt((a * (100 - a) + b * (100 - b)) / games)

    turns = [[m for m in t.split("; ") if not m.endswith(": Done moving")] for t in noted.groups()]
    shares = [share(t) for t in turns]
    if None in shares:
        sys.exit(f"{path}: a noted turn cannot be made")
    worse, better = (0, 1) if shares[1] >= shares[0] else (1, 0)
    low, high = shares[worse], shares[better]
    gap = high - low
    label, found = [], f"none: the two turns are level now ({low:.1f}, {high:.1f})"
    if gap > max(5.0, 2.5 * error(low, high)):
        legion = lambda m: m.split(": Move to")[0]
        mine = {legion(m): m for m in turns[better]}
        theirs = {legion(m): m for m in turns[worse]}
        tried = []
        for l in sorted(set(mine) | set(theirs)):
            if mine.get(l) == theirs.get(l):
                continue
            rest = [m for m in turns[worse] if legion(m) != l]
            s = None
            for hybrid in ([rest + [mine[l]], [mine[l]] + rest] if l in mine else [rest]):
                s = share(hybrid)
                if s is not None:
                    break
            if s is not None:
                tried.append((s, l))
        found = f"none: no one legion carries the gap ({low:.1f} to {high:.1f}; alone: " + ", ".join(f"{s:.1f} {l}" for s, l in tried) + ")"
        if tried:
            s, l = max(tried)
            if s - low >= max(gap / 2, 2.5 * error(low, s)):
                if l in mine:  # up to the land's number: the side attacked from is the planner's to choose
                    label = ["# want: " + re.escape(mine[l].split(",")[0]).replace("\\ ", " ") + "(,|$)"]
                    what = "moved as in the better turn"
                else:
                    label = ["# avoid: " + re.escape(l).replace("\\ ", " ") + ": Move to "]
                    what = "left where it is"
                found = f"{l} {what} gives {s:.1f} alone"
    note = f"# label: {mover} wins {high:.1f}% after the {'deep' if better else 'shallow'} turn, {low:.1f}% after the other ({games} games, ai+r); {found}"
    open(path, "w").write(text.replace(noted.group(0), noted.group(0) + "\n".join([note] + label) + "\n", 1))
    print(f"{name:<8} {note[9:]}" + (f"   {label[0]}" if label else ""), flush=True)
