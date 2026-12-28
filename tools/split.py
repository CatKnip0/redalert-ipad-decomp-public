"""Lay out Ghidra's decompiler output (build/export*.txt) as src/<module>/<file>.c.

  split.py <repo> <export file or directory>

Grouping (see docs/conventions.md):
  1. class methods -> one file per class, in the module config/modules.txt gives the class;
  2. free functions with a known prefix -> the file the prefix rule names, others -> the file a file:<lo>-<hi> rule names;
  3. everything else is placed by its neighbours: gcc emits a translation unit's functions contiguously,
     so an unnamed function between two functions of the same file most likely belongs to that file;
  4. what is still left goes to src/<module>/text_<first address>.c: the module of its neighbours when they
     agree on one, else the module config/modules.txt gives the address range.
"""
import collections
import fnmatch
import glob
import os
import re
import shutil
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from symtool import load_symbols, load_rtti  # noqa: E402

PLACED_RE = re.compile(r"::vf_[0-9a-f]+(_[0-9a-f]+)?$")


def read_export(path):
    files = sorted(glob.glob(os.path.join(path, "export*.txt"))) if os.path.isdir(path) else [path]
    funcs = []
    for fn in files:
        cur = None
        for ln in open(fn, encoding="utf-8"):
            if ln.startswith("@@FUNC "):
                p = ln[7:].rstrip("\n").split("\t")
                while len(p) < 6:
                    p.append("")
                cur = {"addr": int(p[0], 16), "name": p[1], "size": int(p[2]), "sig": p[3], "cc": p[4],
                       "callers": [c for c in p[5].split(";") if c], "c": []}
            elif ln.startswith("@@END"):
                funcs.append(cur)
                cur = None
            elif cur is not None:
                cur["c"].append(ln.rstrip("\n"))
    funcs.sort(key=lambda f: f["addr"])
    # a function exported by several parts keeps its first copy
    out, seen = [], set()
    for f in funcs:
        if f["addr"] not in seen:
            seen.add(f["addr"])
            out.append(f)
    return out


def load_modules(repo):
    rules = []
    for ln in open(os.path.join(repo, "config", "modules.txt"), encoding="utf-8"):
        ln = ln.split("#", 1)[0].strip()
        if not ln:
            continue
        p = ln.split()
        kind, pat = p[0].split(":", 1)
        rules.append((kind, pat, p[1], p[2] if len(p) > 2 else None))
    return rules


def classify(name, addr, rules):
    """-> (module, file stem) for named code, None if the rules do not place it"""
    if name.startswith(("FUN_", "thunk_FUN_")):
        return None
    if "::" in name:
        cls = name.rsplit("::", 1)[0]
        for kind, pat, mod, _ in rules:
            if kind == "class" and fnmatch.fnmatchcase(cls, pat):
                return mod, re.sub(r"\W+", "_", cls).strip("_")
        return None
    for kind, pat, mod, stem in rules:
        if kind == "prefix" and name.startswith(pat):
            return mod, stem
    for kind, pat, mod, stem in rules:
        if kind == "file":
            lo, hi = (int(x, 16) for x in pat.split("-"))
            if lo <= addr < hi:
                return mod, stem
    return None


def range_module(addr, rules):
    for kind, pat, mod, _ in rules:
        if kind == "range":
            lo, hi = (int(x, 16) for x in pat.split("-"))
            if lo <= addr < hi:
                return mod
    return "unsorted"


def status(f, syms):
    n = f["name"]
    if n.startswith(("FUN_", "thunk_FUN_")):
        return "unnamed"
    if PLACED_RE.search(n):
        return "placed"
    return "named"


def main():
    repo, exp = sys.argv[1], sys.argv[2]
    funcs = read_export(exp)
    rules = load_modules(repo)
    _, syms = load_symbols(os.path.join(repo, "config", "symbols.txt"))
    bases, vtables = load_rtti(os.path.join(repo, "config", "rtti.txt"))
    vt_of = {cls: addr + 8 for cls, ott, addr, slots in vtables if ott == 0}

    keys = [classify(f["name"], f["addr"], rules) for f in funcs]
    how = ["rule" if k else None for k in keys]
    # named free functions without a rule: neighbours decide too, but they keep a flag
    # neighbour pass
    n = len(funcs)
    prev_key = [None] * n
    k = None
    for i in range(n):
        if keys[i]:
            k = keys[i]
        prev_key[i] = k
    next_key = [None] * n
    k = None
    for i in range(n - 1, -1, -1):
        if keys[i]:
            k = keys[i]
        next_key[i] = k
    for i in range(n):
        if keys[i] is None and prev_key[i] and prev_key[i] == next_key[i]:
            keys[i] = prev_key[i]
            how[i] = "neighbours"
    # leftovers: group consecutive runs into text_<start>.c
    i = 0
    while i < n:
        if keys[i] is not None:
            i += 1
            continue
        j = i
        while j < n and keys[j] is None:
            j += 1
        pk, nk = prev_key[i], next_key[j - 1]
        mod = pk[0] if pk and nk and pk[0] == nk[0] else range_module(funcs[i]["addr"], rules)
        for t in range(i, j):
            keys[t] = (mod, "text_%08x" % funcs[i]["addr"])
            how[t] = "range"
        i = j

    src = os.path.join(repo, "src")
    if os.path.isdir(src):
        shutil.rmtree(src)
    files = collections.OrderedDict()
    # Windows takes script.c and Script.c for one file, and one would overwrite the other: they share the class's file
    one = {}
    for k in keys:
        low = (k[0].lower(), k[1].lower())
        if low not in one or k[1] < one[low][1]:
            one[low] = k
    for f, k, h in zip(funcs, keys, how):
        files.setdefault(one[(k[0].lower(), k[1].lower())], []).append((f, h))

    index = []
    for (mod, stem), lst in files.items():
        path = os.path.join(src, *mod.split("/"), stem + ".c")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        cls = stem if any("::" in f["name"] and re.sub(r"\W+", "_", f["name"].rsplit("::", 1)[0]).strip("_") == stem
                          for f, _ in lst) else None
        counts = collections.Counter(status(f, syms) for f, _ in lst)
        hdr = ["/*", " * %s/%s.c" % (mod, stem)]
        if cls and cls in vt_of:
            b = bases.get(cls)
            hdr.append(" * class %s%s, vtable address point 0x%08x" % (cls, (" : " + ", ".join(b)) if b else "", vt_of[cls]))
        hdr.append(" * %d functions: %d named, %d placed (vtable slot only), %d unnamed; 0x%08x..0x%08x" % (
            len(lst), counts["named"], counts["placed"], counts["unnamed"], lst[0][0]["addr"], lst[-1][0]["addr"]))
        hdr += [" *",
                " * Generated by tools/split.py from Ghidra's decompiler output: readable, NOT matching, and not meant",
                " * to compile as is. Edit names in config/symbols.txt and types in config/types/, then rebuild.",
                " */", '#include "ra/ra.h"', ""]
        body = []
        for f, h in lst:
            st = status(f, syms)
            s = syms.get(f["addr"])
            tag = ("[%s] %s" % (s[2], s[3])) if s else ("[binary symbol]" if st == "named" else "[unnamed]")
            where = {"neighbours": "; file by neighbours", "range": "; file by address range"}.get(h, "")
            c1 = "/* 0x%08x  %s  %s" % (f["addr"], f["name"], tag.replace("*/", "* /"))
            c2 = " * %d bytes; %s%s" % (f["size"], ("called by " + ", ".join(f["callers"])) if f["callers"] else "no direct callers", where)
            text = "\n".join(f["c"]).strip("\n")
            text = re.sub(r"\n{3,}", "\n\n", text)
            body += [c1, c2 + " */", text, "", ""]
            index.append("0x%08x\t%s\t%s\t%s/%s.c" % (f["addr"], st, f["name"], mod, stem))
        with open(path, "w", newline="\n", encoding="utf-8") as out:
            out.write("\n".join(hdr + body).rstrip("\n") + "\n")
    with open(os.path.join(src, "index.tsv"), "w", newline="\n", encoding="utf-8") as out:
        out.write("address\tstatus\tname\tfile\n" + "\n".join(index) + "\n")
    print("src: %d functions in %d files" % (len(funcs), len(files)))


if __name__ == "__main__":
    main()
