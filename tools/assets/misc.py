"""Small formats: Apple's crushed PNGs, old Excel files (.xls), game texts, palettes, property lists."""
import io
import plistlib
import struct
import zlib

import numpy as np
from PIL import Image


def open_png(data):
    """Opens a PNG, also the kind Xcode writes for iOS (CgBI: raw deflate, BGR order, premultiplied alpha)."""
    if data[12:16] != b"CgBI":
        im = Image.open(io.BytesIO(data))
        im.load()
        return im, False
    p, hdr, idat = 8, None, b""
    while p < len(data):
        n, t = struct.unpack_from(">I4s", data, p)
        body = data[p + 8:p + 8 + n]
        if t == b"IHDR":
            hdr = body
        elif t == b"IDAT":
            idat += body
        p += 12 + n
    raw = zlib.decompressobj(-15).decompress(idat)

    def chunk(t, b):
        return struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b))
    im = Image.open(io.BytesIO(data[:8] + chunk(b"IHDR", hdr) + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b"")))
    a = np.array(im)
    if a.ndim == 3 and a.shape[2] >= 3:
        a[..., :3] = a[..., 2::-1].copy()
        if a.shape[2] == 4:
            al = a[..., 3:].astype(np.uint32)
            c = np.minimum((a[..., :3].astype(np.uint32) * 255 + al // 2) // np.maximum(al, 1), 255)
            a[..., :3] = np.where(al > 0, c, 0)
    return Image.fromarray(a), True


def text_utf8(b):
    """UTF-16 / UTF-8 / Windows-1252 text -> str"""
    if b[:2] in (b"\xff\xfe", b"\xfe\xff"):
        return b.decode("utf-16")
    if b[:3] == b"\xef\xbb\xbf":
        return b[3:].decode("utf-8")
    if len(b) > 3 and b[1] == 0 and b[3] == 0:
        return b.decode("utf-16-le")
    try:
        return b.decode("utf-8")
    except UnicodeDecodeError:
        return b.decode("cp1252", "replace")


def string_ids(config):
    ids, base = [], False
    for ln in config.decode("latin-1").splitlines():
        ln = ln.strip()
        if ln.startswith("#"):
            base = base or ln == "#BASE"
        elif ln and base:
            ids.append(ln)
    return ids


def read_strings(data, ids):
    """texts/generated/t_<lang>: big-endian u32 offsets (one per id + the end), then UTF-16BE text."""
    first = None
    # the offsets count from the end of the table, whose length the file does not give: it is where the sizes agree
    for count in range(1, len(data) // 4):
        end = struct.unpack_from(">I", data, 4 * (count - 1))[0]
        if end == len(data) - 4 * count and count > 1:
            first = count
            break
    if first is None:
        raise ValueError("no offset table")
    off = struct.unpack_from(">%dI" % first, data)
    base = 4 * first
    texts = [data[base + a:base + b].decode("utf-16-be", "surrogatepass") for a, b in zip(off, off[1:])]
    return {(ids[i] if i < len(ids) else "#%d" % i): t for i, t in enumerate(texts)}


def read_text_header(data):
    """texts/generated/hdr: the language list."""
    n, langs = data[7], []
    for i in range(n):
        code, _, a, b = struct.unpack_from(">5sHII", data, 10 + 15 * i)
        langs.append((code.decode().strip(), a, b))
    base = 10 + 15 * n
    return [{"code": c, "name": data[base + a:base + b].decode("utf-16-be")} for c, a, b in langs]


def read_act(data):
    """Photoshop colour table: 256 RGB triples, optionally u16 count + u16 transparent index."""
    n = struct.unpack_from(">H", data, 768)[0] if len(data) >= 772 else 256
    return ["#%02x%02x%02x" % tuple(data[3 * i:3 * i + 3]) for i in range(n or 256)]


def plist_json(data):
    def conv(o):
        if isinstance(o, dict):
            return {str(k): conv(v) for k, v in o.items()}
        if isinstance(o, (list, tuple)):
            return [conv(v) for v in o]
        if isinstance(o, bytes):
            return {"hex": o.hex()}
        return o if isinstance(o, (str, int, float, bool)) or o is None else str(o)
    return conv(plistlib.loads(data))


def _ole_stream(d, names):
    ss, ms = 1 << struct.unpack_from("<H", d, 30)[0], 1 << struct.unpack_from("<H", d, 32)[0]
    dir0, _, cutoff, mfat0, _nm, dif, ndif = struct.unpack_from("<IIIIIII", d, 48)

    def sec(i):
        return d[(i + 1) * ss:(i + 2) * ss]
    fatsecs = [x for x in struct.unpack_from("<109I", d, 76) if x < 0xFFFFFFFC]
    while ndif and dif < 0xFFFFFFFC:
        v = struct.unpack("<%dI" % (ss // 4), sec(dif))
        fatsecs += [x for x in v[:-1] if x < 0xFFFFFFFC]
        dif = v[-1]
        ndif -= 1
    fat = [x for s in fatsecs for x in struct.unpack("<%dI" % (ss // 4), sec(s))]

    def chain(i, table, get):
        out = []
        while i < 0xFFFFFFFC:
            out.append(get(i))
            i = table[i]
        return b"".join(out)
    dr = chain(dir0, fat, sec)
    ent = [dr[i:i + 128] for i in range(0, len(dr), 128)]
    root = struct.unpack_from("<I", ent[0], 116)[0]
    for e in ent:
        n = struct.unpack_from("<H", e, 64)[0]
        if e[:max(n - 2, 0)].decode("utf-16-le") in names:
            start, size = struct.unpack_from("<II", e, 116)
            if size >= cutoff:
                return chain(start, fat, sec)[:size]
            mini = chain(root, fat, sec)
            m = chain(mfat0, fat, sec)
            return chain(start, struct.unpack("<%dI" % (len(m) // 4), m), lambda i: mini[i * ms:(i + 1) * ms])[:size]
    raise ValueError("no workbook stream")


def read_xls(d):
    """Excel 97-2003 -> {sheet: rows}. Text, numbers and stored formula results; no formatting."""
    wb = _ole_stream(d, ("Workbook", "Book"))
    recs, p = [], 0
    while p + 4 <= len(wb):
        t, n = struct.unpack_from("<HH", wb, p)
        recs.append((p, t, wb[p + 4:p + 4 + n]))
        p += 4 + n
    sst, sheets = [], []
    for i, (_, t, b) in enumerate(recs):
        if t == 0x85:
            off = struct.unpack_from("<I", b)[0]
            n, f = b[6], b[7]
            sheets.append((off, b[8:8 + 2 * n].decode("utf-16-le") if f & 1 else b[8:8 + n].decode("latin-1")))
        elif t == 0xFC:
            parts = [b]
            for _, t2, b2 in recs[i + 1:]:
                if t2 != 0x3C:
                    break
                parts.append(b2)
            sst = _sst(parts)
    out = {}
    at = {o: k for k, (o, _, _) in enumerate(recs)}

    def rk(v):
        x = struct.unpack("<d", b"\0" * 4 + struct.pack("<I", v & 0xFFFFFFFC))[0] if not v & 2 else \
            struct.unpack("<i", struct.pack("<I", v))[0] >> 2
        return x / 100 if v & 1 else x

    def num(x):
        return int(x) if float(x).is_integer() else x
    for off, name in sheets:
        cells, last = {}, None
        for _, t, b in recs[at[off]:]:
            if t == 0x0A:
                break
            if t == 0xFD:
                r, c, _, s = struct.unpack_from("<HHHI", b)
                cells[r, c] = sst[s]
            elif t == 0x203:
                r, c, _, v = struct.unpack_from("<HHHd", b)
                cells[r, c] = num(v)
            elif t == 0x27E:
                r, c, _, v = struct.unpack_from("<HHHI", b)
                cells[r, c] = num(rk(v))
            elif t == 0xBD:
                r, c = struct.unpack_from("<HH", b)
                for k in range((len(b) - 6) // 6):
                    cells[r, c + k] = num(rk(struct.unpack_from("<I", b, 6 + 6 * k)[0]))
            elif t == 0x06:
                r, c = struct.unpack_from("<HH", b)
                if b[12:14] == b"\xff\xff":
                    last = (r, c) if b[6] == 0 else None
                    if b[6] in (1, 2):
                        cells[r, c] = bool(b[8]) if b[6] == 1 else "#ERR"
                else:
                    cells[r, c] = num(struct.unpack_from("<d", b, 6)[0])
            elif t == 0x207 and last:
                n, f = struct.unpack_from("<HB", b)
                cells[last] = b[3:3 + 2 * n].decode("utf-16-le") if f & 1 else b[3:3 + n].decode("latin-1")
        w = max((c for _, c in cells), default=-1) + 1
        out[name] = [[cells.get((r, c), "") for c in range(w)] for r in range(max((r for r, _ in cells), default=-1) + 1)]
    return out


def _sst(parts):
    k, p = 0, 8
    total = struct.unpack_from("<I", parts[0], 4)[0]
    out = []

    def take(n):
        nonlocal k, p
        r = b""
        while len(r) < n:
            if p >= len(parts[k]):
                k, p = k + 1, 0
            g = parts[k][p:p + n - len(r)]
            r += g
            p += len(g)
        return r
    for _ in range(total):
        n, f = struct.unpack("<HB", take(3))
        runs = struct.unpack("<H", take(2))[0] if f & 8 else 0
        ext = struct.unpack("<I", take(4))[0] if f & 4 else 0
        s = ""
        while len(s) < n:
            if p >= len(parts[k]):  # the text goes on in a CONTINUE record, which starts with its own flag byte
                k, p = k + 1, 1
                f = parts[k][0]
            w = 2 if f & 1 else 1
            m = min(n - len(s), (len(parts[k]) - p) // w)
            s += parts[k][p:p + m * w].decode("utf-16-le" if w == 2 else "latin-1", "surrogatepass")
            p += m * w
        take(4 * runs + ext)
        out.append(s)
    return out
