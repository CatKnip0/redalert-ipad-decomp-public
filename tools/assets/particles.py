"""Reader for the particle definitions in particles/ (RA iPad 1.8.20).

Three kinds of file, all little-endian, all made of 32-bit signed integers.
Time values are milliseconds, distances/speeds are 1/1000 world units. The game
converts most of them to 16.16 fixed point at load time with `v / 1000 * 65536`
(FUN_0006a1f8); the decoder below returns the converted (float) values.

1. *_particle_system.bin and *_weather_system.bin  (one emitter; same format)
   Loaded by FUN_0006a1f8 into a 0xa0-byte definition. The game loads exactly 18
   of them, in this order (index used by the effect files):
     0 explosion_flame        6 dust_powder           12 abomb_ring1
     1 explosion_fumes        7 rocket_fumes          13 abomb_ring2
     2 explosion_debris       8 dust_weather_system   14 stage_explosion_flame
     3 fire_flame             9 light_weather_system  15 stage_explosion_fumes
     4 fire_fumes            10 fire_flame_only_once  16 stage_explosion_debris
     5 smoke_fumes           11 abomb_blast           17 rocket_angel_trail

   word  def+   field            meaning
   0     0x04   texture          index into the particle texture table (TEXTURES)
   1     0x08   loop             0 = one-shot: every pool slot is used once and the
                                 system ends when all have died; 1 = continuous: a
                                 dead particle is respawned at once
   2     0x0c   tex_env          glTexEnv mode: 0x104 GL_ADD (and additive blending
                                 SRC_ALPHA, ONE) or 0x2100 GL_MODULATE (blending
                                 SRC_ALPHA, ONE_MINUS_SRC_ALPHA)
   3     0x10   count_start      particles alive right after the start
   4     0x14   count_max        pool size = total particles (one-shot) or the
                                 steady-state count (loop)
   5     0x18   emit_time  ms    the alive count ramps linearly from count_start to
                                 count_max over this time
   6     0x1c   lifetime   ms    particle age limit
   7     0x20   time_scale /1000 multiplies the frame time for this system
   8,9   0x24/0x30 spawn_x min,max  /1000  spawn offset from the emitter, uniform
   10,11 0x28/0x34 spawn_y min,max  /1000
   12,13 0x2c/0x38 spawn_z min,max  /1000
   14,15 0x3c/0x40 speed min,max    /1000  initial speed (units/s)
   16,17 0x44/0x48 cone min,max     degrees from +Y (up); the azimuth is a random
                                 0..359 degrees
   18-20 0x4c-0x54 unused           copied but never read by the update/draw code
   21-23 0x58-0x60 accel x,y,z      /1000  initial acceleration (units/s^2)
   24-26 0x64-0x6c accel_damp x,y,z /1000  per frame acc *= (1 - damp * dt)
   then three keyframe tracks, each `u32 n` followed by n keys:
     size   : n x (t ms, size /1000)        half-width of the billboard
     colour : n x (t ms, r, g, b, a)        each channel a full 32-bit word, low
                                            byte used (0..255)
     rotation: n x (t ms, degrees)          roll about the view axis
   At load (FUN_00069ffc) every track gets an extra key at t = 0 (copy of the first
   key) if it starts later, and one at t_end = max(lifetime, last key of every
   track) (copy of the last key) if it ends earlier. Values are interpolated
   linearly in particle age.

2. *_particle_effect.bin  (a group of emitters spawned together)
   u32 count, then count x u32 system index (table above). The game loads 10:
     0 explosion  1 fire  2 smoke  3 dust  4 rocket  5 weather
     6 explosion_barrel  7 abomb  8 stage_explosion  9 rocket_angel

Usage:  python particles.py [particles_dir] [-o out.json]
"""
import json
import os
import struct
import sys

SYSTEMS = [
    "explosion_flame_particle_system.bin", "explosion_fumes_particle_system.bin",
    "explosion_debris_particle_system.bin", "fire_flame_particle_system.bin",
    "fire_fumes_particle_system.bin", "smoke_fumes_particle_system.bin",
    "dust_powder_particle_system.bin", "rocket_fumes_particle_system.bin",
    "dust_weather_system.bin", "light_weather_system.bin",
    "fire_flame_only_once_particle_system.bin", "abomb_blast_particle_system.bin",
    "abomb_ring1_particle_system.bin", "abomb_ring2_particle_system.bin",
    "stage_explosion_flame_particle_system.bin", "stage_explosion_fumes_particle_system.bin",
    "stage_explosion_debris_particle_system.bin", "rocket_angel_trail_particle_system.bin",
]

EFFECTS = [
    "explosion_particle_effect.bin", "fire_particle_effect.bin", "smoke_particle_effect.bin",
    "dust_particle_effect.bin", "rocket_particle_effect.bin", "weather_particle_effect.bin",
    "explosion_barrel_particle_effect.bin", "abomb_particle_effect.bin",
    "stage_explosion_particle_effect.bin", "rocket_angel_particle_effect.bin",
]

# Particle texture table (FUN_00067170, pairs at 0xf9570; all loaded with flags 0x8c80).
TEXTURES = [
    "particles/explosionFlameParticle.png", "particles/explosionFumesParticle.png",
    "particles/explosionDebrisParticle.png", "particles/fireFlameParticle.png",
    "particles/fireFumesParticle.png", "particles/smokeFumesParticle.png",
    "particles/DustPowderParticle.png", "particles/weatherCloud.png",
    "particles/weatherLight.png", "particles/abombBlast.png",
    "particles/abombSmoke.png", "particles/rocketAngelTrailParticle.png",
]

TEX_ENV = {0x104: "GL_ADD", 0x2100: "GL_MODULATE", 0x1e01: "GL_REPLACE", 0xbe2: "GL_BLEND"}


def read_system(data):
    """Returns the emitter definition as a dict (units: seconds, world units, degrees)."""
    w = struct.unpack("<%di" % (len(data) // 4), data[:len(data) // 4 * 4])
    p = 27
    k = lambda v: v / 1000.0
    d = {
        "texture": w[0],
        "texture_file": TEXTURES[w[0]] if 0 <= w[0] < len(TEXTURES) else None,
        "loop": w[1],
        "tex_env": w[2],
        "tex_env_name": TEX_ENV.get(w[2], hex(w[2])),
        "blend": "SRC_ALPHA,ONE" if w[2] == 0x104 else "SRC_ALPHA,ONE_MINUS_SRC_ALPHA",
        "count_start": w[3],
        "count_max": w[4],
        "emit_time": k(w[5]),
        "lifetime": k(w[6]),
        "time_scale": k(w[7]),
        "spawn_min": [k(w[8]), k(w[10]), k(w[12])],
        "spawn_max": [k(w[9]), k(w[11]), k(w[13])],
        "speed": [k(w[14]), k(w[15])],
        "cone_deg": [w[16], w[17]],
        "unused": [w[18], w[19], w[20]],
        "accel": [k(w[21]), k(w[22]), k(w[23])],
        "accel_damp": [k(w[24]), k(w[25]), k(w[26])],
    }
    n = w[p]; p += 1
    d["size_keys"] = [[k(w[p + 2 * i]), k(w[p + 2 * i + 1])] for i in range(n)]
    p += 2 * n
    n = w[p]; p += 1
    d["colour_keys"] = [[k(w[p + 5 * i])] + [w[p + 5 * i + j] & 0xff for j in range(1, 5)]
                        for i in range(n)]
    p += 5 * n
    n = w[p]; p += 1
    d["rotation_keys"] = [[k(w[p + 2 * i]), w[p + 2 * i + 1]] for i in range(n)]
    p += 2 * n
    if p * 4 != len(data):
        raise ValueError("size mismatch: parsed %d of %d bytes" % (p * 4, len(data)))
    # Padding done by the game at load (FUN_00069ffc / FUN_00069e6c / FUN_00069b5c).
    t_end = max(d["lifetime"], d["size_keys"][-1][0], d["colour_keys"][-1][0],
                d["rotation_keys"][-1][0])
    d["t_end"] = t_end
    for name in ("size_keys", "colour_keys", "rotation_keys"):
        keys = [list(x) for x in d[name]]
        if keys[0][0] > 0:
            keys.insert(0, [0.0] + keys[0][1:])
        if keys[-1][0] < t_end:
            keys.append([t_end] + keys[-1][1:])
        d[name + "_padded"] = keys
    return d


def read_effect(data):
    n = struct.unpack_from("<I", data)[0]
    ids = list(struct.unpack_from("<%dI" % n, data, 4))
    if 4 + 4 * n != len(data):
        raise ValueError("size mismatch")
    return {"systems": ids, "system_files": [SYSTEMS[i] for i in ids]}


def sample(keys, t):
    """Linear interpolation of a padded track at age t (seconds)."""
    for a, b in zip(keys, keys[1:]):
        if t <= b[0]:
            f = 0.0 if b[0] == a[0] else (t - a[0]) / (b[0] - a[0])
            return [x + (y - x) * f for x, y in zip(a[1:], b[1:])]
    return keys[-1][1:]


def load_all(folder):
    out = {"textures": TEXTURES, "systems": [], "effects": []}
    for i, name in enumerate(SYSTEMS):
        d = read_system(open(os.path.join(folder, name), "rb").read())
        d.update(index=i, file=name)
        out["systems"].append(d)
    for i, name in enumerate(EFFECTS):
        d = read_effect(open(os.path.join(folder, name), "rb").read())
        d.update(index=i, file=name)
        out["effects"].append(d)
    return out


def main(argv):
    folder = "."
    out_path = None
    args = list(argv)
    if "-o" in args:
        i = args.index("-o")
        out_path = args[i + 1]
        del args[i:i + 2]
    if args:
        folder = args[0]
    text = json.dumps(load_all(folder), indent=1)
    if out_path:
        with open(out_path, "w") as f:
            f.write(text)
    else:
        print(text)


if __name__ == "__main__":
    main(sys.argv[1:])
