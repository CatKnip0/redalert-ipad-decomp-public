"""Recover C++ classes from the Itanium RTTI left in the binary.

Writes config/rtti.txt: every typeinfo, its base classes, and every vtable with its slots.
The game code is stripped, but gcc kept typeinfo names (e.g. "5CUnit"), so each vtable can be tied to
its class and every virtual function to the classes that use it.

usage: rtti.py <baserom> <out rtti.txt>
"""
import re
import sys

from macho import MachO


def parse_type_name(s):
    """Itanium mangled type name -> readable C++ name (enough for this binary)."""
    pos = 0

    def num():
        nonlocal pos
        m = re.match(r"\d+", s[pos:])
        if not m:
            raise ValueError
        pos += len(m.group(0))
        return int(m.group(0))

    def source_name():
        nonlocal pos
        n = num()
        r = s[pos:pos + n]
        if len(r) != n:
            raise ValueError
        pos += n
        return r

    def type_():
        nonlocal pos
        c = s[pos]
        builtin = {"i": "int", "j": "unsigned int", "h": "unsigned char", "c": "char", "f": "float",
                   "v": "void", "s": "short", "t": "unsigned short", "l": "long", "m": "unsigned long",
                   "b": "bool", "d": "double", "a": "signed char"}
        if c in builtin:
            pos += 1
            return builtin[c]
        if c == "P":
            pos += 1
            return type_() + "*"
        if c == "K":
            pos += 1
            return "const " + type_()
        if c == "L":  # literal L<type><value>E
            pos += 1
            type_()
            m = re.match(r"n?\d+", s[pos:])
            pos += len(m.group(0))
            if s[pos] != "E":
                raise ValueError
            pos += 1
            return m.group(0).replace("n", "-")
        return name()

    def template_args():
        nonlocal pos
        pos += 1  # I
        args = []
        while s[pos] != "E":
            args.append(type_())
        pos += 1
        return "<" + ", ".join(args) + ">"

    def name():
        nonlocal pos
        if s[pos] == "N":
            pos += 1
            parts = []
            while s[pos] != "E":
                if s[pos] == "I":
                    parts[-1] += template_args()
                else:
                    parts.append(source_name())
            pos += 1
            return "::".join(parts)
        r = source_name()
        if pos < len(s) and s[pos] == "I":
            r += template_args()
        return r

    try:
        r = name()
    except (ValueError, IndexError):
        return None
    return r if pos == len(s) else None


def main():
    mo = MachO(sys.argv[1])
    text = mo.section("__TEXT", "__text")
    tlo, thi = text[2], text[2] + text[3]

    def is_code(v):
        return v is not None and tlo <= (v & ~1) < thi

    # all aligned words of __DATA
    words = {}
    for name, vm, vs, fo, fs in mo.segments:
        if name != "__DATA":
            continue
        for a in range(vm, vm + fs, 4):
            words[a] = mo.u32(a)

    # 1. typeinfos: dyld binds their first word to one of the __cxxabiv1 type_info vtables; the word at
    #    ti+4 points to the mangled type name
    binds = mo.binds()
    kind_of = {"__ZTVN10__cxxabiv117__class_type_infoE": "class",
               "__ZTVN10__cxxabiv120__si_class_type_infoE": "si",
               "__ZTVN10__cxxabiv121__vmi_class_type_infoE": "vmi"}
    tinfos, tkind = {}, {}
    for a, sym in binds.items():
        if sym not in kind_of:
            continue
        s = mo.cstr(words.get(a + 4) or 0)
        n = parse_type_name(s) if s else None
        if n:
            tinfos[a] = n
            tkind[a] = kind_of[sym]
    # 2. bases: si -> ti+8; vmi -> ti+8 flags, ti+12 count, then (base typeinfo, offset << 8 | flags) pairs
    bases = {}
    for ti, k in tkind.items():
        if k == "si" and words.get(ti + 8) in tinfos:
            bases[ti] = [(words[ti + 8], 0)]
        elif k == "vmi":
            cnt = words.get(ti + 12) or 0
            bl = []
            for j in range(cnt):
                b = words.get(ti + 16 + 8 * j)
                of = words.get(ti + 20 + 8 * j) or 0
                if b in tinfos:
                    bl.append((b, of >> 8))
            bases[ti] = bl
    # 3. vtables: [offset_to_top][typeinfo][slots...]; a zero slot is part of the vtable only when dyld
    #    binds it (to __cxa_pure_virtual); anything else, or the next typeinfo / vtable, ends the table
    vt_starts = []
    for a, v in words.items():
        if v in tinfos:
            ott = words.get(a - 4)
            if ott is not None and (ott == 0 or ott >= 0xFFFF0000):
                vt_starts.append(a - 4)
    vt_starts.sort()
    starts = set(vt_starts)
    vtables = []
    for vs in vt_starts:
        ti = words[vs + 4]
        ott = words[vs]
        if ott >= 0x80000000:
            ott -= 1 << 32
        slots = []
        a = vs + 8
        while a in words and a not in starts and a not in tinfos:
            v = words[a]
            if v == 0 and binds.get(a) == "___cxa_pure_virtual":
                slots.append(0)
            elif v and is_code(v):  # (inline virtuals are also weak-bound to their own symbol)
                slots.append(v & ~1)
            else:
                break
            a += 4
        vtables.append((vs, ti, ott, slots))

    with open(sys.argv[2], "w", newline="\n") as f:
        f.write("# Generated by tools/rtti.py from the baserom. Do not edit.\n")
        f.write("# typeinfo <addr> <class> [bases: <class>@<offset> ...]\n")
        f.write("# vtable <addr> <class> <offset_to_top> <address_point> <nslots>\n")
        f.write("#   slot <byte offset from address point> <function addr|0 = pure virtual>\n")
        for ti in sorted(tinfos):
            b = " ".join("%s@0x%x" % (tinfos[x], o) for x, o in bases.get(ti, []))
            f.write("typeinfo 0x%08x %s%s\n" % (ti, tinfos[ti].replace(" ", ""), (" " + b.replace(", ", ",")) if b else ""))
        for vs, ti, ott, slots in vtables:
            f.write("vtable 0x%08x %s %d 0x%08x %d\n" % (vs, tinfos[ti].replace(" ", ""), ott, vs + 8, len(slots)))
            for i, s in enumerate(slots):
                f.write("  slot 0x%03x 0x%08x\n" % (i * 4, s))
    print("typeinfos %d, with bases %d, vtables %d" % (len(tinfos), len(bases), len(vtables)))


if __name__ == "__main__":
    main()
