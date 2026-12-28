"""The matching build: puts the whole executable together again and checks that it is the original, byte for byte.

  python3 tools/matching/build.py [--only TEXT] [--why TEXT] [--jobs N]          (in WSL, see setup.sh)

1. Every function of __text is disassembled into build/match/asm (generated from your own copy, never committed)
   and assembled again.
2. The sources listed in matching/units.txt are compiled with the original compilers.
3. Everything is linked at the original addresses. A compiled function takes the place of its assembly only when it
   is byte-identical *after linking*, so calls and data references have to go to the right place too.
4. The result, build/match/RedAlert, must have the SHA-1 of the original.

--only  only sources whose path contains TEXT       --why  explain functions whose name contains TEXT
--learn  list unknown symbols with the address the game has in their place, for the map files
"""
import argparse, difflib, itertools, bisect, collections, concurrent.futures as cf, contextlib, functools, hashlib, io, multiprocessing, os, re, shutil, struct, subprocess, sys, tempfile, threading

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [HERE, REPO + "/tools"]
import apple_as
import match as M
from macho import MachO

SHA1 = "1cfff70df841d78427f04b5d45e1a49b07a3b9c0"
ENV = dict(os.environ, LD_LIBRARY_PATH=M.BASE + "/hostlibs")
OUT = REPO + "/build/match"
CALL, JUMP, ABS, REL, THUMB_CALL = 28, 29, 2, 3, 10
PC24, V4BX = 1, 40


# Listed as functions by Ghidra, but in the middle of the one in front: the loop tests of SDKGraphics::SinDeg and CosDeg, the end of HUD_HandAction,
# and the ends of PSurface::LoadPOL, PStrChr and PDrawableSurface::Blit
NOT_STARTS = {0x768a0, 0x769dc, 0x352ac, 0xba7a4, 0xc2fc4, 0xb7fcc}


class Game:
    """The original: bytes, sections, function layout, and the address of every known name."""
    def __init__(self):
        path = REPO + "/baserom/RA_ipad_1.8.20"
        self.rom = M.Rom(path, REPO + "/src/index.tsv")
        self.d = self.rom.d
        self.text, self.tsize = self.rom.text
        self.end = self.text + self.tsize
        self.starts, self.thumb, self.name, self.data = [], {}, {}, []
        for l in open(REPO + "/build/layout.txt", encoding="utf-8"):
            k, a, x, *n = l.rstrip("\n").split(" ", 3)
            a = int(a, 16)
            if k == "F" and (a in NOT_STARTS or re.match(r"inflate_(Part|Err)_", n[0])):
                continue                                                # Ghidra splits the engine's inflate at its jump table
            if k == "F":
                self.starts.append(a); self.thumb[a] = x == "T"; self.name[a] = n[0]
            else:
                self.data.append((a, a + int(x)))
        if self.starts[0] != self.text:
            self.starts.insert(0, self.text); self.thumb[self.text] = False; self.name[self.text] = "start"
        self.missing_starts()
        self.macho()
        self.by_name = collections.defaultdict(set)
        for a, n in self.name.items():
            self.by_name[re.sub(r"_[0-9a-f]{5,8}$", "", n)].add(a); self.by_name[n].add(a)
        for l in open(REPO + "/config/symbols.txt", encoding="utf-8"):
            p = l.split(None, 3)
            if len(p) > 2 and p[0].startswith("0x"):
                self.by_name[p[1]].add(int(p[0], 16))
                self.by_name[re.sub(r"_[0-9a-f]{5}$", "", p[1]).replace("::", "_")].add(int(p[0], 16))     # A::B is A_B as a free function of the sources
        real = [l.split() for l in open(HERE + "/maps/real_names.txt", encoding="utf-8") if not l.startswith("#")]
        demangle([n for n, _ in real])
        for n, a in real:                                               # callers may declare other parameters
            self.by_name[demangled(n)].add(int(a, 16))
        for l in open(REPO + "/config/rtti.txt", encoding="utf-8"):
            p = l.split()
            if p and p[0] == "vtable" and int(p[-3], 0) == 0:
                self.by_name["vtable for " + " ".join(p[2:-3])].add(int(p[-2], 16) - 8)
            elif p and p[0] == "typeinfo":
                self.by_name["typeinfo for " + p[2]].add(int(p[1], 16))

    def missing_starts(self):
        """Ghidra gives a function without a name to the one in front of it: mostly a constructor's jump (C1) behind the literals of
        its body (C2), and the body behind the destructor's jump (D1). Only the layout changes here: what is split off
        has to match on its own like any other function."""
        word = lambda a: struct.unpack("<I", self.rom.read(a, 4))[0]
        def branch(a):
            w = word(a)
            if w >> 25 & 7 != 5 or w >> 28 == 15:
                return None, None
            return w >> 24, a + 8 + ((w & 0xFFFFFF) - (w >> 23 & 1) * 0x1000000) * 4
        entry = lambda a: word(a) >> 16 == 0xE92D and word(a) & 0x4000      # push {..., lr}
        behind_data = {end for _, end in self.data}
        called, inside = set(), set()
        for i, s in enumerate(self.starts):
            if not self.thumb[s]:
                e = self.starts[i + 1] if i + 1 < len(self.starts) else self.end
                for a in range(s, e - 3, 4):
                    k, to = branch(a)
                    if k == 0xEB:
                        called.add(to)
                    elif k is not None and s <= to < e:
                        inside.add((s, to))
        new = []
        for i, s in enumerate(self.starts):
            if self.thumb[s]:
                continue
            e = self.starts[i + 1] if i + 1 < len(self.starts) else self.end
            for a in range(s + 4, e - 3, 4):
                behind_jump = a == s + 4 and branch(s)[0] == 0xEA           # nothing can run on into it
                if (behind_jump and entry(a)) or (a in behind_data and (s, a) not in inside and (entry(a) or a in called)):
                    new.append(a)
        known = set(self.starts) | set(new)
        for f in sorted(os.listdir(HERE + "/maps")):                        # a map file may name a function that Ghidra has not split off
            for l in open(HERE + "/maps/" + f, encoding="utf-8"):
                if (w := l.split()) and len(w) > 1 and re.fullmatch(r"0x[0-9a-fA-F]+", w[1]):
                    a = int(w[1], 16)
                    s = self.starts[bisect.bisect(self.starts, a) - 1]
                    if a % 4 == 0 and self.starts[0] < a < self.starts[-1] and a not in known and not self.thumb[s]:
                        new.append(a); known.add(a)
        for a in new:
            self.thumb[a] = False; self.name[a] = "unnamed_%06x" % a
        self.starts = sorted(self.starts + new)

    def macho(self):
        d, off = self.d, 28
        self.sects, syms, ind = {}, None, None
        for _ in range(struct.unpack_from("<I", d, 16)[0]):
            cmd, size = struct.unpack_from("<II", d, off)
            if cmd == 1:
                for s in range(struct.unpack_from("<I", d, off + 48)[0]):
                    o = off + 56 + s * 68
                    sn, sg = (d[o + k:o + k + 16].rstrip(b"\0").decode() for k in (0, 16))
                    self.sects[sg + "," + sn] = struct.unpack_from("<9I", d, o + 32)
            elif cmd == 2:
                syms = struct.unpack_from("<4I", d, off + 8)
            elif cmd == 11:
                ind, = struct.unpack_from("<I", d, off + 56)
            off += size
        def sym(i):
            x = struct.unpack_from("<I", d, syms[0] + 12 * i)[0] + syms[2]
            return d[x:d.index(b"\0", x)].decode("latin1")
        self.pointers, self.pointer_to, self.stub, self.import_ = collections.defaultdict(set), collections.defaultdict(set), {}, set()
        a, size, *_, r1, r2 = self.sects["__DATA,__nl_symbol_ptr"]
        for k in range(size // 4):
            i, = struct.unpack_from("<I", d, ind + 4 * (r1 + k))
            if i < 0x40000000:
                self.pointers[sym(i)].add(a + 4 * k)
            self.pointer_to[struct.unpack("<I", self.rom.read(a + 4 * k, 4))[0]].add(a + 4 * k)
        a, size, *_, r1, r2 = self.sects["__TEXT,__symbol_stub4"]
        for k in range(size // r2):
            self.stub[sym(struct.unpack_from("<I", d, ind + 4 * (r1 + k))[0])] = a + r2 * k
        self.binds = MachO(REPO + "/baserom/RA_ipad_1.8.20").binds()

        self.objc()

    def objc(self):
        """Classes and instance variables from the Objective-C metadata: {symbol: address}"""
        word = lambda a: struct.unpack("<I", self.rom.read(a, 4))[0]
        def text(a):
            b = self.rom.read(a, 200)
            return b[:b.index(b"\0")].decode()
        self.classes = {}
        a, size = self.sects["__DATA,__objc_classlist"][:2]
        for p in range(a, a + size, 4):
            cls = word(p)
            ro = word(cls + 16) & ~3
            name = text(word(ro + 16))
            self.classes["_OBJC_CLASS_$_" + name] = cls
            self.classes["_OBJC_METACLASS_$_" + name] = word(cls)
            ivars = word(ro + 28)
            for k in range(word(ivars + 4) if ivars else 0):
                off, n = struct.unpack("<II", self.rom.read(ivars + 8 + k * 20, 8))
                self.classes["_OBJC_IVAR_$_%s.%s" % (name, text(n))] = off

    def region(self, a):
        """(start, end, is_thumb) of the function that holds address a"""
        i = bisect.bisect_right(self.starts, a) - 1
        e = self.starts[i + 1] if i + 1 < len(self.starts) else self.end
        return self.starts[i], e, self.thumb[self.starts[i]]

    def is_thumb(self, a):
        return self.text <= a < self.end and self.region(a)[2]

    def find(self, sect, blob, step):
        """Addresses in a section where these bytes stand."""
        a, size = self.sects[sect][:2]
        body, out, i = self.rom.read(a, size), set(), -1
        while (i := body.find(blob, i + 1)) >= 0:
            if (a + i) % step == 0:
                out.add(a + i)
        return out


# ---- objects ------------------------------------------------------------------------------------------------------

AS = [M.ROOT + "arm-none-eabi-as", "-march=armv7-a", "-mfpu=neon", "-meabi=5"]


def assemble(text, path):
    with open(path + ".s", "w") as f:
        f.write(text)
    r = subprocess.run(AS + ["-o", path + ".o", path + ".s"],
                       env=ENV, capture_output=True, text=True)
    return r.returncode, r.stderr


class Elf:
    def __init__(self, path):
        d = self.d = open(path, "rb").read()
        shoff, = struct.unpack_from("<I", d, 32)
        n, stri = struct.unpack_from("<HH", d, 48)
        self.sh = [struct.unpack_from("<10I", d, shoff + 40 * i) for i in range(n)]
        cstr = lambda o: d[o:d.index(b"\0", o)].decode("latin1")
        self.sname = [cstr(self.sh[stri][4] + s[0]) for s in self.sh]
        st = next(s for s in self.sh if s[1] == 2)
        stro = self.sh[st[6]][4]
        self.syms = []
        for i in range(st[5] // 16):
            x, v, sz, info, oth, sec = struct.unpack_from("<IIIBBH", d, st[4] + 16 * i)
            self.syms.append((cstr(stro + x), v, sec, info & 15))
        self.rel = collections.defaultdict(dict)
        for s in self.sh:
            if s[1] == 9:
                for o in range(s[4], s[4] + s[5], 8):
                    off, info = struct.unpack_from("<II", d, o)
                    self.rel[s[7]][off] = (info >> 8, info & 255)

    def body(self, i):
        s = self.sh[i]
        return b"" if s[1] == 8 else self.d[s[4]:s[4] + s[5]]


def patch(kind, word, target, at, thumb_target):
    """The word after linking, or None when it cannot be encoded."""
    if kind == ABS:
        return (word + (target | thumb_target)) & 0xFFFFFFFF
    if kind == REL:
        return (word + (target | thumb_target) - at) & 0xFFFFFFFF
    if kind in (CALL, JUMP, PC24):
        add = word & 0xFFFFFF
        add = (add - (add >> 23 << 24)) * 4 if word >> 25 != 0x7D else ((add - (add >> 23 << 24)) * 4 + (word >> 24 & 1) * 2)
        off = target + add - at
        if word >> 25 == 0x7D or word >> 24 == 0xEB:                    # bl <-> blx
            if thumb_target:
                return 0xFA000000 | (off >> 1 & 1) << 24 | off >> 2 & 0xFFFFFF
            return 0xEB000000 | off >> 2 & 0xFFFFFF
        return None if thumb_target else word & 0xFF000000 | off >> 2 & 0xFFFFFF
    if kind == THUMB_CALL:
        hi, lo = word & 0xFFFF, word >> 16
        add = (hi & 0x7FF) << 12 | (lo & 0x7FF) << 1
        add -= add >> 22 << 23
        off = target + add - at
        if not thumb_target:                                            # blx: from the aligned pc
            off = target + add - (at & ~3)
            return (0xF000 | off >> 12 & 0x7FF) | (0xE800 | off >> 1 & 0x7FE) << 16
        return (0xF000 | off >> 12 & 0x7FF) | (0xF800 | off >> 1 & 0x7FF) << 16
    return None


# ---- 1. assembly of the original ----------------------------------------------------------------------------------

BRANCH = re.compile(r"^(bl?x?(?:eq|ne|cs|cc|mi|pl|vs|vc|hi|ls|ge|lt|gt|le)?(?:\.[nw])?|cbn?z\s+r\d+,)\s+0x([0-9a-f]+)$")


def listing(g, thumb):
    """{address: (length, text)} of a linear disassembly"""
    with tempfile.NamedTemporaryFile(suffix=".bin") as f:
        f.write(g.rom.read(g.text, g.tsize)); f.flush()
        t = subprocess.run([M.ROOT + "arm-none-eabi-objdump", "-D", "-b", "binary", "-marm", "--adjust-vma=%#x" % g.text,
                            *(["-Mforce-thumb"] if thumb else []), f.name], env=ENV, capture_output=True, text=True).stdout
    out = {}
    for l in t.splitlines():
        p = l.split("\t", 2)
        if len(p) == 3 and p[0].endswith(":"):
            raw = p[1].replace(" ", "")
            out[int(p[0][:-1], 16)] = (len(raw) // 2, re.sub(r"\s*[;@].*", "", p[2]).replace("\t", " ").strip())
    return out


def asm_function(g, start, lst, raw):
    """Assembly text of one function. `raw` holds addresses that have to be written as numbers."""
    s, e, thumb = g.region(start)
    i, data = bisect.bisect_right(g.data, (s, 1 << 40)) - 1, set()
    for a, b in g.data[max(i, 0):]:
        if a >= e:
            break
        data.update(range(max(a, s), min(b, e)))
    items, a = [], s
    while a < e:
        n, t = lst.get(a, (0, ""))
        if a in data or a in raw or not n or a + n > e or t.startswith((".", "<", "(")) or "UNDEFINED" in t or "undefined" in t:
            n = 4 if a % 4 == 0 and a + 4 <= e and (a in data and a + 3 in data or not thumb) else 2
            v = int.from_bytes(g.rom.read(a, n), "little")
            t = (".word 0x%08x" if n == 4 else ".short 0x%04x") % v if a in data else (".inst 0x%08x" if not thumb else ".inst.n 0x%04x") % v
        items.append((a, n, t)); a += n
    at, labels, out = {a for a, _, _ in items}, set(), []
    for k, (a, n, t) in enumerate(items):
        m = BRANCH.match(t)
        if m:
            to = int(m.group(2), 16)
            if s <= to < e and to in at and not m.group(1).startswith("bl"):
                labels.add(to); t = "%s .L%08x" % (m.group(1), to)
            else:
                t = "%s f_%08x" % (m.group(1), to)
                known = g.name.get(to)
                t += "  @ " + known if known else ""
        items[k] = (a, n, t)
    out.append("\n@ %s\n\t.section .text.%08x,\"ax\"\n\t.%s\n\t.align %d\n\t.global f_%08x\nf_%08x:"
               % (g.name[s], s, "thumb" if thumb else "arm", 0, s, s))
    where = []
    for a, n, t in items:
        if a in labels:
            out.append(".L%08x:" % a)
        out.append("\t" + t); where.append((a, n))
    return "\n".join(out), items


def disassembled(g, starts, k, lst):
    """Assembles a chunk of functions until every byte agrees. -> {start: bytes}, numbers used"""
    path, raw = "%s/asm/%03d" % (OUT, k), set()
    for _ in range(12):
        text, line_of, n = ["\t.syntax unified"], {}, 1
        for s in starts:
            t, items = asm_function(g, s, lst[g.region(s)[2]], raw)
            it = iter(items)
            for l in t.split("\n"):
                n += 1
                if l.startswith("\t") and not l.startswith(("\t.section", "\t.arm", "\t.thumb", "\t.align", "\t.global")):
                    line_of[n] = next(it)[0]
            text.append(t)
        code, err = assemble("\n".join(text) + "\n", path)
        if code:
            bad = {line_of[int(x)] for x in re.findall(r"\.s:(\d+): Error", err) if int(x) in line_of}
            if not bad - raw:
                raise SystemExit("asm %d: %s" % (k, err[:600]))
            raw |= bad
            continue
        o, done, bad = Elf(path + ".o"), {}, set()
        for i, nm in enumerate(o.sname):
            if not nm.startswith(".text."):
                continue
            s = int(nm[6:], 16)
            b = bytearray(o.body(i))
            for off, (sy, kind) in o.rel.get(i, {}).items():
                if kind == V4BX:
                    continue
                to = int(o.syms[sy][0][2:], 16)
                w = patch(kind, struct.unpack_from("<I", b, off)[0], to, s + off, g.is_thumb(to))
                if w is None:
                    bad.add(s + off)
                else:
                    struct.pack_into("<I", b, off, w)
            want = g.rom.read(s, g.region(s)[1] - s)
            if 0 < len(b) - len(want) < 4:                             # GNU as fills the section up to a word
                del b[len(want):]
            if len(b) != len(want):
                _, items = asm_function(g, s, lst[g.region(s)[2]], raw)
                bad |= first_shift(o, i, b, want, s, items, raw)
            else:
                _, items = asm_function(g, s, lst[g.region(s)[2]], raw)
                bad |= {a for a, n, _ in items if b[a - s:a - s + n] != want[a - s:a - s + n]}
            done[s] = bytes(b)
        if not bad:
            return done, len(raw)
        if not bad - raw:
            raise SystemExit("asm %d: no progress at %s" % (k, ["%#x" % x for x in sorted(bad)[:5]]))
        raw |= bad
    raise SystemExit("asm %d: does not settle" % k)


def first_shift(o, i, b, want, s, items, raw):
    """An instruction came out with another length: everything behind it has moved. Take the first difference."""
    for a, n, _ in items:
        if b[a - s:a - s + n] != want[a - s:a - s + n] and a not in raw:
            return {a}
    return {items[-1][0]}


# ---- 2. compiled sources ------------------------------------------------------------------------------------------

POINTER = re.compile(r"^\s*\.(non_lazy_symbol_pointer|lazy_symbol_pointer|picsymbol_stub4?|symbol_stub4?|section\s+__TEXT,\s*__picsymbol\w*"
                     r"|section\s+__TEXT,\s*__symbol_stub\w*|section\s+__DATA,\s*__(nl|la)_symbol_ptr)\b")
SECTION = re.compile(r"^\s*\.(text|data|cstring|const|const_data|static_data|literal\d+|static_const|section|objc_\w+|constructor|destructor|mod_init_func)\b")
TEXT = re.compile(r"^\s*\.(text\b|section\s+__TEXT,\s*__(?:text|StaticInit))")


def prepare(asm, thumb2=False):
    """Before to_elf: drop pointers and stubs (the game has its own), and make labels of data visible to the linker."""
    out, skip, data, thumb = [], False, False, False
    asm = re.sub(r'"([-+])\[(\w+)(?:\((\w+)\))? ([\w:$]+)\]"', method, asm)
    names, known = set(), set(re.findall(r"^\s*\.globl\s+(\S+)", asm, re.M))
    labels = {x for s in re.split(r"(?m)^(?=\s*\.(?:text|data|cstring|const|static_data|section|literal))", asm) if TEXT.match(s) for x in re.findall(r"^(_[\w$]+):", s, re.M)}
    for l in asm.splitlines():
        if POINTER.match(l):
            skip = True; continue
        if SECTION.match(l):
            skip, data = False, not TEXT.match(l)
        if skip:
            continue
        if m := re.match(r"\s*\.code\s+(16|32)|\s*\.(thumb|arm)\b", l):
            thumb = m.group(1) == "16" or m.group(2) == "thumb"
        if re.fullmatch(r"\s*nop\s*", l):                                # Apple's padding is a move, GNU's a real nop
            l = "\tmov r8, r8" if thumb else "\tmov r0, r0"
        elif not data and thumb and re.fullmatch(r"\s*\.align 2\s*", l):
            l = "\t.balignw 4, 0x%x" % (0xbf00 if thumb2 else 0x46c0)
        elif thumb2 and (m := re.fullmatch(r"\s*sub\s+sp,\s*r7,\s*#(\d+)\s*", l)) and int(m.group(1)) < 256:
            l = "\t.inst.n 0xf1a7\n\t.inst.n 0x0d%02x" % int(m.group(1))     # sub.w sp, r7, #n: GNU as refuses to encode it
        # a pointer to a function of the same file: the assembler would fill it in, but the linker has to, with the game's address
        l = re.sub(r"^(\s*\.long\s+)(_[\w$]+)(-8)?(-\(L\w+)", lambda m: m.group(1) + "same_file$" + m.group(2) + (m.group(3) or "") + m.group(4) if m.group(2) in labels else m.group(0), l)
        m = re.match(r'^(L[\w$.]*):', l)
        if m and data:
            names.add(m.group(1)); out.append("\t.globl " + m.group(1))
        elif (data or l[:1] == "_") and (m := re.match(r"^([\w$.]+):", l)) and m.group(1) not in known:
            out.append("\t.globl " + m.group(1))        # else the assembler refers to section + offset, or fills in a private call
        out.append(l)
    if names:
        out = [re.sub(r"(?<![\w$.])(L[\w$.]*)", lambda m: "data_" + m.group(1) if m.group(1) in names else m.group(1), l) for l in out]
    return "\n".join(out) + "\n"


METHODS = {}


def method(m):
    """"-[Class name:with:]" -> a symbol the assembler takes; the game's name for it is Class::name:with:"""
    s = "_objc_%s_%s_%s" % ("cm"[m.group(1) == "-"], m.group(2), m.group(4).replace(":", "$"))
    METHODS[s] = "%s::%s" % (m.group(2), m.group(4))
    return s


CACHE = M.BASE + "/cache"               # what the compilers made of a source, by its contents; safe to delete at any time
INCLUDE = re.compile(rb'^[ \t]*#[ \t]*(?:include|import)[ \t]*["<]([^">]+)[">]', re.M)


@functools.lru_cache(None)
def short(path, length):
    """A link to a folder whose name has always the same length, wherever the folder is: the length of a path moves the compilers'
    memory, and with it the order of a few equal choices. With other lengths up to three functions stop matching."""
    link = "/tmp/ra-match-" + hashlib.md5(path.encode()).hexdigest()[:length - 14]
    if not (os.path.islink(link) and os.readlink(link) == path):
        part = "%s.%d.%d" % (link, os.getpid(), threading.get_ident()); os.symlink(path, part); os.replace(part, link)
    return link


@functools.lru_cache(None)
def contents(path):
    """The digest of a file and the names it includes; None for a file that is not there."""
    try:
        with open(path, "rb") as f:
            b = f.read()
    except OSError:
        return None
    return hashlib.md5(b).digest(), tuple(n.decode("latin1") for n in INCLUDE.findall(b))


def cache_key(cmd, src):
    """Everything a compiler's output depends on: the command, the compiler, and the source with all it can include (both arms of
    every #if, every folder that has the name). The SDK's own files are taken as fixed."""
    c = next(x for x in cmd if x.startswith(short(M.BASE, 20) + "/build-")); s = os.stat(c)
    h = hashlib.md5(repr((cmd[:-1], s.st_size, s.st_mtime_ns)).encode())
    at = lambda p: p if p.startswith("/") else REPO + "/" + p
    dirs = [at(cmd[i + 1]) for i in range(len(cmd) - 1) if cmd[i] in ("-I", "-isystem", "-iquote")]
    todo = [src] + [at(cmd[i + 1]) for i in range(len(cmd) - 1) if cmd[i] in ("-include", "-imacros")]; seen = set()
    while todo:
        p = os.path.normpath(todo.pop())
        if p in seen:
            continue
        seen.add(p); c = contents(p) if p != src else contents.__wrapped__(p)       # search.py changes its source while it runs
        if c is None:
            continue
        h.update(p.replace(REPO + "/", "").encode() + c[0])
        todo += [d + "/" + n for n in c[1] for d in [os.path.dirname(p)] + dirs]
    return h.hexdigest()


def compile_unit(src, gcc, flags, incs, tag):
    grows = {f[6:] for f in flags if f.startswith("grows=")}; flags = [f for f in flags if not f.startswith("grows=")]
    # declare=N: N unused declarations in front. The compiler numbers its declarations, and in a few functions the numbers decide the
    # order of equal choices; the original had other headers in front of these files (declarations.py finds N)
    for f in [f for f in flags if f.startswith("declare=")]:
        head = "%s/obj/declare_%s.h" % (OUT, f[8:])
        with open("%s.%d" % (head, os.getpid()), "w") as h:
            h.write("".join("extern int unused_declaration_%d(int);\n" % i for i in range(int(f[8:]))))
        os.replace(h.name, head)
        flags = [x for x in flags if x != f] + ["-include", head]
    if src.endswith(".asm"):
        return assemble_library(src, flags, "%s/obj/%s" % (OUT, tag))
    if src.endswith(".o"):
        return apple_object(src, "%s/obj/%s" % (OUT, tag))
    cc = {".c": "cc1", ".cpp": "cc1plus", ".cc": "cc1plus", ".m": "cc1obj", ".mm": "cc1objplus"}[os.path.splitext(src)[1]]
    path = "%s/obj/%s" % (OUT, tag)
    # setarch -R: the compilers sort some things by address, so the same source came out differently from run to run.
    # Paths relative to the repo, links for the two folders (see short) and a fixed environment for the same reason. And the output
    # goes to the memory disk first: the size of its write buffer depends on the disk (/mnt/c or the Linux one)
    tmp = "/dev/shm/ra_cc_%s.s" % hashlib.md5(path.encode()).hexdigest()[:12]
    cmd = ["setarch", "-R", M.BASE + "/build-%s/gcc/%s" % (gcc, cc), "-quiet", "-nostdinc", "-w", "-I", REPO + "/matching/include", *sum((["-I", i] for i in incs), []),
                        *(x for f in flags for x in (sdk(f[4:]) if f.startswith("@sdk") else [f])),
                        *([] if any(f.startswith("@sdk") for f in flags) else ["-isystem", HERE + "/include"]),
                        "-isystem", M.BASE + "/src/gcc-5666.3/gcc/ginclude", src, "-o", tmp]
    base = short(M.BASE, 20)
    cmd = [a[len(REPO) + 1:] if a.startswith(REPO + "/") else base + a[len(M.BASE):] if a.startswith(M.BASE + "/") else a for a in cmd]
    kept = CACHE + "/" + cache_key(cmd, src)
    if os.path.exists(kept):
        shutil.copyfile(kept, path + ".gcc.s")
    else:
        r = subprocess.run(cmd, cwd=REPO, env={"LD_LIBRARY_PATH": base + "/hostlibs", "LC_ALL": "C", "PWD": short(REPO, 19)},
                           capture_output=True, text=True, stdin=subprocess.DEVNULL)
        if r.returncode:
            raise SystemExit("%s does not compile:\n%s" % (src, r.stderr[:3000]))
        shutil.move(tmp, path + ".gcc.s")
        os.makedirs(CACHE, exist_ok=True); part = "%s.%d.%s" % (kept, os.getpid(), tag)
        shutil.copyfile(path + ".gcc.s", part); os.replace(part, kept)
    thumb2 = "-mthumb" in flags and "-march=armv7-a" in flags
    text, funcs = M.to_elf(prepare(open(path + ".gcc.s").read(), thumb2))
    if thumb2:
        text = apple_as.widen(text, path, AS, ENV, grows)
    code, err = assemble(text, path)
    if code:
        raise SystemExit("%s does not assemble:\n%s" % (src, err[:2000]))
    return Elf(path + ".o"), funcs


def assemble_library(src, flags, path):
    """Functions of the compiler's own library, from Apple's assembly source: the part #ifdef L_name for each -DL_name."""
    whole, text = open(src, encoding="latin-1").read(), "\t.text\n"
    for part in [f[2:] for f in flags if f.startswith("-DL_")]:
        m = re.search(r"^#ifdef %s\n\s*FUNC_START (\w+)\n(.*?)\n\s*FUNC_END \1\n#endif" % part, whole, re.M | re.S)
        text += "\t.align 2\n\t.globl ___%s\n___%s:\n%s\n" % (m.group(1), m.group(1), m.group(2))
    text, funcs = M.to_elf(prepare(text))
    code, err = assemble(text, path)
    if code:
        raise SystemExit("%s does not assemble:\n%s" % (src, err[:2000]))
    return Elf(path + ".o"), funcs


def apple_object(src, path):
    """An object file of Apple's (the program start, crt1.3.1.o of the SDK): its code as it is, with the calls the linker fills in."""
    d = open(src, "rb").read()
    if d[:4] == b"\xca\xfe\xba\xbe":                                      # one part for each processor; the last is ARMv7
        at, size = struct.unpack_from(">2I", d, 8 + 20 * (struct.unpack_from(">I", d, 4)[0] - 1) + 8); d = d[at:at + size]
    off, code = 28, None
    for _ in range(struct.unpack_from("<I", d, 16)[0]):
        cmd, size = struct.unpack_from("<2I", d, off)
        if cmd == 1 and d[off + 56:off + 72].rstrip(b"\0") == b"__text":
            _, n, fo, _, ro, nr = struct.unpack_from("<6I", d, off + 56 + 32)
            code, relocs = struct.unpack_from("<%dI" % (n // 4), d, fo), [struct.unpack_from("<2I", d, ro + 8 * i) for i in range(nr)]
        elif cmd == 2:
            so, _, st, _ = struct.unpack_from("<4I", d, off + 8)
        off += size
    calls = {}
    for a, r in relocs:
        assert r >> 28 == 5 and r >> 27 & 1, "only calls of other files' functions are expected"
        s = st + struct.unpack_from("<I", d, so + 12 * (r & 0xFFFFFF))[0]; name = d[s:d.index(b"\0", s)].decode()
        calls[a // 4] = "%s %s" % ("bl" if code[a // 4] >> 24 == 0xEB else "b", name)
    text = "\t.text\n\t.align 2\n\t.globl start\nstart:\n" + "".join("\t%s\n" % (calls.get(i) or ".inst 0x%08x" % w) for i, w in enumerate(code))
    text, funcs = M.to_elf(prepare(text))
    code, err = assemble(text, path)
    if code:
        raise SystemExit("%s does not assemble:\n%s" % (src, err[:2000]))
    return Elf(path + ".o"), funcs


def sdk(version):
    """Include paths of an iOS SDK (sdk.sh), for @sdk4.2 and @sdk4.2-old in units.txt"""
    s = "%s/iPhoneOS%s.sdk" % (M.BASE, version)
    cxx = s + "/usr/include/c++/4.2.1"
    return ["-isystem", cxx, "-isystem", cxx + "/armv7-apple-darwin10", "-isystem", cxx + "/armv6-apple-darwin9",
            "-isystem", M.BASE + "/src/gcc-5666.3/gcc/ginclude", "-isystem", s + "/usr/include", "-iframework", s + "/System/Library/Frameworks"]


class Unit:
    """One compiled source, with its functions and data."""
    def __init__(self, g, o, funcs, names):
        self.g, self.o, self.cache = g, o, {}
        want = set(funcs)
        demangle({x for n, *_ in o.syms for x in [n, *([n[1:n.rindex("$")]] if n.startswith("L_") and "$" in n else [])] if x})
        self.funcs, self.data, by = {}, {}, collections.defaultdict(list)
        for n, v, sec, _ in o.syms:
            if 0 < sec < len(o.sh) and n and not n.startswith((".L", "$")):
                code = v & 1 if n in want else 0                        # text can start at an odd address
                by[sec].append((v - code, n, code))
        for sec, items in by.items():
            items.sort(); body = o.body(sec)
            for v, n, t in items:
                e = next((x[0] for x in items if x[0] > v), len(body))
                (self.funcs if n in want else self.data)[n] = (sec, v, e, bool(t))
        masked = {n: (o.body(s)[v:e], {k + i for k, (_, kind) in o.rel.get(s, {}).items() if kind != V4BX for i in range(4) if v <= k + i < e}
                      if False else {k - v + i for k, (_, kind) in o.rel.get(s, {}).items() if kind != V4BX and v <= k < e for i in range(4)}, {}, t)
                  for n, (s, v, e, t) in self.funcs.items()}
        for n in self.funcs:
            if n in METHODS and len(g.by_name.get(METHODS[n], ())) == 1:
                names = dict(names, **{n: next(iter(g.by_name[METHODS[n]]))})
        names = self.structors(names)
        self.at = M.assign(g.rom, dict(g.rom.names, **names), masked)
        self.names, self.unknown = names, []

    def structors(self, names):
        """A constructor or destructor exists twice: the body (C2, D2) and a jump to it (C1, D1). src/index.tsv has its own names
        for destructors, and gives overloaded constructors other names: those need a line in a map file."""
        g, names = self.g, dict(names)
        for n in self.funcs:
            m = re.match(r"__ZN(?:K?)(.+)([CD])([012])E", n)
            if not m or n in names:
                continue
            plain = demangled(n)
            cls = plain.rsplit("::", 1)[0]
            want = {"D0": ["DeletingDestructor"], "D1": ["DestructBody"], "D2": ["DestructBody"]}.get(m.group(2) + m.group(3), [])
            sec, v, e, _ = self.funcs[n]
            at = {a for x in [cls + "::" + w for w in want] + [plain] for a in g.by_name.get(x, ()) if a in g.name}
            at = {a for a in at if (g.region(a)[1] - a <= 4) == (e - v <= 4)}
            if m.group(2) == "D" and m.group(3) != "0":
                at -= g.by_name.get(cls + "::DeletingDestructor", set())
            if len(at) == 1 and sum(x.startswith(n[:m.end(3)] + "E") for x in self.funcs) == 1:      # not overloaded
                names[n] = at.pop()
        return names

    def resolve(self, name):
        """-> set of possible addresses for a symbol"""
        if name not in self.cache:
            self.cache[name] = set()                                    # guards against data that refers to itself
            self.cache[name] = self.lookup(name)
        return self.cache[name]

    def lookup(self, name):
        g = self.g
        name = name.removeprefix("same_file$")
        if name.endswith("$non_lazy_ptr"):
            x = name.removeprefix("data_")[1:-13]                         # data_: the pointer lies in a data section of the file
            found = set(g.pointers.get(x, ())) | {p for a in self.resolve(x) for p in g.pointer_to.get(a, set()) | g.pointer_to.get(a | 1, set())}
            return found or (self.constant(name) if name in self.data else set())      # to a static function: in __DATA,__data
        if name.endswith("$stub"):
            name = name[1:-5]
        if name in self.names:
            return {self.names[name]}
        if name in self.at:
            return {self.at[name]}
        if name in g.rom.names:
            return {g.rom.names[name]}
        if name in g.classes:
            return {g.classes[name]}
        if name in g.stub:
            return {g.stub[name]}
        if name in self.data and (name.startswith(("data_L", "___utf16_string")) or re.search(r"\.\d+$", name)):
            return self.constant(name)                                  # also constants inside functions (C.68.1234)
        plain = demangled(name)
        return set(g.by_name.get(plain, ()))

    def constant(self, name):
        """Unnamed data (strings, constants, selectors): wherever the game holds the same contents."""
        g, o = self.g, self.o
        sec, v, e, _ = self.data[name]
        blob, sname = o.body(sec)[v:e], o.sname[sec]
        rel = {k - v: x for k, x in o.rel.get(sec, {}).items() if v <= k < e}
        if "cstring" in sname or "objc_methname" in sname:
            s = o.body(sec)[v:]                                          # another label can follow at the same place
            s = s[:s.index(b"\0") + 1]
            return {a for t in ("__TEXT,__cstring", "__TEXT,__objc_methname", "__TEXT,__objc_classname", "__TEXT,__objc_methtype")
                    for a in g.find(t, s, 1) if g.rom.read(a - 1, 1) == b"\0" or a == g.sects[t][0]}
        if "ustring" in sname:                                           # UTF-16; the compiler ends it with one zero byte, .align adds the other
            s = o.body(sec)[v:] + b"\0"
            n = next((i for i in range(0, len(s) - 1, 2) if s[i:i + 2] == b"\0\0"), None)
            return set(g.find("__TEXT,__ustring", s[:n + 1], 2)) if n else set()
        if "gcc_except_tab" in sname:
            return {p for t in ("__TEXT,__gcc_except_tab", "__DATA,__gcc_except_tab")
                    for p in range(g.sects[t][0], g.sects[t][0] + g.sects[t][1] - len(blob) + 1) if self.same(p, blob, rel)}
        if not rel:
            return {a for t in ("__TEXT,__const", "__DATA,__const") for a in g.find(t, blob, 4)}
        out = set()
        for t in ("__DATA,__objc_selrefs", "__DATA,__objc_classrefs", "__DATA,__objc_superrefs", "__DATA,__cfstring", "__DATA,__const", "__DATA,__data"):
            a, size = g.sects[t][:2]
            for p in range(a, a + size - len(blob) + 1, 4):
                if self.same(p, blob, rel):
                    out.add(p)
        return out

    def same(self, p, blob, rel):
        g = self.g
        have, fixed = g.rom.read(p, len(blob)), {k + i for k in rel for i in range(4)}
        if any(have[k] != blob[k] for k in range(len(blob)) if k not in fixed):
            return False
        for k, (sy, kind) in rel.items():
            n, w, v = self.o.syms[sy][0], struct.unpack_from("<I", blob, k)[0], struct.unpack_from("<I", have, k)[0]
            at = p + k if kind == REL else 0
            if v not in {(x + w - at) & 0xFFFFFFFF for x in self.resolve(n)} and g.binds.get(p + k) != n:
                return False
        return True

    def link(self, name):
        """-> (bytes that equal the original | None, list of reasons)"""
        g = self.g
        at = self.at.get(name)
        if at is None:
            return None, ["address unknown"]
        s, e, thumb = g.region(at)
        if s != at:
            return None, ["%#x is not the start of a function" % at]
        sec, v, end, t = self.funcs[name]
        if t != thumb:
            return None, ["compiled for the other instruction set"]
        b, want = bytearray(self.o.body(sec)[v:end]), g.rom.read(s, e - s)
        rel = {k - v: x for k, x in self.o.rel.get(sec, {}).items() if v <= k < end and x[1] != V4BX}
        n = M.trim(bytes(b), {k + i for k in rel for i in range(4)}, thumb)
        why = []
        if not 0 <= len(want) - n <= 4 or any(int.from_bytes(want[k:k + 2], "little") not in (0, 0x46C0, 0xBF00, 0xA0E1, 0xE1A0) and
                                              want[k:k + 2] != b"\0\0" for k in range(n, len(want), 2)):
            why.append("%d bytes, the game has %d" % (n, len(want)))
        b = b[:n]
        for k, (sy, kind) in rel.items():
            if k + 4 > min(n, len(want)):
                continue
            sym = self.o.syms[sy]
            word, have = struct.unpack_from("<I", b, k)[0], struct.unpack_from("<I", want, k)[0]
            if sym[3] == 3:                                             # a section: a function in this file
                cand = {self.at[f] + 0 for f, x in self.funcs.items() if x[0] == sym[2] and x[1] == 0 and f in self.at}
            else:
                cand = self.resolve(sym[0])
            opts = {patch(kind, word, c, s + k, g.is_thumb(c)) for c in cand}
            if have in opts:
                struct.pack_into("<I", b, k, have)
            elif why and not why[0].startswith("+"):
                continue                                                # out of step already, more reasons tell nothing
            else:
                self.unknown.append((sym[0], not cand, s + k, name))
                why.append("+%#x: %s is %s, the game uses %s" % (k, sym[0], " / ".join("%#x" % c for c in sorted(cand)[:3]) or "unknown",
                                                                target(g, kind, word, have, s + k)))
        if b != want[:n]:
            why.insert(0, "code differs")
        return (None, why) if why else (bytes(want), [])


def target(g, kind, word, have, at):
    """What the original refers to, in words."""
    if kind in (CALL, JUMP, PC24) and (have >> 25 & 7) == 5:
        o = have & 0xFFFFFF
        a = at + 8 + (o - (o >> 23 << 24)) * 4 + (2 if have >> 24 == 0xFB else 0)
    elif kind == REL:
        a = (have - word + at) & 0xFFFFFFFF
    elif kind == ABS:
        a = (have - word) & 0xFFFFFFFF
    else:
        return "something else"
    LEARN[at] = a
    n = g.name.get(a) or next((k for k, v in g.stub.items() if v == a), None)
    if not n:
        p = [t for t, s in g.pointer_to.items() if a in s]
        n = "the pointer to %#x" % p[0] if p else ""
        if p:
            n += " " + next((k for k, v in g.by_name.items() if p[0] in v), "")
    return ("%#x %s" % (a, n or next((k for k, v in g.by_name.items() if a in v), ""))).strip()


NAMES, LEARN = {}, {}


def demangle(names):
    """Fills NAMES for many symbols with one run of c++filt."""
    names = sorted({n for n in names if n not in NAMES and "\n" not in n})
    if names:
        out = subprocess.run([M.ROOT + "arm-none-eabi-c++filt"], input="\n".join(n[1:] if n.startswith("_") else n for n in names) + "\n",
                             env=ENV, capture_output=True, text=True).stdout.split("\n")
        for n, x in zip(names, out):
            NAMES[n] = re.sub(r"\(.*", "", x) if not x.startswith(("vtable", "typeinfo")) else x


def demangled(name):
    demangle([name])
    return NAMES[name]


def units(g):
    """matching/units.txt -> [(source, gcc, flags, includes, {symbol: address})]"""
    real = {w[0]: int(w[1], 16) for l in open(HERE + "/maps/real_names.txt", encoding="utf-8") if (w := l.split()) and w[0] != "#"}
    sets, out = {}, []
    for l in open(REPO + "/matching/units.txt", encoding="utf-8"):
        l = os.path.expandvars(l.split("#")[0].strip().replace("$RA_MATCH", M.BASE).replace("$TOOLS", HERE))
        if not l:
            continue
        if l.startswith("set "):
            _, n, gcc, *f = l.split()
            sets[n] = (gcc, f)
        else:
            src, kind, *extra = l.split()
            names, flags = dict(real), []
            for x in extra:
                if x.startswith("map="):
                    for m in open(REPO + "/" + x[4:], encoding="utf-8"):
                        m = m.split("#")[0].split()
                        if len(m) >= 2:
                            names[m[0]] = int(m[1], 16) if m[1].startswith("0x") else g.rom.names[m[1]]
                else:
                    flags.append(x)
            src = src if src.startswith("/") else REPO + "/" + src
            out.append((src, sets[kind][0], sets[kind][1] + flags, [os.path.dirname(src), REPO + "/matching/include"], names))
    return out


def learn(g, u):
    """Unknown symbols and what the game has in their place, for the map files."""
    found = collections.defaultdict(lambda: collections.defaultdict(set))
    for n, new, at, fn in u.unknown:
        if new and at in LEARN:
            to = LEARN[at]
            if n.endswith(("$non_lazy_ptr", "$stub")):
                to, n = next((t for t, s in g.pointer_to.items() if to in s), to), n[1:n.index("$")]
            found[n][to & ~1 if g.is_thumb(to) else to].add(fn)
    for n, c in sorted(found.items()):
        print("  learn %s %s" % (n, "  ".join("%#x %s (%d functions)" % (to, g.name.get(to, ""), len(w)) for to, w in c.items())))


def side_by_side(g, u, f, at):
    """The instructions of both versions next to each other, differing lines marked. Addresses are left out."""
    s, e, thumb = g.region(at)
    sec, v, end, t = u.funcs[f]
    rel = {k - v: u.o.syms[x[0]][0] for k, x in u.o.rel.get(sec, {}).items() if v <= k < end}
    show = lambda b: [re.sub(r"\s*@ .*", "", re.sub(r"\b(0x)?[0-9a-f]{5,}\b.*", "", x)) for x in M.disasm(b, 0x10000000, t)]
    x, y = show(g.rom.read(s, e - s)), show(u.o.body(sec)[v:end])
    print("  %-46s| %s" % ("game %#x" % s, "compiled " + f))
    for op, a, b, c, d in difflib.SequenceMatcher(None, x, y, False).get_opcodes():
        if op == "equal" and b - a > 8:
            rows = [(z, z) for z in x[a:a + 3]] + [("... %d the same" % (b - a - 6), "")] + [(z, z) for z in x[b - 3:b]]
        else:
            rows = list(itertools.zip_longest(x[a:b], y[c:d], fillvalue=""))
        for p, q in rows:
            print("%s %-46s| %s" % (" " if op == "equal" else "*", p, q))
    print("  refers to: " + ", ".join("+%#x %s" % (k, n) for k, n in sorted(rel.items())))


def settle(g, o, funcs, names, path):
    """Thumb functions with constants need a filler or not depending on where they start. In the game each start is known; here
    a function in front that does not match yet moves the ones behind it. So start each at the game's place, modulo 4.
    The label in front of the filler ends the function before."""
    u = Unit(g, o, funcs, names)
    fixed = {f: u.at[f] & 2 for f, x in u.funcs.items() if x[3] and f in u.at and g.region(u.at[f])[0] == u.at[f]}
    if not any((u.funcs[f][1] ^ k) & 2 for f, k in fixed.items()):
        return u
    text = open(path + ".s").read()
    for n, (f, k) in enumerate(sorted(fixed.items())):
        text = re.sub(r"(?m)^(\t\.thumb_func\n(?:\t\.globl .*\n)?\"?%s\"?:)" % re.escape(f), lambda m: "filler_%d:\n\t.balignw 4, 0x46c0\n%s%s" % (n, "\tmov r8, r8\n" * (k // 2), m.group(1)),
                      text, count=1)
    code, err = assemble(text, path)
    if code:
        raise SystemExit("%s: %s" % (path, err[:500]))
    return Unit(g, Elf(path + ".o"), funcs, names)


WORK = None


def link_unit(i):
    """All functions of one source -> ([(address, bytes)], lines to print, rows for the report)"""
    g, a, todo, objs = WORK
    (src, *_, names), (o, funcs) = todo[i], objs[i]
    out = io.StringIO()
    with contextlib.redirect_stdout(out):
        u, got, rows = settle(g, o, funcs, names, "%s/obj/%03d_%s" % (OUT, i, os.path.basename(src))), [], []
        for f in u.funcs:
            b, why = u.link(f)
            at = u.at.get(f)
            if b is not None:
                got.append((at, b))
            rows.append((at or 0, f, src, why))
            if a.why and (a.why in f or a.why == "all") and why:
                print("  %s %s\n      %s" % ("%#x" % at if at else "?", f, "\n      ".join(why[:12])))
            if a.diff and (a.diff in f or a.diff == "all") and why and at:
                side_by_side(g, u, f, at)
        if a.learn:
            learn(g, u)
        print("%4d of %4d functions, %6d bytes  %s" % (len(got), len(u.funcs), sum(len(b) for _, b in got),
              os.path.relpath(src, REPO) if src.startswith(REPO) else os.path.relpath(src, M.BASE + "/src")))
    return got, out.getvalue().rstrip("\n").split("\n"), rows


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--only"); p.add_argument("--learn", action="store_true"); p.add_argument("--why"); p.add_argument("--diff", help="TEXT|all: game and compiled side by side")
    p.add_argument("--jobs", type=int, default=8)
    a = p.parse_args()
    os.makedirs(OUT + "/asm", exist_ok=True); os.makedirs(OUT + "/obj", exist_ok=True)
    g = Game()
    full, code, asm, numbers = not a.only, {}, 0, 0
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        if full:
            lst = dict(zip((False, True), ex.map(lambda t: listing(g, t), (False, True))))
            chunks = [g.starts[i:i + 128] for i in range(0, len(g.starts), 128)]
            for done, raw in ex.map(lambda x: disassembled(g, x[1], x[0], lst), enumerate(chunks)):
                code.update(done); numbers += raw
        todo = [u for u in units(g) if not a.only or a.only in u[0]]
        objs = list(ex.map(lambda x: compile_unit(*x[1][:4], "%03d_%s" % (x[0], os.path.basename(x[1][0]))), enumerate(todo)))
    done, rows = {}, []
    global WORK
    WORK = g, a, todo, objs
    order = sorted(range(len(todo)), key=lambda i: -len(objs[i][1]))
    with cf.ProcessPoolExecutor(a.jobs, mp_context=multiprocessing.get_context("fork")) as ex:
        results = dict(zip(order, ex.map(link_unit, order)))
    for i, (src, *_) in enumerate(todo):
        got, lines, r = results[i]
        for at, b in got:
            done.setdefault(at, (b, src))
        rows += r
        print("\n".join(lines))
    n = sum(len(b) for b, _ in done.values())       # with the numbers and jump tables behind each function, so the total is all of __text
    print("matched after linking: %d functions, %d bytes" % (len(done), n))
    print("of the whole code section: %.1f %% of %d bytes, %d of %d functions" % (100 * n / g.tsize, g.tsize, len(done), len(g.starts)))
    if full:
        for s, (b, _) in done.items():
            code[s] = b
        new = bytearray(g.d)
        off = next(fo + g.text - vm for vm, fo, fs in g.rom.segs if vm <= g.text < vm + fs)
        new[off:off + g.tsize] = b"\xAA" * g.tsize                      # nothing of the original code may survive by accident
        for s, b in code.items():
            new[off + s - g.text:off + s - g.text + len(b)] = b
        with open(OUT + "/RedAlert", "wb") as f:
            f.write(new)
        sha = hashlib.sha1(new).hexdigest()
        print("assembly: %d functions, %d instructions kept as numbers" % (len(code) - len(done), numbers))
        with open(OUT + "/report.tsv", "w") as f:
            for at, n, src, why in sorted(rows):
                f.write("0x%08x\t%s\t%s\t%s\n" % (at, "MATCH" if not why else "-", n, "; ".join(why[:3])))
        print("build/match/RedAlert  %s  %s" % (sha, "OK, identical to the original" if sha == SHA1 else "DIFFERENT"))
        sys.exit(sha != SHA1)


if __name__ == "__main__":
    main()