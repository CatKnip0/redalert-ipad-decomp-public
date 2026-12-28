"""Reader for the game's balance tables in stats/ (and stats/multiplayer/).

Every file is a raw little-endian array that the game reads straight into a
fixed global (PFile::Read with a hard-coded size, loader at 0x3fe80 in the
1.8.20 iPad binary). There are no headers, counts or magic numbers. The
multiplayer folder holds alternative copies of the unit, building, bullet and
super-weapon tables; the game picks that folder when the match is multiplayer.

Units used below:
  world units  the map coordinate unit (positions are 16.16 fixed point).
  ms           milliseconds of game time.
  s            seconds (the game multiplies by 1000).

unit_stats.bin       39 rows x 45 int16 (90 bytes/row). Row = unit type id,
                     the same number mission scripts use for UNIT_TYPE_*.
   0 hp             hit points (current and max)
   1 speed          movement speed, world units/tick x10 (stored as f*0.1)
   2 sight          target acquisition / assist radius (compared squared)
   3 leash          give up a chase beyond this distance from the guard point
   4 range          weapon range (x1.25 while garrisoned)
   5 reload_ms      time between shots; a rank lowers it by field 14 %
   6 damage         damage per hit; -1 = use bullet_stats damage of field 8
   7 armor          armour class 0-3, column of the damage table (see below)
   8 bullet         row in bullet_stats.bin, -1 = unarmed
   9 death_value    copied into the unit's 64-bit time slot when it dies
  10 cost           price; also the experience a killer gains (x victim rank+1)
  11 ai_group       AI defence logic only checks it is >= 0 (meaning unknown)
  12 xp_per_rank    experience needed for each of the 3 veterancy ranks
  13 rank_damage    +% damage per rank
  14 rank_reload    -% reload time per rank
  15-17 unk15..17   copied into the unit object, use not found
  18 vehicle        1 for tracked/wheeled vehicles
  19-20 move_class  two small ints; units whose (20*2+19) differ are flagged
                    when they collide (locomotor / crush class, inferred)
  21 unk21          not read by the code found
  22 unk22          copied into the unit object
  23 flinch_damage  a hit doing at least this much plays a hit reaction, -1 off
  24 category       bit mask (8 infantry, 16 vehicle, 128 special, 8192 air);
                    not read by the code found
  25 side           0 Soviet, 1 Allied, 2 Japan (engineers use 2); not read
  26 flags          bit mask; 0x40 = keeps attacking after its target moves
  27 unk27          not read by the code found
  28 build_time_s   production time in seconds
  29-30 ring_scale  x/z scale of the selection ring sprite
  31-32 unk31..32   not read by the code found
  33-34 unk33..34   copied into the unit object
  35 accel          object stores 10/accel (16.16); inferred acceleration
  36 decel          same for deceleration (inferred)
  37-40 pick_box    /1000: grows the tap/selection box (+x/z, -x/z, +y, -y)
  41 altitude       flying height added to y for air units
  42 radius         /1000: half-size of the collision square
  43 unk43          /1000, stored next to the radius
  44 ring_sprite    selection ring sprite frame (+1 when drawn for an enemy)

building_stats_<side>.bin   17 rows x 37 int32 (148 bytes/row), one file per
                     side (soviets, allied, japanese). Row = building type.
   0-1 offset_x/z   model offset in world units
   2 unk2           byte stored in the object (footprint?)
   3 prereq         bit mask of building types needed before it can be built
                    (-1 = always, 0xff00 = never)
   4 side           0 Soviet, 1 Allied, 2 Japan, 3 neutral
   5 flags          bit mask, meaning unknown
   6-7 produces     64-bit mask of unit types the building can train
   8 tech_bits      unknown bit mask (only lab, radar, super weapon set it)
   9 sight          vision radius revealed around the building
  10 hp             hit points
  11 range          weapon range (100 for buildings without a weapon)
  12 reload_ms      time between shots
  13 damage         -1 = use the bullet damage
  14 armor          armour class (3 for every building)
  15 bullet         row in bullet_stats.bin, -1 = unarmed
  16 cost           price, and experience for whoever destroys it
  17 power          power drawn (negative = produced)
  18-20 unk18..20   20 is copied to a per-player table for defences
  21 build_time_s   construction time in seconds
  22 income_ms      refinery: interval between payouts
  23 income         refinery: credits per payout
  24 repair_delay_ms   time after the last hit before repairing may start
  25 repair_hp      hit points restored per repair tick
  26 repair_interval_ms
  27 repair_cost    credits charged per repair tick
  28-30 unk28..30
  31 ring_sprite    selection ring sprite frame
  32-35 box_adjust  /1000: stored as floats in the object (selection box?)
  36 height         stored as 16.16 in the object (bar/marker height, inferred)

bullet_stats.bin     32 rows x 11 int16 (22 bytes/row). Row = weapon id.
   0 damage         base damage per hit
   1 warhead        row of the damage table
   2 speed          projectile start speed
   3 unk3           not read by the code found (splash radius?)
   4-5 yaw_spread   random launch angle range, degrees
   6-7 pitch_spread random launch angle range, degrees
   8 arc_dist       distance scale for the arc height (20000 = flat)
   9 accel          speed gained over time
  10 homing         0 straight, 1/2 = guided, with smoke trail style 1 or 2

  Damage dealt = damage x TABLE[warhead][armor] (table in the binary at 0xe13a4):
      warhead 0: 100% 50% 25% 25%   (small arms)
      warhead 1: 100% 100% 50% 100% (cannon / anti-armour)
      warhead 2: damage is a % of the target's max hp
      warhead 3: 100% against everything
      warhead 4: kills infantry outright, 0% against armour 1-3

sw_stats.bin         4 rows x 5 int16 (super weapons / special powers).
   0 recharge_s, 1 radius, 2 damage per pulse (warhead 3),
   3 pulse_count (inferred), 4 pulse_ms

unit_anim_stats.bin  39 rows x 17 int16: mesh slot per animation state for each
                     unit type (-1 none). A turret mesh is slot+1. Mesh slot
                     names are in mesh_slots.csv (from the loader at 0x40ca8).
                     State order (inferred): 0 move, 1 idle, 2 idle2, 3 move2,
                     4 attack, 5 death, 6 death2, 7-9 attack variants,
                     10-11 airborne idle/move, 12-16 unused.

building_anim_stats_<side>.bin  17 buildings x 9 states x 6 (mesh slot, mode)
                     int16 pairs. States 5 and 6 hold the 33% and 66% damage
                     meshes; the others are normal/active variants (inferred).

attack_priorities.bin  41 rows x 43 int8. [attacker][target]; the target
                     score is distance / priority, so higher = preferred.
                     Rows 0-38 / columns 0-38 are unit types, row 40 is a
                     defence building (type 5) attacking, column 40 a type-5
                     building target, columns 41/42 other object classes.

Usage:
  python stats.py <stats folder> <output folder> [mesh_slots.csv]
      writes <name>.json + <name>.csv for every table, and all.json
  python stats.py diff <old stats folder> <new stats folder>
      prints the changed values as Markdown
"""
import csv
import json
import os
import struct
import sys

UNITS = [
    "Conscript", "Heavy Tank (Rhino)", "Tesla Trooper", "Apocalypse Tank", "Soviet Engineer",
    "Natasha", "Tanya", "War Bear", "Factory unit 8", "Javelin Soldier",
    "Peacemaker", "Prism Tank", "Attack Dog", "Paladin Tank", "Factory unit 14",
    "Sputnik", "Kirov", "MiG", "Allied Engineer", "Apollo Fighter",
    "Twinblade", "Special Transporter", "Century Bomber", "Prospector", "Flak Trooper",
    "Legionnaire", "Allied Helicopter", "Shinobi", "Izumi", "Imperial Warrior",
    "Tankbuster", "Japanese Engineer", "Rocket Angel", "Tsunami Tank", "Wave-Force Artillery",
    "Expander", "Sky-Wing", "Jet Tengu", "Chopper VX",
]

# Script names (UNIT_TYPE_*) where the mission scripts use them.
UNIT_SCRIPT_NAMES = {
    0: "CONSCRIPT", 1: "HEAVY_TANK", 3: "APOCALYPSE_TANK", 4: "ENGINEER", 7: "BEAR",
    9: "ROCKET_TROOPER", 10: "PEACEMAKER", 11: "PRISM_TANK", 12: "DOG", 13: "PALADIN",
    15: "SPUTNIK", 16: "KIROV", 17: "MIG", 18: "ALLIED_ENGINEER", 19: "JET_FIGHTER",
    20: "TWINBLADE", 22: "CENTURY_BOMBER", 23: "PROSPECTOR", 24: "FLAK_TROOPER",
    26: "ALLIED_HELLI", 27: "SHINOBI", 28: "IZUMI", 29: "IMPERIAL_WARRIOR", 30: "TANKBUSTER",
    31: "JAPAN_ENGINEER", 32: "ROCKET_ANGEL", 33: "TSUNAMI_TANK", 34: "WAVEFORCE",
    35: "EXPANDER", 36: "SKYWING", 37: "JET_TENGU", 38: "CHOPPER_VX",
}

BUILDING_TYPES = [
    "Construction Yard", "Power Plant", "Refinery", "Barracks", "War Factory",
    "Defence Tower", "Turret", "Battle Lab", "Observation Point", "Super Weapon",
    "Anti-Air Defence", "Sentry Gun Turret", "Sentry Gun Pistols", "Airfield",
    "Barracks (primary)", "War Factory (primary)", "Airfield (primary)",
]
# Faction-specific names from the build menu strings (None = generic name).
BUILDING_NAMES = {
    "soviets": {0: "Construction Yard", 1: "Reactor", 3: "Barracks", 5: "Tesla Coil",
                7: "Battle Lab", 10: "Flak Cannon", 13: "Airfield"},
    "allied": {0: "Construction Yard", 1: "Power Plant", 3: "Boot Camp", 4: "Armor Facility",
               5: "Prism Tower", 7: "Defense HQ", 10: "Missile Turret", 13: "Airbase"},
    "japanese": {0: "Construction Yard", 1: "Instant Generator", 3: "Instant Dojo",
                 4: "Mecha Bay", 5: "Wave-Force Tower", 7: "Nanotech Mainframe",
                 10: "Defender", 13: "Airfield"},
}

UNIT_FIELDS = [
    "hp", "speed", "sight", "leash", "range", "reload_ms", "damage", "armor", "bullet",
    "death_value", "cost", "ai_group", "xp_per_rank", "rank_damage", "rank_reload",
    "unk15", "unk16", "unk17", "vehicle", "move_class_a", "move_class_b", "unk21", "unk22",
    "flinch_damage", "category", "side", "flags", "unk27", "build_time_s",
    "ring_scale_x", "ring_scale_z", "unk31", "unk32", "unk33", "unk34", "accel", "decel",
    "pick_x_max", "pick_x_min", "pick_y_max", "pick_y_min", "altitude", "radius", "unk43",
    "ring_sprite",
]
BUILDING_FIELDS = [
    "offset_x", "offset_z", "unk2", "prereq", "side", "flags", "produces_lo", "produces_hi",
    "tech_bits", "sight", "hp", "range", "reload_ms", "damage", "armor", "bullet", "cost",
    "power", "unk18", "unk19", "unk20", "build_time_s", "income_ms", "income",
    "repair_delay_ms", "repair_hp", "repair_interval_ms", "repair_cost", "unk28", "unk29",
    "unk30", "ring_sprite", "box_adjust_0", "box_adjust_1", "box_adjust_2", "box_adjust_3",
    "height",
]
BULLET_FIELDS = ["damage", "warhead", "speed", "unk3", "yaw_min", "yaw_max", "pitch_min",
                 "pitch_max", "arc_dist", "accel", "homing"]
SW_FIELDS = ["recharge_s", "radius", "damage", "pulse_count", "pulse_ms"]
ANIM_STATES = ["move", "idle", "idle2", "move2", "attack", "death", "death2", "attack2",
               "attack3", "attack4", "air_idle", "air_move", "s12", "s13", "s14", "s15", "s16"]

DAMAGE_TABLE = [[1.0, 0.5, 0.25, 0.25], [1.0, 1.0, 0.5, 1.0], [1.0] * 4, [1.0] * 4,
                [1.0, 0.0, 0.0, 0.0]]

SIDES = ("soviets", "allied", "japanese")


def rows(data, fmt, count):
    size = struct.calcsize(fmt)
    if len(data) != size * count:
        raise ValueError(f"expected {size * count} bytes, got {len(data)}")
    return [list(struct.unpack_from(fmt, data, i * size)) for i in range(count)]


def unit_name(i):
    return UNITS[i] if 0 <= i < len(UNITS) else f"unit {i}"


def read_units(data):
    out = []
    for i, v in enumerate(rows(data, "<45h", 39)):
        rec = {"id": i, "name": unit_name(i), "script": UNIT_SCRIPT_NAMES.get(i)}
        rec.update(zip(UNIT_FIELDS, v))
        out.append(rec)
    return out


def read_buildings(data, side):
    out = []
    for i, v in enumerate(rows(data, "<37i", 17)):
        rec = {"id": i, "name": BUILDING_NAMES.get(side, {}).get(i, BUILDING_TYPES[i]),
               "type": BUILDING_TYPES[i]}
        rec.update(zip(BUILDING_FIELDS, v))
        mask = (v[6] & 0xffffffff) | (v[7] & 0xffffffff) << 32
        rec["produces"] = [unit_name(u) for u in range(64) if mask >> u & 1]
        rec["prereq_names"] = ([] if v[3] in (-1, 0xff00) else
                               [BUILDING_TYPES[b] for b in range(17) if v[3] >> b & 1])
        out.append(rec)
    return out


def read_bullets(data):
    out = []
    for i, v in enumerate(rows(data, "<11h", len(data) // 22)):
        rec = {"id": i}
        rec.update(zip(BULLET_FIELDS, v))
        rec["used_by"] = []
        out.append(rec)
    return out


def read_sw(data):
    return [dict(id=i, **dict(zip(SW_FIELDS, v))) for i, v in enumerate(rows(data, "<5h", 4))]


def read_unit_anims(data, meshes=None):
    out = []
    for i, v in enumerate(rows(data, "<17h", 39)):
        rec = {"id": i, "name": unit_name(i)}
        for state, slot in zip(ANIM_STATES, v):
            rec[state] = mesh_label(slot, meshes)
        out.append(rec)
    return out


def read_building_anims(data, side, meshes=None):
    out = []
    for i, v in enumerate(rows(data, "<108h", 17)):
        for s in range(9):
            pairs = v[s * 12:(s + 1) * 12]
            rec = {"building": i, "name": BUILDING_NAMES.get(side, {}).get(i, BUILDING_TYPES[i]),
                   "state": s}
            for k in range(6):
                rec[f"mesh{k}"] = mesh_label(pairs[2 * k], meshes)
                rec[f"mode{k}"] = pairs[2 * k + 1]
            out.append(rec)
    return out


def read_attack_priorities(data):
    n_cols = 43
    table = [list(struct.unpack_from(f"<{n_cols}b", data, r * n_cols))
             for r in range(len(data) // n_cols)]

    def label(i):
        if i < 39:
            return unit_name(i)
        return {39: "slot 39", 40: "defence building", 41: "object class 11",
                42: "object class 13"}[i]
    return [dict(attacker=label(r), **{label(c): table[r][c] for c in range(n_cols)})
            for r in range(len(table))]


def mesh_label(slot, meshes):
    if slot < 0:
        return None
    if meshes and slot in meshes:
        return f"{slot}:{meshes[slot]}"
    return slot


def load_meshes(path):
    if not path or not os.path.exists(path):
        return None
    with open(path, newline="") as f:
        return {int(r["slot"]): r["file"] for r in csv.DictReader(f)}


def read_folder(folder, meshes=None):
    """Returns {table name: list of row dicts} for every file present."""
    def raw(name):
        p = os.path.join(folder, name)
        if not os.path.exists(p):
            return None
        with open(p, "rb") as f:
            return f.read()

    tables = {}
    if (d := raw("unit_stats.bin")) is not None:
        tables["unit_stats"] = read_units(d)
    for side in SIDES:
        if (d := raw(f"building_stats_{side}.bin")) is not None:
            tables[f"building_stats_{side}"] = read_buildings(d, side)
    if (d := raw("bullet_stats.bin")) is not None:
        tables["bullet_stats"] = read_bullets(d)
        for u in tables.get("unit_stats", []):
            if 0 <= u["bullet"] < len(tables["bullet_stats"]):
                tables["bullet_stats"][u["bullet"]]["used_by"].append(u["name"])
        for side in SIDES:
            for b in tables.get(f"building_stats_{side}", []):
                if 0 <= b["bullet"] < len(tables["bullet_stats"]):
                    tables["bullet_stats"][b["bullet"]]["used_by"].append(f"{b['name']} ({side})")
        for b in tables["bullet_stats"]:
            b["used_by"] = sorted(set(b["used_by"]))
    if (d := raw("sw_stats.bin")) is not None:
        tables["sw_stats"] = read_sw(d)
    if (d := raw("unit_anim_stats.bin")) is not None:
        tables["unit_anim_stats"] = read_unit_anims(d, meshes)
    for side in SIDES:
        if (d := raw(f"building_anim_stats_{side}.bin")) is not None:
            tables[f"building_anim_stats_{side}"] = read_building_anims(d, side, meshes)
    if (d := raw("attack_priorities.bin")) is not None:
        tables["attack_priorities"] = read_attack_priorities(d)
    return tables


def write_csv(path, recs):
    cols = []
    for r in recs:
        cols += [k for k in r if k not in cols]
    with open(path, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=cols)
        w.writeheader()
        for r in recs:
            w.writerow({k: ("|".join(v) if isinstance(v, list) else v) for k, v in r.items()})


def dump(folder, out_dir, meshes=None):
    tables = read_folder(folder, meshes)
    os.makedirs(out_dir, exist_ok=True)
    for name, recs in tables.items():
        with open(os.path.join(out_dir, name + ".json"), "w", encoding="utf-8") as f:
            json.dump(recs, f, indent=1)
        write_csv(os.path.join(out_dir, name + ".csv"), recs)
    with open(os.path.join(out_dir, "all.json"), "w", encoding="utf-8") as f:
        json.dump(tables, f, indent=1)
    return tables


def diff(old_dir, new_dir):
    """Markdown lines describing every changed number between two stats folders."""
    old, new = read_folder(old_dir), read_folder(new_dir)
    lines = []
    for name in new:
        if name not in old:
            lines.append(f"- `{name}`: new table")
            continue
        for a, b in zip(old[name], new[name]):
            label = b.get("name") or b.get("attacker") or f"row {b.get('id')}"
            if "state" in b:
                label += f" state {b['state']}"
            for k, v in b.items():
                if k in ("used_by", "produces", "prereq_names"):
                    continue
                if a.get(k) != v:
                    lines.append(f"- `{name}` {label}: {k} {a.get(k)} -> {v}")
    return lines


if __name__ == "__main__":
    if len(sys.argv) >= 4 and sys.argv[1] == "diff":
        print("\n".join(diff(sys.argv[2], sys.argv[3])) or "no differences")
    elif len(sys.argv) >= 3:
        meshes = load_meshes(sys.argv[3] if len(sys.argv) > 3 else None)
        tables = dump(sys.argv[1], sys.argv[2], meshes)
        print(f"wrote {len(tables)} tables to {sys.argv[2]}")
    else:
        sys.exit(__doc__)
