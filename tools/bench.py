#!/usr/bin/env python3
"""The position benchmark: does a player make the turns known to be right?

    tools/bench.py [SAMPLES] [game_sim options] -- POSITION.behemoth ...
    tools/bench.py 16 --x hunt=1 --player ai+r+x -- tests/positions/*/*.behemoth

Each position's notes say what the right turn has (regular expressions,
matched against the moves as a game record writes them, one move at a time):

    # want: Blue 42 \\(.*Titan.*\\): Move to 39        some move of the turn matches
    # avoid: Red 33 \\(.*Titan.*\\): Move to 134       no move of the turn matches

The player (--player, default ai+r, in every seat) plays the movement phase
SAMPLES times (default 16) on different dice; the score is the share of them
that have every `want` and no `avoid`. Positions with neither are skipped.
Seconds a position, where a trial by whole games is hours: but it tells only
whether a player does what was found right, not whether that wins.
"""
import re, subprocess, sys

cut = sys.argv.index("--")
args, files = sys.argv[1:cut], sys.argv[cut + 1:]
samples = int(args.pop(0)) if args and args[0].isdigit() else 16
player = args.pop(args.index("--player") + 1) if "--player" in args else "ai+r"
args = [a for a in args if a != "--player"]
total = count = 0
for path in files:
    text = open(path).read()
    want, avoid = re.findall(r"^# want: (.*)$", text, re.M), re.findall(r"^# avoid: (.*)$", text, re.M)
    if not want and not avoid:
        continue
    seats = len(re.findall(r"^player ", text.split("\ngame ")[1], re.M))  # a snapshot holds a second position: its start
    out = subprocess.run(["build/release/game_sim", "--players", ",".join([player] * seats), "--from", path, "--show-turn", "--games", str(samples), *args],
                         capture_output=True, text=True)
    turns = [line[6:].split("; ") for line in out.stdout.splitlines() if line.startswith("turn:")]
    if len(turns) != samples:
        sys.exit(f"{path}: {out.stderr or out.stdout}")
    right = sum(all(any(re.search(w, m) for m in t) for w in want) and not any(re.search(a, m) for a in avoid for m in t) for t in turns)
    print(f"{right / samples:5.0%}  {path}")
    total += right / samples
    count += 1
print(f"{total / max(count, 1):5.0%}  of {count} positions, {samples} samples each, {player} {' '.join(args)}")
