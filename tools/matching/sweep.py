"""Try many compiler builds and settings on known source and rank them by how many functions become byte-identical.

  python3 sweep.py <rom> <index.tsv> [--map names.txt] --files a.c b.c --dirs v1 v2 --opt="-O1|-Os" --opt="-fPIC|"
Each --opt is one group of alternatives separated by |. Every combination is compiled for every source directory.
"""
import argparse, itertools, os
from concurrent.futures import ThreadPoolExecutor
import match


def main():
    p = argparse.ArgumentParser()
    p.add_argument("rom"); p.add_argument("index"); p.add_argument("--map"); p.add_argument("--gcc", nargs="+", default=["5666.3"])
    p.add_argument("--files", nargs="+", required=True); p.add_argument("--dirs", nargs="+", required=True)
    p.add_argument("--opt", action="append", default=[]); p.add_argument("--top", type=int, default=6)
    p.add_argument("--jobs", type=int, default=10); p.add_argument("--brief", action="store_true", help="only list what does not match")
    a = p.parse_args()
    rom = match.Rom(a.rom, a.index)
    names = dict(rom.names)
    if a.map:
        for l in open(a.map):
            l = l.split("#")[0].split()
            if len(l) == 2:
                names[l[0]] = int(l[1], 16) if l[1].startswith("0x") else rom.names[l[1]]
    combos = [" ".join(x for x in c if x) for c in itertools.product(*(o.split("|") for o in a.opt))]
    jobs = [(d, (g, c), f) for d in a.dirs for g in a.gcc for c in combos for f in a.files if os.path.exists(d + "/" + f)]

    def one(j):
        d, (g, c), f = j
        try:
            fns = match.compile_(d + "/" + f, c.split(), [d], g)
        except SystemExit as e:
            return j, str(e).splitlines()[1:3]
        at = match.assign(rom, names, fns)
        return j, {(f, n): (*match.compare(rom, at[n], fns[n]), at[n]) for n in at}

    total, best, errors = {}, {}, {}
    with ThreadPoolExecutor(a.jobs) as ex:
        for (d, c, f), r in ex.map(one, jobs):
            key = (os.path.basename(d), *c)
            if isinstance(r, list):
                errors[(key, f)] = r; continue
            t = total.setdefault(key, [0, 0, 0.0])
            for n, (ok, score, cl, gl, addr) in r.items():
                t[0] += ok; t[1] += ok * gl; t[2] += score * gl
                if n not in best or score > best[n][0]:
                    best[n] = (score, ok, cl, gl, key, addr)
    print("%d compiles, %d failed" % (len(jobs), len(errors)))
    for k, r in list(errors.items())[:2]:
        print("  error", k, r)
    size = sum(b[3] for b in best.values())
    for k, t in sorted(total.items(), key=lambda x: (-x[1][1], -x[1][2]))[:a.top]:
        print("%3d of %d functions, %6d of %d bytes, similarity %5.1f%%  %s  gcc-%s  %s" % (t[0], len(best), t[1], size, 100 * t[2] / size, *k))
    print("best per function (%d of %d match):" % (sum(b[1] for b in best.values()), len(best)))
    for (_, n), (s, ok, cl, gl, k, addr) in sorted(best.items(), key=lambda x: x[1][5]):
        if not (a.brief and ok): print("  %-5s %5.1f%% %5d/%-5d %#x %-40s %s gcc-%s %s" % ("MATCH" if ok else "", s * 100, cl, gl, addr, n[:40], *k))


if __name__ == "__main__":
    main()