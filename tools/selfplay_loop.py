#!/usr/bin/env python3
"""A self-play loop for the position judge (docs/experiments/E027-selfplay-loop.md).

    tools/selfplay_loop.py --name A [--hours 8] [--games 20000] [--gate 3000] [--yard 4000] [--window 3] [--no-git]

Generation 0: record --games games by the built-in player, fit the judge to them three ways
(the recipes below), and set each against the built-in judge over --yard games a line-up. The
recipe furthest ahead is used from then on, and its network is the best one if it is ahead at
all.

Every later generation: record games played with the best network as every seat's judge; fit
a candidate to the last --window generations; play it against the best over --gate games a
line-up; ahead, it becomes the best (and, unless that match was against the built-in judge
already, is then measured against it over --yard games). Generations are sized from the first
recording's speed so that about eight fit in --hours, and none is started that would not end
in time.

Two machines (different --name) share through git: each promoted network is committed to
docs/experiments/results/E027-nets/ and pushed with the log, and before each generation the
other's newest network is played against the best here and taken if it is ahead.

"Margin" is the lone trial seat's share against two of the other, less the lone other's share
against two of the trial: 0 for equals, +- about 1.7 at 3,000 games a line-up, 1.5 at 4,000.
Stopped and started again, it goes on from the last finished generation (train/data/loop/NAME).
"""
import argparse
import json
import re
import shutil
import subprocess
import time
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SIM, PY, SEAT = "build/release/game_sim", "train/.venv/bin/python", "ai+r+h"
RECIPES = {"plain": [], "extras": ["--extras"], "extras-lam": ["--extras", "--lam", "0.7"]}
SHARE = "docs/experiments/results/E027-nets"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--name", required=True)
    ap.add_argument("--hours", type=float, default=8)
    ap.add_argument("--games", type=int, default=20000)
    ap.add_argument("--gate", type=int, default=3000)
    ap.add_argument("--yard", type=int, default=4000)
    ap.add_argument("--window", type=int, default=3)
    ap.add_argument("--no-git", action="store_true")
    ap.add_argument("--x", default="")       # game_sim --x settings every seat plays with (E138: centre_rung=2)
    ap.add_argument("--tag", default="E027")  # the experiment the log and the shared networks are filed under
    a = ap.parse_args()
    global SEAT, SHARE
    SHARE = SHARE.replace("E027", a.tag)
    xargs = ["--x", a.x] if a.x else []
    if a.x:
        SEAT += "+x"
    work, share = ROOT / "train/data/loop" / a.name, ROOT / SHARE
    log_path = f"docs/experiments/results/{a.tag}-loop-{a.name}.log"
    work.mkdir(parents=True, exist_ok=True)
    share.mkdir(parents=True, exist_ok=True)
    start = time.time()
    deadline = start + a.hours * 3600
    seed0 = 1000 + zlib.crc32(a.name.encode()) % 1000 * 100

    def log(text):
        line = f"{time.strftime('%m-%d %H:%M')}  {text}"
        print(line, flush=True)
        with open(ROOT / log_path, "a") as f:
            f.write(line + "\n")

    def sh(cmd, check=True):
        done = subprocess.run([str(c) for c in cmd], cwd=ROOT, capture_output=True, text=True)
        if done.returncode and check:
            log(f"FAILED: {' '.join(str(c) for c in cmd)}\n{done.stderr[-2000:]}")
            raise SystemExit(1)
        return done.stdout

    def nets(net, base):
        return (["--net", net] if net else []) + (["--net-base", base] if base else [])

    def margin(net, base, games, seed, what):
        """How far `net` is ahead of `base` (None: the built-in), in points of win share."""
        shares = []
        for players in (f"{SEAT}+n,{SEAT},{SEAT}", f"{SEAT}+n,{SEAT}+n,{SEAT}"):
            out = sh([SIM, "--players", players, "--games", games, "--seed", seed, *xargs, *nets(net, base)])
            shares.append([float(x) for x in re.findall(r"wins\s+([\d.]+)%", out)])
        lone, other = shares[0][0], shares[1][2]
        log(f"  {what}: lone trial seat {lone:.1f} (the two others {shares[0][1]:.1f} / {shares[0][2]:.1f}); "
            f"lone other seat {other:.1f} (the two trial {shares[1][0]:.1f} / {shares[1][1]:.1f}); "
            f"margin {lone - other:+.1f}, {games} games a line-up")
        return lone - other

    def record(gen, games, base):
        prefixes = []
        for n, part in ((2, 0.2), (3, 0.6), (4, 0.2)):
            prefix = work / f"g{gen}-{n}p"
            sh([SIM, "--players", ",".join([SEAT] * n), "--games", int(games * part), "--seed", seed0 + gen,
                "--record-net", prefix, *xargs, *nets(None, base)])
            prefixes.append(str(prefix))
        return prefixes

    def fit(recipe, prefixes, out):
        text = sh([PY, "train/standing_net.py", *prefixes, "--no-inc", "--save", out, *RECIPES[recipe]])
        losses = re.findall(r"held-out log-loss ([\d.]+)", text)
        positions = re.search(r"(\d+) positions", text)
        log(f"  fit {recipe} to {positions.group(1) if positions else '?'} positions: held-out log-loss {losses[-1] if losses else '?'}")

    def sync(message):
        if a.no_git:
            return
        sh(["git", "add", SHARE, log_path], check=False)
        sh(["git", "commit", "-q", "-m", f"{a.tag} loop {a.name}: {message}\n\nCo-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>",
            "--", SHARE, log_path], check=False)
        branch = sh(["git", "rev-parse", "--abbrev-ref", "HEAD"]).strip()  # the branch it was started on
        sh(["git", "pull", "--rebase", "-q", "--autostash", "origin", branch], check=False)
        sh(["git", "push", "-q", "origin", branch], check=False)

    state_path = work / "state.json"
    st = json.loads(state_path.read_text()) if state_path.exists() else {"gen": 0, "best": None, "recipe": None, "seen": [], "data": []}

    def finish(message):
        st["gen"] += 1
        state_path.write_text(json.dumps(st))
        sync(message)

    def promote(net, gen, against_built_in):
        st["best"] = str(net)
        shared = share / f"{a.name}-g{gen}.net"
        shutil.copy(net, shared)
        st["seen"].append(shared.name)
        if not against_built_in:
            margin(net, None, a.yard, seed0 + 300 + gen, "the new best against the built-in judge")

    head = sh(["git", "rev-parse", "--short", "HEAD"], check=False).strip()
    log(f"# {a.name}: {a.hours} hours from now, build {head}, generation {st['gen']}, best {st['best'] or 'the built-in judge'}")

    if st["gen"] == 0:
        t = time.time()
        st["data"] = [record(0, a.games, None)]
        st["rate"] = a.games / (time.time() - t)
        log(f"generation 0: {a.games} games by the built-in player recorded, {st['rate']:.1f} games a second")
        results = {}
        for recipe in RECIPES:
            net = work / f"g0-{recipe}.net"
            fit(recipe, st["data"][0], net)
            results[recipe] = margin(net, None, a.yard, seed0 + 200, f"{recipe} against the built-in judge")
        st["recipe"] = max(results, key=results.get)
        ahead = results[st["recipe"]] > 0
        log(f"generation 0: recipe {st['recipe']} ({results[st['recipe']]:+.1f}); "
            + ("its network is the best" if ahead else "none ahead, the built-in judge stays the best"))
        if ahead:
            promote(work / f"g0-{st['recipe']}.net", 0, True)
        finish("generation 0")

    while True:
        gen, t = st["gen"], time.time()
        if t + 1.2 * st.get("last", 0) > deadline:
            break
        # The other machine's newest network, if there is one not yet seen here.
        others = sorted((f for f in share.glob("*.net") if not f.name.startswith(a.name + "-") and f.name not in st["seen"]),
                        key=lambda f: f.stat().st_mtime)
        if others:
            st["seen"] += [f.name for f in others]
            if margin(others[-1], st["best"], a.gate, seed0 + 400 + gen, f"{others[-1].name} against the best here") > 0:
                st["best"] = str(others[-1])
                log(f"generation {gen}: {others[-1].name} taken as the best")
        games = max(min(8000, a.games), min(60000, int(st["rate"] * a.hours * 3600 / 8 / 2)))
        st["data"].append(record(gen, games, st["best"]))
        log(f"generation {gen}: {games} games recorded with {Path(st['best']).name if st['best'] else 'the built-in judge'}")
        cand = work / f"g{gen}.net"
        fit(st["recipe"], [p for g in st["data"][-a.window:] for p in g], cand)
        m = margin(cand, st["best"], a.gate, seed0 + 100 + gen, "the candidate against the best")
        log(f"generation {gen}: " + ("promoted" if m > 0 else "not promoted"))
        if m > 0:
            promote(cand, gen, st["best"] is None)
        st["last"] = time.time() - t
        finish(f"generation {gen}" + (", promoted" if m > 0 else ""))

    log(f"# stopped after {(time.time() - start) / 3600:.1f} hours and {st['gen']} generations; best: {st['best'] or 'the built-in judge'}")
    sync("finished")


if __name__ == "__main__":
    main()
