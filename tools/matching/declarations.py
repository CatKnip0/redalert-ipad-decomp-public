"""Tries 0 to N unused declarations in front of one source (declare= in units.txt) and prints how many functions are identical,
and which ones are missing against the best of all.

  python3 tools/matching/declarations.py SOURCE [N]             (in WSL)
"""
import sys, os, concurrent.futures as cf, multiprocessing
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import build
g = build.Game(); UNIT = [u for u in build.units(g) if sys.argv[1] in u[0]][0]; os.makedirs(build.OUT + "/obj", exist_ok=True)


def run(n):
    s, gcc, flags, incs, names = UNIT
    flags = [f for f in flags if not f.startswith("declare=")] + (["declare=%d" % n] if n else [])
    o, f = build.compile_unit(s, gcc, flags, incs, "decl%d_%s" % (n, os.path.basename(s)))
    u = build.Unit(g, o, f, names)
    return n, {x for x in u.funcs if u.at.get(x) and u.link(x)[0] is not None}


if __name__ == "__main__":
    with cf.ProcessPoolExecutor(6, mp_context=multiprocessing.get_context("fork")) as ex:
        R = list(ex.map(run, range(int(sys.argv[2]) + 1 if len(sys.argv) > 2 else 17)))
    every = set().union(*(r for _, r in R))
    for n, r in R:
        print("declare=%-3d %4d  missing: %s" % (n, len(r), " ".join(sorted(every - r))[:200]))
