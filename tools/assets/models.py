"""3D models (.sme, .mesh) -> glTF 2.0 (.glb).

.sme   big-endian chunks {u8 type, u32 size, u32 object id, payload}: 1 positions, 2 texture coordinates, 3 vertex
       colours (one chunk per animation frame when animated), 4 u16 triangle indices, 5 texture name, 6 object
       matrices (12 x 16.16 per frame, column by column, translation last), 7 named attachment points.
.mesh  big-endian header, then little-endian GL arrays; one object. Layout in load_mesh().

What the .glb holds: the file's own numbers. Vertices keep the units of the file; the scale the game applies when it
loads the model (hard-coded in the program: data/slot_divisors.txt, data/prop_divisors.txt) is the root node's scale,
so the model has its size in the game's world (1 unit = a quarter of a map tile). The game shows whole frames without
blending, so every animation is one morph target per frame with STEP interpolation, or node transforms for rigid parts.
"""
import json
import os
import struct

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
FIX = 1 / 65536.0


def _table(name, key, val):
    out = {}
    for ln in open(os.path.join(HERE, "data", name), encoding="utf-8"):
        p = ln.split("#")[0].split()
        if len(p) > max(key, val):
            out.setdefault(p[key].lower(), float(p[val]))
    return out


DIVISOR = {**_table("prop_divisors.txt", 2, 1), **_table("slot_divisors.txt", 2, 1)}
DURATION = _table("anim_timing.txt", 0, 1)
SLOT_FILE = {}
for _ln in open(os.path.join(HERE, "data", "slot_divisors.txt"), encoding="utf-8"):
    _p = _ln.split("#")[0].split()
    if len(_p) > 2:
        SLOT_FILE[int(_p[0])] = _p[2]
CENTRE_REF = {k: SLOT_FILE.get(int(v)) for k, v in _table("mesh_centre_refs.txt", 0, 1).items()}


def load_sme(data):
    objs = {}
    p = 0
    while p + 9 <= len(data):
        kind, size, oid = data[p], *struct.unpack_from(">II", data, p + 1)
        if size < 4 or p + 5 + size > len(data):
            raise ValueError("bad chunk at 0x%x" % p)
        d = data[p + 9:p + 5 + size]
        o = objs.setdefault(oid, dict(id=oid, texture=None, pos=[], uv=[], col=[], idx=None, mat=None, points=[]))
        if kind == 1:
            o["pos"].append(np.frombuffer(d[:len(d) // 12 * 12], ">i4").reshape(-1, 3).astype(np.int64))
        elif kind == 2:
            o["uv"].append(np.frombuffer(d[:len(d) // 8 * 8], ">i4").reshape(-1, 2).astype(np.int64))
        elif kind == 3:
            o["col"].append(np.frombuffer(d[:len(d) // 3 * 3], "u1").reshape(-1, 3))
        elif kind == 4:
            o["idx"] = np.frombuffer(d[:len(d) // 2 * 2], ">u2").astype(np.uint32)
        elif kind == 5:
            o["texture"] = d[1:1 + d[0]].decode("latin-1")
        elif kind == 6:
            o["mat"] = np.frombuffer(d[:len(d) // 48 * 48], ">i4").reshape(-1, 4, 3).astype(np.int64)
        elif kind == 7:
            n = d[0]
            q = d[1 + n:]
            o["points"].append((d[1:1 + n].decode("latin-1"),
                                np.frombuffer(q[:len(q) // 12 * 12], ">i4").reshape(-1, 3).astype(np.int64)))
        else:
            raise ValueError("chunk type %d" % kind)
        p += 5 + size
    if p != len(data):
        raise ValueError("%d bytes left over" % (len(data) - p))
    return list(objs.values())


def load_mesh(data):
    p = 0

    def rd(fmt):
        nonlocal p
        v = struct.unpack_from(">" + fmt, data, p)
        p += struct.calcsize(">" + fmt)
        return v if len(v) > 1 else v[0]

    def array():
        nonlocal p
        comps, count, _stride, _off, typ = rd("HiiiH")
        dt = {0x1402: "<i2", 0x140C: "<i4", 0x1403: "<u2"}.get(typ, "u1")
        n = max(count, 0) * comps
        a = np.frombuffer(data, dt, n, p).reshape(-1, comps)
        p += n * np.dtype(dt).itemsize
        return a

    flags, frames, npoints, _ = rd("BHBB")
    scale, name_len = rd("ii")
    texture = data[p:p + name_len].decode("latin-1").rstrip("\0")
    p += name_len
    count, _, _, _prim, itype, _ = rd("iiiHHH")
    dt = {0x1403: "<u2", 0x140C: "<i4"}.get(itype, "u1")
    idx = np.frombuffer(data, dt, count, p).astype(np.uint32)
    p += count * np.dtype(dt).itemsize
    if rd("B"):
        array()
    o = dict(id=0, texture=texture, pos=[], uv=[], col=[], idx=idx, mat=None, points=[])
    pts = []
    for f in range(max(frames, 1)):
        if (f == 0 or flags & 4) and rd("B"):
            o["col"].append(array()[:, :3])
        if f == 0 or flags & 1:
            o["pos"].append(array().astype(np.int64))
        if (f == 0 or flags & 2) and rd("B"):
            o["uv"].append(array().astype(np.int64))
        pts.append(np.frombuffer(data, ">i4", npoints * 3, p).reshape(-1, 3).astype(np.int64))
        p += npoints * 12
    o["unread_bytes"] = len(data) - p  # only prop_mineral_rocks.mesh has any
    o["points"] = [("point_%d" % k, np.array([x[k] for x in pts])) for k in range(npoints)]
    o["file_scale"] = scale * FIX
    return [o]


def load(data, name):
    return load_sme(data) if name.lower().endswith(".sme") else load_mesh(data)


def frame_count(o):
    return max(len(o["pos"]), len(o["uv"]), len(o["col"]), len(o["mat"]) if o["mat"] is not None else 0, 1)


def srgb_to_linear(c):
    c = c.astype(np.float64) / 255
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4).astype(np.float32)


def _quat(m):
    """Rotation matrix (columns = images of x, y, z) -> glTF quaternion."""
    t = np.trace(m)
    if t > 0:
        s = 2 * np.sqrt(t + 1)
        q = [(m[2, 1] - m[1, 2]) / s, (m[0, 2] - m[2, 0]) / s, (m[1, 0] - m[0, 1]) / s, s / 4]
    else:
        i = int(np.argmax(np.diag(m)))
        j, k = (i + 1) % 3, (i + 2) % 3
        s = 2 * np.sqrt(max(1 + m[i, i] - m[j, j] - m[k, k], 1e-12))
        q = [0, 0, 0, (m[k, j] - m[j, k]) / s]
        q[i], q[j], q[k] = s / 4, (m[j, i] + m[i, j]) / s, (m[k, i] + m[i, k]) / s
    q = np.array(q)
    return q / np.linalg.norm(q)


def _quat_matrix(q):
    x, y, z, w = q
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def decompose(mat):
    """Chunk-6 matrices -> (T, R quaternions, S) per frame, or None when one of them is not a pure T * R * S."""
    T, R, S = [], [], []
    for m in mat:
        a = m[:3].T * FIX  # columns
        s = np.linalg.norm(a, axis=0)
        if (s < 1e-6).any():
            return None
        r = a / s
        if np.linalg.det(r) < 0:
            s = s * [-1, 1, 1]
            r = a / s
        q = _quat(r)
        if np.abs(_quat_matrix(q) * s - a).max() > 2e-3 * max(1, np.abs(a).max()):
            return None
        if R and np.dot(R[-1], q) < 0:
            q = -q
        T.append(m[3] * FIX)
        R.append(q)
        S.append(s)
    return np.array(T, np.float32), np.array(R, np.float32), np.array(S, np.float32)


class Glb:
    def __init__(self):
        self.j = {"asset": {"version": "2.0", "generator": "Red Alert iPad decomp, tools/assets/models.py"},
                  "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [], "meshes": [], "materials": [], "accessors": [],
                  "bufferViews": [], "buffers": [{}]}
        self.b = bytearray()

    def view(self, raw, target=None):
        while len(self.b) % 4:
            self.b.append(0)
        v = {"buffer": 0, "byteOffset": len(self.b), "byteLength": len(raw)}
        if target:
            v["target"] = target
        self.b += raw
        self.j["bufferViews"].append(v)
        return len(self.j["bufferViews"]) - 1

    def acc(self, a, kind, target=None, minmax=False):
        ct = {np.dtype("f4"): 5126, np.dtype("u4"): 5125, np.dtype("u2"): 5123}[a.dtype]
        d = {"bufferView": self.view(a.tobytes(), target), "componentType": ct, "count": len(a), "type": kind}
        if minmax:
            b = a.reshape(len(a), -1)
            d["min"], d["max"] = b.min(0).tolist(), b.max(0).tolist()
        self.j["accessors"].append(d)
        return len(self.j["accessors"]) - 1

    def node(self, **k):
        self.j["nodes"].append(k)
        return len(self.j["nodes"]) - 1

    def bytes(self):
        while len(self.b) % 4:
            self.b.append(0)
        self.j["buffers"][0]["byteLength"] = len(self.b)
        for k in ("materials", "meshes"):
            if not self.j[k]:
                del self.j[k]
        js = json.dumps(self.j, separators=(",", ":")).encode()
        js += b" " * (-len(js) % 4)
        n = 12 + 8 + len(js) + 8 + len(self.b)
        return (struct.pack("<4sII", b"glTF", 2, n) + struct.pack("<I4s", len(js), b"JSON") + js +
                struct.pack("<I4s", len(self.b), b"BIN\0") + bytes(self.b))


def full_frames(frames, n):
    """Arrays of n rows. Five models of the game have frames with a few rows too few: those keep the frame before."""
    out = []
    for a in frames:
        if len(a) < n:
            if not out:
                return []
            a = np.concatenate([a, out[-1][len(a):]])
        out.append(a[:n])
    return out


def _streams(o):
    """float32 positions, uvs (v down, as glTF wants), linear colours; one array per frame."""
    pos = [(a * FIX).astype(np.float32) for a in o["pos"]]
    n = len(pos[0])
    uv = [np.stack([a[:, 0] * FIX, 1 - a[:, 1] * FIX], 1).astype(np.float32) for a in full_frames(o["uv"], n)]
    col = [srgb_to_linear(a) for a in full_frames(o["col"], n)]
    return pos, uv, col


def to_glb(data, name, texture, load_model=None):
    """texture(name) -> (png bytes, has soft alpha) or None. load_model(file) -> bytes of another model."""
    low = os.path.basename(name).lower()
    is_mesh = low.endswith(".mesh")
    objs = load(data, name)
    d = DIVISOR.get(low, 1.0)
    root_scale = 1 / d if is_mesh else 1 / (10 * d)
    F = max(frame_count(o) for o in objs)
    ms = max(int(DURATION.get(low, 50 * F)) // F, 1) if F > 1 else 0
    g = Glb()
    root = g.node(name=os.path.basename(name), scale=[root_scale] * 3, children=[])
    extras = {"source": name, "divisor": d, "divisor_known": low in DIVISOR, "frames": F}
    if F > 1:
        extras.update(ms_per_frame=ms, duration_known=low in DURATION)
    if objs[0].get("unread_bytes"):
        extras["unread_bytes"] = objs[0]["unread_bytes"]
    short = sum(len(a) < len(o["pos"][0]) for o in objs if o["pos"] for a in o["uv"] + o["col"])
    if short:
        extras["frames_with_missing_values"] = short
    channels, samplers = [], []
    times = None

    def animate(node, path, values, kind):
        nonlocal times
        values = np.asarray(values, np.float32)
        if len(values) < F:
            values = np.concatenate([values, np.repeat(values[-1:], F - len(values), 0)])
        values = np.concatenate([values, values[-1:]])  # the last frame is shown for its full time too
        if times is None:
            times = g.acc((np.arange(F + 1) * ms / 1000).astype(np.float32), "SCALAR", minmax=True)
        if path == "weights":
            values = values.reshape(-1)
        samplers.append({"input": times, "output": g.acc(values, kind), "interpolation": "STEP"})
        channels.append({"sampler": len(samplers) - 1, "target": {"node": node, "path": path}})

    parent = root
    if is_mesh and d != 1.0 and len(objs[0]["pos"][0]):
        # the game moves these to stand on y = 0 around their centre (its loader at 0x738dc)
        ref = objs[0]
        own = True
        rf = CENTRE_REF.get(low)
        if rf:
            own = False
            other = load_model(rf) if load_model and rf.lower().endswith(".mesh") else None
            ref = load_mesh(other)[0] if other else None
        cx = cz = 0.0
        ys = [0.0]
        if ref:
            a = ref["pos"][0]
            cx, cz = [(a[:, k].min() + a[:, k].max()) / 2 * FIX for k in (0, 2)]
            ys = [x[:, 1].min() * FIX for x in (ref["pos"] if own else ref["pos"][-1:])]
        t = np.array([[-cx, -y, -cz] for y in ys], np.float32)
        parent = g.node(name="centre", translation=t[0].tolist(), children=[])
        g.j["nodes"][root]["children"].append(parent)
        if len(t) > 1 and np.ptp(t[:, 1]) > 0:
            animate(parent, "translation", t, "VEC3")
    mats, missing = {}, []
    for o in objs:
        node = g.node(name="object_%d" % o["id"], children=[])
        g.j["nodes"][parent]["children"].append(node)
        baked = None
        if o["mat"] is not None and len(o["mat"]):
            trs = decompose(o["mat"])
            if trs:
                T, R, S = trs
                g.j["nodes"][node].update(translation=T[0].tolist(), rotation=R[0].tolist(), scale=S[0].tolist())
                if len(T) > 1:
                    animate(node, "translation", T, "VEC3")
                    animate(node, "rotation", R, "VEC4")
                    if np.ptp(S, axis=0).max() > 0:
                        animate(node, "scale", S, "VEC3")
            else:  # sheared: apply the matrices to the vertices
                baked = [(o["pos"][f % len(o["pos"])] * FIX) @ (m[:3] * FIX) + m[3] * FIX
                         for f, m in enumerate(o["mat"])] if o["pos"] else None
                g.j["nodes"][node]["extras"] = {"matrices_baked": True}
        for pname, pts in o["points"]:
            if len(pts):
                k = g.node(name=pname, translation=(pts[0] * FIX).astype(np.float32).tolist(), extras={"attachment": True})
                g.j["nodes"][parent]["children"].append(k)  # attachment points are not moved by the object matrix
                if len(pts) > 1 and (pts != pts[0]).any():
                    animate(k, "translation", pts * FIX, "VEC3")
        if not o["pos"] or o["idx"] is None or not len(o["idx"]) or not len(o["pos"][0]):
            continue
        pos, uv, col = _streams(o)
        if baked:
            pos = [a.astype(np.float32) for a in baked]
        idx = o["idx"][:len(o["idx"]) // 3 * 3].reshape(-1, 3)
        if is_mesh:
            idx = idx[:, ::-1]  # .mesh triangles are clockwise
        n = len(pos[0])
        attr = {"POSITION": g.acc(pos[0], "VEC3", 34962, True)}
        if uv:
            attr["TEXCOORD_0"] = g.acc(uv[0], "VEC2", 34962)
        if col:
            attr["COLOR_0"] = g.acc(col[0], "VEC3", 34962)
        tex = o["texture"] or ""
        if tex not in mats:
            m = {"name": tex or "none", "pbrMetallicRoughness": {"metallicFactor": 0, "roughnessFactor": 1},
                 "extensions": {"KHR_materials_unlit": {}}, "doubleSided": True}
            g.j["extensionsUsed"] = ["KHR_materials_unlit"]
            t = texture(tex) if tex else None
            if t:
                png, soft = t
                for k in ("images", "textures"):
                    g.j.setdefault(k, [])
                g.j["samplers"] = [{"wrapS": 10497, "wrapT": 10497}]
                g.j["images"].append({"name": tex, "mimeType": "image/png", "bufferView": g.view(png)})
                g.j["textures"].append({"source": len(g.j["images"]) - 1, "sampler": 0})
                m["pbrMetallicRoughness"]["baseColorTexture"] = {"index": len(g.j["textures"]) - 1}
                m.update({"alphaMode": "BLEND"} if soft else {"alphaMode": "MASK", "alphaCutoff": 0.2})
            elif tex:
                missing.append(tex)
            g.j["materials"].append(m)
            mats[tex] = len(g.j["materials"]) - 1
        prim = {"attributes": attr, "material": mats[tex],
                "indices": g.acc((idx.astype(np.uint16) if n < 65535 else idx).reshape(-1), "SCALAR", 34963)}
        mesh = {"name": "object_%d" % o["id"], "primitives": [prim]}
        nf = max(len(pos), len(uv), len(col))
        if nf > 1:
            targets, weights = [], np.zeros((nf, 0), np.float32)
            for f in range(1, nf):
                t = {}
                if len(pos) > 1:
                    t["POSITION"] = g.acc(pos[min(f, len(pos) - 1)] - pos[0], "VEC3", 34962, True)
                if len(uv) > 1:
                    t["TEXCOORD_0"] = g.acc(uv[min(f, len(uv) - 1)] - uv[0], "VEC2", 34962)
                if len(col) > 1:
                    t["COLOR_0"] = g.acc(col[min(f, len(col) - 1)] - col[0], "VEC3", 34962)
                targets.append(t)
            weights = np.eye(nf, dtype=np.float32)[:, 1:]
            prim["targets"] = targets
            mesh["weights"] = [0.0] * (nf - 1)
        g.j["meshes"].append(mesh)
        g.j["nodes"][node]["mesh"] = len(g.j["meshes"]) - 1
        if nf > 1:
            animate(node, "weights", weights, "SCALAR")
    if channels:
        g.j["animations"] = [{"name": "animation", "channels": channels, "samplers": samplers}]
    if missing:
        extras["missing_textures"] = sorted(set(missing))
    for nd in g.j["nodes"]:
        if nd.get("children") == []:
            del nd["children"]
    g.j["asset"]["extras"] = extras
    return g.bytes(), extras


def read_glb(b):
    """The parts of a .glb the checks need: (json, accessor reader)."""
    n = struct.unpack_from("<I", b, 12)[0]
    j = json.loads(b[20:20 + n])
    base = 20 + n + 8

    def acc(i):
        a = j["accessors"][i]
        v = j["bufferViews"][a["bufferView"]]
        dt = {5126: "<f4", 5125: "<u4", 5123: "<u2"}[a["componentType"]]
        w = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[a["type"]]
        x = np.frombuffer(b, dt, a["count"] * w, base + v["byteOffset"])
        return x.reshape(-1, w) if w > 1 else x
    return j, acc
