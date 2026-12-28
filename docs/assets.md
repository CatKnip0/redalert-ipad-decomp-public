# Assets

`tools/assets/` turns your own copy of the game into two parallel trees. Neither is ever committed (`/assets/` is in
.gitignore): the files are EA's.

```
assets/original/<version>/app/        the app bundle as it is
assets/original/<version>/archive/    files of the .vfs archive that are not also loose in the bundle, with their real names
assets/original/<version>/pack/       resources of the sprite pack (index + df0_0) that are not also loose files
assets/modern/<version>/              the same files in open formats, at the same paths
assets/modern/<version>/manifest.json every original file: size, SHA-256, what was made from it, or why nothing was
```

## Running it

Needs Python 3.10+ with `numpy`, `pillow` and `texture2ddecoder`. The output folders of a version must not exist yet.

```powershell
python tools/assets/extract.py "D:\x\Red Alert.app" --version 1.8.20 --workers 2
python tools/assets/verify.py  "D:\x\Red Alert.app" --version 1.8.20 --workers 2
```

`assets/original/<version>/app` is itself a complete input: move it out of `assets/` to extract again from it.

## What becomes what

A converted file keeps its whole name and gets an extension added (`bear_idle.mesh` -> `bear_idle.mesh.glb`).

| original | modern | reader |
|---|---|---|
| `.sme`, `.mesh` models | glTF 2.0 `.glb`, texture inside, all animation frames, attachment points as named nodes | `models.py` |
| `.pvr`, `.tga` textures | `.png`; light + height maps also as separate `.light.png` and `.height.png` | `pvr.py` |
| `.spr` sprite sheets | folder with `sprite.json` (parts, frames, animations) and one PNG per frame | `sprites.py` |
| `.rff` fonts | `.json`, glyph rectangles in the font's texture | `fonts.py` |
| `_tilemap.bin` + `_entities.bin` | Tiled map `.tmj` and an overview `.jpg`; entities also as `.json` / `.csv` | `tilemap.py`, `entities.py` |
| `scripts/*.bin` missions | XML like EA's own `.xAScript`; compiled back and compared with the original bytes on every run | `scripts.py` |
| `stats/*.bin` | `.json` and `.csv` | `stats.py` |
| `particles/*.bin` | `.json` | `particles.py` |
| `Menu/*.bin` | `.json` | `menus.py` |
| texts (UTF-16, `t_<language>`), `.xls`, `.act`, `.plist`, `.sqlite` | UTF-8, `.json`, `.csv`, `.sql` | `misc.py` |
| `.png` | copied; Apple's crushed variant made standard | `misc.py` |
| `.wav`, `.mp3`, `.jpg`, `.gif`, `.html` | copied, already open formats | |

The layout of each format is described at the top of, or inside, its reader.

## Checked (2026-12-23)

| version | original files | without a modern version | archive files | models rebuilt | problems |
|---|---|---|---|---|---|
| iPad 1.0 | 3041 | 4 | 1978 | 603 | 0 |
| iPad 1.8.20 | 3677 | 6 | 1979 | 604 | 0 |
| iPhone 1.6.8 | 3041 | 3 | 1995 | 604 | 0 |

`verify.py` compares every file of the app, archive and sprite pack with `original/` byte for byte, opens every
converted picture, sound and JSON, and works every frame of every model out again from its `.glb`.

Without a modern version: the program itself (see `src/`), the two sprite pack containers (their contents are
converted), `Thumbs.db`, EA's `gen_idx_file.exe` and the empty `charmap`.

## Limits

- The scale and animation speed of a model are not in its file. They come from the tables in `tools/assets/data/`; the
  `.glb`'s `asset.extras` says when a model has no known value (`divisor_known`, `duration_known`).
- `font.fnt`, the engine's own debug font, is only decompressed. Its glyph format is not worked out.
- Five models have frames with a few vertex colours too few in EA's files (`allied_paladin_turret_fire`,
  `japan_tsunami_tank_body_death`, `soviet_power_plant33H`, `66H`, `100H`). The `.glb` keeps the frame before for those
  vertices. What the game shows there has not been checked.
- `prop_mineral_rocks.mesh` has 1638 bytes after its last frame that the reader does not use.
- The converted models were checked by numbers and by a simple render of ten of them, not yet in a glTF viewer.
- `SC_Info/` (the purchase licence) is left out on purpose: it identifies the buyer.
