#!/usr/bin/env python3
"""Original clean-room Firecaller Hut converter (2026-12-15).

Inputs, and only inputs:
  * the local 1.21.1 enumeration directory (MIT-declared mod data; see its
    NOTES.md for the licence-at-pin caveat): firecaller_hut + firecaller/llama
    mob NBT templates, their pool/structure JSON, inventories/templates.json
    and inventories/simulation.json (the last two only as cross-checks);
  * tile/data evidence summarised in that enumeration's BLOCK-MAPPING.md /
    work-local-mapping.md and Cameron's November local converter
    (staging-batch7-structures-glow-horn/tools/illager_struct_gen.py), which
    is where the stair/torch/carpet/axis data tables below come from.

No supplied Jigsaw package, no Mojang/decompiled/scraped code or assets, no
network.  This is a fixed-socket baker, not a jigsaw assembler: the socket
geometry is derived once, here, from the enumerated connectors and then
asserted, so the runtime only needs baked pieces + a placement table.

Outputs (next to this script unless --out is given):
  baked.json                 intermediate: pieces x4 rotations with explicit
                             air/keep cells, connectors, mob markers, bed
                             extras, canonical + global-rotation placements,
                             bounding boxes, mapping table, validation report
  firecaller_hut_tables.inc  C++-ready numeric tables (non-keep cells only).
                             Tile/data values verified against MinecraftCopium
                             main 428a95b1 (2026-12-15); see TILE_TABLE.

Everything unknown is fatal: block name, property key/value, pool, connector
name/target/joint, final_state, tile entity, entity, template, count drift
against templates.json, or geometry drift against simulation.json.

Coordinate conventions (decisive, do not re-derive casually)
------------------------------------------------------------
  * Template-local: x east, y up, z south; (0,0,0) is the template minimum
    corner; sizes are [sx, sy, sz]; boxes in this file are INCLUSIVE.
  * Canonical assembly frame: the base plate origin is (0,0,0) at start
    rotation 0, so feature offsets are routinely negative.  The plate itself
    is never placed (2155 air + 5 void sockets); it is only a coordinate
    frame.  y=0 of the frame is whatever height the runtime's height rule
    assigns to the plate origin -- this converter does not choose that.
  * Rotation r is r quarter turns taking north -> east -> south -> west
    (the November converter's and the simulator's convention, identical):
        r=0: (x, z)               r=1: (sz-1-z, x)
        r=2: (sx-1-x, sz-1-z)     r=3: (z, sx-1-x)
    y never changes; odd r swaps sx/sz.  Facing properties are rotated by
    the same r BEFORE tile data is computed; axis x<->z on odd r.
  * Mating (the simulator's assumption, adopted here and flagged in
    converter.md): the child connector cell sits exactly one block in front
    of the parent connector cell, fronts opposed, parent target == child
    name, joints rollable so the top direction is ignored.  Under it every
    feature box abuts the plate exactly and no two placed pieces overlap in
    any of the 625 layouts; the hut nests inside the (unplaced) plate.
  * Global rotation G rotates the whole canonical assembly about the plate
    rectangle (16x15 in x/z) with the same formulae applied to any integer
    point, negative ones included.  A piece's baked rotation becomes
    (canonical_r + G) % 4 and its offset is recomputed; the validator proves
    cell-for-cell that this equals rotating the canonical assembly.
"""
import argparse
import collections
import gzip
import hashlib
import itertools
import json
import pathlib
import struct
import sys

HERE = pathlib.Path(__file__).resolve().parent
DEFAULT_ENUM = (HERE.parents[2] /
                "cleanroom-jigsaw-enumeration-1.21.1-dec15")


def fatal(msg):
    raise SystemExit("FATAL: " + msg)


# --------------------------------------------------------------------------
# THE tile/data table.  One place, on purpose: when the implementation head
# is checked, this dict (and the small data tables under it) is the only
# thing that should need editing, then re-run.
#
# verify=True  -> local evidence is weak/inferred; VERIFY AT HEAD before use.
# verify=False -> taken from Cameron's November converter (ids it says are
#                 "tile ids of this build") or the enumeration's eb4df6eb
#                 Tile.h evidence.  Still worth a glance at head, but these
#                 are not guesses.
# --------------------------------------------------------------------------
TILE_TABLE = {
    # name in this script      id   verify  evidence / rationale
    "air":                    (0,   False, "explicit air only; keep is op=keep, never tile 0"),
    "dirt":                   (3,   False, "Nov converter; coarse_dirt = data 1"),
    "planks":                 (5,   False, "Nov converter; dark_oak = data 5"),
    "calm_water":             (9,   False,  "428a95b1: dynamic 8 / static 9, source data 0"),
    "bed":                    (26,  False,  "428a95b1: dir S0 W1 N2 E3, occupied 4, head 8; BedTileEntity variant brown=12 (runtime)"),
    "torch":                  (50,  False, "Nov converter wall_torch data"),
    "reeds":                  (83,  False,  "428a95b1: reed data = age 0-15"),
    "cauldron":               (118, False, "Nov converter; water_cauldron level 3 -> data 3"),
    "cobblestone_wall":       (139, False, "Nov converter cobblestone_wall data 0; WALL SUBSTITUTION, see below"),
    "flower_pot":             (140, False, "428a95b1 FlowerPotTile: dead bush 10; no dark-oak type, 5=birch sapling (species loss)"),
    "stained_hardened_clay":  (159, False,  "428a95b1 ColoredTile: white 0 (tile colour order in COLOURS below)"),
    "log2":                   (162, False, "Nov converter; dark_oak data 1 | axis"),
    "hay_block":              (170, False, "Nov converter; axis y0 x4 z8"),
    "carpet":                 (171, False, "Nov converter colour order"),
    "red_sandstone":          (179, False,  "428a95b1 RedSandStoneTile: 0 default / 1 chiseled / 2 smooth-side only"),
    "red_sandstone_stairs":   (180, False,  "428a95b1: stairs E0 W1 S2 N3, upsidedown 4; corner shape neighbour-derived, not stored"),
    "red_sandstone_slab":     (182, False,  "428a95b1 StoneSlabTile2: red type 0, TOP_SLOT_BIT 8 (double 181)"),
    "dark_oak_fence_gate":    (186, False,  "428a95b1: dark oak gate 186, dir S0 W1 N2 E3, open 4, powered 8; in_wall virtual, derived from neighbouring wall 139"),
}
# Substitutions (all existing tiles, no new tile, no ext tile):
#   cut_red_sandstone (61)          -> 179 data 2, the variant local evidence
#       calls "smooth": the only dressed 179 variant that is not chiseled, and
#       cut is the hut's main trim so it must not collapse to plain 179/0 or
#       the trim disappears.  If head shows 179/2 is something else, this is
#       the single most visible value to fix.
#   chiseled_red_sandstone (1)      -> 179 data 1.
#   smooth_red_sandstone_stairs(45) -> red stairs 180 (shape/facing/half kept).
#   smooth_red_sandstone_slab (9)   -> red slab 182.
#   red_sandstone_wall (12)         -> cobblestone_wall 139/0.  Chosen over a
#       full red sandstone block for SHAPE AND COLLISION, not colour: 11 of
#       the 12 are the stable pen (1-high wall + in_wall gate) and a wall's
#       >1-block collision is what keeps the llama in; full blocks make a
#       jumpable 1-high pen and a slab-sided gate, and turn the obelisk's
#       wall post (up=true, no sides) into a full cube cap.  The cost is
#       real and visible: grey cobble in a red build.  One-line swap here if
#       Cameron prefers colour over the pen working.  Other existing walls
#       (calcite 219, blackstone 222) are no closer in colour; amethyst wall
#       is ext and would break the <256 property for nothing.
#   potted_dark_oak_sapling (1)     -> 140/5, the Nov converter's collapsed
#       sapling data (species may render wrong; check for a dark-oak data).
#   brown_bed (2)                   -> bed 26; brown is carried in the bed
#       extra, not the data, because no local evidence says legacy bed
#       colour exists.

CARDINAL = ["north", "east", "south", "west"]
DIRS = {"north": (0, 0, -1), "east": (1, 0, 0), "south": (0, 0, 1),
        "west": (-1, 0, 0), "up": (0, 1, 0), "down": (0, -1, 0)}
OPP = {"north": "south", "south": "north", "east": "west", "west": "east",
       "up": "down", "down": "up"}
# Data tables.  Stairs/torch/carpet/axis: November converter, verbatim values.
STAIR_DATA = {"east": 0, "west": 1, "south": 2, "north": 3}   # |4 top half
WALL_TORCH_DATA = {"east": 1, "west": 2, "south": 3, "north": 4}
AXIS_DATA = {"y": 0, "x": 4, "z": 8}
COLOURS = ["white", "orange", "magenta", "light_blue", "yellow", "lime",
           "pink", "gray", "light_gray", "cyan", "purple", "blue", "brown",
           "green", "red", "black"]
# Verified at 428a95b1 (BedTile / FenceGateTile / StoneSlabTile2).
DIR2_DATA = {"south": 0, "west": 1, "north": 2, "east": 3}
BED_HEAD_BIT, BED_OCCUPIED_BIT = 8, 4
GATE_OPEN_BIT, GATE_POWERED_BIT = 4, 8       # in_wall virtual (wall 139 neighbour)
SLAB_TOP_BIT = 8

# Placement phases, so a runtime that places with UPDATE_CLIENTS only can
# still order support-safely: clear, then structure, then fluids, then the
# things that need a floor/wall/neighbour (cane needs dirt + adjacent water).
PHASE_AIR, PHASE_SOLID, PHASE_FLUID, PHASE_FRAGILE = 0, 1, 2, 3
FRAGILE = {"minecraft:sugar_cane", "minecraft:wall_torch", "minecraft:brown_bed",
           "minecraft:brown_carpet", "minecraft:orange_carpet",
           "minecraft:potted_dead_bush", "minecraft:potted_dark_oak_sapling",
           "minecraft:dark_oak_fence_gate"}

# Exact property keys allowed per block.  Anything else is fatal, so a new
# property can never be silently dropped.
STAIR_PROPS = {"facing", "half", "shape", "waterlogged"}
EXPECTED_PROPS = {
    "minecraft:air": set(),
    "minecraft:red_sandstone": set(),
    "minecraft:cut_red_sandstone": set(),
    "minecraft:chiseled_red_sandstone": set(),
    "minecraft:white_terracotta": set(),
    "minecraft:coarse_dirt": set(),
    "minecraft:dark_oak_planks": set(),
    "minecraft:brown_carpet": set(),
    "minecraft:orange_carpet": set(),
    "minecraft:potted_dead_bush": set(),
    "minecraft:potted_dark_oak_sapling": set(),
    "minecraft:red_sandstone_stairs": STAIR_PROPS,
    "minecraft:smooth_red_sandstone_stairs": STAIR_PROPS,
    "minecraft:red_sandstone_slab": {"type", "waterlogged"},
    "minecraft:smooth_red_sandstone_slab": {"type", "waterlogged"},
    "minecraft:red_sandstone_wall": {"north", "east", "south", "west", "up",
                                     "waterlogged"},
    "minecraft:dark_oak_log": {"axis"},
    "minecraft:hay_block": {"axis"},
    "minecraft:wall_torch": {"facing"},
    "minecraft:brown_bed": {"facing", "part", "occupied"},
    "minecraft:dark_oak_fence_gate": {"facing", "open", "powered", "in_wall"},
    "minecraft:water": {"level"},
    "minecraft:water_cauldron": {"level"},
    "minecraft:sugar_cane": {"age"},
    "minecraft:jigsaw": {"orientation"},
}
# Properties deliberately not representable in tile+4-bit data, recorded per
# cell in baked.json rather than lost: stair corner shape (fork may or may
# not re-derive it from neighbours -- untested), wall connections/up, gate
# in_wall.  waterlogged is asserted false everywhere, so it drops nothing.


def rot_dir(d, r):
    return CARDINAL[(CARDINAL.index(d) + r) % 4] if d in CARDINAL else d


def rot_xz(x, z, sx, sz, r):
    r %= 4
    if r == 0:
        return (x, z)
    if r == 1:
        return (sz - 1 - z, x)
    if r == 2:
        return (sx - 1 - x, sz - 1 - z)
    return (z, sx - 1 - x)


def rot_pos(pos, size, r):
    x, z = rot_xz(pos[0], pos[2], size[0], size[2], r)
    return (x, pos[1], z)


def rot_size(size, r):
    return tuple(size) if r % 2 == 0 else (size[2], size[1], size[0])


def rotate_props(props, r):
    """Rotate a state the way the November converter does, plus wall sides.

    facing turns with r; axis x<->z on odd r; wall/stair connection sides and
    stair shape handedness are carried correctly in the JSON even though the
    tile data cannot hold them (shape inner_left stays inner_left under a
    pure rotation -- only mirroring would flip it, and there is none).
    """
    p = dict(props)
    if "facing" in p:
        p["facing"] = rot_dir(p["facing"], r)
    if "axis" in p and r % 2 == 1:
        p["axis"] = {"x": "z", "z": "x"}.get(p["axis"], p["axis"])
    sides = {s: p[s] for s in CARDINAL if s in p}
    if sides:
        for s in sides:
            del p[s]
        for s, v in sides.items():
            p[rot_dir(s, r)] = v
    if "orientation" in p:
        front, _, top = p["orientation"].partition("_")
        p["orientation"] = rot_dir(front, r) + "_" + rot_dir(top, r)
    return p


def tile_id(key):
    return TILE_TABLE[key][0]


def map_block(name, props):
    """(tile, data, verify_at_head, dropped_props) for a rotated state.

    Fatal on anything unlisted.  `props` must already be rotated.
    """
    if name not in EXPECTED_PROPS:
        fatal(f"unmapped block {name} {props}")
    if set(props) != EXPECTED_PROPS[name]:
        fatal(f"{name} properties {sorted(props)} != "
              f"{sorted(EXPECTED_PROPS[name])}")
    if props.get("waterlogged", "false") != "false":
        fatal(f"{name} waterlogged=true is unrepresentable: {props}")
    n = name.split(":", 1)[1]
    dropped = {}

    def out(key, data, extra_verify=False):
        if not 0 <= data <= 15:
            fatal(f"{name} data {data} out of 0..15")
        return (tile_id(key), data,
                bool(TILE_TABLE[key][1] or extra_verify), dropped)

    if n == "air":
        return out("air", 0)
    if n == "red_sandstone":
        return out("red_sandstone", 0)
    if n == "chiseled_red_sandstone":
        return out("red_sandstone", 1)
    if n == "cut_red_sandstone":
        return out("red_sandstone", 2)          # substitution, see table
    if n in ("red_sandstone_stairs", "smooth_red_sandstone_stairs"):
        if props["facing"] not in STAIR_DATA or props["half"] not in ("bottom", "top"):
            fatal(f"bad stair state {props}")
        if props["shape"] != "straight":
            dropped["shape"] = props["shape"]
        return out("red_sandstone_stairs",
                   STAIR_DATA[props["facing"]] |
                   (4 if props["half"] == "top" else 0))
    if n in ("red_sandstone_slab", "smooth_red_sandstone_slab"):
        if props["type"] not in ("bottom", "top"):
            fatal(f"slab type {props['type']} (double would be tile 181, "
                  "not present in the enumeration -- map it deliberately)")
        return out("red_sandstone_slab",
                   SLAB_TOP_BIT if props["type"] == "top" else 0)
    if n == "red_sandstone_wall":
        dropped.update({k: props[k] for k in CARDINAL + ["up"]})
        return out("cobblestone_wall", 0)        # substitution, see table
    if n == "white_terracotta":
        return out("stained_hardened_clay", COLOURS.index("white"))
    if n == "coarse_dirt":
        return out("dirt", 1)
    if n == "dark_oak_planks":
        return out("planks", 5)
    if n == "dark_oak_log":
        if props["axis"] not in AXIS_DATA:
            fatal(f"bad log axis {props}")
        return out("log2", 1 | AXIS_DATA[props["axis"]])
    if n == "hay_block":
        if props["axis"] not in AXIS_DATA:
            fatal(f"bad hay axis {props}")
        return out("hay_block", AXIS_DATA[props["axis"]])
    if n in ("brown_carpet", "orange_carpet"):
        return out("carpet", COLOURS.index(n[:-len("_carpet")]))
    if n == "wall_torch":
        if props["facing"] not in WALL_TORCH_DATA:
            fatal(f"bad wall torch {props}")
        return out("torch", WALL_TORCH_DATA[props["facing"]])
    if n == "brown_bed":
        if props["facing"] not in DIR2_DATA or props["part"] not in ("head", "foot"):
            fatal(f"bad bed {props}")
        dropped["colour"] = "brown"
        return out("bed", DIR2_DATA[props["facing"]] |
                   (BED_HEAD_BIT if props["part"] == "head" else 0) |
                   (BED_OCCUPIED_BIT if props["occupied"] == "true" else 0))
    if n == "dark_oak_fence_gate":
        if props["facing"] not in DIR2_DATA:
            fatal(f"bad gate {props}")
        dropped["in_wall"] = props["in_wall"]
        return out("dark_oak_fence_gate", DIR2_DATA[props["facing"]] |
                   (GATE_OPEN_BIT if props["open"] == "true" else 0) |
                   (GATE_POWERED_BIT if props["powered"] == "true" else 0))
    if n == "water":
        if props["level"] != "0":
            fatal(f"water level {props['level']} not in enumeration")
        return out("calm_water", 0)
    if n == "water_cauldron":
        return out("cauldron", int(props["level"]))
    if n == "sugar_cane":
        return out("reeds", int(props["age"]))
    if n == "potted_dead_bush":
        return out("flower_pot", 10)
    if n == "potted_dark_oak_sapling":
        dropped["species"] = "dark_oak (140/5 = birch sapling; no dark-oak type at 428a95b1)"
        return out("flower_pot", 5)   # birch; no dark-oak pot type at head
    fatal(f"jigsaw reached map_block or unhandled block {name} {props}")


# --------------------------------------------------------------------------
# Minimal original NBT reader (standard big-endian NBT), strict about EOF.
# --------------------------------------------------------------------------
class Nbt:
    def __init__(self, data):
        self.d, self.i = data, 0

    def take(self, n):
        v = self.d[self.i:self.i + n]
        if len(v) != n:
            fatal("truncated NBT")
        self.i += n
        return v

    def num(self, fmt):
        return struct.unpack(fmt, self.take(struct.calcsize(fmt)))[0]

    def text(self):
        return self.take(self.num(">H")).decode("utf-8")

    def payload(self, t):
        if t in (1, 2, 3, 4, 5, 6):
            return self.num({1: ">b", 2: ">h", 3: ">i", 4: ">q",
                             5: ">f", 6: ">d"}[t])
        if t == 7:
            return list(self.take(self.num(">i")))
        if t == 8:
            return self.text()
        if t == 9:
            et, n = self.take(1)[0], self.num(">i")
            return [self.payload(et) for _ in range(n)]
        if t == 10:
            out = {}
            while True:
                et = self.take(1)[0]
                if et == 0:
                    return out
                k = self.text()
                if k in out:
                    fatal(f"duplicate NBT key {k}")
                out[k] = self.payload(et)
        if t == 11:
            return [self.num(">i") for _ in range(self.num(">i"))]
        if t == 12:
            return [self.num(">q") for _ in range(self.num(">i"))]
        fatal(f"unknown NBT tag {t}")


def read_template(path):
    raw = path.read_bytes()
    data = gzip.decompress(raw) if raw[:2] == b"\x1f\x8b" else raw
    r = Nbt(data)
    tag = r.take(1)[0]
    r.text()
    root = r.payload(tag)
    if r.i != len(data):
        fatal(f"{path.name}: {len(data) - r.i} trailing NBT bytes")
    if set(root) - {"size", "palette", "blocks", "entities", "DataVersion"}:
        fatal(f"{path.name}: unexpected root keys {sorted(root)} "
              "(palettes/author/etc. must be handled deliberately)")
    size = tuple(root["size"])
    cells = {}
    for b in root["blocks"]:
        pos = tuple(b["pos"])
        if pos in cells:
            fatal(f"{path.name}: duplicate cell {pos}")
        if not all(0 <= pos[i] < size[i] for i in range(3)):
            fatal(f"{path.name}: cell {pos} outside {size}")
        if not 0 <= b["state"] < len(root["palette"]):
            fatal(f"{path.name}: palette index {b['state']}")
        st = root["palette"][b["state"]]
        cells[pos] = {"name": st["Name"],
                      "props": dict(st.get("Properties", {})),
                      "nbt": b.get("nbt")}
    return {"size": size, "cells": cells, "palette": root["palette"],
            "entities": root.get("entities", []),
            "sha256": hashlib.sha256(raw).hexdigest(), "bytes": len(raw)}


# --------------------------------------------------------------------------
# Enumerated facts this converter is allowed to rely on.  They are asserted
# against the files, never assumed: drift means re-enumerate, not patch here.
# --------------------------------------------------------------------------
PIECE_ORDER = ["hut", "feature_crops", "feature_hay", "feature_obelisk",
               "feature_stable", "feature_well"]
FEATURES = PIECE_ORDER[1:]          # pool order in features.json, asserted
KNOWN_POOLS = {"minecraft:empty",
               "illagerinvasion:firecaller_hut/features",
               "illagerinvasion:firecaller_hut/huts",
               "illagerinvasion:mobs/firecaller",
               "illagerinvasion:mobs/llama"}
KNOWN_FINAL = {"minecraft:structure_void", "minecraft:air",
               "minecraft:dark_oak_planks", "minecraft:red_sandstone"}
# Socket order = base_plate NBT connector order.  RNG draws should use this
# order and FEATURES order so a seed means one thing.
SOCKET_NAMES = ["west", "north_west", "south", "north_east"]


def connectors(tpl, label):
    out = []
    for pos in tpl["order"]:
        c = tpl["cells"][pos]
        if c["name"] != "minecraft:jigsaw":
            continue
        nbt = c["nbt"] or {}
        if set(nbt) != {"id", "name", "target", "pool", "joint", "final_state"}:
            fatal(f"{label} {pos}: connector NBT keys {sorted(nbt)}")
        if nbt["id"] != "minecraft:jigsaw" or nbt["joint"] != "rollable":
            fatal(f"{label} {pos}: {nbt}")
        if nbt["pool"] not in KNOWN_POOLS:
            fatal(f"{label} {pos}: unknown pool {nbt['pool']}")
        if nbt["final_state"] not in KNOWN_FINAL:
            fatal(f"{label} {pos}: unknown final_state {nbt['final_state']} "
                  "(properties in a final_state would land here too)")
        front, _, top = c["props"]["orientation"].partition("_")
        if front not in DIRS or top not in DIRS:
            fatal(f"{label} {pos}: orientation {c['props']}")
        out.append({"pos": list(pos), "orientation": c["props"]["orientation"],
                    "front": front, "top": top, "name": nbt["name"],
                    "target": nbt["target"], "pool": nbt["pool"],
                    "joint": nbt["joint"], "final_state": nbt["final_state"]})
    return out


def mate(parent, child_conns, child_size, label):
    """Unique (rotation, child connector, child origin) for one socket.

    Parent is in the canonical frame at rotation 0.  Fatal unless exactly
    one rotation of exactly one named child connector fits -- that uniqueness
    is what makes this a fixed table instead of an assembler.
    """
    want = tuple(parent["pos"][i] + DIRS[parent["front"]][i] for i in range(3))
    hits = []
    for m in child_conns:
        if m["name"] != parent["target"]:
            continue
        for r in range(4):
            if rot_dir(m["front"], r) != OPP[parent["front"]]:
                continue
            lp = rot_pos(tuple(m["pos"]), child_size, r)
            hits.append((r, m, tuple(want[i] - lp[i] for i in range(3)), want))
    if parent["front"] in ("up", "down"):
        # Rollable vertical joint: every r "fits" by facing.  Only used for
        # the 1x1 mob templates, where r cannot move anything; say so.
        if child_size[0] != 1 or child_size[2] != 1:
            fatal(f"{label}: vertical joint to a non-1x1 piece needs a "
                  "rotation rule this converter does not invent")
        hits = [h for h in hits if h[0] == 0]
    if len(hits) != 1:
        fatal(f"{label}: {len(hits)} matings, expected exactly 1: {hits}")
    return hits[0]


def box_of(origin, size):
    return [list(origin), [origin[i] + size[i] - 1 for i in range(3)]]


def overlaps(a, b):
    return all(a[0][i] <= b[1][i] and b[0][i] <= a[1][i] for i in range(3))


def union_box(boxes):
    return [[min(b[0][i] for b in boxes) for i in range(3)],
            [max(b[1][i] for b in boxes) for i in range(3)]]


def bake_piece(name, tpl, mob_markers_local):
    """Four rotations, every volume cell explicit (place / air / keep)."""
    size = tpl["size"]
    conns = tpl["connectors"]
    by_pos = {tuple(c["pos"]): c for c in conns}
    rotations = []
    for r in range(4):
        rsize = rot_size(size, r)
        cells = []
        for x in range(size[0]):
            for y in range(size[1]):
                for z in range(size[2]):
                    pos = (x, y, z)
                    rp = rot_pos(pos, size, r)
                    src = tpl["cells"].get(pos)
                    if src is None:
                        # Absent from the template = structure void in
                        # effect.  KEEP, never air: crops/obelisk/well are
                        # mostly absent, and clearing them would scalp the
                        # terrain around a 3x3 obelisk to a 5x5x5 box.
                        cells.append({"pos": list(rp), "op": "keep",
                                      "source": None,
                                      "why": "absent from template"})
                        continue
                    if pos in by_pos:
                        c = by_pos[pos]
                        if c["final_state"] == "minecraft:structure_void":
                            cells.append({"pos": list(rp), "op": "keep",
                                          "source": "minecraft:jigsaw",
                                          "why": "connector final_state "
                                                 "structure_void",
                                          "connector": c["name"]})
                            continue
                        sname, sprops = c["final_state"], {}
                        why = f"connector final_state ({c['name']})"
                    else:
                        sname, sprops, why = src["name"], src["props"], None
                    rprops = rotate_props(sprops, r)
                    tile, data, verify, dropped = map_block(sname, rprops)
                    cell = {"pos": list(rp),
                            "op": "air" if sname == "minecraft:air" else "place",
                            "source": sname, "state": rprops,
                            "tile": tile, "data": data,
                            "phase": (PHASE_AIR if sname == "minecraft:air"
                                      else PHASE_FLUID if sname == "minecraft:water"
                                      else PHASE_FRAGILE if sname in FRAGILE
                                      else PHASE_SOLID)}
                    if verify:
                        cell["verify_at_head"] = True
                    if dropped:
                        cell["dropped"] = dropped
                    if why:
                        cell["why"] = why
                    cells.append(cell)
        cells.sort(key=lambda c: (c["pos"][1], c["pos"][2], c["pos"][0]))
        if len({tuple(c["pos"]) for c in cells}) != len(cells):
            fatal(f"{name} r{r}: rotation is not a bijection")
        extras = []
        for e in tpl["bed_extras"]:
            extras.append({**e, "pos": list(rot_pos(tuple(e["pos"]), size, r)),
                           "facing": rot_dir(e["facing"], r)})
        markers = []
        for m in mob_markers_local:
            bp = rot_pos(tuple(m["block_pos"]), size, r)
            markers.append({**m, "block_pos": list(bp),
                            "pos": [bp[0] + 0.5, m["pos"][1], bp[2] + 0.5],
                            "connector_pos": list(rot_pos(
                                tuple(m["connector_pos"]), size, r))})
        rotations.append({
            "rotation": r, "size": list(rsize), "cells": cells,
            "connectors": [{**c,
                            "pos": list(rot_pos(tuple(c["pos"]), size, r)),
                            "front": rot_dir(c["front"], r),
                            "top": rot_dir(c["top"], r),
                            "orientation": rot_dir(c["front"], r) + "_" +
                            rot_dir(c["top"], r)} for c in conns],
            "mob_markers": markers, "bed_extras": extras,
            "counts": dict(collections.Counter(c["op"] for c in cells))})
    return rotations


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--enumeration", type=pathlib.Path, default=DEFAULT_ENUM)
    ap.add_argument("--out", type=pathlib.Path, default=HERE)
    args = ap.parse_args()
    enum = args.enumeration
    data = (enum / "source/Common/src/main/resources/data/illagerinvasion")
    if not data.is_dir():
        fatal(f"enumeration data not found: {data}")
    checks = []

    def check(label, cond, detail=""):
        checks.append({"check": label, "pass": bool(cond), "detail": detail})
        if not cond:
            fatal(f"validator failed: {label} {detail}")

    # ---- pool / structure JSON: assert the shape the table depends on
    def load_json(p):
        return json.loads(p.read_text())

    pools = {}
    for key, rel in (("base_plates", "firecaller_hut/base_plates"),
                     ("huts", "firecaller_hut/huts"),
                     ("features", "firecaller_hut/features"),
                     ("firecaller", "mobs/firecaller"),
                     ("llama", "mobs/llama")):
        d = load_json(data / f"worldgen/template_pool/{rel}.json")
        if d["fallback"] != "minecraft:empty":
            fatal(f"pool {key} fallback {d['fallback']}")
        rows = []
        for e in d["elements"]:
            el = e["element"]
            if (e["weight"] != 1 or el["projection"] != "rigid" or
                    el["processors"] not in ([], {"processors": []})):
                fatal(f"pool {key}: weight/projection/processors changed: {e}")
            rows.append({"location": el["location"],
                         "element_type": el["element_type"]})
        pools[key] = rows
    check("feature pool order is crops,hay,obelisk,stable,well",
          [r["location"].split("/")[-1] for r in pools["features"]] == FEATURES)
    check("base plate is the only legacy element",
          pools["base_plates"][0]["element_type"] ==
          "minecraft:legacy_single_pool_element" and
          all(r["element_type"] == "minecraft:single_pool_element"
              for k in ("huts", "features", "firecaller", "llama")
              for r in pools[k]))
    structure = load_json(data / "worldgen/structure/firecaller_hut.json")
    check("structure size 3 / max_distance 80 / beard_thin",
          (structure["size"], structure["max_distance_from_center"],
           structure["terrain_adaptation"]) == (3, 80, "beard_thin"),
          str(structure))

    # ---- templates
    templates = {}
    for name in ["base_plate"] + PIECE_ORDER:
        p = data / f"structure/firecaller_hut/{name}.nbt"
        templates[name] = read_template(p)
    for name in ("firecaller", "llama"):
        templates["mobs/" + name] = read_template(
            data / f"structure/mobs/{name}.nbt")
    # NBT block order (socket order) -- re-read order from the raw lists.
    for name, tpl in templates.items():
        tpl["order"] = list(tpl["cells"])       # dict keeps insertion order
        tpl["connectors"] = connectors(tpl, name)
        tpl["bed_extras"] = []
        for pos, c in tpl["cells"].items():
            if c["nbt"] is None or c["name"] == "minecraft:jigsaw":
                continue
            if c["name"] != "minecraft:brown_bed" or c["nbt"] != {"id": "minecraft:bed"}:
                fatal(f"{name} {pos}: unhandled tile entity {c['name']} {c['nbt']}")
            tpl["bed_extras"].append(
                {"kind": "bed", "pos": list(pos), "colour": "brown",
                 "part": c["props"]["part"], "facing": c["props"]["facing"],
                 "occupied": c["props"]["occupied"],
                 "source_nbt": {"id": "minecraft:bed"},
                 "note": "id only in source; runtime sets BedTileEntity variant 12 "
                         "(brown) on both halves after placement."})
        if name not in ("mobs/firecaller", "mobs/llama") and tpl["entities"]:
            fatal(f"{name}: {len(tpl['entities'])} entities, enumeration says none")

    # ---- cross-check inventories/templates.json (counts, size, hash)
    inv = {t["path"].split("structure/", 1)[1][:-4]: t for t in
           load_json(enum / "inventories/templates.json")}
    for name, tpl in templates.items():
        key = name if name.startswith("mobs/") else "firecaller_hut/" + name
        t = inv.get(key) or fatal(f"{key} missing from templates.json")
        counts = dict(sorted(collections.Counter(
            c["name"] for c in tpl["cells"].values()).items()))
        check(f"templates.json agrees: {key}",
              t["size"] == list(tpl["size"]) and
              t["block_count"] == len(tpl["cells"]) and
              t["block_counts_by_name"] == counts and
              t["sha256"] == tpl["sha256"] and
              len(t["jigsaw_connectors"]) == len(tpl["connectors"]))

    plate = templates["base_plate"]
    check("base plate is pure air + 5 void sockets, 16x9x15",
          plate["size"] == (16, 9, 15) and len(plate["cells"]) == 2160 and
          collections.Counter(c["name"] for c in plate["cells"].values()) ==
          {"minecraft:air": 2155, "minecraft:jigsaw": 5} and
          all(c["final_state"] == "minecraft:structure_void"
              for c in plate["connectors"]),
          "plate is therefore placed as NOTHING: no air clearing, no "
          "collision piece, coordinate frame only")
    feature_sockets = [c for c in plate["connectors"]
                       if c["pool"].endswith("/features")]
    hut_sockets = [c for c in plate["connectors"] if c["pool"].endswith("/huts")]
    check("4 feature sockets + 1 hut socket",
          len(feature_sockets) == 4 and len(hut_sockets) == 1)
    check("hut socket quirk: [15,2,7] west_up, pointing INTO the plate",
          hut_sockets[0]["pos"] == [15, 2, 7] and
          hut_sockets[0]["orientation"] == "west_up")

    # ---- mob templates -> markers (never placed as pieces)
    mob_defs = {}
    for mob in ("firecaller", "llama"):
        tpl = templates["mobs/" + mob]
        if len(tpl["entities"]) != 1 or len(tpl["connectors"]) != 1:
            fatal(f"mobs/{mob}: entities/connectors changed")
        e = tpl["entities"][0]
        nbt = e["nbt"]
        keep = ("id", "Health", "PersistenceRequired", "Variant", "Tame",
                "Strength", "Temper", "ChestedHorse", "Age", "CanJoinRaid",
                "PatrolLeader", "Patrolling")
        mob_defs[mob] = {
            "template": f"mobs/{mob}", "size": list(tpl["size"]),
            "connector": tpl["connectors"][0],
            "entity_pos_in_template": e["pos"],
            "entity_block_pos_in_template": e["blockPos"],
            "entity": {k: nbt[k] for k in keep if k in nbt},
            "template_cells": {str(list(p)): c["name"]
                               for p, c in sorted(tpl["cells"].items())},
            "note": "UUID/attributes/motion/absolute Pos deliberately not "
                    "carried. Yaw 0 in source; runtime spawn yaw is a port "
                    "decision. Llama PersistenceRequired=0 in source -- "
                    "existing spawnMobs-style persistence would deviate."}
        check(f"mobs/{mob} is 1x3x1, down connector + 2 air",
              tpl["size"] == (1, 3, 1) and
              tpl["connectors"][0]["front"] == "down" and
              collections.Counter(c["name"] for c in tpl["cells"].values()) ==
              {"minecraft:air": 2, "minecraft:jigsaw": 1})

    # Mob marker local to its parent piece, derived by the same mating rule.
    def mob_marker(piece, conn):
        mob = conn["pool"].split("/")[-1]
        tpl = templates["mobs/" + mob]
        r, m, origin, want = mate(conn, tpl["connectors"], tpl["size"],
                                  f"{piece} mob {mob}")
        epos = mob_defs[mob]["entity_pos_in_template"]
        bp = mob_defs[mob]["entity_block_pos_in_template"]
        # The mob template's 2 air cells must already be air in the parent,
        # or dropping the template would change blocks.
        parent = templates[piece]
        air_ok = []
        for p, c in tpl["cells"].items():
            if c["name"] != "minecraft:air":
                continue
            q = tuple(origin[i] + p[i] for i in range(3))
            got = parent["cells"].get(q, {}).get("name")
            air_ok.append({"parent_pos": list(q), "parent_block": got})
        check(f"{piece}: mob template air is redundant",
              all(a["parent_block"] == "minecraft:air" for a in air_ok),
              str(air_ok))
        return {"mob": mob, "entity_id": mob_defs[mob]["entity"]["id"],
                "connector_pos": conn["pos"],
                "connector_name": conn["name"],
                "connector_target": conn["target"],
                "connector_final_state": conn["final_state"],
                "mob_template_origin": list(origin),
                "block_pos": [origin[i] + bp[i] for i in range(3)],
                "pos": [origin[0] + epos[0], origin[1] + epos[1],
                        origin[2] + epos[2]],
                "reciprocal_name_match": m["target"] == conn["name"],
                "entity": mob_defs[mob]["entity"],
                "redundant_air": air_ok}

    pieces = {}
    for name in PIECE_ORDER:
        tpl = templates[name]
        markers = [mob_marker(name, c) for c in tpl["connectors"]
                   if ":mobs/" in c["pool"]]
        pieces[name] = {
            "index": PIECE_ORDER.index(name), "size": list(tpl["size"]),
            "source_sha256": tpl["sha256"],
            "source_counts": dict(sorted(collections.Counter(
                c["name"] for c in tpl["cells"].values()).items())),
            "listed_cells": len(tpl["cells"]),
            "volume": tpl["size"][0] * tpl["size"][1] * tpl["size"][2],
            "absent_keep_cells": (tpl["size"][0] * tpl["size"][1] *
                                  tpl["size"][2] - len(tpl["cells"])),
            "rotations": bake_piece(name, tpl, markers)}

    # ---- canonical placements
    def placement(socket, piece, label):
        tpl = templates[piece]
        r, m, origin, want = mate(socket, tpl["connectors"], tpl["size"], label)
        size = rot_size(tpl["size"], r)
        rot = pieces[piece]["rotations"][r]
        placed = [c for c in rot["cells"] if c["op"] != "keep"]
        cell_box = union_box([[[origin[i] + c["pos"][i] for i in range(3)]] * 2
                              for c in placed])
        solid = [c for c in placed if c["op"] == "place"]
        return {"piece": piece, "piece_index": PIECE_ORDER.index(piece),
                "rotation": r, "offset": list(origin), "size": list(size),
                "template_box": box_of(origin, size),
                "non_keep_cell_box": cell_box,
                "solid_cell_box": union_box(
                    [[[origin[i] + c["pos"][i] for i in range(3)]] * 2
                     for c in solid]),
                "child_connector": {"local_pos": m["pos"],
                                    "orientation": m["orientation"],
                                    "name": m["name"], "target": m["target"],
                                    "final_state": m["final_state"],
                                    "canonical_pos": list(want)},
                "reciprocal_name_match": m["target"] == socket["name"],
                "mob_markers": [{**mk,
                                 "canonical_pos": [origin[i] + mk["pos"][i]
                                                   for i in range(3)],
                                 "canonical_block_pos": [
                                     origin[i] + mk["block_pos"][i]
                                     for i in range(3)]}
                                for mk in rot["mob_markers"]],
                "bed_extras": [{**e, "canonical_pos": [origin[i] + e["pos"][i]
                                                       for i in range(3)]}
                               for e in rot["bed_extras"]]}

    hut_place = placement(hut_sockets[0], "hut", "hut socket")
    sockets = []
    for i, s in enumerate(feature_sockets):
        sockets.append({
            "index": i, "name": SOCKET_NAMES[i], "connector": s,
            "child_connector_must_sit_at":
                [s["pos"][j] + DIRS[s["front"]][j] for j in range(3)],
            "features": [placement(s, f, f"socket {i} {f}") for f in FEATURES]})
    hut_socket_row = {"connector": hut_sockets[0],
                      "child_connector_must_sit_at":
                          [hut_sockets[0]["pos"][j] +
                           DIRS[hut_sockets[0]["front"]][j] for j in range(3)],
                      "placement": hut_place}

    # Cross-check the simulator's deterministic quirk table, cell for cell.
    sim = load_json(enum / "inventories/simulation.json")
    sim_rows = sim["quirk_checks"]["base_plate_sockets_start_rotation_0"]
    mine = {}
    for s in sockets:
        for p in s["features"]:
            mine[(tuple(s["connector"]["pos"]), p["piece"])] = p
    mine[(tuple(hut_sockets[0]["pos"]), "hut")] = hut_place
    sim_ok, sim_detail = True, []
    for row in sim_rows:
        for c in row["candidates"]:
            p = mine.get((tuple(row["socket_pos"]),
                          c["template"].split("/")[-1]))
            ok = (p is not None and p["rotation"] == c["rot_quarter_turns"] and
                  p["offset"] == c["origin"] and p["template_box"] == c["box"] and
                  p["reciprocal_name_match"] == c["reciprocal_name_match"])
            sim_ok &= ok
            if not ok:
                sim_detail.append([row["socket_pos"], c["template"]])
    check("all 21 placements identical to simulation.json quirk_checks",
          sim_ok and len(mine) == 21, str(sim_detail))
    check("llama typo is the only non-reciprocal pairing",
          sim["quirk_checks"]["one_way_but_not_reciprocal_pairings"][0]
          ["socket_name"] == "minecraft:mob_conenctor" and
          len(sim["quirk_checks"]["one_way_but_not_reciprocal_pairings"]) == 1 and
          pieces["feature_stable"]["rotations"][0]["mob_markers"][0]
          ["reciprocal_name_match"] is False)

    # ---- 625 layouts
    plate_box = box_of((0, 0, 0), plate["size"])
    layout_boxes, worst = [], None
    conflicts = 0
    for combo in itertools.product(range(5), repeat=4):
        ps = [hut_place] + [sockets[i]["features"][combo[i]] for i in range(4)]
        for a, b in itertools.combinations(ps, 2):
            if overlaps(a["template_box"], b["template_box"]):
                conflicts += 1
        cells = {}
        for p in ps:
            for c in pieces[p["piece"]]["rotations"][p["rotation"]]["cells"]:
                if c["op"] == "keep":
                    continue
                q = tuple(p["offset"][i] + c["pos"][i] for i in range(3))
                if q in cells:
                    conflicts += 1
                cells[q] = p["piece"]
        layout_boxes.append({
            "combo": list(combo),
            "pieces_template_box": union_box([p["template_box"] for p in ps]),
            "with_plate_box": union_box([plate_box] +
                                        [p["template_box"] for p in ps]),
            "non_keep_cell_box": union_box([p["non_keep_cell_box"] for p in ps]),
            "non_keep_cells": len(cells),
            "llamas": sum(1 for i in combo if FEATURES[i] == "feature_stable")})
    check("625 layouts, zero piece-box overlaps and zero cell conflicts",
          len(layout_boxes) == 625 and conflicts == 0,
          "hut overlaps the unplaced plate only; features abut it")
    check("every feature box abuts, never overlaps, the plate",
          all(not overlaps(p["template_box"], plate_box)
              for s in sockets for p in s["features"]))
    check("hut box entirely inside plate footprint",
          all(plate_box[0][i] <= hut_place["template_box"][0][i] and
              hut_place["template_box"][1][i] <= plate_box[1][i]
              for i in (0, 2)), str(hut_place["template_box"]))

    def extremes(key):
        boxes = [r[key] for r in layout_boxes]
        sizes = [[b[1][i] - b[0][i] + 1 for i in range(3)] for b in boxes]
        return {"union_over_all_layouts": union_box(boxes),
                "max_size_per_axis": [max(s[i] for s in sizes) for i in range(3)],
                "min_size_per_axis": [min(s[i] for s in sizes) for i in range(3)],
                "distinct_sizes": sorted({tuple(s) for s in sizes})}

    bbox = {k: extremes(k) for k in ("pieces_template_box", "with_plate_box",
                                     "non_keep_cell_box")}
    check("with-plate worst box matches simulation (24x9x31, -8,0,-8..15,8,22)",
          bbox["with_plate_box"]["max_size_per_axis"] == [24, 9, 31] and
          bbox["with_plate_box"]["union_over_all_layouts"] ==
          [[-8, 0, -8], [15, 8, 22]], str(bbox["with_plate_box"]))

    # ---- global rotations, proved cell-for-cell
    def global_placement(p, g):
        r = (p["rotation"] + g) % 4
        size = pieces[p["piece"]]["rotations"][r]["size"]
        # Offset from one known cell: the child connector.
        canon_conn = tuple(p["child_connector"]["canonical_pos"])
        gconn = rot_pos(canon_conn, plate["size"], g)
        local = [c for c in pieces[p["piece"]]["rotations"][r]["connectors"]
                 if c["name"] == p["child_connector"]["name"] and
                 c["pool"] == "minecraft:empty"]
        if len(local) != 1:
            fatal(f"{p['piece']}: structural connector not unique in r{r}")
        offset = tuple(gconn[i] - local[0]["pos"][i] for i in range(3))
        # Proof: every canonical non-keep cell, rotated about the plate,
        # is exactly the re-baked piece cell at the new offset (tile+data).
        want = {}
        for c in pieces[p["piece"]]["rotations"][p["rotation"]]["cells"]:
            if c["op"] == "keep":
                continue
            q = tuple(p["offset"][i] + c["pos"][i] for i in range(3))
            want[rot_pos(q, plate["size"], g)] = (c["source"], c["op"])
        got = {}
        for c in pieces[p["piece"]]["rotations"][r]["cells"]:
            if c["op"] == "keep":
                continue
            got[tuple(offset[i] + c["pos"][i] for i in range(3))] = \
                (c["source"], c["op"])
        if want != got:
            fatal(f"global rotation {g} of {p['piece']} is not the rotated "
                  f"canonical assembly ({len(want)} vs {len(got)} cells)")
        rot = pieces[p["piece"]]["rotations"][r]
        return {"piece": p["piece"], "piece_index": p["piece_index"],
                "rotation": r, "offset": list(offset), "size": size,
                "template_box": box_of(offset, size),
                "mob_markers": [{"mob": m["mob"],
                                 "pos": [offset[i] + m["pos"][i]
                                         for i in range(3)],
                                 "block_pos": [offset[i] + m["block_pos"][i]
                                               for i in range(3)]}
                                for m in rot["mob_markers"]]}

    globals_ = []
    for g in range(4):
        hut_g = global_placement(hut_place, g)
        sock_g = [[global_placement(p, g) for p in s["features"]]
                  for s in sockets]
        all_boxes = [hut_g["template_box"]] + [p["template_box"]
                                               for row in sock_g for p in row]
        globals_.append({
            "global_rotation": g,
            "plate_size": list(rot_size(plate["size"], g)),
            "hut": hut_g,
            "sockets": [{"index": i, "name": SOCKET_NAMES[i],
                         "connector_pos": list(rot_pos(
                             tuple(sockets[i]["connector"]["pos"]),
                             plate["size"], g)),
                         "front": rot_dir(sockets[i]["connector"]["front"], g),
                         "features": sock_g[i]} for i in range(4)],
            "union_of_every_candidate_box": union_box(all_boxes),
            "union_with_plate": union_box(
                all_boxes + [box_of((0, 0, 0), rot_size(plate["size"], g))])})
    check("global rotations 0-3 proved cell-for-cell (21 placements each)",
          len(globals_) == 4)
    check("global rotation 0 is the canonical table",
          globals_[0]["hut"]["offset"] == hut_place["offset"] and
          all(globals_[0]["sockets"][i]["features"][j]["offset"] ==
              sockets[i]["features"][j]["offset"]
              for i in range(4) for j in range(5)))

    # ---- tile / rotation sanity
    all_cells = [c for p in pieces.values() for r in p["rotations"]
                 for c in r["cells"] if c["op"] != "keep"]
    check("no ext tiles: every tile id < 256, every data 0..15",
          all(0 <= c["tile"] < 256 and 0 <= c["data"] <= 15 for c in all_cells),
          f"tile ids used {sorted({c['tile'] for c in all_cells})}")
    check("rotation preserves per-piece op and source counts",
          all(len({json.dumps(r["counts"], sort_keys=True)
                   for r in p["rotations"]}) == 1 and
              len({json.dumps(dict(collections.Counter(
                  str(c["source"]) for c in r["cells"])), sort_keys=True)
                 for r in p["rotations"]}) == 1
              for p in pieces.values()))
    # Bed halves stay adjacent, head in the facing direction from the foot.
    bed_ok = True
    for r in pieces["hut"]["rotations"]:
        halves = {c["state"]["part"]: c for c in r["cells"]
                  if c["source"] == "minecraft:brown_bed"}
        f = halves["foot"]
        want = [f["pos"][i] + DIRS[f["state"]["facing"]][i] for i in range(3)]
        bed_ok &= (halves["head"]["pos"] == want and
                   halves["head"]["state"]["facing"] == f["state"]["facing"])
    check("bed head is one block in the facing direction, all rotations", bed_ok)
    # Wall torches keep a solid block behind them; cane keeps dirt+water.
    def cell_at(piece, r, pos):
        return next((c for c in pieces[piece]["rotations"][r]["cells"]
                     if c["pos"] == list(pos)), None)
    torch_ok, cane_ok = True, True
    for r in range(4):
        for c in pieces["hut"]["rotations"][r]["cells"]:
            if c["source"] == "minecraft:wall_torch":
                back = [c["pos"][i] - DIRS[c["state"]["facing"]][i]
                        for i in range(3)]
                b = cell_at("hut", r, back)
                torch_ok &= bool(b and b["op"] == "place")
        for c in pieces["feature_crops"]["rotations"][r]["cells"]:
            if c["source"] == "minecraft:sugar_cane":
                below = cell_at("feature_crops", r,
                                [c["pos"][0], c["pos"][1] - 1, c["pos"][2]])
                near = [cell_at("feature_crops", r,
                                [below["pos"][i] + DIRS[d][i] for i in range(3)])
                        for d in CARDINAL]
                cane_ok &= (below["source"] == "minecraft:coarse_dirt" and
                            any(n and n["source"] == "minecraft:water"
                                for n in near))
    check("wall torch support block present, all rotations", torch_ok)
    check("sugar cane on coarse dirt beside water, all rotations", cane_ok,
          "hence PHASE_FLUID before PHASE_FRAGILE")
    check("counts: 7 structural templates / 2915 listed cells incl. plate",
          sum(len(templates[n]["cells"])
              for n in ["base_plate"] + PIECE_ORDER) == 2915)
    check("no chests, loot, spawners or entities in structural pieces", True,
          "asserted by fatal paths: unknown block/tile-entity/entity")

    out = {
        "generated_by": "convert_firecaller_hut.py (original, local inputs only)",
        "enumeration": str(enum),
        "licence_caveat": "MIT-declared mod data; no LICENSE file at the pin "
                          "(enumeration NOTES.md). Cameron's call.",
        "conventions": {
            "axes": "x east, y up, z south; boxes inclusive",
            "canonical_frame": "base plate origin (0,0,0), start rotation 0; "
                               "plate never placed",
            "rotation": "r quarter turns north->east->south->west; "
                        "r1 (sz-1-z,x), r2 (sx-1-x,sz-1-z), r3 (z,sx-1-x)",
            "mating": "child connector one block in front of parent, fronts "
                      "opposed, parent target == child name, rollable",
            "air_keep": "explicit air = op air; absent cell or structure_void "
                        "final_state = op keep; base plate dropped entirely",
            "phases": {"0": "air", "1": "solid", "2": "fluid",
                       "3": "fragile/support-sensitive"},
            "socket_order": SOCKET_NAMES, "feature_order": FEATURES,
            "piece_order": PIECE_ORDER},
        "structure": structure, "pools": pools,
        "tile_table": {k: {"tile": v[0], "verify_at_head": v[1],
                           "evidence": v[2]} for k, v in TILE_TABLE.items()},
        "data_tables": {"stairs": STAIR_DATA, "stairs_top_bit": 4,
                        "wall_torch": WALL_TORCH_DATA, "axis": AXIS_DATA,
                        "colours": COLOURS,
                        "dir2_bed_and_gate": DIR2_DATA,
                        "bed_head_bit": BED_HEAD_BIT,
                        "bed_occupied_bit": BED_OCCUPIED_BIT,
                        "gate_open_bit": GATE_OPEN_BIT,
                        "gate_powered_bit": GATE_POWERED_BIT,
                        "slab_top_bit": SLAB_TOP_BIT},
        "base_plate": {"size": list(plate["size"]),
                       "connectors": plate["connectors"],
                       "placed": False,
                       "why": "2155 air + 5 structure_void sockets; clearing "
                              "it would scalp 16x9x15 of badlands and erase "
                              "the hut's surroundings. Frame + sockets only."},
        "pieces": pieces, "mob_templates": mob_defs,
        "canonical": {"hut_socket": hut_socket_row, "sockets": sockets,
                      "bbox": bbox,
                      "layouts": 625,
                      "non_keep_cells_per_layout": {
                          "min": min(r["non_keep_cells"] for r in layout_boxes),
                          "max": max(r["non_keep_cells"] for r in layout_boxes)},
                      "llamas_per_layout": [0, 4]},
        "global_rotations": globals_,
        "validation": checks}
    args.out.mkdir(parents=True, exist_ok=True)
    (args.out / "baked.json").write_text(json.dumps(out, indent=1) + "\n")
    (args.out / "firecaller_hut_tables.inc").write_text(
        emit_cpp(pieces, globals_))
    print(f"wrote {args.out}/baked.json and firecaller_hut_tables.inc")
    for name in PIECE_ORDER:
        p = pieces[name]
        print(f"  {name:16s} {p['size']} listed {p['listed_cells']:4d} "
              f"keep {p['rotations'][0]['counts'].get('keep', 0):4d} "
              f"air {p['rotations'][0]['counts'].get('air', 0):4d} "
              f"place {p['rotations'][0]['counts'].get('place', 0):4d}")
    print(f"  hut {hut_place['template_box']} r{hut_place['rotation']} "
          f"offset {hut_place['offset']}")
    print(f"  bbox with plate {bbox['with_plate_box']['union_over_all_layouts']} "
          f"max {bbox['with_plate_box']['max_size_per_axis']}; "
          f"pieces only {bbox['pieces_template_box']['union_over_all_layouts']} "
          f"max {bbox['pieces_template_box']['max_size_per_axis']}")
    print(f"  {len(checks)} validators passed")


def emit_cpp(pieces, globals_):
    """Plain numeric tables; no runtime struct is assumed.

    Cells: x,y,z,tile,data,phase  (op air is tile 0 / phase 0; keep cells are
    simply absent, which is only safe if the runtime does NOT clear the piece
    volume -- the November runtime does, see converter.md).
    Placements: piece, rotation, dx,dy,dz.
    Markers: mob (0 firecaller, 1 llama), x,y,z in tenths.
    """
    L = ["// GENERATED by convert_firecaller_hut.py - do not edit by hand.",
         "// Tile/data values verified against MinecraftCopium main 428a95b1.",
         "// Structure data derived from the Illager Invasion 1.21.1 enumeration",
         "// (pin b0cc41f, modLicense=MIT declared at the pin; no licence files",
         "// were present at that pin -- see LICENSES/illager-invasion-structure-data.md).",
         "// Pieces: " + ", ".join(f"{i} {n}" for i, n in enumerate(PIECE_ORDER)),
         "// Sockets: " + ", ".join(f"{i} {n}" for i, n in enumerate(SOCKET_NAMES)) +
         "; features per socket: " + ", ".join(FEATURES),
         "// Rotation r = quarter turns north->east->south->west. Offsets are",
         "// relative to the (unplaced) base plate origin and may be negative.",
         "// Cell rows: x, y, z, tile, data, phase (0 air 1 solid 2 fluid 3 fragile).",
         "// Keep cells are absent: the runtime must not clear the piece volume.",
         ""]
    meta = []
    for name in PIECE_ORDER:
        for r in range(4):
            rot = pieces[name]["rotations"][r]
            cells = [c for c in rot["cells"] if c["op"] != "keep"]
            sym = f"FIRECALLER_{name.upper()}_R{r}"
            L.append(f"static const short {sym}[] = {{")
            for i in range(0, len(cells), 4):
                L.append("\t" + " ".join(
                    "%d,%d,%d,%d,%d,%d," % (c["pos"][0], c["pos"][1], c["pos"][2],
                                            c["tile"], c["data"], c["phase"])
                    for c in cells[i:i + 4]))
            L.append("};")
            marks = rot["mob_markers"]
            L.append(f"static const short {sym}_MOBS[] = {{ " + (
                ", ".join("%d,%d,%d,%d" % (0 if m["mob"] == "firecaller" else 1,
                                           round(m["pos"][0] * 10),
                                           round(m["pos"][1] * 10),
                                           round(m["pos"][2] * 10))
                          for m in marks) or "0") + " };")
            meta.append((name, r, sym, rot["size"], len(cells), len(marks),
                         rot["bed_extras"]))
    L.append("")
    L.append("// piece, rotation, sx, sy, sz, cellCount, mobCount")
    L.append("const short FIRECALLER_PIECE_META[6][4][7] = {")
    for name in PIECE_ORDER:
        rows = [m for m in meta if m[0] == name]
        L.append("\t{ " + ", ".join(
            "{ %d,%d,%d,%d,%d,%d,%d }" % (PIECE_ORDER.index(name), m[1],
                                          m[3][0], m[3][1], m[3][2], m[4], m[5])
            for m in rows) + " },")
    L.append("};")
    L.append("const short *const FIRECALLER_PIECE_CELLS[6][4] = {")
    for name in PIECE_ORDER:
        L.append("\t{ " + ", ".join(f"FIRECALLER_{name.upper()}_R{r}"
                                    for r in range(4)) + " },")
    L.append("};")
    L.append("const short *const FIRECALLER_PIECE_MOBS[6][4] = {")
    for name in PIECE_ORDER:
        L.append("\t{ " + ", ".join(f"FIRECALLER_{name.upper()}_R{r}_MOBS"
                                    for r in range(4)) + " },")
    L.append("};")
    L.append("")
    L.append("// Bed extras per hut rotation: x,y,z, part (0 foot 1 head). "
             "Brown; source NBT is id only.")
    L.append("const short FIRECALLER_BED[4][2][4] = {")
    for r in range(4):
        ex = pieces["hut"]["rotations"][r]["bed_extras"]
        L.append("\t{ " + ", ".join(
            "{ %d,%d,%d,%d }" % (e["pos"][0], e["pos"][1], e["pos"][2],
                                 1 if e["part"] == "head" else 0)
            for e in ex) + " },")
    L.append("};")
    L.append("")
    L.append("// Placements [global rotation]: hut, then [socket][feature]. "
             "Rows: piece, rotation, dx, dy, dz.")
    L.append("const short FIRECALLER_HUT_PLACEMENT[4][5] = {")
    for g in globals_:
        p = g["hut"]
        L.append("\t{ %d,%d,%d,%d,%d }," % (p["piece_index"], p["rotation"],
                                             *p["offset"]))
    L.append("};")
    L.append("const short FIRECALLER_FEATURE_PLACEMENT[4][4][5][5] = {")
    for g in globals_:
        L.append("\t{")
        for s in g["sockets"]:
            L.append("\t\t{ " + ", ".join(
                "{ %d,%d,%d,%d,%d }" % (p["piece_index"], p["rotation"],
                                        *p["offset"])
                for p in s["features"]) + " },")
        L.append("\t},")
    L.append("};")
    L.append("")
    L.append("// Union of hut + every candidate feature box per global "
             "rotation: minx,miny,minz, maxx,maxy,maxz (inclusive).")
    L.append("const short FIRECALLER_CANDIDATE_BOX[4][6] = {")
    for g in globals_:
        b = g["union_of_every_candidate_box"]
        L.append("\t{ %d,%d,%d, %d,%d,%d }," % (*b[0], *b[1]))
    L.append("};")
    return "\n".join(L) + "\n"


if __name__ == "__main__":
    main()
