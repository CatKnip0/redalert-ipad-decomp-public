"""Which Thumb-2 instructions Apple's assembler makes wide.

GNU as picks the narrow form of a literal load or a branch whenever it reaches. Apple's assembler (cctools, layout.c and
arm.c) goes over the section again and again, and while the code in front of an instruction is still growing or shrinking
it can take the address of a literal for misaligned; if that happens while the code shrinks, the instruction stays wide
for good. widen() repeats that calculation and writes ".w" where Apple's assembler ends up with the wide form."""
import re, subprocess

LOW = r"r[0-7]"
COND = "eq|ne|cs|hs|cc|lo|mi|pl|vs|vc|hi|ls|ge|lt|gt|le"
LITERAL = re.compile(r"\s*ldr\s+%s,\s*(\.?L[\w$.]*)([+-]\d+)?\s*(?:@.*)?$" % LOW)
BRANCH = re.compile(r"\s*b(%s)?\s+(\.?L[\w$.]*)\s*(?:@.*)?$" % COND)
CONST = re.compile(r"\s*(?:(?:ldr|str)[bh]?\s+%s,\s*\[%s(?:,\s*#-?\d+)?\]|(?:ldr|str)\s+%s,\s*\[sp(?:,\s*#-?\d+)?\]|(?:cmp|cmn|movs)\s+%s,\s*#-?\d+|(?:add|sub)s\s+%s,\s*(?:%s,\s*)?#-?\d+|add\s+%s,\s*sp,\s*#\d+)\s*(?:@.*)?$" % ((LOW,) * 7))
LABEL = re.compile(r"\s*([\w$.]+):")
SECTION = re.compile(r"\s*\.(text|section|data|bss)\b(.*)")


def sizes(text, path, cmd, env):
    """bytes each line of the text comes to with GNU as"""
    open(path + ".l.s", "w").write(text)
    r = subprocess.run(cmd + ["--listing-lhs-width=8", "--listing-cont-lines=100000", "-aln=" + path + ".lst", "-o", "/dev/null", path + ".l.s"],
                       env=env, capture_output=True, text=True)
    out = {}
    if r.returncode:
        return out
    for l in open(path + ".lst"):
        m = re.match(r"\s*(\d+) (?:([0-9a-f]{4,}) |\s{5})((?:[0-9A-F]{2,8} ?)+)\s*(?:\t|$)", l)
        if m:
            out[int(m[1])] = out.get(int(m[1]), 0) + len(m[3].replace(" ", "")) // 2
    return out


def relax(items, labels):
    """items: [kind, size, ...]; gives the final sizes"""
    n = len(items); frozen = set(); size = [i[1] for i in items]; at = [0] * n; last = None
    pad = lambda a, p: -a % p
    for outer in range(200):
        a = 0
        for i, it in enumerate(items):
            at[i] = a
            if it[0] == "align": size[i] = pad(a, it[2])
            elif it[0] in ("lit", "b", "const") and i not in frozen: size[i] = 2
            a += size[i]
        for sweep in range(500):
            stretch = grown = 0
            for i, it in enumerate(items):
                k = it[0]; was = at[i]; at[i] = here = was + stretch
                if k == "align": new = pad(here, it[2])
                elif k == "fix" or i in frozen: continue
                elif k == "const": new = it[2]
                elif k == "late": new = 4 if outer or sweep else 0
                else:
                    t, off = labels[it[2]], it[3]
                    to = at[t[0]] + t[1] + off + (stretch if t[0] > i else 0)
                    if k == "lit":
                        d = to - ((here + 4) & ~3)
                        new = 4 if to & 3 or not 0 <= d <= 1020 else 2
                    else:
                        d = to - here - 4
                        new = 2 if -it[4] <= d < it[4] else 4
                if k not in ("align", "late") and new > 2 and stretch <= 0: frozen.add(i)
                if new != size[i]:
                    stretch += new - size[i]; size[i] = new; grown += 1
            if not grown: break
        else:
            return None
        if at == last: return size
        last = at[:]
    return None


def fixed(items, size):
    """code of a fixed length: one item for a whole run"""
    if items and items[-1][0] == "fix": items[-1] = ("fix", items[-1][1] + size)
    else: items.append(("fix", size))


def widen(text, path, cmd, env, grows=()):
    """grows: functions with code in front of them that still grew in the second round (it is in the game, but not yet in the source)"""
    size = sizes(text, path, cmd, env)
    lines = text.split("\n"); section = None; parts = {}
    for i, l in enumerate(lines):
        if m := SECTION.match(l):
            section = (m[1] + m[2]) if m[1] == "text" or "__TEXT" in m[2] or "text" in m[2] else None
        if section is None: continue
        items, labels = parts.setdefault(section, ([], {}))
        if m := LABEL.match(l):
            if m[1] in grows: items.append(("late", 0))
            fixed(items, 0); labels[m[1]] = (len(items) - 1, items[-1][1]); continue
        if m := re.match(r"\s*\.balignw (\d+)|\s*\.align (\d+)", l):
            items.append(("align", 0, int(m[1]) if m[1] else 1 << int(m[2]), None, None, i)); continue
        s = size.get(i + 1, 0)
        if not s: continue
        if m := LITERAL.match(l): items.append(("lit", 2, m[1], int(m[2] or 0), None, i))
        elif m := BRANCH.match(l): items.append(("b", 2, m[2], 0, 256 if m[1] else 2048, i))
        elif s == 4 and CONST.match(l): items.append(("const", 2, 4, None, None, i))
        else: fixed(items, s)
    for items, labels in parts.values():
        items.append(("fix", 0))
        if any(k[0] in ("lit", "b") and k[2] not in labels for k in items): continue
        final = relax(items, labels)
        if final is None: continue
        for it, s in zip(items, final):
            if it[0] in ("lit", "b") and s == 4:
                lines[it[5]] = re.sub(r"^(\s*)(ldr|b\w*)(\s)", r"\1\2.w\3", lines[it[5]])
    return "\n".join(lines)
