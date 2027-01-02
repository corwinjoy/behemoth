#!/usr/bin/env python3
"""The battles a person fought against an AI Titan's legion, from saved games, as battle_lab --setups rows.
   tools/person_titan.py OUT_PREFIX GAME.behemoth...   -> OUT_PREFIX-defend.tsv (the AI's Titan defended), OUT_PREFIX-attack.tsv
   Saves of one game repeat its battles: a battle is kept once (same move, land, legions and setup row)."""
import re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

def battles(path):
    out = subprocess.run(["build/release/game_sim", "--battles", path, "--playouts", "-1"], capture_output=True, text=True).stdout.split("\n")
    return [(a, b) for a, b in zip(out, out[1:]) if a.startswith("# move") and b.count("\t") == 7]

seen = {}
with ThreadPoolExecutor(6) as pool:
    for rows in pool.map(battles, sys.argv[2:]):
        for a, b in rows:
            f = b.split("\t")
            ai = f[6] if "the person defender" in a else f[7]  # the side the person did not play
            if "Titan" in ai.split(): seen.setdefault((re.sub(r", margin.*", "", a), b), (a, b))
for side, mark in (("defend", "the person attacker"), ("attack", "the person defender")):
    rows = [r for r in seen.values() if mark in r[0]]
    with open(f"{sys.argv[1]}-{side}.tsv", "w") as out:
        out.write(f"# Battles a person fought against an AI Titan's legion that was {side}ing (tools/person_titan.py), as battle_lab --setups reads them.\n")
        for a, b in rows: out.write(a + "\n" + b + "\n")
    print(side, len(rows))
