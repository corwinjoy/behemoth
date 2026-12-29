#!/usr/bin/env python3
"""E178: does a seven held to strike make the attack?

  tools/held_follow.py DIR [--positions 48] [--games 8] [--jobs 180] [--out train/data/E178-runs]

DIR holds a `game_sim --diverge` playon.txt (position|the --x choice|the default's choice). Takes the positions
where the --x choice splits a legion the default's choice keeps whole, draws POSITIONS of them as
tools/flagged_playon.sh does with SPREAD=1, plays GAMES games from each with the default's choice forced
(`--verbose`, which plays one game a run: seeds 7, 8, ...; stopped by `--turns` six player-turns on, enough for
the owner's next turn), and follows the held legion through the turn of the hold and its owner's next turn.
"""
import argparse, collections, concurrent.futures, os, re, subprocess, sys

SPLIT = re.compile(r"(\w+) (\d+) \(([^)]*)\): Split off")


def held(x_choice, default_choice):
    """(land, contents) of the first legion the --x choice splits and the default's does not, or None."""
    kept = {(m.group(2), m.group(3)) for m in SPLIT.finditer(default_choice)}
    for m in SPLIT.finditer(x_choice):
        if (m.group(2), m.group(3)) not in kept:
            return int(m.group(2)), tuple(sorted(m.group(3).split()))
    return None


def parse(text):
    """[(turn, mover, {player: {land: contents}}, [(land, attacker, defender)])], one entry a player-turn."""
    turns, player = [], None
    for line in text.splitlines():
        if m := re.match(r"turn (\d+), player (\d+) to move", line):
            turns.append((int(m.group(1)), int(m.group(2)), collections.defaultdict(dict), []))
        elif not turns:
            continue
        elif m := re.match(r"  player (\d+)  score", line):
            player = int(m.group(1))
        elif m := re.match(r"    (\d+): (.*)", line):
            turns[-1][2][player][int(m.group(1))] = tuple(sorted(m.group(2).split()))
        elif m := re.match(r"  engagement: (\d+): (.*?)  attacks  \d+: (.*)", line):
            turns[-1][3].append((int(m.group(1)), tuple(sorted(m.group(2).split())), tuple(sorted(m.group(3).split()))))
    return turns


def contains(big, small):
    return not (collections.Counter(small) - collections.Counter(big))


def follow(turns, land, contents):
    """What the held legion did: a dict of flags for the turn of the hold ('0') and its owner's next turn ('1')."""
    r = collections.Counter()
    if not turns or turns[0][2][turns[0][1]].get(land) != contents:
        return {"unread": 1}
    owner = turns[0][1]
    mine = [i for i, t in enumerate(turns) if t[1] == owner]
    for k, i in enumerate(mine[:2]):
        if i + 1 >= len(turns):  # the game ended, or the owner was out, before the turn's result was shown
            r[f"no_result{k}"] = 1
            break
        if k == 1:  # between the two turns the legion stood on its land: was it attacked there, is it still there
            for t in turns[mine[0] + 1:i]:
                if any(l == land and d == contents for l, _, d in t[3]):
                    r["attacked_first"] = 1
            if r["attacked_first"]:
                contents = turns[i][2][owner].get(land)
                if contents is None:
                    r["lost_defending"] = 1
                    break
            r["turn1"] = 1
            r[f"height1_{len(contents)}"] = 1
        after = turns[i + 1][2][owner]
        fights = [(l, d) for l, a, d in turns[i][3] if a == contents]
        if fights:
            l, d = fights[0]
            r[f"attacked{k}"] = 1
            r[f"titan{k}"] = int("Titan" in d)
            r[f"won{k}"] = int(l in after)
            if l not in after:
                break
            land, contents = l, after[l]
        else:
            whole = [l for l, c in after.items() if contains(c, contents)]
            if not whole and "Angel" in contents:  # its Angel summoned to another legion's battle: it is still whole
                less = list(contents)
                less.remove("Angel")
                whole = [l for l, c in after.items() if contains(c, less)]
                r[f"angel_lent{k}"] = int(bool(whole))
                contents = tuple(less) if whole else contents
            if not whole:
                r[f"split{k}"] = 1
                break
            r[f"whole{k}"] = 1
            land = whole[0] if land not in whole else land
            contents = after[land]
    return r


def demo():
    text = """turn 5, player 0 to move
  player 0  score 0
    3: A B C D E F G
  player 1  score 0
    9: Titan X
  engagement: 9: A B C D E F G  attacks  9: Titan X
turn 6, player 1 to move
  player 0  score 0
    9: A B C D E F
  player 1  score 0
turn 7, player 0 to move
  player 0  score 0
    9: A B C D E F
  player 1  score 0
turn 8, player 1 to move
  player 0  score 0
    12: A B C D E F H
  player 1  score 0
"""
    r = follow(parse(text), 3, tuple("ABCDEFG"))
    assert r["attacked0"] and r["titan0"] and r["won0"] and r["whole1"] and not r["attacked1"], r
    assert held("Red 3 (A B): Split off A; Red: Done", "Red: Done") == (3, ("A", "B"))
    assert held("Red 3 (A B): Split off A", "Red 3 (A B): Split off B") is None


def main():
    p = argparse.ArgumentParser()
    p.add_argument("dir")
    p.add_argument("--positions", type=int, default=48)
    p.add_argument("--games", type=int, default=8)
    p.add_argument("--jobs", type=int, default=180)
    p.add_argument("--out", default="train/data/E178-runs")
    p.add_argument("--sim", default="build/release/game_sim")
    a = p.parse_args()
    demo()
    os.makedirs(a.out, exist_ok=True)
    lines = [l.rstrip("\n").split("|") for l in open(f"{a.dir}/playon.txt") if not l.startswith("#")]
    keep = [l for l in lines if held(l[1], l[2])]
    print(f"{len(lines)} positions differ; in {len(keep)} the default keeps whole a legion the --x choice splits")
    listing = f"{a.out}/kept.txt"
    open(listing, "w").write("".join("|".join(l) + "\n" for l in keep))
    drawn = subprocess.run(f"shuf --random-source=tools/flagged_playon.sh {listing} | head -{a.positions}", shell=True,
                           capture_output=True, text=True).stdout.splitlines()

    def play(job):
        pos, default, seed = job
        path = f"{a.out}/{pos}-s{seed}.txt"
        if not os.path.exists(path):
            save = open(f"{a.dir}/{pos}.behemoth").read()
            turn = int(re.search(r"^game turn=(\d+)", save, re.M).group(1))
            seats = ",".join(["ai+r+h"] * len(set(re.findall(r"^player (\w+)", save, re.M))))
            out = subprocess.run([a.sim, "--players", seats, "--from", f"{a.dir}/{pos}.behemoth", "--first", default,
                                  "--games", "1", "--seed", str(seed), "--verbose", "--turns", str(turn + 6)],
                                 capture_output=True, text=True, stdin=subprocess.DEVNULL).stdout
            open(path + ".tmp", "w").write(out)
            os.rename(path + ".tmp", path)
        return path

    jobs = [(l.split("|")[0], l.split("|")[2], 7 + g) for l in drawn for g in range(a.games)]
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as pool:
        paths = list(pool.map(play, jobs))
    total, heights = collections.Counter(), collections.Counter()
    for l, n in collections.Counter(len(held(*l.split("|")[1:3])[1]) for l in drawn).items():
        heights[l] = n
    for (pos, _, seed), path, line in zip(jobs, paths, [l for l in drawn for _ in range(a.games)]):
        r = follow(parse(open(path).read()), *held(*line.split("|")[1:3]))
        total.update(r)
        print(pos, seed, " ".join(f"{k}" for k, v in sorted(r.items()) if v))
    print(f"\n{len(drawn)} positions, {len(jobs)} games; heights of the held legions: {dict(heights)}")
    for k in sorted(total):
        print(f"{k:16} {total[k]}")


if __name__ == "__main__":
    demo() if sys.argv[1:] == ["--demo"] else main()
