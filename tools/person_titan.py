#!/usr/bin/env python3
"""The battles a person fought against an AI Titan's legion, from saved games, as battle_lab --setups rows.
   tools/person_titan.py OUT_PREFIX GAME.behemoth...   -> OUT_PREFIX-defend.tsv (the AI's Titan defended), OUT_PREFIX-attack.tsv
   Saves of one game repeat its battles: a battle is kept once (same move, land, legions and setup row)."""
import re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

def script(record, humans, end, rounds=2):
    """The person's maneuvers in the first rounds of the battle that ended at move `end`, as battle_lab --a-script reads them."""
    start = max((n for n in record if n < end and "Resolve the engagement" in record[n]), default=None)
    if start is None: return ""
    out, rnd = [], 1
    for n in range(start, end + 1):
        m = re.match(r"(\w+): (?:(\w+) on (\w+) to (\w+)|(\w+) to (\w+)|(Done moving))", record.get(n, ""))
        if not m or m.group(1) not in humans or rnd > rounds: continue
        if m.group(7): rnd += 1
        elif m.group(2): out.append(f"{rnd}:{m.group(2)}@{m.group(3)}>{m.group(4)}")
        else: out.append(f"{rnd}:{m.group(5)}>{m.group(6)}")
    return ",".join(out)

def battles(path):
    out = subprocess.run(["build/release/game_sim", "--battles", path, "--playouts", "-1"], capture_output=True, text=True).stdout.split("\n")
    text = open(path, errors="replace").read()
    humans = (re.search(r"^humans (.*)$", text, re.M) or [None, ""])[1].split()
    record = {int(m.group(1)): m.group(2) for m in re.finditer(r"^(\d+)\. (.*)$", text, re.M)}
    # The row's ninth field: the person's first two rounds of maneuvers (tools/titan_defence.sh with SCRIPT=1 cuts it off for --setups).
    return [(a, b + "\t" + script(record, humans, int(re.match(r"# move (\d+)", a).group(1)))) for a, b in zip(out, out[1:]) if a.startswith("# move") and b.count("\t") == 7]

seen = {}
with ThreadPoolExecutor(6) as pool:
    for rows in pool.map(battles, sys.argv[2:]):
        for a, b in rows:
            f = b.split("\t")[:8]
            ai = f[6] if "the person defender" in a else f[7]  # the side the person did not play
            if "Titan" in ai.split(): seen.setdefault((re.sub(r", margin.*", "", a), "\t".join(f)), (a, b))
for side, mark in (("defend", "the person attacker"), ("attack", "the person defender")):
    rows = [r for r in seen.values() if mark in r[0]]
    with open(f"{sys.argv[1]}-{side}.tsv", "w") as out:
        out.write(f"# Battles a person fought against an AI Titan's legion that was {side}ing (tools/person_titan.py), as battle_lab --setups reads them.\n")
        for a, b in rows: out.write(a + "\n" + b + "\n")
    print(side, len(rows))
