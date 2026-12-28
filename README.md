# Command & Conquer: Red Alert (iPad)

A matching decompilation of EA Mobile's Red Alert for iPad, version 1.8.20.

The game was pulled from the App Store years ago, and because it is a 32-bit app it won't run on any current version of iOS. This
repository preserves how it works, as source code that can be read, changed and rebuilt.

Compiled with the Apple compilers used for the original, the source produces an executable that is byte-for-byte identical to the
decrypted original (SHA-1 `1cfff70df841d78427f04b5d45e1a49b07a3b9c0`).

You need your own copy of the game. No game files are included here.

## Status

3,685 of 3,686 functions match, which is 906,240 of 911,188 bytes of code (99.5 %).

The remaining function is `CTerrainEOS::GeneratePatch`. It has been decompiled, but three instructions come out with two registers swapped,
so the build uses the original machine code for it.

Tables, strings and other data are copied from your executable during the build.

This is not EA's source code. Class names were recovered from the type information in the executable, and 1,481 function names from the
iPhone version 1.0.6, which shipped with its symbols. All other names and the comments were added by this project. Where the original
wording of a piece of code is a guess, a comment usually says so.

The result of the build is the original iPad program, not a port to PC or newer devices. The iPhone game is a separate program and isn't
covered.

## Building

The build has been tested on Windows with WSL (Ubuntu). Ghidra runs on Windows and the compilers run in WSL.

Requirements:

- the decrypted game executable, version 1.8.20 (`Red Alert.app/Red Alert`, 1,124,384 bytes)
- `xcode_3.2.5_and_ios_sdk_4.2_final.dmg` from Apple (3.8 GB)
- Ghidra 12.1 and a compatible JDK
- PowerShell 7
- Python 3.10 or newer, on Windows and in WSL
- 2 GB of disk space for the toolchain, and several more while the SDK is being unpacked

Save the executable as `baserom/RA_ipad_1.8.20`. Its SHA-1 must be the one given above.

Run the Ghidra step once, on Windows:

```powershell
pwsh tools/build.ps1 -Ghidra C:\path\to\ghidra
```

It analyses the executable, writes `build/layout.txt` and regenerates `src/` and `include/`. The first run can take 20 minutes or so.

Set up the toolchain once, in WSL:

```sh
bash tools/matching/setup.sh
bash tools/matching/sdk.sh /path/to/xcode_3.2.5_and_ios_sdk_4.2_final.dmg
```

`setup.sh` downloads Apple's GCC sources, zlib and TinyXML, verifies them and builds the compilers in `~/ra-match`. Set `RA_MATCH` to
use a different folder. Root access is not needed.

Then build:

```sh
python3 tools/matching/build.py
```

The executable is written to `build/match/RedAlert`, and the last line of the output should end with `OK, identical to the original`.

To work on a single function or file:

```sh
python3 tools/matching/build.py --diff CUnit::Update    # compare original and compiled code
python3 tools/matching/build.py --why GeneratePatch     # show why a function doesn't match
python3 tools/matching/build.py --only terrain          # build only files with this text in their path
```

## Compilers

| Part | Compiler |
|---|---|
| Game code | Apple GCC 4.2.1, build 5666.3 |
| Engine library | Apple GCC 4.0.1, build 5493 |
| JSON library and TinyXML | Apple GCC 4.2.1, build 5575.11 |

The game uses modified versions of zlib and TinyXML. The setup script recreates them from the public releases.

## Repository layout

```
matching/     the matching source, about 70,000 lines of C++ and Objective-C
  game/         units, buildings, AI, terrain, menus, HUD
  engine/       files, images, 3D, OpenGL ES
  ios/          iPad layer
  net/          Wi-Fi and Bluetooth multiplayer
  json/         JSON library
  units.txt     compiler and flags for each source file
src/          Ghidra output with names and types applied (generated)
include/      headers for src/ (generated)
config/       names, types and modules used to generate src/
tools/        build scripts, Ghidra scripts and asset tools
docs/         documentation
baserom/      your copy of the executable (ignored by git)
build/        build output (ignored by git)
assets/       extracted game files (ignored by git)
```

`matching/` is the code to read and edit. `src/` doesn't compile, but it lists every function with its address, size and callers, which
makes it useful as a reference. Don't edit `src/` or `include/` by hand; change `config/` and run `tools/build.ps1` again.

## Documentation

- [Build and matching notes](docs/matching_build.md)
- [Identifying the compilers](docs/matching.md)
- [The executable](docs/binary.md)
- [Modules](docs/modules.md)
- [Naming conventions](docs/conventions.md)
- [Bugs in the original game](docs/original_bugs.md)
- [Multiplayer](docs/multiplayer.md)
- [Extracting the assets](docs/assets.md)
- [Progress on names and types](docs/progress.md)

## Contributing

Pull requests are welcome. Run a full build before opening one. It has to stay identical to the original, and the number of matching functions
must not go down.

If you want to try `GeneratePatch`, the attempts so far are listed in [docs/matching_build.md](docs/matching_build.md). Corrections to
names go in `config/symbols.txt`; please explain what they are based on.

Do not post or request game files or Apple SDK files, or links to them.

## Legal

This is an unofficial, non-commercial preservation project. It is not affiliated with or endorsed by Electronic Arts. Command & Conquer
and Red Alert are trademarks of Electronic Arts.

The repository contains no game executable, artwork, audio, text files or levels, and no Apple SDK files. Licences for the open-source
libraries used by the game are listed in [THIRD_PARTY.md](THIRD_PARTY.md).
