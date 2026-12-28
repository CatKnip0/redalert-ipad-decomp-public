"""Reader for the level entity files (levels/<Level>/<level>_entities.bin).

The file tells the game which units, buildings, props, waypoints and trigger
areas exist when a mission starts. It has no header and no count: it is a flat
stream of records read until end of file. Each record starts with a u8 tag
(the entity class); the class decides how many bytes follow. All numbers are
little-endian. "fx" below means signed 16.16 fixed point (value / 65536).

Common entity header (every tag except 4 and 0x6c):
  u8   tag      entity class (see table)
  s16  id       script id of the entity (entityId in the mission scripts);
                0 for anonymous props
  s16  x        position, map units (see coordinates)
  s16  y        position, map units
then, depending on the class:
  classes 0, 2, 5, 8, 9, 10, 11:
    fx   angle  heading in degrees (e.g. 34.0, -122.0). Props often store
                0x80000000 here (meaning not verified, probably "unset").
  classes 0, 2 additionally:
    fx   scale  model scale (1.0, 1.2, 0.8, ...); the game keeps 1/scale
  and then the class specific part read by the class's virtual Load():

  tag 5  CUnit (pool slots 0-127)              total 16 bytes
    u8 unit_type   (UNIT_TYPES below)
    u8 owner       player index from level_info.xml (0 = first <Player>,
                   1 = second); 2 = neutral. Swapped 0<->1 by the game on the
                   multiplayer client.
    u8 unknown     stored at CUnit+0x30 (always 0 in shipped levels)
    u8 group       AI/script group number (0..127) - CUnit+0x11d
    u8 veterancy   rank 0..3 - CUnit+0x150
  tag 6  CBuilding (pool slots 128-255)        total 11 bytes (no angle)
    u8 building_type (BUILDING_TYPES below; models depend on faction)
    u8 owner       as for units
    u8 faction     0 = Soviet, 1 = Allied, 2 = Japan (selects
                   building_stats_<faction>.bin and the models)
    u8 flag        != 0 sets bit 0x1000 in the entity flags (meaning unknown)
  tag 0  CDecorator, static prop (pool 480-1479)  total 28 bytes
    u8  texture    decal texture index (used only when mesh == -1)
    u8  unk[3]     read but not used by the loader
    u8  half_w, half_h   decal half size in units of 2 (only for mesh == -1)
    u8  u0, v0, u1, v1   decal texture coordinates / 256 (only for mesh == -1)
    s16 mesh       prop model id (PROP_MESHES below), -1 = flat decal
    u8  flag       stored as a bool at +0x176
  tag 2  CAnimDecorator (pool 1594-1657)       total 31 bytes
    the 13 CDecorator bytes, then
    s16 height     height offset in 1/1000 units
    u8  absolute   0 = height is added to the terrain height, 1 = absolute
  tag 8  CBridge (pool 1540-1549)              total 22 bytes
    u8 a, u8 b     unknown
    s16 mesh       prop model id
    s16 height     1/1000 units, u8 absolute (as for tag 2)
    s16 link_a, s16 link_b   unknown (usually -1; probably linked entity ids)
  tag 9  CControlBridge (pool 1550-1569)       total 18 bytes
    u8 unknown, s16 mesh, s16 unk_a, s16 unk_b
  tag 10 CExpansionPoint (pool 1570-1579)      total 28 bytes
    the 13 CDecorator bytes, then u32 unknown (usually -1)
  tag 11 CGarrison, garrisonable building (pool 1480-1539)  total 16 bytes
    u8 unknown, s16 mesh, s16 capacity (clamped to 1..5)
  tag 14 (pool 1580-1593)                      total 7 bytes, header only
  tags 1, 3, 7, 12, 13 are never written (1/3/7 would be header only).

Records without the common header:
  tag 4  waypoint (max 96)                     total 13 bytes
    s16 id, u16 x, u16 y, u16 z (height, stored << 16),
    s16 next   id of the next waypoint in the path (0 = none)
    s16 unknown
  tag 0x6c ('l') trigger / script area (max 32) total 30 bytes
    s16 id, s16 x, s16 y, s16 width, s16 height  (rectangle, map units)
    u8 a, u8 b, s8 c, u8 d, s16 e, u8 f
    s16 script     ActionScript id started by the area (e.g. 11002), -1 none
    s16 g[5]       unknown

Coordinates: x grows east, y grows south (same axes as the light/height map
image). The engine divides them by 7.5 to get its internal units, which are
light/height map pixels; a tile (tilemap cell) is 30 map units. A 64x64 tile
map is therefore 1920 x 1920 map units and its 257x257 height map covers it.
Mission scripts (TestAreaUnits left/top/right/bottom, BuildStructure x/y) use
the same map units.

Loader: FUN_000407d4 (iPad 1.8.20) reads the tag byte, creates the entity
through FUN_000404b0 and reads it with FUN_00012bf8 + the class's Load().

Usage:
  python entities.py <level folder | *_entities.bin> [output folder]
writes <level>_entities.json, <level>_entities.csv and <level>_entities.png
(labelled dots over the height map) into the output folder (default: cwd).
"""
import csv
import glob
import json
import os
import struct
import sys
import xml.etree.ElementTree as ET

FIX = 1 / 65536.0
UNITS_PER_PIXEL = 7.5  # map units per light/height map pixel
UNITS_PER_TILE = 30

CLASS_NAMES = {
    0: "decorator", 2: "anim_decorator", 4: "waypoint", 5: "unit", 6: "building",
    8: "bridge", 9: "control_bridge", 10: "expansion_point", 11: "garrison",
    14: "class14", 0x6c: "area",
}

FACTIONS = ["soviet", "allied", "japan"]

# Unit type ids. Names from unit_anim_stats.bin (row = type, values = mesh
# slots) matched against the mesh loader, cross-checked with the compiled
# mission scripts (UNIT_TYPE_* in the .xAScript sources).
UNIT_TYPES = [
    "conscript", "heavy_tank (rhino)", "tesla_trooper", "apocalypse_tank",
    "engineer (soviet)", "natasha", "tanya", "bear", "unit_8 (natasha meshes)",
    "rocket_trooper", "peacemaker", "prism_tank", "dog", "paladin",
    "unit_14 (natasha meshes)", "sputnik", "kirov", "mig", "allied_engineer",
    "jet_fighter (apollo)", "twinblade", "transporter", "century_bomber",
    "prospector", "flak_trooper", "legionnaire", "helicopter",
    "shinobi", "izumi", "imperial_warrior", "tankbuster", "japan_engineer",
    "rocket_angel", "tsunami_tank", "waveforce", "expander", "skywing",
    "jet_tengu", "chopper_vx",
]

# Building type ids (building_stats_*.bin rows); models from
# building_anim_stats_<faction>.bin. 6, 9, 11, 12 are unused / turret parts.
BUILDING_TYPES = {
    "soviet": ["construction_yard", "reactor", "ore_refinery", "barracks",
               "war_factory", "tesla_coil", "type_6", "battle_lab", "radar",
               "type_9", "sentry_gun", "type_11", "type_12", "airfield",
               "sputnik_outpost", "academy", "hospital"],
    "allied": ["construction_yard", "power_plant", "ore_refinery", "boot_camp",
               "armor_facility", "prism_tower", "type_6", "battle_lab", "radar",
               "type_9", "sentry_gun", "type_11", "type_12", "airfield",
               "prospector_outpost", "academy", "hospital"],
    "japan": ["construction_yard", "instant_generator", "refinery", "instant_dojo",
              "mecha_bay", "waveforce_tower", "type_6", "nanotech_mainframe", "radar",
              "type_9", "defender", "type_11", "type_12", "airfield",
              "expander_outpost", "academy", "hospital"],
}

# Prop model ids (s16 mesh field), from the lazy mesh loader FUN_00051028.
PROP_MESHES = [
    'prop_winter_3_6_bridge.sme',  # 0
    'prop_winter_3_8_bridge.sme',  # 1
    'prop_winter_barrel_A.mesh',  # 2
    'prop_winter_barrel_B.mesh',  # 3
    'prop_winter_barrel_C.mesh',  # 4
    'prop_winter_barrel_D.mesh',  # 5
    'garissonable_cabin_01.sme',  # 6
    'prop_winter_dead_tree_A.mesh',  # 7
    'prop_winter_dead_tree_B.mesh',  # 8
    'prop_winter_dead_tree_C.mesh',  # 9
    'prop_winter_pine_tree_A.mesh',  # 10
    'prop_winter_pine_tree_B.mesh',  # 11
    'prop_winter_pine_tree_C.mesh',  # 12
    'prop_winter_rocks_black0.mesh',  # 13
    'prop_winter_rocks_black1.mesh',  # 14
    'prop_winter_rocks_black2.mesh',  # 15
    'prop_winter_rocks_black3.mesh',  # 16
    'prop_winter_rocks_black4.mesh',  # 17
    'prop_winter_rocks_black5.mesh',  # 18
    'prop_winter_rocks_black6.mesh',  # 19
    'prop_winter_rocks_grey0.mesh',  # 20
    'prop_winter_rocks_grey1.mesh',  # 21
    'prop_winter_rocks_grey2.mesh',  # 22
    'prop_winter_rocks_grey3.mesh',  # 23
    'prop_winter_rocks_grey4.mesh',  # 24
    'prop_winter_rocks_grey5.mesh',  # 25
    'prop_winter_rocks_grey6.mesh',  # 26
    'prop_winter_sandbags_corner_BACK_LEFT.mesh',  # 27
    'prop_winter_sandbags_corner_BACK_RIGHT.mesh',  # 28
    'prop_winter_sandbags_corner_FRONT_RIGHT.mesh',  # 29
    'prop_winter_sandbags_corner_FRONT_LEFT.mesh',  # 30
    'prop_winter_sandbags_CURVED_BACK.mesh',  # 31
    'prop_winter_sandbags_CURVED_FRONT.mesh',  # 32
    'prop_winter_sandbags_CURVED_LEFT.mesh',  # 33
    'prop_winter_sandbags_CURVED_RIGHT.mesh',  # 34
    'prop_winter_sandbags_FRONT.mesh',  # 35
    'prop_winter_sandbags_SEMICIRCLE_BACK.mesh',  # 36
    'prop_winter_sandbags_SEMICIRCLE_FRONT.mesh',  # 37
    'prop_winter_sandbags_SEMICIRCLE_LEFT.mesh',  # 38
    'prop_winter_sandbags_SEMICIRCLE_RIGHT.mesh',  # 39
    'prop_winter_sandbags_SHORT_FRONT.mesh',  # 40
    'prop_winter_sandbags_SHORT_SIDE.mesh',  # 41
    'prop_winter_sandbags_SIDE.mesh',  # 42
    'prop_winter_snowman.mesh',  # 43
    'prop_winter_wire_fence_CORNER_BL.mesh',  # 44
    'prop_winter_wire_fence_CORNER_BR.sme',  # 45
    'prop_winter_wire_fence_CORNER_FL.mesh',  # 46
    'prop_winter_wire_fence_CORNER_FR.mesh',  # 47
    'prop_winter_wire_fence_FRONT.mesh',  # 48
    'prop_winter_wire_fence_FRONT_DOOR.mesh',  # 49
    'prop_winter_wire_fence_SIDE.mesh',  # 50
    'prop_winter_wood_crate_A.mesh',  # 51
    'prop_winter_wood_crate_B.mesh',  # 52
    'prop_winter_wood_crate_C.mesh',  # 53
    'conifer_tree.mesh',  # 54
    None,  # 55
    'prop_mineral_rocks.sme',  # 56
    'prop_huge_bridge_colapse56.sme',  # 57
    'garissonable_block_A_straight_01.sme',  # 58
    'garissonable_block_A_straight_02.sme',  # 59
    'garissonable_block_A_straight_03.sme',  # 60
    'garissonable_blocks_B_straight_01.sme',  # 61
    'garissonable_blocks_B_straight_02.sme',  # 62
    'garissonable_blocks_B_straight_03.sme',  # 63
    'garissonable_blocks_C_straight_01.sme',  # 64
    'garissonable_blocks_C_straight_02.sme',  # 65
    'garissonable_blocks_C_straight_03.sme',  # 66
    'garissonable_cabin_01.sme',  # 67
    'garissonable_cabin_02.sme',  # 68
    'garissonable_cabin_03.sme',  # 69
    'garissonable_gater_01.sme',  # 70
    'garissonable_gater_02.sme',  # 71
    'special_bridge_controller_barrier.sme',  # 72
    'special_bridge_controller_base.sme',  # 73
    'prop_tree_green.sme',  # 74
    'prop_tree_red.sme',  # 75
    'prop_tree_yellow.sme',  # 76
    'prop_winter_dead_tree_A.sme',  # 77
    'prop_winter_dead_tree_B.sme',  # 78
    'prop_winter_dead_tree_C.sme',  # 79
    'prop_winter_pine_tree_A.sme',  # 80
    'prop_winter_pine_tree_B.sme',  # 81
    'prop_winter_pine_tree_C.sme',  # 82
    'prop_pine_frozen_00.sme',  # 83
    'prop_pine_frozen_01.sme',  # 84
    'prop_pine_frozen_02.sme',  # 85
    'prop_large_truck.sme',  # 86
    'prop_winter_3_6_bridge_collapsing.sme',  # 87
    'prop_winter_3_7_bridge_static.sme',  # 88
    'prop_winter_3_9_bridge_static.sme',  # 89
    'water.sme',  # 90
    'prop_palmtree_1.sme',  # 91
    'prop_palmtree_2.sme',  # 92
    'prop_palmtree_3.sme',  # 93
    'prop_palmtree_dead_a.sme',  # 94
    'prop_palmtree_dead_b.sme',  # 95
    'prop_bush_1.sme',  # 96
    'prop_bush_2.sme',  # 97
    'prop_aircraft.sme',  # 98
    'prop_sezlong.sme',  # 99
    None,  # 100
    None,  # 101
    None,  # 102
    None,  # 103
    None,  # 104
    None,  # 105
    None,  # 106
    None,  # 107
    None,  # 108
    None,  # 109
    None,  # 110
    None,  # 111
    None,  # 112
    None,  # 113
    None,  # 114
    None,  # 115
    None,  # 116
    None,  # 117
    'prop_rock1.sme',  # 118
    'prop_rock2.sme',  # 119
    'prop_rock3.sme',  # 120
    'prop_rock4.sme',  # 121
    'prop_rock5.sme',  # 122
    'prop_rock6.sme',  # 123
    'prop_umbrella1.sme',  # 124
    'prop_umbrella2.sme',  # 125
    'prop_umbrella3.sme',  # 126
    'prop_umbrella4.sme',  # 127
    'garrisonable_hut1.sme',  # 128
    'garrisonable_hut2.sme',  # 129
    'garrisonable_hut3.sme',  # 130
    'garrisonable_hut4.sme',  # 131
    'garrisonable_hut5.sme',  # 132
    'garissonable_soviet_flag.sme',  # 133
    'garrisonable_barricade_A_red.sme',  # 134
    'garrisonable_barricade_B_red.sme',  # 135
    'garrisonable_barricade_C_red.sme',  # 136
    'garrisonable_barricade_cab1_red.sme',  # 137
    'garrisonable_barricade_cab2_red.sme',  # 138
    'garrisonable_barricade_cab3_red.sme',  # 139
    'garrisonable_barricade_gater1_red.sme',  # 140
    'garrisonable_barricade_gater2_red.sme',  # 141
    'garrisonable_barricade_hu1_red.sme',  # 142
    'garrisonable_barricade_hu2_red.sme',  # 143
    'garrisonable_barricade_hu3_red.sme',  # 144
    'garrisonable_barricade_hu4_red.sme',  # 145
    'garrisonable_barricade_hu5_red.sme',  # 146
    'garissonable_allied_flag.sme',  # 147
    'garrisonable_barricade_A_blue.sme',  # 148
    'garrisonable_barricade_B_blue.sme',  # 149
    'garrisonable_barricade_C_blue.sme',  # 150
    'garrisonable_barricade_cab1_blue.sme',  # 151
    'garrisonable_barricade_cab2_blue.sme',  # 152
    'garrisonable_barricade_cab3_blue.sme',  # 153
    'garrisonable_barricade_gater1_blue.sme',  # 154
    'garrisonable_barricade_gater2_blue.sme',  # 155
    'garrisonable_barricade_hu1_blue.sme',  # 156
    'garrisonable_barricade_hu2_blue.sme',  # 157
    'garrisonable_barricade_hu3_blue.sme',  # 158
    'garrisonable_barricade_hu4_blue.sme',  # 159
    'garrisonable_barricade_hu5_blue.sme',  # 160
    'garissonable_jap_flag.sme',  # 161
    'garrisonable_barricade_A_yellow.sme',  # 162
    'garrisonable_barricade_B_yellow.sme',  # 163
    'garrisonable_barricade_C_yellow.sme',  # 164
    'garrisonable_barricade_cab1_yellow.sme',  # 165
    'garrisonable_barricade_cab2_yellow.sme',  # 166
    'garrisonable_barricade_cab3_yellow.sme',  # 167
    'garrisonable_barricade_gater1_yellow.sme',  # 168
    'garrisonable_barricade_gater2_yellow.sme',  # 169
    'garrisonable_barricade_hu1_yellow.sme',  # 170
    'garrisonable_barricade_hu2_yellow.sme',  # 171
    'garrisonable_barricade_hu3_yellow.sme',  # 172
    'garrisonable_barricade_hu4_yellow.sme',  # 173
    'garrisonable_barricade_hu5_yellow.sme',  # 174
]

# bytes after the tag
_SIZES = {0: 27, 2: 30, 4: 12, 5: 15, 6: 10, 8: 21, 9: 17, 10: 27, 11: 15, 14: 6, 0x6c: 29}


def _decor(b, o, rec):
    tex, u1, u2, u3, hw, hh, u0, v0, uu1, vv1 = struct.unpack_from("<10B", b, o)
    mesh, flag = struct.unpack_from("<hB", b, o + 10)
    rec.update(texture=tex, unk=[u1, u2, u3], half_w=hw, half_h=hh,
               uv=[u0, v0, uu1, vv1], mesh=mesh, flag=flag)
    return o + 13


def read_records(data):
    """Yields one dict per record, in file order."""
    p = 0
    while p < len(data):
        tag = data[p]
        if tag not in _SIZES:
            raise ValueError(f"unknown entity tag 0x{tag:02x} at offset 0x{p:x}")
        b = data[p + 1:p + 1 + _SIZES[tag]]
        if len(b) < _SIZES[tag]:
            raise ValueError(f"truncated record at 0x{p:x}")
        rec = {"offset": p, "tag": tag, "class": CLASS_NAMES[tag]}
        if tag == 4:
            i, x, y, z, nxt, unk = struct.unpack("<hHHHhh", b)
            rec.update(id=i, x=x, y=y, z=z, next=nxt, unk=unk)
        elif tag == 0x6c:
            v = struct.unpack("<5h4BhB6h", b)
            rec.update(id=v[0], x=v[1], y=v[2], w=v[3], h=v[4], a=v[5], b=v[6],
                       c=v[7] - 256 if v[7] > 127 else v[7], d=v[8], e=v[9], f=v[10],
                       script=v[11], g=list(v[12:]))
        else:
            i, x, y = struct.unpack_from("<hhh", b, 0)
            rec.update(id=i, x=x, y=y)
            o = 6
            if tag in (0, 2, 5, 8, 9, 10, 11):
                raw = struct.unpack_from("<i", b, o)[0]
                rec["angle"] = None if raw == -0x80000000 else raw * FIX
                o += 4
            if tag in (0, 2):
                rec["scale"] = struct.unpack_from("<i", b, o)[0] * FIX
                o += 4
            if tag == 5:
                t, own, unk, grp, vet = struct.unpack_from("<5B", b, o)
                rec.update(type=t, owner=own, unk=unk, group=grp, veterancy=vet)
            elif tag == 6:
                t, own, fac, flag = struct.unpack_from("<4B", b, o)
                rec.update(type=t, owner=own, faction=fac, flag=flag)
            elif tag in (0, 10):
                o = _decor(b, o, rec)
                if tag == 10:
                    rec["unk_u32"] = struct.unpack_from("<i", b, o)[0]
            elif tag == 2:
                o = _decor(b, o, rec)
                h, ab = struct.unpack_from("<hB", b, o)
                rec.update(height=h / 1000.0, absolute=ab)
            elif tag == 8:
                a, bb, mesh, h, ab, l1, l2 = struct.unpack_from("<BBhhBhh", b, o)
                rec.update(a=a, b=bb, mesh=mesh, height=h / 1000.0, absolute=ab, link_a=l1, link_b=l2)
            elif tag == 9:
                u, mesh, a, bb = struct.unpack_from("<Bhhh", b, o)
                rec.update(unk=u, mesh=mesh, unk_a=a, unk_b=bb)
            elif tag == 11:
                u, mesh, cap = struct.unpack_from("<Bhh", b, o)
                rec.update(unk=u, mesh=mesh, capacity=cap)
        yield rec
        p += 1 + _SIZES[tag]


def type_name(rec):
    tag = rec["tag"]
    if tag == 5:
        t = rec["type"]
        return UNIT_TYPES[t] if t < len(UNIT_TYPES) else f"unit_{t}"
    if tag == 6:
        names = BUILDING_TYPES[FACTIONS[rec["faction"]]] if rec["faction"] < 3 else []
        t = rec["type"]
        return names[t] if t < len(names) else f"building_{t}"
    if "mesh" in rec:
        m = rec["mesh"]
        if m == -1:
            return f"decal_{rec.get('texture', 0)}"
        if 0 <= m < len(PROP_MESHES) and PROP_MESHES[m]:
            return PROP_MESHES[m].rsplit(".", 1)[0]
        return f"mesh_{m}"
    if tag == 0x6c:
        return f"area_script_{rec['script']}" if rec["script"] != -1 else "area"
    return rec["class"]


def read_level_info(path):
    players = []
    if os.path.exists(path):
        root = ET.parse(path).getroot()
        for p in root.findall("Player"):
            fac = p.find("Faction")
            players.append({"control": p.get("control"),
                            "faction": fac.get("value") if fac is not None else None})
    return players


def owner_name(owner, players):
    if owner < len(players):
        return f"{owner}:{players[owner]['control']}/{players[owner]['faction']}"
    return f"{owner}:neutral"


def load(path):
    """path = level folder or *_entities.bin. Returns (level name, folder, records, players)."""
    if os.path.isdir(path):
        path = glob.glob(os.path.join(path, "*_entities.bin"))[0]
    folder = os.path.dirname(path)
    level = os.path.basename(path)[:-len("_entities.bin")]
    with open(path, "rb") as f:
        records = list(read_records(f.read()))
    players = read_level_info(os.path.join(folder, level + "_level_info.xml"))
    for r in records:
        r["name"] = type_name(r)
        if "owner" in r:
            r["owner_name"] = owner_name(r["owner"], players)
    return level, folder, records, players


CSV_FIELDS = ["offset", "class", "id", "name", "owner_name", "x", "y", "angle", "scale",
              "type", "owner", "faction", "group", "veterancy", "mesh", "w", "h", "script", "next"]


def write_csv(records, path):
    with open(path, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, CSV_FIELDS, extrasaction="ignore")
        w.writeheader()
        for r in records:
            w.writerow(r)


OWNER_COLOURS = [(40, 120, 255), (255, 50, 40), (255, 210, 0)]


def draw(records, folder, level, out_path, scale=3, props=True):
    """Draws the entities as labelled dots over the light/height map."""
    from PIL import Image, ImageDraw
    hm = glob.glob(os.path.join(folder, "*_light_and_height_map.tga"))
    if hm:
        img = Image.open(hm[0]).convert("RGB")
    else:
        img = Image.new("RGB", (257, 257), (40, 40, 40))
    img = img.resize((img.width * scale, img.height * scale), Image.NEAREST)
    img = Image.blend(img, Image.new("RGB", img.size, (0, 0, 0)), 0.35)
    d = ImageDraw.Draw(img)
    k = scale / UNITS_PER_PIXEL

    def pt(x, y):
        return x * k, y * k

    for r in records:
        if r["tag"] == 0x6c:
            x0, y0 = pt(r["x"], r["y"])
            x1, y1 = pt(r["x"] + r["w"], r["y"] + r["h"])
            d.rectangle([x0, y0, x1, y1], outline=(0, 255, 255))
            d.text((x0 + 2, y0 + 1), f"A{r['id']} s{r['script']}", fill=(0, 255, 255))
    byid = {r["id"]: r for r in records if r["tag"] == 4}
    for r in records:
        if r["tag"] == 4:
            x, y = pt(r["x"], r["y"])
            n = byid.get(r["next"])
            if n and r["next"]:
                d.line([x, y, *pt(n["x"], n["y"])], fill=(160, 255, 160))
            d.ellipse([x - 2, y - 2, x + 2, y + 2], fill=(160, 255, 160))
            d.text((x + 3, y - 5), f"W{r['id']}", fill=(160, 255, 160))
    if props:
        for r in records:
            if r["tag"] in (0, 2, 8, 9, 10, 11):
                x, y = pt(r["x"], r["y"])
                c = (230, 140, 255) if r["tag"] in (8, 9, 10, 11) else (120, 120, 120)
                d.point([x, y], fill=c) if r["tag"] in (0, 2) else d.rectangle([x - 2, y - 2, x + 2, y + 2], outline=c)
                if r["tag"] in (8, 9, 10, 11):
                    d.text((x + 3, y - 5), f"{r['name']}", fill=c)
    for r in records:
        if r["tag"] in (5, 6):
            x, y = pt(r["x"], r["y"])
            c = OWNER_COLOURS[r["owner"]] if r["owner"] < 3 else (255, 255, 255)
            if r["tag"] == 6:
                d.rectangle([x - 4, y - 4, x + 4, y + 4], fill=c, outline=(255, 255, 255))
            else:
                d.ellipse([x - 3, y - 3, x + 3, y + 3], fill=c, outline=(0, 0, 0))
            label = r["name"].split(" ")[0] + (f"#{r['id']}" if r["id"] else "")
            d.text((x + 5, y - 5), label, fill=(255, 255, 255))
    d.text((4, 4), f"{level}: blue=owner 0, red=owner 1, yellow=neutral; squares=buildings, "
                   f"dots=units, cyan=areas, green=waypoints", fill=(255, 255, 255))
    img.save(out_path)


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 1
    out = argv[2] if len(argv) > 2 else "."
    os.makedirs(out, exist_ok=True)
    level, folder, records, players = load(argv[1])
    base = os.path.join(out, level + "_entities")
    with open(base + ".json", "w", encoding="utf-8") as f:
        json.dump({"level": level, "players": players, "entities": records}, f, indent=1)
    write_csv(records, base + ".csv")
    draw(records, folder, level, base + ".png")
    counts = {}
    for r in records:
        counts[r["class"]] = counts.get(r["class"], 0) + 1
    print(level, counts, "->", base + ".{json,csv,png}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
