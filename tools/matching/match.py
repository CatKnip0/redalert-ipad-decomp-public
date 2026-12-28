"""Compile a C / C++ file with the rebuilt Apple GCC 4.2.1 and compare every function with the game's bytes.

Runs inside WSL (see setup.sh):
  python3 match.py <rom> <index.tsv> <source> [--flags "-Os -mthumb ..."] [--map names.txt] [-I dir] [--diff NAME]

GCC writes Darwin assembly. It is rewritten for the GNU ARM assembler (only directives and local label names change)
and the ELF object is read back. Fields the linker fills in are masked: relocated words, and the offset of bl / blx.
A function counts as matched only when every other byte is equal and the game's function has the same length, apart
from the alignment padding (at most one nop) behind it.
"""
import argparse, difflib, os, re, struct, subprocess, sys, tempfile, bisect

BASE = os.environ.get("RA_MATCH", os.path.expanduser("~/ra-match"))
ROOT = BASE + "/root/usr/bin/"


class Rom:
    """The Mach-O executable: bytes by address, symbols, function starts from src/index.tsv."""
    def __init__(self, path, index):
        d = self.d = open(path, "rb").read()
        assert struct.unpack_from("<I", d)[0] == 0xFEEDFACE, "not a 32-bit Mach-O"
        self.segs, self.names, off = [], {}, 28
        for _ in range(struct.unpack_from("<I", d, 16)[0]):
            cmd, size = struct.unpack_from("<II", d, off)
            if cmd == 1:
                vm, vs, fo, fs = struct.unpack_from("<IIII", d, off + 24)
                self.segs.append((vm, fo, fs))
                for s in range(struct.unpack_from("<I", d, off + 48)[0]):
                    o = off + 56 + s * 68
                    if d[o:o + 16].rstrip(b"\0") == b"__text":
                        self.text = struct.unpack_from("<II", d, o + 32)
            elif cmd == 2:
                so, n, st, _ = struct.unpack_from("<IIII", d, off + 8)
                for i in range(n):
                    x, typ, sect, desc, val = struct.unpack_from("<IBBHI", d, so + i * 12)
                    if typ & 0xE0 == 0 and typ & 0x0E == 0x0E:
                        self.names[d[st + x:d.index(b"\0", st + x)].decode("latin1")] = val & ~1
            off += size
        self.starts, self.label = [], {}
        for line in open(index, encoding="utf-8").read().splitlines()[1:]:
            a, _, name = line.split("\t")[:3]
            self.starts.append(int(a, 16)); self.label[int(a, 16)] = name
            self.names.setdefault(name, int(a, 16))
        self.starts.sort()

    def read(self, addr, n):
        for vm, fo, fs in self.segs:
            if vm <= addr < vm + fs:
                return self.d[fo + addr - vm:fo + addr - vm + n]
        return b""

    def end(self, addr):
        i = bisect.bisect_right(self.starts, addr)
        return self.starts[i] if i < len(self.starts) else self.text[0] + self.text[1]


DROP = re.compile(r"\s*\.(private_extern|subsections_via_symbols|indirect_symbol|reference|lazy_reference|no_dead_strip"
                  r"|weak_reference|stabs|stabn|stabd|constructor|destructor|mod_init_func|loc|file|weak_def_can_be_hidden)\b")


def to_elf(asm):
    """Darwin assembler syntax -> GNU as for ELF. Returns the text and the labels of functions."""
    labels = set(re.findall(r"^(L[\w$.]*):", asm, re.M)) | set(re.findall(r'^"(L[^"]*)":', asm, re.M))
    asm = re.sub(r"(?<![\w$.])(L[\w$.]*)", lambda m: "." + m.group(1) if m.group(1) in labels else m.group(1), asm)
    out, funcs, code = [], [], False
    for line in asm.splitlines():
        t = line.strip()
        if DROP.match(line):
            continue
        if t.startswith(".thumb_func"):
            line = "\t.thumb_func"
        elif t.startswith(".text"):
            code = True
        elif t.startswith(".section"):
            seg, sect = [x.strip() for x in t[8:].split(",")[:2]]
            code = sect.startswith(("__text", "__StaticInit"))
            line = '\t.section %s.%s,"%s"' % (seg, sect, "ax" if code or "stub" in sect else "aw")
        elif re.match(r"\.(cstring|const|const_data|static_data|literal\d+|static_const|constructor|non_lazy_symbol_pointer"
                      r"|lazy_symbol_pointer|picsymbol_stub4?|symbol_stub4?|objc_\w+|ustring|eh_frame)\b", t):
            code = False
            line = '\t.section d%s,"aw"' % t.split()[0].replace(".", "_")
        elif re.match(r"\.data\b", t):
            code = False
        elif t.startswith(".weak_definition"):
            line = "\t.weak " + t.split(None, 1)[1]
        elif t.startswith(".zerofill"):
            p = [x.strip() for x in t[9:].split(",")]
            line = "\t.comm %s,%s" % (p[2], p[3]) if len(p) > 3 else ""
        elif t.startswith(".lcomm"):
            line = "\t.comm " + ",".join(t[6:].split(",")[:2]).strip()     # .comm keeps the name in the references
        elif t.startswith(".comm"):
            line = "\t" + ",".join(t.split(",")[:2])
        m = re.match(r'^"?([A-Za-z_][\w$.]*)"?:', line)
        if m and code:
            funcs.append(m.group(1))
        out.append(line)
    return "\n".join(out) + "\n", funcs


def run(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=120, **kw)
    if r.returncode:
        raise SystemExit("failed: %s\n%s" % (" ".join(cmd), (r.stderr or r.stdout)[:3000]))
    return r.stdout


def compile_(src, flags, incs, gcc="5666.3", keep=None):
    """-> {function: (bytes, set of masked offsets, {offset: symbol}, is_thumb)}"""
    cxx = src.endswith((".cpp", ".cc", ".cxx"))
    here = os.path.dirname(os.path.abspath(__file__))
    with tempfile.TemporaryDirectory() as tmp:
        s = tmp + "/a.s"
        run(["setarch", "-R", BASE + "/build-%s/gcc/%s" % (gcc, "cc1plus" if cxx else "cc1"), "-quiet", "-nostdinc", "-w",
             *sum((["-I", i] for i in incs), []), "-isystem", here + "/include", "-isystem", BASE + "/src/gcc-5666.3/gcc/ginclude",
             *flags, src, "-o", s])
        text, funcs = to_elf(open(s).read())
        open(tmp + "/b.s", "w").write(text)
        if keep:
            open(keep, "w").write(text)
        env = dict(os.environ, LD_LIBRARY_PATH=BASE + "/hostlibs")
        run([ROOT + "arm-none-eabi-as", "-march=armv7-a", "-mfpu=neon", "-meabi=5", "-o", tmp + "/b.o", tmp + "/b.s"], env=env)
        return read_elf(open(tmp + "/b.o", "rb").read(), funcs)


def read_elf(d, funcs):
    shoff, = struct.unpack_from("<I", d, 32)
    shnum, = struct.unpack_from("<H", d, 48)
    sh = [struct.unpack_from("<10I", d, shoff + 40 * i) for i in range(shnum)]
    symtab = next(s for s in sh if s[1] == 2)
    stro = sh[symtab[6]][4]
    cstr = lambda o: d[o:d.index(b"\0", o)].decode()
    syms = []
    for i in range(symtab[5] // 16):
        n, v, sz, info, oth, sec = struct.unpack_from("<IIIBBH", d, symtab[4] + 16 * i)
        syms.append((cstr(stro + n), v, sec, info))
    rel = {}
    for s in sh:
        if s[1] in (4, 9):
            step = 8 if s[1] == 9 else 12
            for o in range(s[4], s[4] + s[5], step):
                off, info = struct.unpack_from("<II", d, o)
                rel.setdefault(s[7], {})[off] = (syms[info >> 8][0], info & 255)
    want, out, by = set(funcs), {}, {}
    for n, v, sec, info in syms:
        if n in want and 0 < sec < shnum:
            by.setdefault(sec, []).append((v & ~1, n, v & 1))
    for sec, items in by.items():
        items.sort()
        body = d[sh[sec][4]:sh[sec][4] + sh[sec][5]]
        for i, (v, n, thumb) in enumerate(items):
            e = next((x[0] for x in items[i + 1:] if x[0] > v), len(body))
            r = {o - v: s for o, s in rel.get(sec, {}).items() if v <= o < e and s[1] != 40}   # 40 = R_ARM_V4BX
            out[n] = (body[v:e], {o + k for o in r for k in range(4)}, {o: s[0] for o, s in r.items()}, bool(thumb))
    return out


def trim(b, mask, thumb):
    """Length without the alignment padding at the end: at most one nop (GNU as may write the ARMv6 form e320f000)."""
    n, step = len(b), 2 if thumb else 4
    nops = (b"\0\0", b"\xc0\x46", b"\x00\xbf") if thumb else (b"\x00\xf0\x20\xe3", b"\x00\x00\xa0\xe1")
    return n - step if n > step and b[n - step:n] in nops and n - step not in mask else n

def branch(w):
    """Condition and kind of an ARM branch. The linker turns bl into blx when the target is Thumb code."""
    return ("branch", 0xEB if w >> 25 == 0x7D else w >> 24)


def units(b, mask, thumb):
    """Instruction words with linker-filled fields blanked."""
    out, i, step = [], 0, 2 if thumb else 4
    while i + step <= len(b):
        w = int.from_bytes(b[i:i + step], "little")
        if thumb and w & 0xF800 == 0xF000 and i + 4 <= len(b) and int.from_bytes(b[i + 2:i + 4], "little") & 0xC000 == 0xC000:
            out += ["bl", "bl"]; i += 4; continue
        if i in mask:
            out.append(branch(w) if not thumb and (w >> 25) & 7 == 5 else "reloc")   # b / bl: keep condition and kind
        elif not thumb and (w >> 24) & 0xF == 0xB and w >> 28 != 0xF or not thumb and w >> 25 == 0x7D:
            out.append(branch(w))
        else:
            out.append(w)
        i += step
    return out


# what Apple's assembler puts between functions: zero, a Thumb nop, an ARM nop (e1a00000) or its first two bytes
PAD = (0, 0x46C0, 0xA0E1, 0xE1A00000)


def compare(rom, addr, fn):
    """-> (matched, score 0..1, compiled length, game length)"""
    b, mask, _, thumb = fn
    n, glen = trim(b, mask, thumb), rom.end(addr) - addr
    g = rom.read(addr, glen)
    a, c = units(b[:n], mask, thumb), units(g, set(), thumb)
    c = ["reloc" if i < len(a) and a[i] == "reloc" else branch(x) if i < len(a) and type(a[i]) is tuple and type(x) is int
         else x for i, x in enumerate(c)]
    ok = a == c[:len(a)] and 0 <= glen - n <= 4 and not any(x for x in c[len(a):] if x not in PAD)
    if ok:
        return True, 1.0, n, glen
    return False, difflib.SequenceMatcher(None, a, c, autojunk=False).ratio(), n, glen


def locate(rom, fn):
    """Addresses of every function in the game that is byte-equal to this one."""
    return [a for a in rom.starts if abs(rom.end(a) - a - len(fn[0])) <= 4 and compare(rom, a, fn)[0]]


def demangle(names):
    env = dict(os.environ, LD_LIBRARY_PATH=BASE + "/hostlibs")
    out = run([ROOT + "arm-none-eabi-c++filt"], input="\n".join(n[1:] if n.startswith("__Z") else n for n in names), env=env)
    return dict(zip(names, (re.sub(r"\(.*", "", x) for x in out.splitlines())))


def assign(rom, names, fns):
    """{compiled symbol: game address}: by map or symbol first, else by the name src/index.tsv gives, best overload wins."""
    out = {n: names[n] for n in fns if n in names}
    rest = [n for n in fns if n not in out]
    plain, by, taken = demangle(rest) if rest else {}, {}, set(out.values())
    for a, l in rom.label.items():
        by.setdefault(re.sub(r"_[0-9a-f]{5,8}$", "", l), []).append(a)
    pairs = [(compare(rom, a, fns[n]), n, a) for n in rest for a in by.get(plain[n], []) if a not in taken]
    for (ok, score, cl, gl), n, a in sorted(pairs, key=lambda x: (-x[0][1], abs(x[0][2] - x[0][3]))):
        if n not in out and a not in taken:
            out[n] = a; taken.add(a)
    return out


def disasm(b, addr, thumb):
    with tempfile.NamedTemporaryFile(suffix=".bin") as f:
        f.write(b); f.flush()
        env = dict(os.environ, LD_LIBRARY_PATH=BASE + "/hostlibs")
        t = run([ROOT + "arm-none-eabi-objdump", "-D", "-b", "binary", "-marm", "--no-show-raw-insn", "--adjust-vma=%#x" % addr,
                 *(["-Mforce-thumb"] if thumb else []), f.name], env=env)
    return [re.sub(r"\s+", " ", l.split(":", 1)[1]).strip() for l in t.splitlines() if re.match(r"\s*[0-9a-f]+:\t", l)]


def diff(rom, addr, fn, limit=80):
    strip = lambda l: re.sub(r"(0x)?[0-9a-f]{5,}.*|;.*|@.*", "@", l)
    a = [strip(x) for x in disasm(rom.read(addr, rom.end(addr) - addr), addr, fn[3])]
    b = [strip(x) for x in disasm(fn[0], addr, fn[3])]
    lines = list(difflib.unified_diff(a, b, "game", "compiled", lineterm="", n=2))
    return "\n".join(lines[:limit])


def main():
    p = argparse.ArgumentParser()
    p.add_argument("rom"); p.add_argument("index"); p.add_argument("source")
    p.add_argument("--flags", default="-Os -mthumb -march=armv6k")
    p.add_argument("--map", help="lines '<compiled symbol> <game address or name>'")
    p.add_argument("-I", action="append", default=[]); p.add_argument("--gcc", default="5666.3")
    p.add_argument("--diff", action="append", default=[], help="symbol whose differences to show, or all"); p.add_argument("--keep")
    a = p.parse_args()
    rom = Rom(a.rom, a.index)
    names = dict(rom.names)
    if a.map:
        for l in open(a.map):
            l = l.split("#")[0].split()
            if len(l) == 2:
                names[l[0]] = int(l[1], 16) if l[1].startswith("0x") else rom.names[l[1]]
    fns = compile_(a.source, a.flags.split(), a.I, a.gcc, a.keep)
    names = assign(rom, names, fns)
    done = size = 0
    for n, fn in fns.items():
        if n in names:
            ok, score, cl, gl = compare(rom, names[n], fn); at = "%#x" % names[n]
        else:
            hit = locate(rom, fn)
            ok, score, cl, gl = bool(hit), float(bool(hit)), len(fn[0]), 0; at = ",".join("%#x" % h for h in hit[:3]) or "?"
        done += ok; size += ok * cl
        print("%-5s %5.1f%%  %5d/%-5d %-10s %s" % ("MATCH" if ok else "diff", score * 100, cl, gl, at, n))
        if n in names and not ok and (n in a.diff or "all" in a.diff):
            print(diff(rom, names[n], fn))
    print("%d of %d functions match (%d bytes)" % (done, len(fns), size))


if __name__ == "__main__":
    main()