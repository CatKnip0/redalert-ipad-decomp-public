"""Checks an extracted version against the app it came from.

  python tools/assets/verify.py "<path>/Red Alert.app" --version 1.8.20 [--out assets]

- every file of the app is in original/ byte for byte (except the ones listed as left out), and so is every file of the
  archive and every resource of the sprite pack;
- every manifest entry's SHA-256 is right, and every file it says was made exists;
- every PNG and JPEG opens, every JSON parses, every WAV has the samples its header promises;
- every model: triangles, vertices, texture coordinates, colours of every frame, worked out again from the .glb, equal the
  original file's numbers.
"""
import argparse
import hashlib
import json
import multiprocessing
import os
import struct
import sys
import wave

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import numpy as np  # noqa: E402
from PIL import Image  # noqa: E402
import models  # noqa: E402
from vfs import find_vfs, read_vfs  # noqa: E402


def matrix(n):
    m = np.eye(4)
    if "rotation" in n:
        m[:3, :3] = models._quat_matrix(n["rotation"])
    m[:3, :3] = m[:3, :3] * n.get("scale", [1, 1, 1])
    m[:3, 3] = n.get("translation", [0, 0, 0])
    return m


def check_model(src, glb):
    """-> largest difference of a vertex coordinate, relative to the model's size"""
    raw = open(src, "rb").read()
    objs = models.load(raw, src)
    j, acc = models.read_glb(open(glb, "rb").read())
    F = max(models.frame_count(o) for o in objs)
    nodes = {n.get("name"): (i, n) for i, n in enumerate(j["nodes"])}
    chan = {}
    for c in j.get("animations", [{"channels": []}])[0]["channels"]:
        s = j["animations"][0]["samplers"][c["sampler"]]
        assert s["interpolation"] == "STEP" and len(acc(s["input"])) == F + 1
        chan[c["target"]["node"], c["target"]["path"]] = acc(s["output"])
    worst = 0.0
    mesh = src.lower().endswith(".mesh")
    for o in objs:
        i, n = nodes["object_%d" % o["id"]]
        drawable = o["pos"] and o["idx"] is not None and len(o["idx"]) and len(o["pos"][0])
        assert bool(drawable) == ("mesh" in n), "missing object"
        if not drawable:
            continue
        prim = j["meshes"][n["mesh"]]["primitives"][0]
        want = o["idx"][:len(o["idx"]) // 3 * 3].reshape(-1, 3)
        assert (acc(prim["indices"]).reshape(-1, 3) == (want[:, ::-1] if mesh else want)).all(), "triangles"
        for k, key in (("uv", "TEXCOORD_0"), ("col", "COLOR_0")):
            assert bool(o[k]) == (key in prim["attributes"]), key + " left out"
        base = {k: acc(v).astype(np.float64) for k, v in prim["attributes"].items()}
        size = max(np.abs(o["pos"][0] / 65536).max(), 1e-3)
        for f in range(models.frame_count(o)):
            w = chan.get((i, "weights"))
            cur = dict(base)
            if w is not None:
                for t, x in zip(prim["targets"], w.reshape(F + 1, -1)[f]):
                    if x:
                        for k, v in t.items():
                            cur[k] = cur[k] + x * acc(v)
            nd = dict(n)
            for k in ("translation", "rotation", "scale"):
                if (i, k) in chan:
                    nd[k] = chan[i, k][f].astype(np.float64)
            m = matrix(nd)
            got = cur["POSITION"] @ m[:3, :3].T + m[:3, 3]
            p = o["pos"][min(f, len(o["pos"]) - 1)] / 65536
            if o["mat"] is not None and len(o["mat"]):
                q = o["mat"][min(f, len(o["mat"]) - 1)] / 65536
                p = p @ q[:3] + q[3]
            worst = max(worst, np.abs(got - p).max() / size)
            if "TEXCOORD_0" in cur:
                u = o["uv"][min(f, len(o["uv"]) - 1)] / 65536
                assert np.abs(cur["TEXCOORD_0"][:len(u)] * [1, -1] + [0, 1] - u).max() < 1e-5 * max(1, np.abs(u).max()), "texture coordinates"
            if "COLOR_0" in cur:
                c = models.srgb_to_linear(o["col"][min(f, len(o["col"]) - 1)])
                assert np.abs(cur["COLOR_0"][:len(c)] - c).max() < 1e-6, "colours"
    return worst


def check(a):
    orig, modern, r = a
    try:
        src = os.path.join(orig, r["original"])
        assert hashlib.sha256(open(src, "rb").read()).hexdigest() == r["sha256"], "SHA-256"
        x = 0.0
        files = [f for f in r["modern"] if not f.startswith("...")]
        if files and files[0].endswith("sprite.json"):
            d = os.path.dirname(files[0])
            files += [d + "/" + q["image"] for q in json.load(open(os.path.join(modern, files[0]), encoding="utf-8"))["frames"] if "image" in q]
        for f in files:
            p = os.path.join(modern, f)
            low = f.lower()
            assert os.path.getsize(p) > 0, "empty"
            if low.endswith((".png", ".jpg", ".gif")):
                with Image.open(p) as im:
                    im.load()
            elif low.endswith((".json", ".tmj")):
                json.load(open(p, encoding="utf-8"))
            elif low.endswith(".wav"):
                with wave.open(p) as w:
                    n = w.getnframes() * w.getnchannels() * w.getsampwidth()
                    x = 1 if len(w.readframes(w.getnframes())) != n else 0
                    assert not x, "samples missing"
            elif low.endswith(".glb"):
                x = check_model(src, p)
                assert x < 1e-4, "vertices differ by %g of the model's size" % x
        return r["path"], len(files), x, None
    except Exception as e:  # noqa: BLE001
        return r["path"], 0, 0.0, repr(e)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("app")
    ap.add_argument("--version", required=True)
    ap.add_argument("--out", default=os.path.join(HERE, "..", "..", "assets"))
    ap.add_argument("--workers", type=int, default=4)
    a = ap.parse_args()
    orig, modern = (os.path.abspath(os.path.join(a.out, k, a.version)) for k in ("original", "modern"))
    man = json.load(open(os.path.join(modern, "manifest.json"), encoding="utf-8"))
    bad, n = [], 0
    for d, _, fs in os.walk(a.app):
        for f in fs:
            p = os.path.join(d, f)
            rel = os.path.relpath(p, a.app).replace(os.sep, "/")
            if rel in man["left_out"]:
                continue
            n += 1
            q = os.path.join(orig, "app", rel)
            if not os.path.exists(q) or open(p, "rb").read() != open(q, "rb").read():
                bad.append("app file " + rel)
    data, ents, _ = read_vfs(find_vfs(a.app))
    have = {r["sha256"] for r in man["files"]}
    miss = sum(hashlib.sha256(data[o:o + s]).hexdigest() not in have for o, _, s in ents)
    pack = next(open(os.path.join(orig, r["original"]), "rb").read() for r in man["files"] if r["path"].lower() == "df0_0")
    miss_pack = sum(hashlib.sha256(pack[r["offset"]:r["offset"] + r["size"]]).hexdigest() not in have for r in man["pack"])
    covered = sum(r["size"] for r in man["pack"])
    print("app files equal: %d, archive files missing: %d of %d, pack resources missing: %d of %d (%d of %d bytes covered)"
          % (n, miss, len(ents), miss_pack, len(man["pack"]), covered, len(pack)))
    if miss or miss_pack or covered != len(pack):
        bad.append("archive or pack incomplete")
    with multiprocessing.Pool(a.workers) as pool:
        res = pool.map(check, [(orig, modern, r) for r in man["files"]], chunksize=8)
    bad += ["%s: %s" % (p, e) for p, _, _, e in res if e]
    glb = [x for p, _, x, _ in res if p.lower().endswith((".sme", ".mesh"))]
    print("%d original files, %d converted files opened, %d models rebuilt (largest difference %.1e of the model's size), %d problems"
          % (len(res), sum(k for _, k, _, _ in res), len(glb), max(glb), len(bad)))
    for b in bad[:30]:
        print("  BAD", b)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
