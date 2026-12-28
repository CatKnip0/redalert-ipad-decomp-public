# The executable

## Facts from the Mach-O (tools/macho.py)

| item | value | what it tells |
|---|---|---|
| header | `MH_EXECUTE`, CPU ARM, subtype 9 (armv7), single architecture | armv7-only build (not fat) |
| flags | 0x18085: NOUNDEFS, DYLDLINK, TWOLEVEL, WEAK_DEFINES, BINDS_TO_WEAK; **no MH_PIE** | not position independent: deployment target below iOS 4.3 |
| entry | `LC_UNIXTHREAD` (no `LC_MAIN`) | linked by an ld64 older than Xcode 4.5 / deployment target < iOS 6 |
| missing | no `LC_VERSION_MIN_IPHONEOS`, no `LC_FUNCTION_STARTS`, no `LC_SOURCE_VERSION`, no `LC_DATA_IN_CODE` | ld64 older than the one in Xcode 4.2 (2011) |
| present | `LC_DYLD_INFO_ONLY`, `LC_ENCRYPTION_INFO` (cryptid 0), `LC_CODE_SIGNATURE` | iOS 3.1+ dyld info; decrypted dump |
| sections | `__symbol_stub4`, `__stub_helper`, `__gcc_except_tab` in `__TEXT` | ARM symbol stubs of the iOS 4-era ld64; gcc exception tables |
| libraries | `libstdc++.6`, `libgcc_s.1`, Foundation, UIKit, OpenGLES, QuartzCore, AudioToolbox, CoreAudio, CoreGraphics, StoreKit (weak), MediaPlayer (weak), GameKit (weak), SystemConfiguration, libz, libsqlite3 | GCC runtime (libgcc_s), C++ via libstdc++ |
| __text | 0x2080..0xe07d4, 911,188 bytes; 3483 functions + 647 thunks / stubs | |
| UUID | 525df87a-6772-6eb0-9f29-9325235ea179 | |

## Code patterns (capstone over `__text`)

- **Game code (0x2000-0xb5000) is ARM (A32), not Thumb.** Prologue `push {r4-r7, lr}; add r7, sp, #12; push {r8, sl, fp}`
  is Apple's Darwin ARM frame (r7 frame pointer). Addresses come from PC-relative literal pools
  (`ldr rX, [pc, #n]; add rX, pc`), never `movw/movt` pairs; `movw` appears only for 16-bit constants (109 times),
  and there is no `ubfx`/`bfi`/`sdiv`. This is **Apple GCC 4.2** code generation for armv7 with `-marm`
  (`-mno-thumb`); llvm-gcc and clang of that time use `movw/movt` for addresses and `ubfx`/`bfi` freely [I].
- **The engine library (P*, GLES, zlib, around 0xb5000-0xd8000) is Thumb-1, except TinyXML, which is ARM**: no `it` blocks, no
  32-bit Thumb-2 data ops, the GCC Thumb-1 idioms `mov r6, fp; mov r5, sl; mov r4, r8; push {r4-r6}` and
  `adds rX, rY, #0` for moves. It was built as Thumb for armv6 (a prebuilt static library, most likely) and
  linked into the armv7 executable [I].
- Fixed-point maths everywhere (`PVector3` / `PMatrix3D` are 16.16 `s32`; `___muldi3` / `___divdi3` from libgcc).
  A little VFP (`vldr`, `vmov`, 35 + 81 uses) in the game code.

Conclusion [I]: Xcode 3.2.x - 4.1 era (2010 - mid 2011), iOS SDK 4.x, deployment target iOS 3.2 - 4.2,
compiler **Apple GCC 4.2.1** (Apple build 5664 / 5666.3 family), two configurations: game `-marm`, engine Thumb
(armv6 `-mthumb`).

**Settled by the matching pilot (docs/matching.md):** the game code was built with build 5664 or 5666.3 and `-Os -marm`,
the engine library with the older build 5575.11 (or one close to it) and `-Os` for armv6 and iPhone OS 2.x.
