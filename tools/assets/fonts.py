"""Bitmap fonts (.rff + .pvr) from Red Alert iPad.

Each font is a glyph table (.rff) plus a texture with the same base name
(extracted/fonts/font_*.pvr, RGBA8888). Layout of the .rff (sizes match every
font in the 1.8.20 bundle with 0 bytes left over):

    u8   0x21                       (constant)
    u8   1, 2                       (constants; read by the game as direction flags)
    s8   line_gap                   font_hud -1, font_messages -4                      [I]
    u8   ascent                     baseline below the line top (font_hud 28)          [I]
    u8   descent                    font_hud 5; line pitch = ascent + descent + gap    [I]
    u8   0, 0
    u16  glyph_count     BIG-endian N
    u16  module_count    BIG-endian (total pieces, not needed to parse)
    u16  chars[N]        BIG-endian, sorted UCS-2 code points
    u16  offsets[N]      BIG-endian, byte offset of each glyph in the data block
    glyph data:
        u8 advance, u8 piece_count, then piece_count x 8 bytes:
        u16 tex_x (LE), u16 tex_y (LE), s8 ox, s8 oy, u8 w, u8 h

`oy` is the height of the piece's bottom edge above the baseline ('g' -4, '-' 5),
so on screen (y down) a piece covers
    x = pen_x + ox ..+w,   y = baseline - oy - h ..+h,   baseline = line top + ascent
Pen advance = advance. (Header meanings fitted against the reference screenshot:
"Reactor"/"$800" in the sidebar and "$5200" under the minimap match to about 1 px with
baseline = top + 28 and a 32 px line pitch for font_hud.) Game draw code: FUN_0007fa28 (one line),
FUN_0007fe00 (wrapped lines, '|' is a line break), glyph lookup FUN_0007b6e4,
advance FUN_0007b5e8. Text strings use '|' as an explicit line break.

CLI:
    python fonts.py info   <font.rff>
    python fonts.py render <font.rff> <texture.pvr|png> <out.png> "text" [--scale N] [--bg R,G,B]
"""

import argparse
import os
import struct
import sys

from PIL import Image


class Font:
    def __init__(self, data):
        self.magic = data[0]
        self.line_gap = struct.unpack_from("b", data, 3)[0]
        self.ascent = data[4]
        self.descent = data[5]
        self.line_height = self.ascent + self.descent + self.line_gap
        self.space_advance = self.descent
        n = struct.unpack_from(">H", data, 8)[0]
        self.piece_total = struct.unpack_from(">H", data, 10)[0]
        p = 12
        chars = struct.unpack_from(">%dH" % n, data, p)
        p += 2 * n
        offs = struct.unpack_from(">%dH" % n, data, p)
        p += 2 * n
        blob = data[p:]
        self.glyphs = {}
        end = 0
        for ch, o in zip(chars, offs):
            adv, cnt = blob[o], blob[o + 1]
            pieces = [struct.unpack_from("<HHbbBB", blob, o + 2 + 8 * k) for k in range(cnt)]
            self.glyphs[ch] = (adv, pieces)
            end = max(end, o + 2 + 8 * cnt)
        self.trailing = len(blob) - end

    @classmethod
    def load(cls, path):
        with open(path, "rb") as fh:
            return cls(fh.read())

    def advance(self, ch):
        g = self.glyphs.get(ord(ch))
        return g[0] if g else self.space_advance

    def width(self, line):
        return sum(self.advance(c) for c in line)

    def draw(self, img, tex, text, x, y, align="left"):
        """Draw text (lines split on '|' or newline) with the top of the first line at y."""
        lines = text.replace("\n", "|").split("|")
        for i, line in enumerate(lines):
            w = self.width(line)
            pen = x - (w // 2 if align == "center" else w if align == "right" else 0)
            base = y + i * self.line_height + self.ascent
            for ch in line:
                g = self.glyphs.get(ord(ch))
                if g:
                    for tx, ty, ox, oy, pw, ph in g[1]:
                        part = tex.crop((tx, ty, tx + pw, ty + ph))
                        img.alpha_composite(part, (pen + ox, base - oy - ph))
                pen += self.advance(ch)
        return len(lines) * self.line_height


def load_texture(path):
    if path.lower().endswith(".pvr"):
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        from pvr import pvr_to_image
        with open(path, "rb") as fh:
            img = pvr_to_image(fh.read())
        if img is None:
            raise SystemExit(f"cannot decode {path}")
        return img.convert("RGBA")
    return Image.open(path).convert("RGBA")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("info")
    p.add_argument("rff")
    p = sub.add_parser("render")
    p.add_argument("rff")
    p.add_argument("texture")
    p.add_argument("out")
    p.add_argument("text")
    p.add_argument("--scale", type=int, default=1)
    p.add_argument("--bg", default="40,40,40")
    a = ap.parse_args(argv)
    font = Font.load(a.rff)
    if a.cmd == "info":
        print(f"glyphs {len(font.glyphs)}  ascent {font.ascent}  descent {font.descent}  line_gap {font.line_gap}  "
              f"line_height {font.line_height}  trailing {font.trailing}")
        for code, (adv, pieces) in sorted(font.glyphs.items()):
            print(f"  U+{code:04X} {ascii(chr(code)):10} adv {adv:3d}  " +
                  "  ".join(f"[{tx},{ty} {w}x{h} off {ox},{oy}]" for tx, ty, ox, oy, w, h in pieces))
        return
    tex = load_texture(a.texture)
    lines = a.text.replace("\n", "|").split("|")
    w = max(font.width(l) for l in lines) + 8
    h = len(lines) * font.line_height + 8
    bg = tuple(int(v) for v in a.bg.split(",")) + (255,)
    img = Image.new("RGBA", (w, h), bg)
    font.draw(img, tex, a.text, 4, 4)
    if a.scale != 1:
        img = img.resize((img.width * a.scale, img.height * a.scale), Image.NEAREST)
    img.save(a.out)
    print(f"wrote {a.out} ({img.width}x{img.height})")


if __name__ == "__main__":
    main()
