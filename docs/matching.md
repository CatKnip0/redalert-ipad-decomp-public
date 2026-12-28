# How the compilers were identified

This was the first test, before the full build (docs/matching_build.md), and its numbers are from then. The question: can the original compiler be rebuilt, and does it turn plausible source back into the
game's exact bytes? **Result: go.** Both compilers behind the executable run on a normal PC, and known source comes
out byte-identical with one set of flags per part of the program.

## Result

| part | compiler | flags | test source | byte-identical |
|---|---|---|---|---|
| game code | Apple GCC 4.2.1 build 5666.3 (5664 gives the same) | `-marm -fPIC -Os -march=armv7-a` | 14 game functions, reconstructed source | 13 of 14 |
| | | the same, `-DNO_GZIP` | zlib 1.2.2 | 4 of 8 functions, 744 of 7724 bytes |
| engine library | Apple GCC 4.2.1 build 5575.11 | `-marm -fPIC -Os -march=armv6k -miphoneos-version-min=2.0` | TinyXML 2.5.3 | 135 of 150 functions, 19800 of 24424 bytes (81 %) |
| | | `-mthumb` instead of `-marm`, `-DNO_GZIP` | zlib 1.2.2 / 1.2.3 | 2 of 8 functions, 220 of 2494 bytes |

- The 14 game functions were drawn at random (fixed seed) from functions of 44 to 140 bytes in seven modules, before
  any was tried. 11 matched at the first attempt, 2 more after rephrasing the source.
- The compiler builds are told apart by their code. With 5666.3, TinyXML gets only 77 functions and 10 % of the bytes: the
  engine makes virtual calls with `mov lr, pc; ldr pc, [...]`, which later builds replaced by `blx`. With 5575.11 the
  game functions drop from 13 to 9 of 14.
- "Byte-identical" leaves out what the linker fills in: relocated words, and the offset of `bl` / `blx`. The compare
  tool does not check that a call goes to the *right* function. The full build does.
- TinyXML's count contains 40 functions under 16 bytes, which match easily, and a few that are compiled into two files
  and counted twice. Of those of 16 bytes or more, 95 of 110 match. The byte count is the better measure.

## What does not match, and why

(As of this test. The full build has since solved all of these: zlib 1.2.1 with the developers' edits, the string class and
`LoadFile` of TinyXML, and `CDecorator::LoadFromFile`. See docs/matching_build.md.)

- **Game zlib:** edited by the developers. It returns -15 where zlib returns -6 (`Z_VERSION_ERROR`) and clears the error
  message instead of setting a text, so the public source cannot match those functions.
- **Engine zlib:** open. `adler32`, `inflate_fast` and `inflate_table` differ in ways no tested flag explains; the source is
  probably edited as well, but that is not shown.
- **TinyXML:** one known edit, `TiXmlString::quit()` is a separate function (tools/matching/engine_tinyxml.py). The engine
  also has an `operator new` that may return null (include/engine_new.h). The 15 left include five entries of
  `TiXmlString` itself and both `LoadFile` variants; `reserve` and `assign` are about twice as long in the game, so the
  string class was probably edited further [I].
- **`CDecorator::LoadFromFile`:** right length, but the arguments of three calls are set up in another order. About 30
  phrasings gave the same result.

## Running it

```sh
bash tools/matching/setup.sh    # once
bash tools/matching/pilot.sh    # all tests, seconds
```

Run both in WSL. The scripts limit their own memory (`ulimit -v`).

| file | what |
|---|---|
| `tools/matching/setup.sh` | build packages, both compilers, zlib and TinyXML |
| `tools/matching/match.py` | compiles one file and compares every function; `--diff NAME` shows the differing instructions |
| `tools/matching/sweep.py` | tries combinations of compiler builds, source versions and flags, and ranks them |
| `tools/matching/include/` | small stand-ins for the iOS SDK headers |
| `matching/` | the matching source, kept apart from the generated `src/` |

GCC writes Darwin assembly. The compare tool rewrites its directives for the GNU ARM assembler, so no Apple assembler,
linker or SDK is needed. The Objective-C shell needs the iOS 4.2 SDK
headers (docs/matching_build.md).
