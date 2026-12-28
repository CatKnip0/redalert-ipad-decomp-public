"""Tries -DV=0..N-1 on one source with #if V blocks and prints, for every function that is not identical in all of them,
how many instructions differ with each V (0: identical, x: only names or addresses differ).

  python3 tools/matching/variants.py SOURCE N [V FUNCTION]             (in WSL; with V and FUNCTION also shows that code)
"""
import sys, os, difflib, contextlib, io, concurrent.futures as cf, types
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import build, multiprocessing
src, n = sys.argv[1], int(sys.argv[2]); show = sys.argv[3:]; os.makedirs(build.OUT + '/obj', exist_ok=True)
g = build.Game(); unit = [u for u in build.units(g) if src in u[0]][0]
def run(v):
    s, gcc, flags, incs, names = unit
    try: o, f = build.compile_unit(s, gcc, flags + ['-DV=%d' % v], incs, 'var%d_%s' % (v, os.path.basename(s)))
    except SystemExit as e: return {'compile': str(e)[-300:]}
    u = build.Unit(g, o, f, names); r = {}
    for x in u.funcs:
        at = u.at.get(x)
        if not at: continue
        b, why = u.link(x)
        if b is not None: r[x] = 0; continue
        out = io.StringIO()
        with contextlib.redirect_stdout(out): build.side_by_side(g, u, x, at)
        r[x] = sum(l.startswith('*') and not __import__('re').match(r'^\*\s+blx\s*\|\s*bl\s*$', l) for l in out.getvalue().splitlines()) or 'x' # BLX
        if show and int(show[0]) == v and show[1] in x: r['~'+x] = '\n' + out.getvalue() + '\n'.join(why); s, e, _ = g.region(at); sec, a, z, _ = u.funcs[x]; p, q = g.rom.read(s, e - s), u.o.body(sec)[a:z]; r['~'+x] += '\n' + '\n'.join('+%#x game %s compiled %s' % (i, p[i:i+4][::-1].hex(), q[i:i+4][::-1].hex()) for i in range(0, min(len(p), len(q)), 4) if p[i:i+4] != q[i:i+4])[:1500]
    return r
with cf.ProcessPoolExecutor(int(os.environ.get('RA_WORKERS', 2)), mp_context=multiprocessing.get_context('fork')) as ex: R = list(ex.map(run, range(n)))
for x in sorted({k for r in R for k in r}):
    row = [r.get(x, '-') for r in R]
    if set(row) != {0}: print('%-60s %s' % (x[:60], ' '.join(map(str, row))))
