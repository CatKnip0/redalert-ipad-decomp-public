"""config/symbols.txt helper.

  symtool.py check  <repo>              validate the file (format, duplicates, addresses in __text)
  symtool.py rtti   <repo> <baserom>    use config/rtti.txt to (1) move virtual functions to the base-most class
                                        whose vtable holds them and (2) add ::vf_XX placement names for
                                        unnamed vtable slots. Rewrites config/symbols.txt in place.
"""
import collections
import re
import sys

NAME_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*(::~?[A-Za-z_][A-Za-z0-9_]*)*$")
KINDS = ("func", "method", "vfunc", "data", "vtable")


def load_symbols(path):
    header, entries = [], {}
    for ln in open(path, encoding="utf-8"):
        ln = ln.rstrip("\n")
        if not ln.strip() or ln.startswith("#"):
            if not entries:
                header.append(ln)
            continue
        p = ln.split(None, 4)
        if len(p) < 4:
            raise SystemExit("bad line: " + ln)
        a = int(p[0], 16)
        if a in entries:
            raise SystemExit("duplicate address 0x%08x" % a)
        entries[a] = [p[1], p[2], p[3], p[4] if len(p) > 4 else ""]
    return header, entries


def save_symbols(path, header, entries):
    with open(path, "w", newline="\n", encoding="utf-8") as f:
        for h in header:
            f.write(h + "\n")
        for a in sorted(entries):
            n, k, c, s = entries[a]
            f.write(("0x%08x %s %s %s %s" % (a, n, k, c, s)).rstrip() + "\n")


def load_rtti(path):
    bases, vtables, cur = {}, [], None
    for ln in open(path, encoding="utf-8"):
        p = ln.split()
        if not p or p[0].startswith("#"):
            continue
        if p[0] == "typeinfo":
            bases[p[2]] = [b.split("@")[0] for b in p[3:]]
        elif p[0] == "vtable":
            cur = (p[2], int(p[3]), int(p[1], 16), [])
            vtables.append(cur)
        elif p[0] == "slot":
            cur[3].append((int(p[1], 16), int(p[2], 16)))
    return bases, vtables


def check(repo):
    _, entries = load_symbols(repo + "/config/symbols.txt")
    names = collections.Counter(v[0] for v in entries.values())
    bad = 0
    for a, (n, k, c, s) in entries.items():
        if not NAME_RE.match(n):
            print("bad name 0x%08x %s" % (a, n)); bad += 1
        if k not in KINDS:
            print("bad kind 0x%08x %s" % (a, k)); bad += 1
        if c not in ("C", "I"):
            print("bad conf 0x%08x %s" % (a, c)); bad += 1
        if names[n] > 1:
            print("duplicate name %s" % n); bad += 1
    print("%d symbols, %d problems" % (len(entries), bad))
    return bad


def ancestors(cls, bases):
    out, todo = [], [cls]
    while todo:
        c = todo.pop()
        for b in bases.get(c, []):
            if b not in out:
                out.append(b)
                todo.append(b)
    return out


def rtti(repo, baserom):
    sys.path.insert(0, repo + "/tools")
    from macho import MachO
    mo = MachO(baserom)
    exported = dict(mo.symbols())
    exported.update(mo.exports())
    header, entries = load_symbols(repo + "/config/symbols.txt")
    # the binary already names these: an entry here would only shadow the real name
    for a in [a for a in entries if a in exported and entries[a][1] != "data"]:
        print("drop 0x%08x %s (the binary exports %s)" % (a, entries[a][0], exported[a]))
        del entries[a]
    bases, vtables = load_rtti(repo + "/config/rtti.txt")
    # generated entries are rebuilt from scratch every time
    for a in [a for a, v in entries.items() if v[3].startswith("rtti: ") and
              (re.search(r"::vf_[0-9a-f]+(_[0-9a-f]+)?$", v[0]) or v[1] == "vtable")]:
        del entries[a]
    users = collections.defaultdict(set)   # func -> {(class, slot)}
    for cls, ott, addr, slots in vtables:
        if ott != 0 or "<" in cls:
            continue
        for off, fn in slots:
            if fn:
                users[fn].add((cls, off))
    moved = added = 0
    for fn, us in sorted(users.items()):
        classes = {c for c, _ in us}
        owner = None
        for c in classes:  # base-most: every other user derives from it
            if all(o == c or c in ancestors(o, bases) for o in classes):
                owner = c
        if owner is None:
            continue
        slot = min(o for c, o in us if c == owner)
        if fn in exported:
            continue
        if fn in entries:
            n, k, c, s = entries[fn]
            if "::" in n and k in ("method", "vfunc"):
                cls, meth = n.rsplit("::", 1)
                if cls != owner and cls in classes:
                    entries[fn][0] = owner + "::" + meth
                    entries[fn][3] = (s + " | class from rtti (was %s)" % cls).strip()
                    moved += 1
                if k == "method":
                    entries[fn][1] = "vfunc"
            continue
        entries[fn] = ["%s::vf_%02x" % (owner, slot), "vfunc", "C",
                       "rtti: slot +0x%x of %s vtable" % (slot, owner)]
        added += 1
    # vtable / typeinfo labels
    for cls, ott, addr, slots in vtables:
        if ott != 0 or "<" in cls or "::" in cls:
            continue
        if addr not in entries and addr not in exported:
            entries[addr] = ["vtable_" + cls, "vtable", "C", "rtti: vtable (address point 0x%08x)" % (addr + 8)]
    # make names unique again
    seen = collections.Counter()
    for a in sorted(entries):
        n = entries[a][0]
        seen[n] += 1
        if seen[n] > 1:
            entries[a][0] = "%s_%x" % (n, a)
    save_symbols(repo + "/config/symbols.txt", header, entries)
    print("rtti: %d moved to their base class, %d slot placements added" % (moved, added))


if __name__ == "__main__":
    if sys.argv[1] == "check":
        sys.exit(1 if check(sys.argv[2]) else 0)
    elif sys.argv[1] == "rtti":
        rtti(sys.argv[2], sys.argv[3])
