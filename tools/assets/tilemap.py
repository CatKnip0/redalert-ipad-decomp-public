"""Reader for the terrain formats: *_tileset.bin (atlas rectangles) and *_tilemap.bin
(per-cell tile placement), plus a PNG renderer.

Which tileset a level uses comes from <level>_level_info.xml:
  <Terrain>
    <Tileset sprite="tilesets/winter_tileset.bin" image="tilesets/winter_tileset.png"
             optimized_image="tilesets/winter_tileset.pvr" width="1024" height="1024"/>
    <Tilemap value="levels/.../<level>_tilemap.bin"/>
  </Terrain>
Only `width` is used by the mesh builder: atlas pixel coords are divided by it
to get UVs (the atlas is square).

All numbers are little-endian (read straight into memory on ARM).

_tileset.bin  (one rectangle per tile)
  u16  count
  count x 10-byte records:
    s16  x        left edge in the atlas, pixels
    s16  y        top edge in the atlas, pixels
    s16  w        width,  pixels (60 in the 1024 atlases, 30 in the 512 debug one)
    s16  h        height, pixels
    u8   orient   base orientation of the tile (same bits as the tilemap); 0 in all shipped files
    u8   unused   0
  Tiles sit on a 64-pixel grid with a 2-pixel gutter (x, y = 2 + 64*k). The
  record index is the tile number used by the tilemap. A few tropical records
  are 60x58 / 62x58; every rectangle is stretched over one map cell.

_tilemap.bin
  u32  unused (the loader seeks past it; always 0)
  u8   width   in cells (64 everywhere except Russian_Campaign5: 100)
  u8   height  in cells (64; Russian_Campaign5: 48)
  s16  tile[width*height]     tileset record index, row-major (index = row*width + col)
  u8   orient[width*height]   per-cell orientation, row-major
  File size is therefore 6 + 3*width*height (12294 for 64x64).

Orientation. Effective bits e = cell orient combined with record orient r:
  r bit2 clear: e = cell ^ r
  r bit2 set:   e = r, then cell bit0 -> e ^= 2, cell bit1 -> e ^= 1, cell bit2 -> e ^= 7
With (s, t) in [0,1] the position inside the cell (s along columns, t along rows):
  bit2 clear: u = x + w*s, v = y + h*t        (atlas pixels, v top-down)
  bit2 set:   u = x + w*t, v = y + h*(1 - s)  (= rotate 90 degrees clockwise)
  then bit0 mirrors u inside the rect, bit1 mirrors v.
In image terms: 1 = mirror H, 2 = mirror V, 3 = 180, 4 = 90 CW, 5 = transverse,
6 = transpose, 7 = 90 CCW.

Geometry (engine): each cell is a 4x4 quad grid, one world unit per quad, so a
cell is 4 units and a 64x64 map is 256 units. The map is built in chunks of
4x4 cells. Vertex heights and colours come from the light/height TGA
((4*width+1) x (4*height+1), one texel per vertex): RGB = light colour,
alpha / 10 = height in world units.

Usage: python tilemap.py <level folder> [out.png] [--cell N]
       python tilemap.py <x_tilemap.bin> [out.png] --tileset <x_tileset.bin> [--cell N]
       python tilemap.py --all <levels folder> <out folder>
"""
import os
import re
import struct
import sys

from PIL import Image

# effective orient value -> PIL transpose (None = untouched)
_T = Image.Transpose
ORIENT = {
    0: None,
    1: _T.FLIP_LEFT_RIGHT,
    2: _T.FLIP_TOP_BOTTOM,
    3: _T.ROTATE_180,
    4: _T.ROTATE_270,     # PIL rotates counter-clockwise, so 270 = 90 clockwise
    5: _T.TRANSVERSE,
    6: _T.TRANSPOSE,
    7: _T.ROTATE_90,
}


def load_tileset(path):
    """Returns a list of (x, y, w, h, orient) atlas rectangles."""
    with open(path, "rb") as f:
        data = f.read()
    count = struct.unpack_from("<H", data, 0)[0]
    return [struct.unpack_from("<4hB", data, 2 + 10 * i) for i in range(count)]


def combine_orient(cell, rec):
    """Effective orientation from a cell's byte and its tileset record's byte."""
    if not rec & 4:
        return (cell ^ rec) & 7
    e = rec
    if cell & 1:
        e ^= 2
    if cell & 2:
        e ^= 1
    if cell & 4:
        e ^= 7
    return e & 7


def load_tilemap(path):
    """Returns {width, height, tiles, orient}; tiles/orient are row-major lists."""
    with open(path, "rb") as f:
        data = f.read()
    w, h = data[4], data[5]
    n = w * h
    if len(data) != 6 + 3 * n:
        raise ValueError(f"{path}: size {len(data)} != 6 + 3*{w}*{h}")
    tiles = list(struct.unpack_from(f"<{n}h", data, 6))
    orient = list(data[6 + 2 * n:6 + 3 * n])
    return {"width": w, "height": h, "tiles": tiles, "orient": orient}


def level_terrain(level_dir):
    """Finds (tilemap, tileset .bin, tileset image) for a level folder via its level_info.xml."""
    root = os.path.normpath(os.path.join(level_dir, "..", ".."))
    xml = next(f for f in os.listdir(level_dir) if f.endswith("_level_info.xml"))
    with open(os.path.join(level_dir, xml), encoding="utf-8", errors="replace") as f:
        text = f.read()
    sprite = re.search(r'<Tileset[^>]*sprite\s*=\s*"([^"]+)"', text).group(1)
    image = re.search(r'<Tileset[^>]*\simage\s*=\s*"([^"]+)"', text).group(1)
    tmap = re.search(r'<Tilemap\s+value\s*=\s*"([^"]+)"', text).group(1)
    return tuple(os.path.join(root, p) for p in (tmap, sprite, image))


def render(tilemap, rects, atlas, cell=60):
    """Composites the map; one cell = `cell` pixels square."""
    w, h = tilemap["width"], tilemap["height"]
    out = Image.new("RGB", (w * cell, h * cell))
    cache = {}
    for i, (t, o) in enumerate(zip(tilemap["tiles"], tilemap["orient"])):
        key = (t, o)
        if key not in cache:
            x, y, tw, th, ro = rects[t]
            img = atlas.crop((x, y, x + tw, y + th))
            e = combine_orient(o, ro)
            if ORIENT[e] is not None:
                img = img.transpose(ORIENT[e])
            cache[key] = img.resize((cell, cell), Image.Resampling.LANCZOS)
        out.paste(cache[key], ((i % w) * cell, (i // w) * cell))
    return out


def render_level(level_dir, out_path, cell=60):
    tmap, sprite, image = level_terrain(level_dir)
    atlas = Image.open(image).convert("RGB")
    render(load_tilemap(tmap), load_tileset(sprite), atlas, cell).save(out_path)
    return os.path.basename(sprite)


def main(argv):
    if not argv:
        print(__doc__)
        return 1
    if argv[0] == "--all":
        src, dst = argv[1], argv[2]
        os.makedirs(dst, exist_ok=True)
        for name in sorted(os.listdir(src)):
            d = os.path.join(src, name)
            if os.path.isdir(d):
                ts = render_level(d, os.path.join(dst, name.lower() + "_terrain.png"), 30)
                print(name, ts)
        return 0
    cell = 60
    tileset = None
    args = []
    i = 0
    while i < len(argv):
        if argv[i] == "--cell":
            cell = int(argv[i + 1]); i += 2
        elif argv[i] == "--tileset":
            tileset = argv[i + 1]; i += 2
        else:
            args.append(argv[i]); i += 1
    src = args[0]
    if os.path.isdir(src):
        tmap, sprite, image = level_terrain(src)
    else:
        tmap, sprite = src, tileset
        image = os.path.splitext(tileset)[0] + ".png"
    out = args[1] if len(args) > 1 else os.path.splitext(os.path.basename(tmap))[0].replace("_tilemap", "") + "_terrain.png"
    m = load_tilemap(tmap)
    render(m, load_tileset(sprite), Image.open(image).convert("RGB"), cell).save(out)
    print(f"{m['width']}x{m['height']} cells, {os.path.basename(sprite)} -> {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
