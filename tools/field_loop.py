#!/usr/bin/env python3
"""A self-play loop for the field network (docs/experiments/E100-field-net.md).

    tools/field_loop.py --name A [--hours 8] [--battles 150000] [--gate 3000] [--window 3] [--explore 0.15] [--ahead 0] [--no-git]

Once: the setups of the battles of 1,500 games by the standard player are recorded. Then, every
generation: --battles of those battles are played by the tree battle player - its leaves valued
by the best network so far (by material while there is none), --explore of its maneuvers a
candidate placement taken at random - and recorded; a candidate network is fitted to the last
--window generations; and it is set against the best in whole games, --gate a line-up. Ahead,
it becomes the best, and is then measured against the player with no network.

"Margin" is the lone trial seat's share against two of the other, less the lone other's share
against two of the trial: 0 for equals, +- about 1.7 at 3,000 games a line-up.

Two machines (different --name) share through git: each promoted network is committed to
docs/experiments/results/E100-nets/ and pushed with the log, and before each generation the
other's newest network is played against the best here and taken if it is ahead.
Stopped and started again, it goes on from the last finished generation (train/data/field/NAME).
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
SIM, LAB, PY, SEAT = "build/release/game_sim", "build/release/battle_lab", "train/.venv/bin/python", "ai+r+h"
TREE = ["--tree-all", "--attacker", "deep", "--defender", "deep", "--x-tree", 4, "--x-tree-defend", 6, "--x-tree-risk", 0.5]  # the game's battle player
SHARE = "docs/experiments/results/E100-nets"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--name", required=True)
    ap.add_argument("--hours", type=float, default=8)
    ap.add_argument("--battles", type=int, default=150000)
    ap.add_argument("--gate", type=int, default=3000)
    ap.add_argument("--window", type=int, default=3)
    ap.add_argument("--explore", type=float, default=0.15)
    ap.add_argument("--ahead", type=float, default=0, help="promote a candidate whose margin is above this")
    ap.add_argument("--no-git", action="store_true")
    a = ap.parse_args()
    work, share = ROOT / "train/data/field" / a.name, ROOT / SHARE
    log_path = f"docs/experiments/results/E100-loop-{a.name}.log"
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

    def margin(net, base, games, seed, what):
        """How far the battle player with `net` is ahead of the one with `base` (None: no network), in points of win share."""
        shares = []
        for players in (f"{SEAT}+f,{SEAT},{SEAT}", f"{SEAT}+f,{SEAT}+f,{SEAT}"):
            out = sh([SIM, "--players", players, "--games", games, "--seed", seed, "--field-net", net, *(["--field-net-base", base] if base else [])])
            shares.append([float(x) for x in re.findall(r"wins\s+([\d.]+)%", out)])
        lone, other = shares[0][0], shares[1][2]
        log(f"  {what}: lone trial seat {lone:.1f} (the two others {shares[0][1]:.1f} / {shares[0][2]:.1f}); "
            f"lone other seat {other:.1f} (the two trial {shares[1][0]:.1f} / {shares[1][1]:.1f}); "
            f"margin {lone - other:+.1f}, {games} games a line-up")
        return lone - other

    def sync(message):
        if a.no_git:
            return
        sh(["git", "add", SHARE, log_path], check=False)
        sh(["git", "commit", "-q", "-m", f"E100 loop {a.name}: {message}\n\nCo-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>",
            "--", SHARE, log_path], check=False)
        branch = sh(["git", "rev-parse", "--abbrev-ref", "HEAD"]).strip()  # the branch it was started on
        sh(["git", "pull", "--rebase", "-q", "--autostash", "origin", branch], check=False)
        sh(["git", "push", "-q", "origin", branch], check=False)

    state_path = work / "state.json"
    st = json.loads(state_path.read_text()) if state_path.exists() else {"gen": 0, "best": None, "seen": [], "data": []}
    setups = work / "setups.tsv"
    head = sh(["git", "rev-parse", "--short", "HEAD"], check=False).strip()
    log(f"# {a.name}: {a.hours} hours from now, build {head}, generation {st['gen']}, best {st['best'] or 'no network'}")
    if not setups.exists():
        sh([SIM, "--players", ",".join([SEAT] * 3), "--games", 1500, "--seed", seed0, "--record-battles", setups])
        log(f"setups of {len(setups.read_text().splitlines())} battles from 1,500 games")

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
        rows = work / f"g{gen}.rows"
        rows.unlink(missing_ok=True)  # --record appends
        out = sh([LAB, *TREE, "--setups", setups, "--take", "0,100000000", "--batch", a.battles, "--record", rows, "--explore", a.explore,
                  "--seed", seed0 + gen, *(["--field-net-base", st["best"]] if st["best"] else [])])
        st["data"].append(str(rows))
        log(f"generation {gen}: {out.strip().splitlines()[-1]}, leaves by {Path(st['best']).name if st['best'] else 'material'}")
        for old in st["data"][:-a.window]:
            Path(old).unlink(missing_ok=True)
        cand = work / f"g{gen}.net"
        log("  fit: " + sh([PY, "train/field_net.py", *st["data"][-a.window:], "--save", cand]).strip().splitlines()[-1])
        m = margin(cand, st["best"], a.gate, seed0 + 100 + gen, "the candidate against the best")
        log(f"generation {gen}: " + ("promoted" if m > a.ahead else "not promoted"))
        if m > a.ahead:
            had = st["best"]
            st["best"] = str(share / f"{a.name}-g{gen}.net")
            shutil.copy(cand, st["best"])
            st["seen"].append(Path(st["best"]).name)
            if had:
                margin(st["best"], None, a.gate, seed0 + 300 + gen, "the new best against the player with no network")
        st["last"] = time.time() - t
        st["gen"] += 1
        state_path.write_text(json.dumps(st))
        sync(f"generation {gen}" + (", promoted" if m > a.ahead else ""))

    log(f"# stopped after {(time.time() - start) / 3600:.1f} hours and {st['gen']} generations; best: {st['best'] or 'no network'}")
    sync("finished")


if __name__ == "__main__":
    main()
