"""Tries small rewrites of one function that keep its meaning (order of statements and operands, split conditions, locals)
until the compiler's output is the game's.

  python3 tools/matching/search.py SOURCE SECONDS FUNCTION...          (in WSL; W=8 sets the number of processes)

Calls to earlier functions of the file become jumps, so empty bodies stand in for those. The best version goes to
build/match/search/FUNCTION.txt. Read it before using it: a rewrite is only a hint until the build accepts it, and some
of the rewrites (types of locals, places of statements) can change what the code does.
"""
import sys, os, re, random, time, difflib, concurrent.futures as cf, multiprocessing
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import build, match as M
SRC, SEC, FN = sys.argv[1], float(sys.argv[2]), sys.argv[3:]
WHERE = build.REPO + '/build/match/search'; os.makedirs(WHERE, exist_ok=True); os.makedirs(build.OUT + '/obj', exist_ok=True)
g = build.Game(); build.OUT = '/dev/shm/perm'; os.makedirs(build.OUT + '/obj', exist_ok=True); UNIT = [u for u in build.units(g) if SRC in u[0]][0]
TEXT = open(UNIT[0]).read()
def split(text):
    """-> everything before the first function that is not a declaration, {name: (start, end)} of definitions"""
    d = {}
    for m in re.finditer(r'^[a-zA-Z][^;={}]*?\b(\w+::~?\w+|\w+)\([^;{}]*?\)[^;{}]*\n\{\n', text, re.M):
        e = text.index('\n}\n', m.start()) + 3; d.setdefault(m[1], (m.start(), e))
    return d
D = split(TEXT); FIRST = min(a for a, b in D.values())
DECL = [TEXT[a:b].split('\n{\n')[0].rstrip() for k, (a, b) in D.items() if '::' not in TEXT[a:b].split('\n{\n')[0]]
def norm(L):
    r = []
    for l in L:
        l = re.sub(r'\s*@.*', '', l); l = re.sub(r'\b(0x)?[0-9a-f]{5,}\b.*', '', l); l = re.sub(r'^blx? $', 'bl', l); l = re.sub(r'\[pc, #\d+\]', '[pc]', l)
        if not re.match(r'(andeq|muleq|strdeq|ldrdeq|strheq|mvnpl|nop|\.word|<undef)', l) and l: r.append(l)
    return r
def body(b): return norm(M.disasm(b, 0x10000000, False))
STUBS = {}; MEMO = {}; LAST = [0]
def stubs(k, name):
    """empty bodies for the functions that stand before this one: only those can be jumped to"""
    r = 'extern volatile s32 g_stub;\n'
    for n, (a, b) in D.items():
        at = [v for f, v in g_at.items() if re.search(r'\d%sE' % re.escape(n.split('::')[-1]), f)]
        head = TEXT[a:b].split('\n{\n')[0]
        if n == name or '~' in n or ' : ' in head or not at or at[0] >= g_at[k]: continue
        t = head.split(n)[0].strip()
        r += '__attribute__((noinline)) %s\n{\n    asm volatile("" ::: "memory");%s\n}\n' % (head, '' if t == 'void' else ' return (%s)g_stub;' % t if t else '')
    STUBS[k] = r
def compiled(fn, code, tag):
    p = '/dev/shm/perm_%s.cpp' % tag; open(p, 'w').write(TEXT[:FIRST] + '\n' + ''.join(x + ';\n' for x in DECL) + STUBS.get(fn, '') + code)
    s, gcc, flags, incs, names = UNIT
    if tag == 'first': LAST[0] = ('first', fn)
    q = '/dev/shm/perm_%s.s' % tag
    if tag != 'first':                                      # most rewrites give the same code: then the rest is not needed
        r = build.subprocess.run(['setarch', '-R', M.BASE + '/build-%s/gcc/cc1plus' % gcc, '-quiet', '-nostdinc', '-w', '-I', build.REPO + '/matching/include', '-I', os.path.dirname(UNIT[0]),
            *sum((['-I', i] for i in incs), []), *flags, '-DV=0', '-isystem', build.HERE + '/include', '-isystem', M.BASE + '/src/gcc-5666.3/gcc/ginclude', p, '-o', q], capture_output=True, text=True)
        if r.returncode: return None
        t = open(q).read(); i = t.find('\n%s:' % fn); t = re.sub(r'L\w*?(\d+)\b', 'L', t[i:t.find('\n\t.align', i)])
        if hash(t) in MEMO: return MEMO[hash(t)]
        LAST[0] = hash(t)
        try:
            text, f = M.to_elf(build.prepare(open(q).read())); code, err = build.assemble(text, p)
            if code: return None
            o = build.Elf(p + '.o')
        except SystemExit: return None
    else:
      try: o, f = build.compile_unit(p, gcc, flags + ['-I', os.path.dirname(UNIT[0]), '-DV=0'], incs, 'perm_' + tag)
      except SystemExit as e:
        print(str(e)[:600])
        return None
    y = [(v & ~1, sec) for n, v, sec, _ in o.syms if n == fn and 0 < sec < len(o.sh)]
    if not y: return None
    a, sec = y[0]; z = min([v & ~1 for n, v, s2, _ in o.syms if s2 == sec and v & ~1 > a and n and not n.startswith(('.L', '$'))] or [len(o.body(sec))])
    MEMO[LAST[0]] = o.body(sec)[a:z]; return MEMO[LAST[0]]
def score(want, have):
    n = 0
    for op, a, b, c, d in difflib.SequenceMatcher(None, want, have, False).get_opcodes():
        if op == 'equal': continue
        x, y = want[a:b], have[c:d]; n += 10 * abs(len(x) - len(y))
        for p, q in zip(x, y): n += 3 if p.split(' ')[0] == q.split(' ')[0] else 10
    return n
ATOM = r'(?:[A-Za-z_]\w*(?:\((?:[\w>.\-]*)\))?(?:(?:->|\.)\w+(?:\(\))?|\[[\w.\-> +]*\])*|\d+)'
def ind(l): return len(l) - len(l.lstrip())
def block(L, i):
    """the lines of the statement that starts at i"""
    if i >= len(L): return i
    j = i + 1
    if L[i].rstrip().endswith('{'):
        while j < len(L) and not (ind(L[j]) == ind(L[i]) and L[j].lstrip().startswith('}')): j += 1
        if j < len(L) and L[j].rstrip().endswith('{'): return block(L, j)
        return j + 1
    if re.match(r'\s*(if|for|while|else)\b', L[i]) and not L[i].rstrip().endswith(';'):
        j = block(L, j)
        if j < len(L) and re.match(r'\s*else\b', L[j]) and ind(L[j]) == ind(L[i]): j = block(L, j)
    return j
def neg(c):
    m = re.fullmatch(r'([^&|<>=!]+) (==|!=|<=|>=|<|>) ([^&|<>=!]+)', c)
    if m: return '%s %s %s' % (m[1], {'==': '!=', '!=': '==', '<': '>=', '>=': '<', '>': '<=', '<=': '>'}[m[2]], m[3])
    if re.fullmatch(r'!\w[\w.\->]*(\([^()]*\))?', c): return c[1:]
    if re.fullmatch(r'\w[\w.\->]*(\([^()]*\))?', c): return '!' + c
    return '!(%s)' % c
def top(c, op):
    d = 0; r = []; k = 0
    for i, ch in enumerate(c):
        d += (ch in '([') - (ch in ')]')
        if d == 0 and c.startswith(' %s ' % op, i): r.append(c[k:i]); k = i + 4
    return r + [c[k:]]
def mutate(code, R):
    L = code.rstrip('\n').split('\n'); k = L.index('{'); B = L[k + 1:-1]
    if not B: return code
    kind = R.randrange(13); i = R.randrange(len(B)); l = B[i]; s = ' ' * ind(l)
    if kind in (0, 1):                                      # two statements change places
        j = block(B, i)
        if j < len(B) and ind(B[j]) == ind(l) and not re.match(r'\s*(else|case|default|break|return|\})', B[j]) and not re.match(r'\s*(else|case|default|break|return|\})', l):
            e = block(B, j); B[i:e] = B[j:e] + B[i:j]
    elif kind == 2:                                         # operands change places
        ms = list(re.finditer(r'(?<![\w.>\])])(%s) (\+|\*|==|!=|\||&) (%s)(?![\w(\[.]|->)' % (ATOM, ATOM), l))
        if ms: m = R.choice(ms); B[i] = l[:m.start()] + '%s %s %s' % (m[3], m[2], m[1]) + l[m.end():]
    elif kind == 3:                                         # a < b, b > a
        ms = list(re.finditer(r'(%s) (<=|>=|<|>) (%s)(?![\w(\[.]|->)' % (ATOM, ATOM), l))
        if ms: m = R.choice(ms); B[i] = l[:m.start()] + '%s %s %s' % (m[3], {'<': '>', '>': '<', '<=': '>=', '>=': '<='}[m[2]], m[1]) + l[m.end():]
    elif kind == 4:                                         # T a = x, b = y;  <->  two declarations, any order
        m = re.match(r'(\s*)(const )?(s32|u32|fixed|s64|u64|bool|u8) (.*);$', l)
        if m:
            p = top(m[4].replace(', ', ' , '), ','); p = [x.strip().replace(' , ', ', ') for x in p]
            if len(p) > 1: R.shuffle(p); B[i:i + 1] = ['%s%s %s;' % (m[1], m[3], x) for x in p] if R.random() < .6 else ['%s%s %s;' % (m[1], m[3], ', '.join(p))]
            elif ' = ' in p[0]:
                n, v = p[0].split(' = ', 1)
                if R.random() < .5: B[i:i + 1] = ['%s%s %s;' % (m[1], m[3], n), '%s%s = %s;' % (m[1], n, v)]
                else: B[i] = '%s%s = %s;' % (m[1], n, v); B.insert(0, '    %s %s;' % (m[3], n))
    elif kind == 5:                                         # another type for a local
        m = re.match(r'(\s*)(s32|u32|bool|u8|s8|fixed|s64) (\w+.*)', l)
        if m: B[i] = m[1] + R.choice(['s32', 'u32', 'bool', 'u8', 's64']) + ' ' + m[3]
    elif kind in (6, 7):                                    # if (a && b) x;  <->  if (a) { if (b) x; }      if (a || b) return;  <->  two ifs
        m = re.match(r'(\s*)(\} else )?if \((.*)\)( \{)?$', l)
        if m and not m[2]:
            e = block(B, i); body_ = B[i + 1:e - 1] if m[4] else B[i + 1:e]; other = any(ind(x) == ind(l) and 'else' in x for x in B[i + 1:e])
            p = top(m[3], '&&'); q = top(m[3], '||')
            if len(p) > 1 and not other:
                n = R.randrange(1, len(p)); a, b = ' && '.join(p[:n]), ' && '.join(p[n:])
                un = lambda c: c[1:-1] if re.fullmatch(r'\([^()]*(\([^()]*\)[^()]*)*\)', c) and len(top(c, '&&')) == 1 else c
                B[i:e] = [s + 'if (%s) {' % un(a), s + '    if (%s) {' % un(b)] + ['    ' + x for x in body_] + [s + '    }', s + '}']
            elif len(q) > 1 and not other and len(body_) == 1 and 'return' in body_[0]:
                n = R.randrange(1, len(q)); a, b = ' || '.join(q[:n]), ' || '.join(q[n:])
                B[i:e] = [s + 'if (%s)' % a, body_[0], s + 'if (%s)' % b, body_[0]]
            elif not other and body_ and re.match(r'\s*if \(', body_[0]) and block(body_, 0) == len(body_) and not any(ind(x) == ind(body_[0]) and 'else' in x for x in body_[1:]):
                n = re.match(r'\s*if \((.*)\)( \{)?$', body_[0])
                if n:
                    w = lambda c: '(%s)' % c if len(top(c, '||')) > 1 else c
                    B[i:e] = [s + 'if (%s && %s)%s' % (w(m[3]), w(n[1]), ' {' if n[2] else '')] + [x[4:] for x in body_[1:]]
    elif kind == 8:                                         # if (c) A else B  <->  if (!c) B else A
        m = re.match(r'(\s*)if \((.*)\) \{$', l)
        if m:
            e = i + 1
            while e < len(B) and not (ind(B[e]) == ind(l) and B[e].lstrip().startswith('}')): e += 1
            if e < len(B) and B[e].strip() == '} else {':
                f = e + 1
                while f < len(B) and not (ind(B[f]) == ind(l) and B[f].lstrip().startswith('}')): f += 1
                if f < len(B) and B[f].strip() == '}':
                    p, q = top(m[2], '&&'), top(m[2], '||')
                    c = ' || '.join(map(neg, p)) if len(p) > 1 and len(q) == 1 else ' && '.join(map(neg, q)) if len(q) > 1 and len(p) == 1 else neg(m[2])
                    B[i:f + 1] = [s + 'if (%s) {' % c] + B[e + 1:f] + [s + '} else {'] + B[i + 1:e] + [s + '}']
    elif kind == 9:                                         # a local for something that is read
        ms = [m for m in re.finditer(r'(?<![\w.>&])((?:\w+->)?\w+(?:->|\.)[\w.]+|[a-z]\w*_\w+)(?![\w(\[]|->| =[^=]| [-+|&]=|\+\+|--)', l) if not l.lstrip().startswith(('for', 'case', '}'))]
        if ms and not re.match(r'\s*(else|\})', l):
            m = R.choice(ms); n = 'v%d' % R.randrange(1000); e = block(B, i)
            if R.random() < .5: B[i:e] = [x.replace(m[1], n) for x in B[i:e]]
            else: B[i] = l[:m.start()] + n + l[m.end():]
            B.insert(i, '%s%s %s = %s;' % (s, 'fixed', n, m[1]))
    elif kind == 10:                                        # a local disappears
        m = re.match(r'\s*(?:s32|u32|fixed|bool) (\w+) = ([^,]*);$', l)
        if m:
            v = m[2] if re.fullmatch(ATOM, m[2]) else '(%s)' % m[2]
            B[i:i + 1] = []; B[i:] = [re.sub(r'(?<![\w.>])%s\b' % m[1], lambda _: v, x) for x in B[i:]]
    elif kind == 11:                                        # x = v; y = v;  ->  x = y = v;
        j = i + 1; m = re.match(r'\s*([\w.\->]+) = (.*);$', l)
        if m and j < len(B):
            n = re.match(r'\s*([\w.\->]+) = (.*);$', B[j])
            if n and n[2] == m[2]: B[i:j + 1] = [s + '%s = %s = %s;' % ((m[1], n[1], m[2]) if R.random() < .5 else (n[1], m[1], m[2]))]
        m = re.match(r'\s*([\w.\->]+) = ([\w.\->]+) = (.*);$', l)
        if m: B[i:i + 1] = [s + '%s = %s;' % (m[2], m[3]), s + '%s = %s;' % (m[1], m[3])]
    elif kind == 12:                                        # x += y  <->  x = x + y
        m = re.match(r'(\s*)([\w.\->\[\]]+) ([-+|&])= (.*);$', l)
        if m: B[i] = '%s%s = %s %s %s;' % (m[1], m[2], m[2], m[3], m[4] if re.fullmatch(ATOM, m[4]) else '(%s)' % m[4])
    return '\n'.join(L[:k + 1] + B + ['}', ''])
def work(a):
    fn, code, want, seed, st = a; STUBS[fn] = st; R = random.Random(seed); c = code
    for _ in range(R.choice([1, 1, 1, 2, 2, 3, 4])):
        for _ in range(40):
            x = mutate(c, R)
            if x != c: break
        c = x
    if c == code: return None
    b = compiled(fn, c, 'w%d' % os.getpid())
    return None if b is None else (score(want, body(b)), c)
class Job:
    def __init__(self, name):
        self.name = name; self.k = k = [f for f in g_at if re.search(r'\d%sE' % re.escape(name), f)][0]; d = next(x for x in D if x.endswith('::' + name))
        a, z = D[d]; self.first = code = TEXT[a:z]; s, e, _ = g.region(g_at[k]); self.want = body(g.rom.read(s, e - s)); stubs(k, d); b = compiled(k, code, 'first')
        self.n = 0; self.best = self.start = score(self.want, body(b)) if b is not None else None; self.pop = [(self.best, code)]; self.seen = {code}; self.R = random.Random(1)
    def task(self, seed): return self.k, self.pop[min(int(self.R.expovariate(.4)), len(self.pop) - 1)][1], self.want, seed, STUBS[self.k]
    def take(self, r):
        self.n += 1
        if r and r[1] not in self.seen and r[0] <= self.best + 12:
            self.seen.add(r[1]); self.pop = sorted(self.pop + [r], key=lambda x: (x[0], len(x[1])))[:14]; self.best = min(self.best, r[0])
def main(ex):
    jobs = [Job(x) for x in FN]; bad = [j.name for j in jobs if j.start is None]
    if bad: print('does not compile alone:', *bad)
    jobs = [j for j in jobs if j.start is not None]; t = time.time(); run = {}; seed = 0; turn = 0
    while time.time() - t < SEC:
        live = [j for j in jobs if j.best]
        if not live: break
        while len(run) < 3 * W:
            seed += 1; turn += 1; j = live[turn % len(live)]; run[ex.submit(work, j.task(seed))] = j
        for f in cf.wait(run, return_when=cf.FIRST_COMPLETED, timeout=5)[0]: run.pop(f).take(f.result())
    for f in run: f.cancel()
    for j in jobs:
        if j.best < j.start: open('%s/%s.txt' % (WHERE, j.name), 'w').write(j.pop[0][1])
        print('%-28s %4d -> %4d  %5d tried' % (j.name, j.start, j.best, j.n))
    print('%d tried in %.0f s' % (sum(j.n for j in jobs), time.time() - t), flush=True)
W = int(os.environ.get('W', 8))
o, f = build.compile_unit(UNIT[0], UNIT[1], UNIT[2] + ['-DV=0'], UNIT[3], 'perm_all'); g_at = build.Unit(g, o, f, UNIT[4]).at
with cf.ProcessPoolExecutor(W, mp_context=multiprocessing.get_context('fork')) as ex: main(ex)
