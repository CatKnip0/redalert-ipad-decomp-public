"""Generate C headers from config/types/*.tsv (+ config/rtti.txt and config/symbols.txt for vtables).

  gen_headers.py <repo> [<baserom>]

Writes include/ra/*.h (committed, for readers) and build/ghidra_types.h (one flat file with no
preprocessor lines, parsed by tools/ghidra/ApplyTypes.java). Every field keeps its offset as a comment;
gaps become explicit padding so the layout is exact. Overlapping or unrepresentable readings are kept
as comments instead of fields.
"""
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from symtool import load_rtti, load_symbols  # noqa: E402

PRIM = {"int8": ("s8", 1), "uint8": ("u8", 1), "char": ("char", 1), "bool8": ("u8", 1), "bool": ("u8", 1),
        "int16": ("s16", 2), "uint16": ("u16", 2), "int32": ("s32", 4), "uint32": ("u32", 4),
        "int64": ("s64", 8), "uint64": ("u64", 8), "float": ("f32", 4), "double": ("f64", 8),
        "ptr": ("void *", 4)}
KEYWORDS = {"class", "new", "delete", "default", "this", "operator", "template", "typename", "private",
            "public", "protected", "virtual", "friend", "auto", "register", "signed", "unsigned", "char", "int",
            "short", "long", "float", "double", "void", "struct", "union", "enum", "const", "static", "switch",
            "case", "break", "continue", "return", "goto", "if", "else", "for", "while", "do", "sizeof",
            "typedef", "extern", "volatile", "inline", "bool", "true", "false", "code"}
BASIC = """typedef signed char s8;
typedef unsigned char u8;
typedef short s16;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;
typedef long long s64;
typedef unsigned long long u64;
typedef float f32;
typedef double f64;
"""
# Engine value types (P* library). Layouts from the engine's own exported methods.
ENGINE = {
    "PVector3": (12, ["s32 x; /* 0x0 16.16 fixed */", "s32 y; /* 0x4 */", "s32 z; /* 0x8 */"],
                 "16.16 fixed-point vector (PMatrix3D::TransformPoint reads three s32) [I]"),
    "PAABB3": (24, ["PVector3 min; /* 0x0 */", "PVector3 max; /* 0xc */"], "axis-aligned box [I]"),
    "PMatrix3D": (48, ["s32 m[3][4]; /* 0x0 16.16 fixed, row-major 3x4 */"],
                  "PMatrix3D::SetIdentity writes 0x10000 at 0x0/0x14/0x28 and 12 words in all [C]"),
}
AREA_TITLE = {"entities": "Game objects (CEntity hierarchy)", "combat": "Combat, movement and stats tables",
              "ai": "Computer player, scripts and economy", "hud": "HUD and audio",
              "frontend": "Front end, app object, camera, saves", "render": "Particles, meshes, shading",
              "world": "Level, terrain, tiles and world globals"}


def demangle_last(m):
    """__ZN5CUnit6UpdateEv -> Update (enough for vtable slot names)."""
    if not m.startswith("__ZN"):
        return None
    pos, parts = 4, []
    while pos < len(m) and m[pos] != "E":
        if m[pos] in "CD" and pos + 1 < len(m) and m[pos + 1].isdigit():
            parts.append(("~" if m[pos] == "D" else "") + (parts[-1] if parts else "?"))
            pos += 2
            continue
        if m[pos] == "K":
            pos += 1
            continue
        mm = re.match(r"\d+", m[pos:])
        if not mm:
            return None
        n = int(mm.group(0))
        pos += len(mm.group(0))
        parts.append(m[pos:pos + n])
        pos += n
    if not parts:
        return None
    last = parts[-1]
    return ("dtor" if last.startswith("~") else "ctor" if len(parts) > 1 and last == parts[-2] else last)


def parse_type(t):
    """-> (base, dims) or None"""
    t = t.strip()
    m = re.match(r"^([A-Za-z_]\w*\s*\**)((\[\d+\])*)$", t)
    if not m:
        return None
    base = m.group(1).replace(" ", "")
    dims = [int(x) for x in re.findall(r"\[(\d+)\]", m.group(2))]
    return base, dims


def main():
    repo = sys.argv[1]
    exported = {}
    if len(sys.argv) > 2 and os.path.exists(sys.argv[2]):
        sys.path.insert(0, repo + "/tools")
        from macho import MachO
        mo = MachO(sys.argv[2])
        exported = dict(mo.symbols())
        exported.update(mo.exports())
    bases, vtables = load_rtti(repo + "/config/rtti.txt")
    _, syms = load_symbols(repo + "/config/symbols.txt")

    structs = collections.OrderedDict()   # name -> {"area", "size", "fields": [(off, type, name, conf, note)]}
    enums = collections.OrderedDict()     # name -> {"area", "values": [(v, name, conf, note)]}
    for fn in sorted(os.listdir(repo + "/config/types")):
        if not fn.endswith(".tsv"):
            continue
        area = fn[:-4]
        for ln in open(repo + "/config/types/" + fn, encoding="utf-8"):
            p = ln.rstrip("\n").split("\t")
            if len(p) < 5 or p[0] == "struct":
                continue
            while len(p) < 6:
                p.append("")
            s, off, typ, field, conf, note = p[:6]
            if s.startswith("enum:"):
                e = enums.setdefault(s[5:], {"area": area, "values": []})
                e["values"].append((int(off), field, conf, note))
                continue
            st = structs.setdefault(s, {"area": area, "size": None, "fields": []})
            if off == "size":
                st["size"] = int(typ, 16)
            else:
                st["fields"].append((int(off, 16), typ, field, conf, note))

    primary_vt = {cls: (addr, slots) for cls, ott, addr, slots in vtables if ott == 0}

    def ancestors(c):
        out = []
        for b in bases.get(c, []):
            out.append(b)
            out.extend(ancestors(b))
        return out

    # flatten: base-class fields first (CUnit gets CEntity's fields), then the class's own
    def all_fields(s):
        own = list(structs[s]["fields"])
        chain = [b for b in reversed(ancestors(s)) if b in structs]
        out = []
        for b in chain:
            lim = structs[b]["size"] or 1 << 30
            out.extend((o, t, n, c, nt, b) for o, t, n, c, nt in structs[b]["fields"] if o < lim)
        out.extend((o, t, n, c, nt, None) for o, t, n, c, nt in own)
        return out

    sizes = {k: v[0] for k, v in ENGINE.items()}
    for s, st in structs.items():
        if st["size"]:
            sizes[s] = st["size"]

    aligns = {k: 4 for k in ENGINE}

    def ctype(t, note):
        """-> (c decl prefix, suffix dims string, size, align) or None"""
        pt = parse_type(t)
        if pt is None:
            return None
        base, dims = pt
        if base.endswith("*"):
            inner = base.rstrip("*")
            if inner in structs or inner in ENGINE:
                c, size = inner + " " + "*" * (len(base) - len(inner)), 4
            else:
                c, size = "void *", 4
            al = 4
        elif base in PRIM:
            c, size = PRIM[base]
            al = size
            m = re.search(r"enum:(\w+)", note or "")
            if base in ("int32", "uint32") and not dims and m and m.group(1) in enums:
                c = m.group(1)
            c = c if c.endswith("*") else c + " "
        elif base in ENGINE or base in structs:
            if base not in sizes:
                return None
            c, size = base + " ", sizes[base]
            al = aligns.get(base, 4)
        else:
            return None
        n = 1
        for d in dims:
            n *= d
        return c, "".join("[%d]" % d for d in dims), size * n, al

    # dependency order for by-value members
    deps = collections.defaultdict(set)
    for s in structs:
        for o, t, n, c, nt, _ in all_fields(s):
            pt = parse_type(t)
            if pt and not pt[0].endswith("*") and pt[0] in structs and pt[0] != s:
                deps[s].add(pt[0])
    order, done = [], set()

    def visit(s, stack=()):
        if s in done or s in stack:
            return
        for d in sorted(deps[s]):
            visit(d, stack + (s,))
        done.add(s)
        order.append(s)
    for s in structs:
        visit(s)

    report = []
    offsets = []

    def slot_names(cls):
        addr, slots = primary_vt[cls]
        names = []
        chain = list(reversed(ancestors(cls))) + [cls]
        for off, fn in slots:
            name = None
            for c in chain:  # base-most class that has this slot names it
                if c in primary_vt:
                    s2 = dict(primary_vt[c][1])
                    if off in s2 and s2[off]:
                        f2 = s2[off]
                        if f2 in syms and syms[f2][1] in ("vfunc", "method", "func"):
                            nm = syms[f2][0].split("::")[-1]
                            if not nm.startswith("vf_"):
                                name = nm
                                break
                        elif f2 in exported:
                            nm = demangle_last(exported[f2])
                            if nm:
                                name = nm
                                break
            if name is None:
                name = "vf_%02x" % off
            names.append((off, fn, re.sub(r"\W", "_", name.replace("~", "dtor_"))))
        seen = collections.Counter()
        out = []
        for off, fn, n in names:
            seen[n] += 1
            out.append((off, fn, n if seen[n] == 1 else "%s_%02x" % (n, off)))
        return out

    def emit_struct(s):
        st = structs[s]
        flds = all_fields(s)
        lines, used_names, cur, comments, placed, spans = [], collections.Counter(), 0, [], [], []
        poly = s in primary_vt
        items = []
        if poly:
            flds = [f for f in flds if f[0] != 0]  # slot 0 is always the vtable pointer
            items.append((0, "%s_vtbl *" % s, "", "vptr", 4, "C", "vtable pointer (rtti)", None, 4))
        for o, t, n, c, nt, frm in sorted(flds, key=lambda x: (x[0], x[5] is None)):
            ct = ctype(t, nt)
            if ct is None:
                comments.append("/* 0x%x %s %s: type not representable (%s) %s */" % (o, t, n, c, nt))
                continue
            items.append((o, ct[0], ct[1], n, ct[2], c, nt, frm, ct[3]))
        # the object size limits the alignment any member may need (a 0x17a-byte record cannot hold an s32
        # at natural alignment without growing); such members, and unaligned ones, become byte arrays
        size_al = 8
        if st["size"]:
            while size_al > 1 and st["size"] % size_al:
                size_al //= 2
        fixed = []
        for o, cdecl, dims, n, size, c, nt, frm, al in items:
            if o % al or al > size_al:
                nt = ("%s%s unaligned here, kept as bytes; " % (cdecl.strip(), dims)) + nt
                cdecl, dims, al = "u8 ", "[0x%x]" % size, 1
            fixed.append((o, cdecl, dims, n, size, c, nt, frm, al))
        items = fixed
        maxal = 1
        last = None
        for o, cdecl, dims, n, size, c, nt, frm, al in items:
            if last is not None and o == last[0] and size == last[1]:
                continue  # same field seen from the base class
            if st["size"] and o + size > st["size"]:
                lines.append("    /* 0x%x past the object size: %s%s%s (%s) %s */" % (o, cdecl, n, dims, c, nt.replace("*/", "")))
                continue
            if o < cur:
                # wholly inside an array, vector or list already emitted: a second name for one of its members
                inside = [p for p in spans if p[0] <= o and o + size <= p[1] and p[3]]
                word = "inside %s:" % inside[-1][2] if inside else "overlaps:"
                lines.append("    /* 0x%x %s %s%s%s (%s) %s */" % (o, word, cdecl, n, dims, c, nt.replace("*/", "")))
                continue
            if o > cur:
                lines.append("    u8 pad_%x[0x%x]; /* 0x%x */" % (cur, o - cur, cur))
            if n in KEYWORDS:
                n += "_"
            used_names[n] += 1
            nm = n if used_names[n] == 1 else "%s_%x" % (n, o)
            note = (" " + nt.replace("*/", "")) if nt else ""
            from_base = (" (from %s)" % frm) if frm else ""
            lines.append("    %s%s%s; /* 0x%x [%s]%s%s */" % (cdecl, nm, dims, o, c, from_base, note))
            placed.append((o, nm))
            spans.append((o, o + size, nm, bool(dims) or size > 8))
            cur = o + size
            last = (o, size)
            maxal = max(maxal, al)
        size = st["size"]
        if size is None:
            size = cur
            while maxal > 1 and size % maxal:
                size += 1
        elif cur > size:
            report.append("%s: fields end at 0x%x past size 0x%x" % (s, cur, size))
            size = cur
        if size > cur:
            lines.append("    u8 pad_%x[0x%x]; /* 0x%x */" % (cur, size - cur, cur))
        base = bases.get(s)
        hdr = "/* %s, size 0x%x%s */" % (s, size, (", derives from " + ", ".join(base)) if base else "")
        out = [hdr, "struct %s {" % s] + (lines or ["    u8 pad_0[1];"]) + ["};"] + comments
        sizes[s] = size
        aligns[s] = maxal
        offsets.extend((s, o, nm) for o, nm in placed)
        offsets.append((s, -1, "%d" % size))
        return "\n".join(out)

    def emit_vtbl(s):
        out = ["/* %s vtable, address point 0x%08x */" % (s, primary_vt[s][0] + 8), "struct %s_vtbl {" % s]
        for off, fn, n in slot_names(s):
            out.append("    void *%s; /* 0x%x -> 0x%08x */" % (n, off, fn))
        out.append("};")
        return "\n".join(out)

    def emit_enum(e):
        vals = enums[e]["values"]
        out = ["typedef enum %s {" % e]
        seen = set()
        for v, n, c, note in sorted(vals):
            nm = "%s_%s" % (e, n)
            if nm in seen:
                nm += "_%d" % v
            seen.add(nm)
            out.append("    %s = %d, /* [%s] %s */" % (nm, v, c, note.replace("*/", "")))
        out.append("} %s;" % e)
        return "\n".join(out)

    texts = {s: emit_struct(s) for s in order}
    vtbls = {s: emit_vtbl(s) for s in structs if s in primary_vt}
    etexts = {e: emit_enum(e) for e in enums}

    inc = repo + "/include/ra"
    os.makedirs(inc, exist_ok=True)
    for fn in os.listdir(inc):
        if fn.endswith(".h"):
            os.remove(os.path.join(inc, fn))
    gen = "/* Generated by tools/gen_headers.py from config/types/*.tsv. Edit the .tsv, not this file. */\n"
    fwd = [gen, "#ifndef RA_TYPES_H", "#define RA_TYPES_H", "", BASIC]
    for k, (sz, flds, note) in ENGINE.items():
        fwd.append("/* %s: %s, size 0x%x */" % (k, note, sz))
        fwd.append("typedef struct %s {\n    %s\n} %s;\n" % (k, "\n    ".join(flds), k))
    for s in structs:
        fwd.append("typedef struct %s %s;" % (s, s))
        if s in primary_vt:
            fwd.append("typedef struct %s_vtbl %s_vtbl;" % (s, s))
    fwd += ["", "#endif", ""]
    open(inc + "/types.h", "w", newline="\n").write("\n".join(fwd))
    areas = sorted({v["area"] for v in structs.values()} | {v["area"] for v in enums.values()})
    for area in areas:
        g = "RA_%s_H" % area.upper()
        body = [gen, "/* %s */" % AREA_TITLE.get(area, area), "#ifndef " + g, "#define " + g, "",
                '#include "types.h"', ""]
        for e in enums:
            if enums[e]["area"] == area:
                body += [etexts[e], ""]
        for s in order:
            if structs[s]["area"] == area:
                body += [texts[s], ""]
        body += ["#endif", ""]
        open("%s/%s.h" % (inc, area), "w", newline="\n").write("\n".join(body))
    vt = [gen, "#ifndef RA_VTABLES_H", "#define RA_VTABLES_H", "", '#include "types.h"', ""]
    vt += [vtbls[s] + "\n" for s in vtbls] + ["#endif", ""]
    open(inc + "/vtables.h", "w", newline="\n").write("\n".join(vt))
    um = [gen, "#ifndef RA_H", "#define RA_H", '#include "types.h"'] + \
         ['#include "%s.h"' % a for a in areas] + ['#include "vtables.h"', "#endif", ""]
    open(inc + "/ra.h", "w", newline="\n").write("\n".join(um))

    # flat file for Ghidra's C parser: enums, structs in dependency order (by-value deps across areas too)
    os.makedirs(repo + "/build", exist_ok=True)
    flat = [BASIC]
    for k, (sz, flds, note) in ENGINE.items():
        flat.append("typedef struct %s {\n    %s\n} %s;\n" % (k, "\n    ".join(flds), k))
    for s in structs:
        flat.append("typedef struct %s %s;" % (s, s))
        if s in primary_vt:
            flat.append("typedef struct %s_vtbl %s_vtbl;" % (s, s))
    flat += [etexts[e] for e in enums] + [texts[s] for s in order] + list(vtbls.values())
    open(repo + "/build/ghidra_types.h", "w", newline="\n").write("\n".join(flat) + "\n")
    with open(repo + "/build/ghidra_offsets.tsv", "w", newline="\n") as f:
        for s, o, nm in offsets:
            f.write("%s\t%d\t%s\n" % (s, o, nm))
    print("headers: %d structs, %d enums, %d vtables" % (len(structs), len(enums), len(vtbls)))
    for r in report:
        print("  note:", r)


if __name__ == "__main__":
    main()
