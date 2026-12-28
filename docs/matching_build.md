# Matching build

`tools/matching/build.py` rebuilds the whole executable: functions that match come from source,
all others are assembled from their disassembly, data is taken from the original. The result must have the SHA-1 of the
original, or the build fails.

State: identical. 3,685 functions, 906,240 bytes of source-built code (99.5 % of the 911,188 code bytes); 1
function still comes from assembly. (Both counts include the constants and jump tables that lie behind a function.)

<!-- parts -->
| part | files | compiled functions that match | bytes |
|---|---|---|---|
| the game, `matching/game/` | 111 | 2,778 of 2,863 | 701,646 |
| engine library, `matching/engine/` | 44 | 432 of 443 | 61,376 |
| iPad layer (Objective-C), `matching/ios/` | 22 | 411 of 411 | 73,420 |
| network, `matching/net/` | 19 | 284 of 299 | 32,100 |
| JSON library, `matching/json/` | 4 | 50 of 52 | 8,696 |
| pilot, `matching/pilot` | 1 | 13 of 16 | 1,032 |
| TinyXML and zlib, public source with the developers' edits (not in git) | 14 | 196 of 303 | 47,410 |

The largest files:

| file | functions | bytes | file | functions | bytes |
|---|---|---|---|---|---|
| `game/game_state.cpp` | 90 of 92 | 112,800 | `game/cHUD.cpp` | 80 of 103 | 65,824 |
| `game/CUnit.cpp` | 153 of 154 | 40,472 | `game/hud_screen.cpp` | 70 of 70 | 31,912 |
| `game/terrain.cpp` | 96 of 107 | 31,320 | `game/redalert.cpp` | 64 of 65 | 27,856 |
| `game/script_ops.cpp` | 103 of 103 | 23,272 | `game/hud_controls.cpp` | 148 of 150 | 22,924 |
| `game/CBuilding.cpp` | 116 of 116 | 22,592 | `ios/eamtx/mtx.mm` | 45 of 45 | 19,516 |
| `game/MenuManager.cpp` | 37 of 37 | 16,460 | `game/CDecorator.cpp` | 158 of 159 | 14,344 |
| `game/cSprite.cpp` | 49 of 49 | 13,368 | `game/CCamera.cpp` | 54 of 54 | 11,176 |
| `game/pathfinder.cpp` | 43 of 43 | 11,148 | `game/CMeshKeyFrame_3DS.cpp` | 43 of 45 | 10,612 |
| `game/cCollisionManager.cpp` | 48 of 51 | 10,580 | `engine/gles/GLES.cpp` | 70 of 71 | 10,196 |
| `game/SDKGraphics.cpp` | 50 of 50 | 9,240 | `ios/dmg/DMGViewController.mm` | 26 of 26 | 8,648 |
| `game/script.cpp` | 20 of 20 | 8,416 | `game/CMeshKeyFrame.cpp` | 21 of 22 | 8,084 |
| `game/image.cpp` | 15 of 16 | 7,468 | `game/AudioDevice.mm` | 63 of 67 | 7,308 |
| `game/text_draw.cpp` | 19 of 19 | 7,196 | `game/projectile.cpp` | 11 of 11 | 6,720 |
| `game/CSWeapon.cpp` | 78 of 78 | 6,612 | `game/CParticleSystem.cpp` | 16 of 16 | 6,576 |
| `engine/gles/copy_texture.cpp` | 9 of 9 | 6,436 | `game/text.cpp` | 38 of 39 | 6,428 |
| `game/MenuButton.cpp` | 14 of 14 | 6,420 | `game/MasterAI.cpp` | 54 of 54 | 6,288 |
| `game/CEntity.cpp` | 102 of 102 | 6,084 | `ios/eamtx/EAMTX_Controller.mm` | 38 of 38 | 6,020 |
| `game/CLevelStore.cpp` | 4 of 4 | 6,020 | | | |
<!-- /parts -->

A function the compiler puts into several files counts in each of them here, and the linker keeps one, so these columns add up to more than the
state above. "Not matching" are almost all such copies whose place in the original is not known. `tools/matching/state_table.py` writes the table from
the output of a full build.

What still comes from the original's assembly: `CTerrainEOS::GeneratePatch`, nothing else. Four pieces that were never the authors' code are Apple's own files, taken
in as the authors' build took them: the program start (`start`, 44 bytes) is linked from `crt1.3.1.o` of the iOS 4.2 SDK, and the helpers for `switch` in
Thumb code (`___switch8/16/32`) are assembled from Apple's GCC sources (`gcc/config/arm/lib1funcs.asm`). Neither is in this repo.

The 116 bytes at 0x2080 look like Apple's start code but are the game's: the constructor of the path finder's 80,000 nodes, run before `main`, and at 0x20e8
the entry of the list of such constructors.

`CTerrainEOS::GeneratePatch` differs in three of its 1,229 lines, all of them two registers in swapped order. The section on it below has what is known.

That a listing almost agrees does not prove the logic. `TryFire` differed in four jump targets only, and the cause was a real mistake: two groups of unit
types were swapped. `DoMove` set animation column 2 on arrival instead of 1, and the flag on captured buildings mixed up faction and colour; both
showed only as differences in registers. The other way round, a match proves what the function does, not how it was worded: where the text is a guess, a
comment at the place says so.

## Running it

```sh
bash tools/matching/setup.sh             # once
bash tools/matching/sdk.sh <xcode .dmg>  # once, for Objective-C and sockets
python3 tools/matching/build.py          # the build, about 10 s
```

`--only TEXT` looks at sources with TEXT in the path, `--diff NAME|all` shows game and compiled code side by side,
`--why NAME|all` gives the reason, `--learn` suggests addresses for unknown symbols. `matching/units.txt` lists the sources,
their compiler and flags; `tools/matching/maps/` holds addresses that `src/index.tsv` does not give.

Two tools for functions that almost match:

- `variants.py SOURCE N` compiles a source with `-DV=0` to `N-1` and shows per function how far each is off. Put the
  candidates into `#if V == n` blocks, many functions at once. This solved most of `CUnit`.
- `search.py SOURCE SECONDS FUNCTION...` makes small rewrites by itself, about 100 to 200 a second. It finds operand and
  statement order, rarely more. Its rewrites can change the meaning, so read them.

Unlike the pilot's compare tool, the build also checks that every call and every reference goes to the right address.

The SDK headers come from Xcode 3.2.5 with the iOS 4.2 SDK. They are Apple's and stay outside git, like the game.

## What was learned about the original

- **Compilers:** game code Apple GCC 4.2.1, build 5666.3. The engine library Apple GCC 4.0.1 (build 5493 fits, the last one Apple published of that
  version): it has no reassociation pass, schedules prologues, and keeps loads and stores behind `sub sp`. Changing to it raised the exact bytes of
  the engine files from 1,588 to 4,368 and of its zlib from 436 to 6,340 without a change in the sources. JSON and TinyXML fit 5575.11.
- **The compilers sort some things by memory address.** Under Linux the same source came out differently from run to run, so they run with
  `setarch -R` (fixed addresses). Apple's machines had another layout: a define that nothing uses (`-DLAYOUT=x`, any length) moves the memory and can
  bring the original order back. Try it only when a function differs in the order of equal cases.
  The length of folder names and Windows line ends moved the memory too: up to two functions (`GLES::DisableEnable`, `PTextureManager::AddTexture`) then matched or
  not. `build.py` therefore calls the compilers through links of a fixed length in `/tmp`, and the repo keeps Unix line ends. The count is the same in every folder.
- **They also sort with the C library's `qsort`, and elements that compare as equal decide registers and stack slots.** glibc keeps their order, the
  Mac's does not. `mac_sort.sh` links a second copy of each compiler with the Mac's (`mac_qsort.c`; the sets `game_mac` and `engine_mac`). With it
  both `inflate_fast` are exact and the engine's `inflate` fell from 1,094 differing lines to 234. Try it when variables sit in the wrong registers or
  slots. The other files stay on the first copy: a few of them were written to fit it (SetBuildingAnimation, PAtoi, PStreamVFS::Seek).
- **Order within a file matters.** The compiler jumps to a function instead of calling it only if that function stands
  further up in the same file. Keep functions in address order, one file per class.
- Variables defined in the same file are addressed directly, others through a pointer. That shows which file owns a
  variable: the money belongs to the file with `Level::RepairBuilding`.
- **Early exits show in the layout.** `if (a && b) return;` puts the code after it far down in the function;
  `if (!a || !b) { ... }` does not. Several conditions that each leave were written as separate `if`s.
- **Small inline helpers** leave traces: a comparison turned into 0 or 1 and then tested (`InRange`), the same block several
  times in a file (the search for a target), a test whose answer is already known.
- `switch`: the order of the cases in the source is the order of their code; the numbers are in the jump table.
- Distances: `s64 dx = a.x - b.x` and `fixed dx` give different registers. Both occur.
- `FixMul` and `FixToInt` are macros. The unit table is read as one flat array, `g_UnitStats[row + n]` with `row = type * 45`.
- Game code is compiled with `-fvisibility=hidden -fvisibility-inlines-hidden`.
- Flags in classes are `s8` in the network layer and `bool` in game code: `ldrsb` against `ldrb` tells them apart.
- `(x + (x >> 31)) ^ (x >> 31)` is the game's own absolute value; the built-in one gives other code.
- Address 0 is written out: `sin_addr.s_addr = INADDR_ANY` after a `memset` leaves no instruction, but changes registers.
- **The rules are one file.** 0x3e434 to 0x5a094 (tables, production, repair, name hashes) is `gamelogic.cpp`. Inside one file
  the compiler knows that `GetBuildingStat` or `GetBuildTime` only read, and orders the code around the calls differently.
- **A result nobody uses still shows.** `CStream::Read` returns a value; declared `void`, every loader has its argument moves in
  another order. Likewise a declaration with an argument too few: `Instance_SetMesh` takes four.
- **Tables are arrays of numbers, not structures:** `g_ScriptRunners[][10]`, `g_AreaData[at + 4]` with `at += 18`. With a structure
  the compiler knows that two fields differ and moves the writes.
- **Script commands** step over the opcode with `pc++`, then read every operand with `Script::GetRegistryValue(runner, code[pc++])` and
  `return pc`. A few read the word first and convert it in a second statement.
- `UtilEntity::CheckTriggers` takes three numbers, not a vector; declared with a vector, its callers cannot match.
- Values are often computed into locals first and then stored together (`x = ..., y = ..., z = ...; to->x = x; ...`).
- `if (a) x = true; else x = false;` and `x = a;` give different code; the building class uses the first.
- `FindExpansionPointAt` (0x3e518) is an empty stub. Such tiny functions, missing from `src/index.tsv`, are counted to the function
  in front of them, which then cannot match: `GetBuildingAnimEntry`, `ComparePairs`, two priority queue destructors.
- The compiler's choices seem to depend even on the declarations before a function. Splitting one member of `CEntity` in two
  lost `CPriorityQueue::Pop`. Always run the whole build after changing a shared header.

- **A pure swap of registers can come from a loop far away.** Registers are given out by `(int)(log2(references) * frequency / length of life * 10)`, and
  equal numbers go to the lower register number. The frequencies of the whole function are scaled by its loops. `SDKUtils::drawSubString` had three registers
  swapped in front of its loop until the missing glyph inside the loop was an early `continue` with its own `SDKImpl::advance`; the two calls are merged
  later, so the instructions are the same. `-fdump-rtl-life2` shows frequencies, references and lengths.

### The last function: `CTerrainEOS::GeneratePatch`

It builds the mesh of one terrain patch. Three lines differ, all of them two registers in swapped order: the load and the store of the `turn & 2` line and
the `mla` of the first `FillColorBuffers`. Help is welcome. What is known:

- **The cause.** The compiler gives the number of a value that is no longer used to the next new one. Those numbers decide stack places and operand order, so
  the dead values that small functions and local variables leave behind count. In a test compiler that swaps entries 54 and 81 (counted from 0 at the top) of
  the list of free names at the start of `ivopts`, the text in `terrain.cpp` gives the original's code in every line. That is a test, not a match: the
  wording that gives this list is not known.
- **What the wording has to do.** Entry 54 has to be a small number (741 works, 865 does not) and entry 81 a large one, with `join` right after it at 82.
  About 25 other entries between 28 and 134 may only hold a certain range, and the present text already meets all of those.
- **Search in the full file only.** Without the other functions of `terrain.cpp`, or even without only the ones after it, the same text gives other places
  on the stack.
- **A second original.** The iPhone version 1.0.6 has the same function, built with compiler 5575.11, `-march=armv6k` and no extra declarations. An earlier
  text came within 7 lines of it, three of them the same three as here.
- **`FillColorBuffers` takes two `unsigned int`.** Its symbol in 1.0.6 ends in `jj`.

Tried without a better result than three lines, all in the full file:

| what | tries |
|---|---|
| every single change of wording | 665 |
| pairs of forms of the flat ground loop | about 740 |
| ways to write `Away` and the bends | 2,184 |
| guided searches over everything together | about 15,000 |
| yes/no helpers for the flatness tests: they push the list 25 to 40 entries too far | 384 |
| one unused variable at each of 193 places: never repairs entry 54 or 81 | 963 |

So the missing piece is probably a different structure of some part, not something extra. A `bool` inside the `squares == 4` part, set by the last test and
read after it, puts a large number exactly at entry 81, but changes 109 instructions.

### The engine library (src/engine)

The library was built apart from the game. Its Thumb C++ classes build with compiler 5575.11 and
`-mthumb -msched-prolog -fclone-structors -fPIC -Os -march=armv6k` (set `engine` in `matching/units.txt`).
`-fclone-structors` is needed: its constructors and destructors are full copies (C1/C2, D0/D1/D2), where the game's are
jumps to one body. The few ARM functions of the library were not tried.

- `PStream` and `PStreamSeekable` are one source file: the second destructor contains the first and uses its vtable
  directly. `~PStream` is declared `virtual inline` with its body in the source file.
- Still differing and without a known flag or spelling: the order of some vtable loads and of the operands of some
  additions; `PSin`/`PCos`, where the game takes the 0xffff mask from a constant and uses `asrs` for the index.
- Thumb functions lie on 2-byte boundaries but their constants are aligned to 4, so a function that starts on the other
  side of a 4-byte boundary than in the game differs by one padding halfword although its code is right.

More habits of the original source: small inline helpers (an equality test, a vector setter) decide matches; some loops have the body before
the condition; the order of local declarations sets the stack and the registers; script operands are read with `pc++`; clamps are `MIN(1, x)`.

The engine's zlib (Thumb, 0xc51f4 to 0xc8e44) is older than 1.2.2: `inflateReset` (0xc6704) does not set `adler` (added in 1.2.2), and the
inflate state has neither `dmax` nor `head` (total at 24, window size at 32), so it is not 1.2.3 either. The text "1.2.3" its callers pass
comes from the SDK's zlib.h. It is 1.2.1: with that source `inflateReset` is exact. The game's own copy (ARM, 0x8d2e4) is 1.2.2.

The engine's zlib calls the C library's memcpy and memset, takes its memory from the engine, and leaves out the texts for
return codes (`z_errmsg`); the texts `inflate` sets itself are there.
It has no `inflateSetDictionary`: `updatewindow` then has one caller, the compiler puts it into `inflate`, and `inflate` is exact.

`tools/matching/engine_zlib.py` makes both variants from the public source (`setup.sh` runs it). The game's copy is one
translation unit (it takes the address of `zcalloc` directly), was compiled as C++ with `-fno-builtin`, is built with `PKZIP_BUG_WORKAROUND`, sets `msg` to
`Z_NULL` where zlib has a text, numbers its modes as a build with gzip does, compares `state->mode` as a signed number
and returns -15 where `inflateInit2_` has `Z_VERSION_ERROR`.

`longest_match` (engine) is right but not counted: `settle` in `build.py` does not put the filler in front of a `static`
function, because `.globl` stands between `.thumb_func` and the label.


Found with the mathematics and the rest of the game code:

- **A small function in front, in the same file, changes its caller.** `CEntity::FindTarget` differed in the order of two argument moves until
  `CEntity::GetTargetScore` was written in the same file. Write missing neighbours before trying spellings.
- Vector operators clear the result with `memset(&r, 0, sizeof r)` before setting x, y and z.
- `w = w == 0 ? w + 1 : w` and `if (w == 0) w++` give different code; so do an early `return` in both arms and one behind them.
- A buffer of bytes that holds numbers was a structure: its alignment moves the stack (`CLevelStore::LoadCampaign`).
- Global objects with constructors are set up in a function at the start of the code (0x20f4 is the one of the random numbers).
- The only virtual function of `CAutoVec` is `Clear`.
- `g_AnimTable` (0x1019e8) has nothing to do with animation: it says how much each attacker prefers each kind of target.

Found with the menus:

- **A flag, or a small inline test, sends its code to the end of the function.** `bool held = false; if (dragging) held = true;` followed by
  `if (held) ... else ...`: the first way into the test keeps the block, the others get copies behind everything else.
- A result kept in a variable (`used = 1; ... return used;`) and `return 1` differ in which side of the last test jumps (`Slider::Update`).
- Every `break` of a switch that ends in `return 1` takes a register in turn. If all registers are one step off from some case on, a case
  is missing there, even when no code of its own is left of it (`Menu_FrontEndEvent`: 1310 stands apart from 106).
- `MenuPoint` and rectangles are read through their own methods (`Height()`); `y1 - y0` written out gives another order of loads.
- For constructors the order of the assignments can be searched: move one line at a time and keep what is nearer.

Found with the HUD's drawing (`cHUD::Render`):

- **A test of the first element that stands at the function's end was a short counting loop.** `shown = 3; for (i = 0; i < 3; i++) if (id < 0) {
  shown = i; break; } if (shown) ...` is unrolled completely; written as nested ifs the test stays in place and all stack slots shift.
- Stack slots follow the order in which the variables come up. If only the slot numbers differ, a loop counter is shared (one `i` for all
  loops of the function) or a structure is declared further out (`FingerPoint p, move;` in front of the switch, not in its cases).
- The corner of three points is `MIN(MIN(px, qx), rx)` with the macro, and all x are read before all y (`Selection_ThreeFingerRect`).
- A distance is taken of a point (`MapPoint way(...)`), not of two numbers: the same sums, other registers.
- An inline function that returns the test itself (`return hud->mode == mode;`) and one with `if (...) return true;` differ in the likely side.
- **A call to a function that stands further up in the same file orders its arguments differently.** `cHUD::StartLevel` had `mov r0, r5` too early
  until `cHUD::InitBuildingItems` stood in `cHUD.cpp`, at its address: a direct call counts as reading what was stored before it, which gives those
  stores a higher priority in the scheduler; a call through a stub does not.
- **The test before the one that differs can be the cause.** In `SDKGraphics::DrawRegion` the plain `USE_IMAGE` was right; the off-screen test in
  front of it was a `bool` first (`bool hidden = ...; if (hidden) return;`). GCC joins `a != b || c != d` into `cmp, cmpeq` only
  while the block in front has at most five instructions, so what stands before a test decides which of its parts are joined.
- Text buffers for a number are 8 bytes, not 12. Buffers of one size share a stack slot, so a wrong size moves other variables.
- Pure arithmetic is moved into the `if` that uses it, loads are not: a load in front of a test means that the sum was written there too.
- **Pointers that the compiler makes for a loop take their stack slots by the version numbers of its temporaries, and it uses freed numbers again**,
  the last freed first. The last six lines of `cHUD::Render` (sp+656 and sp+700 swapped in tutorial case 7) were decided by statements in other
  cases. The chain, for the next function of this kind:
  - The pass `dce3` (`-fdump-tree-dce3-details`, "Deleting :") frees one number for each dead copy, in the order of the blocks. The loop passes take
    34 of them, `ivopts` the next; so the pointers get the numbers of copies a fixed distance from the end of that list.
  - Which of two pointers comes first is decided in the pass out of SSA: the one whose smaller number (of the loop's phi and its increment) is lower.
    Against other variables, such as `steps`, the highest number of the group counts.
  - The numbers of the copies themselves come from `sra`, which splits small structures: each field of a `MapPoint` or `FingerPoint` copy takes some.
  - So the *count* of copies per case matters, not how a statement is written: a parameter by value makes two more, `d = a - b` apart from the
    declaration two more, a structure copied out of an array four in `sra`. About 200 other rewrites (order, flags, split conditions, separate
    declarations) changed neither count and gave the same code.
  - Here one copy less behind case 1, one more in case 1, and four numbers less in front of it were needed: `Length(const MapPoint &)`,
    `MapPoint d; d = ...` in case 1, and `fingers[i].x, fingers[i].y` as arguments in case 7. Each of the three alone is 50 to 81 lines off.
    That case 1 alone declares `d` first is what fits, not something the bytes prove: the length by value, the assignment in cases 1 and 6 and a
    `FingerPoint at` in case 0 fit as well.
- `HUD_DrawObjectiveMarkers`: `kind` is read behind `dx` and `dy`, not in front of them; that alone puts the two squares in the original order.
