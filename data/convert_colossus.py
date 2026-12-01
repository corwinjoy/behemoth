#!/usr/bin/env python3
"""Generate engine/data_generated.inc from Colossus' default variant.

Usage:
    git clone https://github.com/cleka/colossus-titan
    python3 data/convert_colossus.py colossus-titan/Colossus/variants/Default

The geometry rules below (hex sides, label sides, battle hex labels, entry
hexes) restate what Colossus computes at load time in MasterBoard.java,
MasterBoardTerrain.java, BattleHex.java and HexMap.java.
"""
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "engine" / "data_generated.inc"

TERRAINS = ["Brush", "Desert", "Hills", "Jungle", "Marsh", "Mountains",
            "Plains", "Swamp", "Tower", "Tundra", "Woods"]
GATES = {"BLOCK": "Block", "ARCH": "Arch", "ARROW": "Arrow", "ARROWS": "Arrows"}
HEX_TERRAINS = ["Plains", "Tree", "Brambles", "Drift", "Volcano", "Bog", "Sand", "Tower"]
HEXSIDES = {"d": "Dune", "c": "Cliff", "s": "Slope", "w": "Wall"}
# Creature XML attribute -> HexTerrain it makes the creature native to.
NATIVE_ATTRS = {"Brambles": "Brambles", "Drift": "Drift", "Bog": "Bog",
                "Sand": "Sand", "Volcano": "Volcano"}
# Attributes that only matter to other variants; must be false here.
VARIANT_ONLY = ["Stone", "Tree", "Lake"]


def flag(el, name):
    return el.get(name).lower() == "true"


def cbool(b):
    return "true" if b else "false"


# --- creatures ---------------------------------------------------------------

def creatures(root):
    names, rows = [], []
    for c in ET.parse(root / "DefaultCre.xml").getroot().iter("creature"):
        assert not any(flag(c, a) for a in VARIANT_ONLY), c.get("name")
        native = " | ".join(f"native_bit(HexTerrain::{t})"
                            for a, t in NATIVE_ATTRS.items() if flag(c, a)) or "0"
        power = max(int(c.get("power")), 0)  # Titan is -1: power comes from score
        names.append(c.get("name"))
        rows.append(
            f'    {{"{c.get("name")}", {power}, {c.get("skill")}, {c.get("count")}, '
            f'{native}, {cbool(flag(c, "slope"))}, {cbool(flag(c, "flies"))}, '
            f'{cbool(flag(c, "rangestrikes"))}, {cbool(flag(c, "magic_missile"))}, '
            f'{cbool(flag(c, "lord"))}, {cbool(flag(c, "demilord"))}, '
            f'{cbool(flag(c, "summonable"))}}},')
    return names, rows


# --- muster trees ------------------------------------------------------------

def muster(root, creature_names):
    trees = {}
    for t in ET.parse(root / "DefaultTer.xml").getroot().iter("terrain"):
        if t.get("regular_recruit") != "True":
            continue  # Tower mustering is a rule, not a table (RULES.md 6.3)
        steps = [(r.get("name"), int(r.get("number"))) for r in t.iter("recruit")]
        assert all(n in creature_names for n, _ in steps) and len(steps) <= 4
        trees[t.get("name")] = steps
    assert sorted(trees) == sorted(t for t in TERRAINS if t != "Tower")
    rows = []
    for name in TERRAINS:
        steps = trees.get(name, [])
        body = ", ".join(f"{{Creature::{n}, {k}}}" for n, k in steps)
        rows.append(f"    {{{len(steps)}, {{{body}}}}},  // {name}")
    return rows


# --- masterboard -------------------------------------------------------------

def masterboard(root):
    board = ET.parse(root / "DefaultMap.xml").getroot()
    width, height = int(board.get("width")), int(board.get("height"))
    hexes = sorted(board.iter("hex"), key=lambda h: int(h.get("label")))
    index = {h.get("label"): i for i, h in enumerate(hexes)}
    pos = {h.get("label"): (int(h.get("xpos")), int(h.get("ypos"))) for h in hexes}
    at = {p: label for label, p in pos.items()}
    assert len(at) == len(hexes)

    # Lands are triangles in a grid; parity says which ones point down.
    parity = next(1 - ((x + y) & 1) for x in range(width) for y in range(height - 1)
                  if (x, y) in at and (x, y + 1) in at)

    def inverted(x, y):
        return ((x + y) & 1) == parity

    def side_towards(x, y, dest):
        dx, dy = pos[dest]
        if dx == x:
            assert abs(dy - y) == 1
            return 0 if dy == y - 1 else 3
        assert dy == y and abs(dx - x) == 1
        odd = (x + y + parity) & 1
        return 2 - odd if dx == x + 1 else 4 + odd

    def label_side(x, y):
        # The side the land's number is printed on: it fixes how the
        # battleland is oriented relative to the masterboard.
        dx = x - (width - 1) / 2.0
        dy = (y - (height - 1) / 2.0) * width / height
        ratio = dx * 99999999 if dy == 0 else dx / dy
        inv = inverted(x, y)
        if abs(ratio) < 0.6:
            return 3 if inv else 0
        if (dx >= 0) == (dy >= 0):
            return 5 if inv else 2
        return 1 if inv else 4

    exits = {h.get("label"): ["None"] * 6 for h in hexes}
    neighbor = {h.get("label"): [-1] * 6 for h in hexes}
    for h in hexes:
        label = h.get("label")
        x, y = pos[label]
        for e in h.iter("exit"):
            dest = e.get("label")
            k = side_towards(x, y, dest)
            assert exits[label][k] == "None"
            exits[label][k] = GATES[e.get("type")]
            neighbor[label][k] = index[dest]
            neighbor[dest][(k + 3) % 6] = index[label]

    rows = []
    for h in hexes:
        label = h.get("label")
        x, y = pos[label]
        assert h.get("terrain") in TERRAINS
        nb = ", ".join(f"{n}" for n in neighbor[label])
        ex = ", ".join(f"Gate::{g}" for g in exits[label])
        rows.append(f"    {{{label}, Terrain::{h.get('terrain')}, {label_side(x, y)}, "
                    f"{x}, {y}, {{{nb}}}, {{{ex}}}}},")
    return rows


# --- battlelands -------------------------------------------------------------

VISIBLE = [[0, 0, 1, 1, 1, 0],   # VISIBLE[x][y]
           [0, 1, 1, 1, 1, 0],
           [0, 1, 1, 1, 1, 1],
           [1, 1, 1, 1, 1, 1],
           [0, 1, 1, 1, 1, 1],
           [0, 1, 1, 1, 1, 0]]
CELLS = [(x, y) for x in range(6) for y in range(6) if VISIBLE[x][y]]
HEX_INDEX = {c: i for i, c in enumerate(CELLS)}
# Entry hexes per entry side, as (x, y); from MasterBoardTerrain.setupEntrances.
ENTRY = [[(3, 0), (4, 1), (5, 1)],
         [(5, 1), (5, 2), (5, 3), (5, 4)],
         [(5, 4), (4, 5), (3, 5)],
         [(3, 5), (2, 5), (1, 4), (0, 4)],
         [(0, 4), (0, 3), (0, 2)],
         [(0, 2), (1, 1), (2, 1), (3, 0)]]


def hex_label(x, y):
    return "ABCDEF"[x] + str(6 - y - abs(int((x - 3) / 2)))


def hex_neighbor(x, y, k):
    nx, ny = [(x, y - 1), (x + 1, y - ((x + 1) & 1)), (x + 1, y + (x & 1)),
              (x, y + 1), (x - 1, y + (x & 1)), (x - 1, y - ((x + 1) & 1))][k]
    return HEX_INDEX.get((nx, ny), -1)


def battlelands(root):
    labels = {hex_label(x, y): HEX_INDEX[(x, y)] for x, y in CELLS}
    assert len(labels) == 27
    out, tower_start = [], None
    for name in TERRAINS:
        bm = ET.parse(root / "Battlelands" / f"{name}.xml").getroot()
        terrain = ["Plains"] * 27
        elevation = [0] * 27
        sides = [["None"] * 6 for _ in range(27)]
        for h in bm.iter("battlehex"):
            i = HEX_INDEX[(int(h.get("x")), int(h.get("y")))]
            assert h.get("terrain") in HEX_TERRAINS, h.get("terrain")
            terrain[i] = h.get("terrain")
            elevation[i] = int(h.get("elevation"))
            for b in h.iter("border"):
                sides[i][int(b.get("number"))] = HEXSIDES[b.get("type")]
        if bm.get("tower") == "True":
            tower_start = [labels[r.get("label")] for r in bm.iter("battlehexref")]
        out.append(f"    {{  // {name}")
        out.append("        {" + ", ".join(f"HexTerrain::{t}" for t in terrain) + "},")
        out.append("        {" + ", ".join(map(str, elevation)) + "},")
        out.append("        {")
        for s in sides:
            out.append("            {" + ", ".join(f"Hexside::{v}" for v in s) + "},")
        out.append("        },")
        out.append("    },")
    geometry = [
        "inline constexpr std::array<const char*, kBattleHexCount> kBattleHexLabel = {",
        "    " + ", ".join(f'"{hex_label(x, y)}"' for x, y in CELLS) + ",",
        "};",
        "",
        "// Column x and row y of each hex; odd columns sit half a row lower.",
        "inline constexpr std::array<std::array<std::int8_t, 2>, kBattleHexCount> kBattleHexXY = {{",
        "    " + ", ".join(f"{{{x}, {y}}}" for x, y in CELLS) + ",",
        "}};",
        "",
        "// Neighbour hex across side 0..5 (0 = up, then clockwise), or -1.",
        "inline constexpr std::array<std::array<std::int8_t, 6>, kBattleHexCount> "
        "kBattleHexNeighbor = {{",
        *("    {" + ", ".join(str(hex_neighbor(x, y, k)) for k in range(6)) + "},"
          for x, y in CELLS),
        "}};",
        "",
        "// Hexes a creature may enter on, per EntrySide; -1 pads the 3-hex sides.",
        "inline constexpr std::array<std::array<std::int8_t, 4>, 6> kEntryHexes = {{",
        *("    {" + ", ".join(str(HEX_INDEX[c]) for c in e) + (", -1" if len(e) == 3 else "")
          + "}," for e in ENTRY),
        "}};",
        "",
        "// Where the defender deploys in the Tower battleland.",
        f"inline constexpr std::array<std::int8_t, {len(tower_start)}> kTowerStartHexes = {{",
        "    " + ", ".join(map(str, tower_start)) + ",",
        "};",
    ]
    return out, geometry


def main():
    root = Path(sys.argv[1])
    names, creature_rows = creatures(root)
    lands = masterboard(root)
    maps, geometry = battlelands(root)
    lines = [
        "// GENERATED by data/convert_colossus.py - do not edit.",
        "// Source: Colossus default variant (https://github.com/cleka/colossus-titan), GPLv2.",
        "// Included from engine/data.h, inside namespace bh.",
        "",
        "enum class Creature : std::uint8_t {",
        "    " + ", ".join(names) + ",",
        "};",
        f"inline constexpr int kCreatureCount = {len(names)};",
        "",
        "inline constexpr std::array<CreatureInfo, kCreatureCount> kCreatures = {{",
        *creature_rows,
        "}};",
        "",
        "// Indexed by Terrain. Tower is empty: see RULES.md 6.3.",
        "inline constexpr std::array<MusterTree, kTerrainCount> kMusterTrees = {{",
        *muster(root, names),
        "}};",
        "",
        f"inline constexpr int kLandCount = {len(lands)};",
        "inline constexpr std::array<Land, kLandCount> kLands = {{",
        *lands,
        "}};",
        "",
        *geometry,
        "",
        "// Indexed by Terrain.",
        "inline constexpr std::array<Battleland, kTerrainCount> kBattlelands = {{",
        *maps,
        "}};",
        "",
    ]
    OUT.write_text("\n".join(lines))
    print(f"wrote {OUT}")


if __name__ == "__main__":
    main()
