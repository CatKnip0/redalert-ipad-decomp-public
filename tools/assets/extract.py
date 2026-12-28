"""Game files -> assets/original/<version>/ (EA's formats, unpacked, with their real names) and
assets/modern/<version>/ (the same files as PNG, glTF, WAV, JSON, XML, Tiled maps ...).

  python tools/assets/extract.py "<path>/Red Alert.app" --version 1.8.20 [--out assets] [--workers 4]

A converted file keeps the whole original name and adds an extension: Meshes/bear_idle.mesh -> Meshes/bear_idle.mesh.glb.
manifest.json lists every original file with its size, SHA-256 and what was made from it. Needs Pillow, numpy and
texture2ddecoder. Your own copy of the game is the only source; nothing is downloaded.
"""
import argparse
import csv
import functools
import hashlib
import io
import json
import multiprocessing
import os
import re
import shutil
import sqlite3
import struct
import sys
import tempfile
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from PIL import Image  # noqa: E402
import entities  # noqa: E402
import fonts  # noqa: E402
import menus  # noqa: E402
import misc  # noqa: E402
import models  # noqa: E402
import particles  # noqa: E402
import pvr  # noqa: E402
import scripts  # noqa: E402
import sprites  # noqa: E402
import stats  # noqa: E402
import tilemap  # noqa: E402
from vfs import find_vfs, read_vfs  # noqa: E402
from vfs_hash import vfs_hash  # noqa: E402

# Left out of assets/original: the purchase licence, which identifies the buyer. It is not part of the game.
PRIVATE = ("sc_info/", "itunesmetadata.plist", "embedded.mobileprovision")
AS_IS = {"wav": "already an open format (PCM)", "mp3": "already an open format", "jpg": "already an open format",
         "gif": "already an open format", "html": "already readable"}
TEXT = {"txt", "uni", "bag", "h", "log", "bat", "xml", "xsprite", "xentity", "xtiledmap", "xascript", "xscript",
        "xworld", "xgdf", "xtileset", "xeosscript"}


class Game:
    """All files of one version by path; bytes are read when asked for."""

    def __init__(self, root):
        self.root = root
        self.files = {}
        for r, _, fs in os.walk(root):
            for f in fs:
                p = os.path.relpath(os.path.join(r, f), root).replace(os.sep, "/")
                q = p.split("/", 1)[1]  # app/..., archive/..., pack/...
                if q.lower() not in self.files or p.startswith("app/"):
                    self.files[q.lower()] = p

    def read(self, name):
        p = self.files.get(name.lower())
        if p is None:
            return None
        with open(os.path.join(self.root, p), "rb") as f:
            return f.read()


GAME = None
OUT = None


def _init(root, out):
    global GAME, OUT
    GAME, OUT = Game(root), out


def put(rel, data):
    p = os.path.join(OUT, rel)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, "wb") as f:
        f.write(data.encode("utf-8", "surrogatepass") if isinstance(data, str) else data)
    return rel


def put_json(rel, obj):
    return put(rel, json.dumps(obj, indent=1, ensure_ascii=False))


def put_png(rel, im):
    b = io.BytesIO()
    im.save(b, "PNG")
    return put(rel, b.getvalue())


def put_csv(rel, rows):
    s = io.StringIO()
    csv.writer(s, lineterminator="\n").writerows(rows)
    return put(rel, "\ufeff" + s.getvalue())  # the mark makes Excel read it as UTF-8


@functools.lru_cache(8)
def image(name):
    b = GAME.read(name)
    if b is None:
        return None
    if name.lower().endswith(".pvr"):
        return pvr.pvr_to_image(b)
    if name.lower().endswith(".png"):
        return misc.open_png(b)[0]
    return Image.open(io.BytesIO(b))


@functools.lru_cache(16)
def model_texture(tex):
    stem = "Meshes/" + re.split(r"[\\/]", tex)[-1]
    im = image(stem + ".pvr")
    if im is None:
        im = image(stem + ".png")
    if im is None:
        return None
    im = im.convert("RGBA")
    a = im.getchannel("A").histogram()
    soft = sum(a[26:230]) > 0.05 * sum(a)
    b = io.BytesIO()
    (im if min(im.getchannel("A").getextrema()) < 255 else im.convert("RGB")).save(b, "PNG")
    return b.getvalue(), soft


def sprite(rel, data, textures):
    """Sheet layout as JSON, every frame as a PNG."""
    wide = True
    s = sprites.Sprite(data)
    if s.trailing:  # the 480 x 320 build stores animation offsets as bytes
        s, wide = sprites.Sprite(data, wide_aframes=False), False
    if s.trailing:
        raise ValueError("%d bytes left over" % s.trailing)
    j = {"textures": textures, "frames": [], "animations": [],
         "modules": [list(v) for v in zip(s.mx, s.my, s.mw, s.mh)]}
    outs = []
    im = image(textures[0]) if textures else None
    if im is not None:
        im = im.convert("RGBA")
    for f in range(s.frame_count):
        x0, y0, x1, y1 = s.bounds(f)
        fr = {"x": x0, "y": y0, "w": x1 - x0, "h": y1 - y0,
              "parts": [{k: m[k] for k in ("module", "x", "y", "flags")} for m in s.modules(f)]}
        if im is not None and x1 > x0 and y1 > y0:
            fr["image"] = "frame_%03d.png" % f
            outs.append(put_png("%s/%s" % (rel, fr["image"]), s.render(f, im, pad=0)[0]))
        j["frames"].append(fr)
    for a in range(len(s.anim_start) - 1):
        r = range(s.anim_start[a], s.anim_start[a + 1])
        j["animations"].append([{"frame": s.aframe[i], "x": s.ax[i], "y": s.ay[i], "time": s.atime[i],
                                 "flags": s.aflags[i]} for i in r])
    j["wide_animation_offsets"] = wide
    return [put_json(rel + "/sprite.json", j)] + outs


def level(rel, data):
    """*_tilemap.bin -> a Tiled map (tiles + entities as objects) and an overview picture."""
    with tempfile.TemporaryDirectory() as t:
        p = os.path.join(t, "x")
        open(p, "wb").write(data)
        m = tilemap.load_tilemap(p)
        info = GAME.read(rel.replace("_tilemap.bin", "_level_info.xml"))
        text = info.decode("utf-8", "replace")
        ts_name, img_name = [re.search(r"<Tileset[^>]*\s%s\s*=\s*\"([^\"]+)\"" % k, text).group(1) for k in ("sprite", "image")]
        open(p, "wb").write(GAME.read(ts_name))
        rects = tilemap.load_tileset(p)
    atlas = image(img_name)
    size = max(r[2] for r in rects)
    gap = min(r[0] for r in rects)
    step, cols = size + 2 * gap, atlas.width // (size + 2 * gap)
    H, V, D = 0x80000000, 0x40000000, 0x20000000
    flag = {0: 0, 1: H, 2: V, 3: H | V, 4: H | D, 5: H | V | D, 6: D, 7: V | D}
    gids = []
    for tile, o in zip(m["tiles"], m["orient"]):
        x, y, _, _, ro = rects[tile]
        gids.append((y // step * cols + x // step + 1) | flag[tilemap.combine_orient(o, ro)])
    depth = rel.count("/")
    objs, k = [], size / 30.0
    ent = GAME.read(rel.replace("_tilemap.bin", "_entities.bin"))
    for i, r in enumerate(entities.read_records(ent) if ent else []):
        o = {"id": i + 1, "name": entities.type_name(r), "type": r["class"], "x": r["x"] * k, "y": r["y"] * k,
             "width": 0, "height": 0, "rotation": r.get("angle") or 0, "visible": True}
        if r["tag"] == 0x6C:
            o.update(width=r["w"] * k, height=r["h"] * k)
        else:
            o["point"] = True
        o["properties"] = [{"name": n, "type": {int: "int", float: "float"}.get(type(v), "string"),
                            "value": v if isinstance(v, (int, float)) else json.dumps(v)}
                           for n, v in r.items() if v is not None and n not in ("x", "y", "class", "offset")]
        objs.append(o)
    tmj = {"type": "map", "version": "1.10", "tiledversion": "1.10.2", "orientation": "orthogonal", "renderorder": "right-down",
           "width": m["width"], "height": m["height"], "tilewidth": size, "tileheight": size, "infinite": False,
           "nextlayerid": 3, "nextobjectid": len(objs) + 1,
           "tilesets": [{"firstgid": 1, "name": os.path.basename(ts_name)[:-4], "image": "../" * depth + img_name + (
               "" if img_name.lower().endswith(".png") else ".png"), "imagewidth": atlas.width, "imageheight": atlas.height,
               "tilewidth": size, "tileheight": size, "margin": gap, "spacing": 2 * gap, "columns": cols,
               "tilecount": cols * (atlas.height // step)}],
           "layers": [{"id": 1, "type": "tilelayer", "name": "terrain", "x": 0, "y": 0, "width": m["width"], "height": m["height"],
                       "opacity": 1, "visible": True, "data": gids},
                      {"id": 2, "type": "objectgroup", "name": "entities", "draworder": "index", "x": 0, "y": 0, "opacity": 1,
                       "visible": True, "objects": objs}]}
    pic = tilemap.render(m, rects, atlas.convert("RGB"), 30)
    b = io.BytesIO()
    pic.save(b, "JPEG", quality=90)
    return [put(rel + ".tmj", json.dumps(tmj, ensure_ascii=False)), put(rel + ".jpg", b.getvalue())]


def table(rel, data):
    n = os.path.basename(rel).lower()
    side = next((s for s in stats.SIDES if s in n), None)
    meshes = models.SLOT_FILE
    recs = (stats.read_units(data) if n == "unit_stats.bin" else stats.read_buildings(data, side) if n.startswith("building_stats") else
            stats.read_bullets(data) if n == "bullet_stats.bin" else stats.read_sw(data) if n == "sw_stats.bin" else
            stats.read_unit_anims(data, meshes) if n == "unit_anim_stats.bin" else
            stats.read_building_anims(data, side, meshes) if n.startswith("building_anim") else stats.read_attack_priorities(data))
    for r in recs:
        r.pop("used_by", None)
    cols = list(recs[0])
    return [put_json(rel + ".json", recs),
            put_csv(rel + ".csv", [cols] + [["|".join(map(str, r[c])) if isinstance(r[c], list) else r[c] for c in cols] for r in recs])]


def convert(rel, data):
    """-> (files made, note). An exception is a file that should convert and did not."""
    low = rel.lower()
    base = low.rsplit("/", 1)[-1]
    ext = base.rsplit(".", 1)[-1] if "." in base else ""
    if not data:
        return [], "empty file"
    if base == "itunesartwork":  # the shop's picture, stored without an extension
        kind = "png" if data[:4] == b"\x89PNG" else "jpg"
        return [put(rel + "." + kind, data)], "already an open format"
    if ext in AS_IS:
        return [put(rel, data)], AS_IS[ext]
    if ext == "png":
        im, crushed = misc.open_png(data)
        return ([put_png(rel, im)], "Apple's PNG variant made standard") if crushed else ([put(rel, data)], "already an open format")
    if ext == "pvr":
        im = pvr.pvr_to_image(data)
        if im is None:
            raise ValueError("pixel type 0x%x" % (struct.unpack_from("<I", data, 16)[0] & 255))
        return [put_png(rel + ".png", im)], None
    if ext == "tga":
        im = Image.open(io.BytesIO(data))
        im.load()
        out = [put_png(rel + ".png", im)]
        if low.endswith("_light_and_height_map.tga") and im.mode == "RGBA":
            out += [put_png(rel + ".light.png", im.convert("RGB")), put_png(rel + ".height.png", im.getchannel("A"))]
        return out, None
    if ext in ("sme", "mesh"):
        glb, x = models.to_glb(data, rel, model_texture, lambda f: GAME.read("Meshes/" + f))
        return [put(rel + ".glb", glb)], "texture not in the game: " + ", ".join(x["missing_textures"]) if "missing_textures" in x else None
    if ext == "spr":
        stem = rel[:-4]
        if low.startswith("df0_0.resources/"):
            n = int(re.search(r"(\d+)", base).group(1)) + 1
            tex = []
            while t := next((x for x in ("%s/%03d.%s" % (os.path.dirname(rel), n, e) for e in ("pvr", "png"))
                             if x.lower() in GAME.files), None):
                tex.append(t)
                n += 1
        else:
            tex = [stem + e for e in (".pvr", ".png") if (stem + e).lower() in GAME.files][:1]
        return sprite(rel, data, tex), None if tex else "no texture of its own name"
    if ext == "rff":
        f = fonts.Font(data)
        g = {"U+%04X" % c: {"char": chr(c), "advance": a, "pieces": [dict(zip(("x", "y", "dx", "dy", "w", "h"), q)) for q in ps]}
             for c, (a, ps) in sorted(f.glyphs.items())}
        return [put_json(rel + ".json", {"texture": os.path.basename(rel)[:-4] + ".pvr.png", "ascent": f.ascent, "descent": f.descent,
                                         "line_gap": f.line_gap, "line_height": f.line_height, "glyphs": g})], None
    if low.endswith("_tilemap.bin"):
        return level(rel, data), None
    if low.endswith("_tileset.bin"):
        n = struct.unpack_from("<H", data)[0]
        return [put_json(rel + ".json", [dict(zip(("x", "y", "w", "h", "orient"), struct.unpack_from("<4hB", data, 2 + 10 * i)))
                                         for i in range(n)])], None
    if low.endswith("_entities.bin"):
        recs = list(entities.read_records(data))
        for r in recs:
            r["name"] = entities.type_name(r)
        cols = [c for c in entities.CSV_FIELDS if c != "owner_name"]
        return [put_json(rel + ".json", recs), put_csv(rel + ".csv", [cols] + [[r.get(c, "") for c in cols] for r in recs])], None
    if low.startswith("stats/") and ext == "bin":
        return table(rel, data), None
    if low.startswith("particles/") and ext == "bin":
        return [put_json(rel + ".json", particles.read_effect(data) if "_effect" in base else particles.read_system(data))], None
    if low.startswith("scripts/") and ext == "bin":
        x = scripts.decompile(data, os.path.basename(rel)[:-4])
        if scripts.compile_xml(x) != data:
            raise ValueError("the XML does not compile back to the same bytes")
        return [put(rel + ".xml", x)], None
    if base == "menuwaypoints.bin":
        return [put_json(rel + ".json", menus.read_waypoints(data))], None
    if low.startswith("menu/") and ext == "bin":
        h = GAME.read("Menu/MenuId.h")
        ids = menus.menu_ids(misc.text_utf8(h)) if h else None
        try:
            m = menus.read_menus(data, ids)
        except (KeyError, struct.error):
            m = menus.read_menus(data, ids, wide_font=False)
        return [put_json(rel + ".json", m)], None
    if low.startswith("texts/generated/t_"):
        t = misc.read_strings(data, misc.string_ids(GAME.read("texts/chunk_config.txt")))
        return [put_json(rel + ".json", t)], None
    if low == "texts/generated/hdr":
        return [put_json(rel + ".json", misc.read_text_header(data))], None
    if ext == "xls":
        out = []
        for name, rows in misc.read_xls(data).items():
            if rows:
                out.append(put_csv("%s.%s.csv" % (rel, re.sub(r"[^\w-]+", "_", name)), rows))
        return out, "text and numbers of every sheet"
    if ext == "act":
        return [put_json(rel + ".json", misc.read_act(data))], None
    if ext in ("plist", "strings") or base == "coderesources":
        return [put_json(rel + ".json", misc.plist_json(data))] if data[:6] in (b"bplist", b"<?xml ") else [put(rel, misc.text_utf8(data))], None
    if ext == "sqlite":
        with tempfile.TemporaryDirectory() as t:
            p = os.path.join(t, "x")
            open(p, "wb").write(data)
            c = sqlite3.connect(p)
            sql = "\n".join(c.iterdump())
            c.close()
        return [put(rel + ".sql", sql + "\n")], None
    if ext == "fnt" and data[:4] == b"PLZP":
        return [put(rel + ".unpacked", zlib.decompress(data[12:]))], "the engine's own debug font, only decompressed (glyph format not worked out)"
    if ext in TEXT or base == "pkginfo":
        return [put(rel, misc.text_utf8(data))], "text, stored as UTF-8"
    if low == "df0_0" or low == "index":
        return [], "container: its contents are in df0_0.resources/"
    if low == "red alert":
        return [], "the program itself: see src/"
    if base == "thumbs.db":
        return [], "Windows folder thumbnails"
    if ext == "exe":
        return [], "EA's map index tool, a Windows program"
    raise ValueError("no converter")


def job(item):
    rel, stored = item
    data = open(os.path.join(GAME.root, stored), "rb").read()
    r = {"path": rel, "original": stored, "size": len(data), "sha256": hashlib.sha256(data).hexdigest()}
    try:
        r["modern"], note = convert(rel, data)
        if len(r["modern"]) > 6:
            r["modern"] = r["modern"][:1] + ["... %d frames" % (len(r["modern"]) - 1)]
        if note:
            r["note"] = note
    except Exception as e:  # noqa: BLE001 - reported, and the run ends with an error
        r["modern"], r["error"] = [], repr(e)
    return r


def unpack(app, root):
    """The bundle as it is, the archive's files under their names, the sprite pack's numbered resources."""
    dst = os.path.join(root, "app")
    skipped, have = [], {}
    for r, _, fs in os.walk(app):
        for f in sorted(fs):
            src = os.path.join(r, f)
            rel = os.path.relpath(src, app).replace(os.sep, "/")
            if rel.lower().startswith(PRIVATE):
                skipped.append(rel)
                continue
            to = os.path.join(dst, rel)
            os.makedirs(os.path.dirname(to), exist_ok=True)
            shutil.copyfile(src, to)
            have[rel.lower()] = to
    names = {}
    for ln in open(os.path.join(HERE, "data", "names.txt"), encoding="utf-8"):
        if ln.strip():
            names[vfs_hash(ln.strip())] = ln.strip()
    data, ents, _ = read_vfs(find_vfs(app))
    same = unnamed = 0
    files = {}
    for off, h, size in ents:
        blob = data[off:off + size]
        rel = names.get(h) or "_unnamed/%08x.bin" % h
        unnamed += h not in names
        files[rel.lower()] = blob
        if rel.lower() in have and open(have[rel.lower()], "rb").read() == blob:
            same += 1
            continue
        to = os.path.join(root, "archive", rel)
        os.makedirs(os.path.dirname(to), exist_ok=True)
        open(to, "wb").write(blob)
    # index: a header, then per resource u32 offset + u16 pack number (iPad), or only the offset (iPhone)
    idx, pack = files["index"], files["df0_0"]
    for start, step in ((40, 6), (28, 4)):
        offs = [struct.unpack_from("<I", idx, i)[0] for i in range(start, len(idx) - 3, step)]
        if offs[0] == 0 and offs == sorted(offs) and offs[-1] < len(pack):
            break
    else:
        sys.exit("the sprite pack's index has an unknown layout")
    known = {}
    for k, p in have.items():
        if k.startswith("sprites/"):
            known.setdefault(hashlib.sha256(open(p, "rb").read()).digest(), k)
    listing = []
    roles = {}
    for ln in open(os.path.join(HERE, "data", "pack_names.txt"), encoding="utf-8"):
        if ln[0] != "#":
            roles[int(ln.split(" ", 1)[0])] = ln.split(" ", 1)[1].strip()
    for i, o in enumerate(offs):
        end = min([x for x in offs if x > o], default=len(pack))
        blob = pack[o:end]
        if not blob:
            continue
        kind = "pvr" if blob[44:48] == b"PVR!" else "png" if blob[:4] == b"\x89PNG" else "spr"
        name = known.get(hashlib.sha256(blob).digest())
        listing.append({"resource": i, "offset": o, "size": len(blob), "kind": kind, "same_as": name})
        if not name and i in roles and len(offs) == 96:
            listing[-1]["file_name_in_1.8.20"] = roles[i]
        if not name:
            to = os.path.join(root, "pack", "df0_0.resources", "%03d.%s" % (i, kind))
            os.makedirs(os.path.dirname(to), exist_ok=True)
            open(to, "wb").write(blob)
    return {"archive_files": len(ents), "archive_files_also_loose_in_the_app": same, "archive_names_unknown": unnamed,
            "left_out": skipped, "pack": listing}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("app")
    ap.add_argument("--version", required=True)
    ap.add_argument("--out", default=os.path.join(HERE, "..", "..", "assets"))
    ap.add_argument("--workers", type=int, default=4)
    a = ap.parse_args()
    root = os.path.abspath(os.path.join(a.out, "original", a.version))
    out = os.path.abspath(os.path.join(a.out, "modern", a.version))
    for d in (root, out):
        if os.path.exists(d):
            sys.exit("%s exists already: move or delete it first" % d)
    info = unpack(a.app, root)
    print("unpacked:", {k: v for k, v in info.items() if k != "pack"}, "pack resources", len(info["pack"]), flush=True)
    game = Game(root)
    items = [(p.split("/", 1)[1], p) for p in sorted(game.files.values())]
    items = [i for i in items if not i[0].lower().endswith(".vfs")]
    with multiprocessing.Pool(a.workers, _init, (root, out)) as pool:
        recs = sorted(pool.imap_unordered(job, items, chunksize=4), key=lambda r: r["path"].lower())
    man = {"version": a.version, **info, "files": recs}
    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump(man, f, indent=1, ensure_ascii=False)
    bad = [r for r in recs if "error" in r]
    none = [r for r in recs if not r["modern"] and "error" not in r]
    print("%d files: %d converted, %d without a modern version, %d failed" % (len(recs), len(recs) - len(bad) - len(none), len(none), len(bad)))
    for r in none:
        print("  -", r["path"], ":", r["note"])
    for r in bad[:40]:
        print("  FAILED", r["path"], r["error"])
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
