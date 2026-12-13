#!/usr/bin/env python3
"""Was the turn played in a game better than the AI's? Each position written by
`game_sim --review` (a movement phase, the roll made) is played out to the end
many times, once after the turn the record has and once with the AI choosing,
the same players and dice otherwise, and the mover's share of wins compared.

    tools/position_study.py GAMES [game_sim options] -- POSITION.behemoth ...
    tools/position_study.py 2000 --rollouts 64 --horizon 4 -- tests/positions/ethan1/*.behemoth

Every legion is seen in these games. A turn is "better" only as far as these
players can show it: what they cannot punish (E003) they cannot mark.
"""
import math, re, subprocess, sys

cut = sys.argv.index("--")
games, options, files = int(sys.argv[1]), sys.argv[2:cut], sys.argv[cut + 1:]
print("position            mover  played   ai's own   played - ai's (+- error), in points of the mover's share of wins;", games, "games each", *options)
for path in files:
    text = open(path).read()
    game, move = re.search(r"^# (\S+), move (\d+):", text, re.M).groups()
    mover = re.search(r"^game .*mover=(\w+)", text, re.M).group(1)
    seats = re.findall(r"^player (\w+)", text, re.M)
    record = dict(re.findall(r"^(\d+)\. (.*)$", open(game).read(), re.M))
    turn, n = [], int(move) + 1
    while str(n) in record and record[str(n)].startswith(mover):  # its moves, then "Done moving" if it said so
        turn.append(record[str(n)])
        n += 1
        if turn[-1].endswith("Done moving"):
            break

    def share(first):
        run = ["build/release/game_sim", "--players", ",".join(["ai+r"] * len(seats)), "--games", str(games), "--from", path, *options]
        out = subprocess.run(run + (["--first", "; ".join(first)] if first else []), capture_output=True, text=True)
        wins = re.findall(r"wins\s+([\d.]+)%", out.stdout)
        if len(wins) != len(seats):
            sys.exit(f"{path}: {out.stderr or out.stdout}")
        return float(wins[seats.index(mover)])

    played, own = share(turn), share([])
    error = math.sqrt((played * (100 - played) + own * (100 - own)) / games)
    name = path.rsplit("/", 1)[-1].removesuffix(".behemoth")
    print(f"{name:<19} {mover:<6} {played:5.1f}    {own:5.1f}     {played - own:+5.1f} +- {error:.1f}{'  **' if abs(played - own) > 2 * error else ''}", flush=True)
