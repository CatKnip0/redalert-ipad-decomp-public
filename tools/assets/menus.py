"""Front-end screens: menus.bin, menuBackground.bin (node trees) and menuWaypoints.bin (airship paths) -> dicts.

Node = u8 template, u8 child count, s16 x, y (not for templates 11, 12), s16 menu id, u8 flags, the template's own
parameters, then the children. Positions are absolute screen pixels. Little-endian. font is s16 on the iPhone, s32 on
the iPad (0x7c790).
"""
import re
import struct

MARKER = "sprite:b frame:b anim:b text:h anchor:b font:F"
BUTTON = "sprite:b frame:b text:h font:F label_align:b click_anim:b"
T = {1: ("Menu Screen", "w:h h:h"), 2: ("Menu Button", BUTTON), 4: ("Marker", MARKER),
     7: ("Scroll Text", "w:h h:h text:h leading:b font:F"), 9: ("Panel", "w:h h:h expand_from:b"),
     10: ("ScrollText", "w:h h:h"), 11: ("ScrollTextLine", "text:h font:F align:b leading:b"),
     12: ("ScrollTextDecorator", "sprite:b frame:b align:b"), 19: ("Zepelin", MARKER + " path_id:h start_point:b"),
     20: ("Briefing", ""), 51: ("List Button", BUTTON), 52: ("ListBox", "w:h h:h"),
     53: ("Game Button", BUTTON + " game_id:h game_flags:h credits:h"), 54: ("ComboBox", "w:h h:h"),
     55: ("Counter", MARKER + " min:h max:h"), 56: ("MTFText", "w:h h:h"), 57: ("SunRays", ""),
     128: ("Ratio Button", "sprite:b on_frame:b on_text:h off_frame:b off_text:h"),
     129: ("Slider", "sprite:b back_frame:b glow_frame:b button_frame:b orientation:b border_offset:B")}


def menu_ids(header_text):
    """MenuId.h -> {number: name}"""
    return {int(v): n for n, v in re.findall(r"(\w+)\s*=\s*(-?\d+)", header_text)}


def read_menus(data, ids=None, wide_font=True):
    p = 0

    def rd(f):
        nonlocal p
        v = struct.unpack_from("<" + f, data, p)[0]
        p += struct.calcsize("<" + f)
        return v

    def node():
        t = rd("B")
        name, params = T[t]
        n = rd("B")
        o = {"template": name}
        if t not in (11, 12):
            o["x"], o["y"] = rd("h"), rd("h")
        o["menu_id"] = rd("h")
        if ids and o["menu_id"] in ids:
            o["menu_name"] = ids[o["menu_id"]]
        o["flags"] = rd("B")
        for q in params.split():
            k, f = q.split(":")
            o[k] = rd(("i" if wide_font else "h") if f == "F" else f)
        kids = [node() for _ in range(n)]
        if kids:
            o["children"] = kids
        return o

    out = []
    while p < len(data):
        out.append(node())
    return out


def read_waypoints(data):
    n = struct.unpack_from("<H", data)[0]
    p, out = 2, []
    for _ in range(n):
        _tid, pid, _kids, kind, user, m = struct.unpack_from("<BhBHHH", data, p)
        p += 10
        out.append({"path_id": pid, "type": kind, "user": user,
                    "points": [list(struct.unpack_from("<hh", data, p + 4 * i)) for i in range(m)]})
        p += 4 * m
    if p != len(data):
        raise ValueError("%d bytes left over" % (len(data) - p))
    return out
