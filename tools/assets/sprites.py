"""2D sprite sheets (.spr + texture) from Red Alert iPad.

A .spr is the compiled form of an EosGameStudio .xSprite (exported with
wideImage/wideFrames).  The game parses it in FUN_00081848 (iPad 1.8.20) and
draws frames with FUN_00082328 -> FUN_00082254 -> FUN_00081fd4.  All values are
little-endian.

    u8   header                     (read and ignored by the loader)
    u16  module_count               M
    u16  module_x[M], module_y[M]   texture rect origin, pixels
    u16  module_w[M], module_h[M]   texture rect size, pixels
    u16  frame_count                F
    u8   frame_fmodule_count[F]     frame f uses fmodules [start_f, start_f + count_f)
    u16  fmodule_count              N
    s16  fm_x[N], fm_y[N]           top-left of the module inside the frame (after flags)
    u8   fm_module[N]               module index (position in the arrays above)
    u8   fm_flags[N]                1 = FlipX, 2 = FlipY, 4 = Rot90 (flip first, then 90 deg clockwise)
    u16  anim_count                 A
    u8   anim_aframe_count[A]
    u16  aframe_count               K
    s16  af_x[K], af_y[K]           (s16 on iPad, FUN_0006ae48; s8 on the 480x320 build)
    u8   af_frame[K], af_time[K], af_flags[K]

Module and frame indices are positions in the file, NOT the id="" attributes of
the .xSprite (the XML lists them out of id order; the exporter renumbers).
The texture is the matching .pvr (one per resource pair in df0_0 / index).

CLI:
    python sprites.py info  <file.spr>
    python sprites.py render <file.spr> <texture.pvr|png> <out_dir> [frames...] [--scale N] [--sheet]
"""

import argparse
import os
import struct
import sys

from PIL import Image, ImageDraw

FLIP_X, FLIP_Y, ROT90 = 1, 2, 4


class Reader:
    def __init__(self, data):
        self.d, self.p = data, 0

    def u8(self, n=None):
        if n is None:
            v = self.d[self.p]; self.p += 1; return v
        v = list(self.d[self.p:self.p + n]); self.p += n; return v

    def u16(self, n=None):
        if n is None:
            v = struct.unpack_from("<H", self.d, self.p)[0]; self.p += 2; return v
        v = list(struct.unpack_from(f"<{n}H", self.d, self.p)); self.p += 2 * n; return v

    def s16(self, n):
        v = list(struct.unpack_from(f"<{n}h", self.d, self.p)); self.p += 2 * n; return v

    def s8(self, n):
        v = list(struct.unpack_from(f"<{n}b", self.d, self.p)); self.p += n; return v


class Sprite:
    def __init__(self, data, has_xy=True, wide_aframes=True):
        r = Reader(data)
        self.header = r.u8()
        m = r.u16()
        if has_xy:
            self.mx, self.my = r.u16(m), r.u16(m)
        else:
            self.mx = self.my = [0] * m
        self.mw, self.mh = r.u16(m), r.u16(m)
        f = r.u16()
        counts = r.u8(f)
        self.frame_start = [0]
        for c in counts:
            self.frame_start.append(self.frame_start[-1] + c)
        n = r.u16()
        self.fx, self.fy = r.s16(n), r.s16(n)
        self.fmod, self.fflags = r.u8(n), r.u8(n)
        a = r.u16()
        counts = r.u8(a)
        self.anim_start = [0]
        for c in counts:
            self.anim_start.append(self.anim_start[-1] + c)
        k = r.u16()
        if wide_aframes:
            self.ax, self.ay = r.s16(k), r.s16(k)
        else:
            self.ax, self.ay = r.s8(k), r.s8(k)
        self.aframe, self.atime, self.aflags = r.u8(k), r.u8(k), r.u8(k)
        self.size_read = r.p
        self.trailing = len(data) - r.p

    @classmethod
    def load(cls, path):
        with open(path, "rb") as fh:
            return cls(fh.read())

    @property
    def frame_count(self):
        return len(self.frame_start) - 1

    def modules(self, frame):
        """List of dicts for one frame, in draw order (later = on top)."""
        out = []
        for i in range(self.frame_start[frame], self.frame_start[frame + 1]):
            m = self.fmod[i]
            out.append(dict(module=m, x=self.fx[i], y=self.fy[i], flags=self.fflags[i],
                            rect=(self.mx[m], self.my[m], self.mw[m], self.mh[m])))
        return out

    def bounds(self, frame):
        """(x0, y0, x1, y1) of a frame in sprite pixels (origin = frame anchor)."""
        bx = []
        for fm in self.modules(frame):
            w, h = fm["rect"][2:]
            if fm["flags"] & ROT90:
                w, h = h, w
            bx.append((fm["x"], fm["y"], fm["x"] + w, fm["y"] + h))
        if not bx:
            return (0, 0, 0, 0)
        return (min(b[0] for b in bx), min(b[1] for b in bx),
                max(b[2] for b in bx), max(b[3] for b in bx))

    def render(self, frame, tex, pad=2):
        """Render a frame to an RGBA image. Returns (image, (anchor_x, anchor_y))."""
        x0, y0, x1, y1 = self.bounds(frame)
        img = Image.new("RGBA", (x1 - x0 + 2 * pad, y1 - y0 + 2 * pad), (0, 0, 0, 0))
        for fm in self.modules(frame):
            x, y, w, h = fm["rect"]
            part = tex.crop((x, y, x + w, y + h))
            fl = fm["flags"]
            if fl & FLIP_X:
                part = part.transpose(Image.FLIP_LEFT_RIGHT)
            if fl & FLIP_Y:
                part = part.transpose(Image.FLIP_TOP_BOTTOM)
            if fl & ROT90:
                part = part.transpose(Image.ROTATE_270)  # PIL rotates CCW; 270 CCW = 90 CW
            img.alpha_composite(part, (fm["x"] - x0 + pad, fm["y"] - y0 + pad))
        return img, (-x0 + pad, -y0 + pad)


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


def checker(size, cell=8):
    bg = Image.new("RGBA", size, (90, 90, 90, 255))
    d = ImageDraw.Draw(bg)
    for y in range(0, size[1], cell):
        for x in range(0, size[0], cell):
            if (x // cell + y // cell) % 2:
                d.rectangle((x, y, x + cell - 1, y + cell - 1), fill=(120, 120, 120, 255))
    return bg


def on_background(img, anchor, scale):
    bg = checker(img.size)
    bg.alpha_composite(img)
    d = ImageDraw.Draw(bg)
    ax, ay = anchor
    d.line((ax - 3, ay, ax + 3, ay), fill=(255, 0, 255, 255))
    d.line((ax, ay - 3, ax, ay + 3), fill=(255, 0, 255, 255))
    if scale != 1:
        bg = bg.resize((bg.width * scale, bg.height * scale), Image.NEAREST)
    return bg


def contact_sheet(tiles, cols=6, label_h=14):
    cw = max(t.width for _, t in tiles) + 8
    ch = max(t.height for _, t in tiles) + label_h + 8
    rows = (len(tiles) + cols - 1) // cols
    sheet = Image.new("RGBA", (cw * cols, ch * rows), (30, 30, 30, 255))
    d = ImageDraw.Draw(sheet)
    for i, (label, t) in enumerate(tiles):
        cx, cy = (i % cols) * cw, (i // cols) * ch
        d.text((cx + 4, cy + 2), label, fill=(255, 255, 255, 255))
        sheet.alpha_composite(t, (cx + 4, cy + label_h))
    return sheet


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("info")
    p.add_argument("spr")
    p.add_argument("frames", nargs="*", type=int)
    p = sub.add_parser("render")
    p.add_argument("spr")
    p.add_argument("texture")
    p.add_argument("out")
    p.add_argument("frames", nargs="*", type=int)
    p.add_argument("--scale", type=int, default=1)
    p.add_argument("--sheet", action="store_true", help="also write contact_sheet.png")
    p.add_argument("--raw", action="store_true", help="transparent PNGs without checker/anchor")
    a = ap.parse_args(argv)

    spr = Sprite.load(a.spr)
    frames = a.frames or list(range(spr.frame_count))
    if a.cmd == "info":
        print(f"modules {len(spr.mw)}  frames {spr.frame_count}  fmodules {len(spr.fmod)}  "
              f"anims {len(spr.anim_start) - 1}  aframes {len(spr.aframe)}  trailing bytes {spr.trailing}")
        for f in frames:
            print(f"frame {f}: bounds {spr.bounds(f)}")
            for fm in spr.modules(f):
                fl = "|".join(n for b, n in ((1, "FlipX"), (2, "FlipY"), (4, "Rot90")) if fm["flags"] & b)
                print(f"    module {fm['module']:3d} rect {fm['rect']} at ({fm['x']}, {fm['y']}) {fl}")
        return
    tex = load_texture(a.texture)
    os.makedirs(a.out, exist_ok=True)
    tiles = []
    for f in frames:
        img, anchor = spr.render(f, tex)
        out = img if a.raw else on_background(img, anchor, a.scale)
        out.save(os.path.join(a.out, f"frame_{f}.png"))
        tiles.append((f"{f}", on_background(img, anchor, a.scale)))
    if a.sheet and tiles:
        contact_sheet(tiles).save(os.path.join(a.out, "contact_sheet.png"))
    print(f"wrote {len(frames)} frames to {a.out}")


if __name__ == "__main__":
    main()
