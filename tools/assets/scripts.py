"""Mission scripts (scripts/*.bin, int16 words) <-> the XML form of EA's own .xAScript sources.

decompile(data, name) -> XML text; compile_xml(text) -> the same bytes again. Statement: opcode + operands, fixed length
per opcode (data/script_ops.txt); block (0): len, n, statements; if (1) / while (2): len, conditions, statements, both.
"""
import os
import struct
import xml.etree.ElementTree as ET

HERE = os.path.dirname(os.path.abspath(__file__))
OPS, TAGS, SYM, NAME = {}, {}, {}, {}
for _l in open(os.path.join(HERE, "data", "script_ops.txt"), encoding="utf-8"):
    _p = _l.split()
    if _p and _p[0] != "#":
        _ops = [(x.split("=")[0].partition(":")[0], x.split("=")[0].partition(":")[2]) for x in _p[3:]]
        OPS[int(_p[0], 16)] = (None if _p[1] == "-" else _p[1], _ops)
        if _p[1] != "-":
            TAGS[_p[1]] = int(_p[0], 16)
for _l in open(os.path.join(HERE, "data", "script_symbols.txt"), encoding="utf-8"):
    _p = _l.split()
    if _p and _p[0] != "#":
        SYM[_p[0]] = int(_p[1])
        NAME.setdefault((_p[2], int(_p[1])), _p[0])
STRUCT = ("block", "if", "while")


def _word(v, kind, ops, args):
    if 15000 <= v <= 15003:
        return "REG_%d" % (v - 15000)
    if kind == "s":
        cls = [a for (n, k), a in zip(ops, args) if k == "c"]
        kind = {5: "u", 6: "b"}.get(cls[0]) if cls else None
    return NAME.get((kind, v), str(v))


def _stmt(w, p, depth, out):
    pad = "  " * depth
    op = w[p] & 0xFFFF
    if op <= 2:
        n = w[p + 1]
        nc, nb, q = (0, w[p + 2], p + 3) if op == 0 else (w[p + 2], w[p + 3], p + 4)
        out.append("%s<%s>" % (pad, STRUCT[op]) if nc or nb else "%s<%s/>" % (pad, STRUCT[op]))
        for _ in range(nc):
            out.append(pad + "  <condition>")
            q = _stmt(w, q, depth + 2, out)
            out.append(pad + "  </condition>")
        for _ in range(nb):
            q = _stmt(w, q, depth + 1, out)
        if nc or nb:
            out.append("%s</%s>" % (pad, STRUCT[op]))
        if q != p + n:
            raise ValueError("structure at word %d: length %d, statements end at +%d" % (p, n, q - p))
        return q
    tag, ops = OPS[op]
    args = w[p + 1:p + 1 + len(ops)]
    if len(args) != len(ops):
        raise ValueError("statement at word %d runs past the end" % p)
    t = [_word(v, k, ops, args) for v, (_, k) in zip(args, ops)]
    if tag:
        out.append(pad + "<" + tag + "".join(' %s="%s"' % (n, v) for (n, _), v in zip(ops, t)) + "/>")
    else:
        out.append('%s<Op code="0x%02x" args="%s"/>' % (pad, op, " ".join(t)))
    return p + 1 + len(ops)


def decompile(data, name):
    w = struct.unpack("<%dh" % (len(data) // 2), data)
    out = ['<?xml version="1.0"?>', "", '<ActionScript registers="4" id="%d" name="%s">' % (w[0], name)]
    p = 1
    while p < len(w):
        p = _stmt(w, p, 1, out)
    return "\n".join(out + ["</ActionScript>"]) + "\n"


def _val(s):
    return SYM[s] if s in SYM else int(s)


def _comp(n):
    if n.tag in STRUCT:
        conds = [_comp(c[0]) for c in n if c.tag == "condition"]
        body = [_comp(c) for c in n if c.tag != "condition"]
        x = sum(conds + body, [])
        op = STRUCT.index(n.tag)
        return [0, 3 + len(x), len(body)] + x if op == 0 else [op, 4 + len(x), len(conds), len(body)] + x
    if n.tag == "Op":
        return [int(n.get("code"), 16)] + [_val(v) for v in n.get("args").split()]
    code = TAGS[n.tag]
    return [code] + [_val(n.get(k)) for k, _ in OPS[code][1]]


def compile_xml(text):
    r = ET.fromstring(text)
    w = [int(r.get("id"))] + sum((_comp(c) for c in r), [])
    return struct.pack("<%dh" % len(w), *w)
