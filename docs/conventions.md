# Conventions

## Names (config/symbols.txt)

One line per address: `address name kind conf source`. The source is the rest of the line.

| kind | meaning | Ghidra treatment |
|---|---|---|
| func | free function | global namespace |
| method | non-virtual member | class namespace, `__thiscall` |
| vfunc | virtual member (in a vtable) | class namespace, `__thiscall` |
| data | global variable or table | label |
| vtable | vtable (start, offset-to-top word) | label |

- Classes are the binary's own RTTI names (`CUnit`, `CBuilding`, `CEntity`, `MasterAI`, `Player`, `cHUD`,
  `CBaseMenu`, ...). A virtual function belongs to the **base-most** class whose vtable holds it (`tools/symtool.py
  rtti` enforces this), e.g. a slot shared by every entity class is a `CEntity::` (or `ISceneNode::`) method.
- Methods and free functions are PascalCase verbs. Script opcodes are `ScriptOp_<command>` with the command as the
  game's script compiler spells it. Free helpers of one subsystem share a prefix (`HUD_`, `Pathfinder_`,
  `Terrain_`, `Voice_`), which `config/modules.txt` uses to file them.
- Globals are `g_PascalCase`.
- In-game names everywhere: Heavy Tank, not Rhino; Tesla Coil; Sputnik, Prospector and Expander, not MCV; expansion point, not ore field.
- Destructors: where a class has a virtual destructor, the complete-object destructor is `Class::~Class` and the
  next vtable slot is `Class::DeletingDestructor`. When `~Class` only jumps to a separate body, that body is
  `Class::DestructBody`. Constructors are `Class::Class`, factories `Class::Create`.
- An override has the same name as the function it overrides, so one vtable slot has one name in every class.
- Entities: `Load` reads the level file (slot 0x80); `SaveState` / `LoadState` are the saved game (0x150 / 0x154).
- When two functions would get the same name, the later address gets `_<hex address>` appended.

### Real names

The iPhone version 1.0.6 still has the names of all its functions. 1,481 functions of 1.8.20 got their real name from it: the two
programs were matched by code, strings, calls and position, near-identical functions were told apart by their neighbours, and
the class tables (vtables) of both versions were lined up slot by slot, which also checks the names found by code. Doubtful pairs
were left out. In `config/symbols.txt` the source of such a name starts with `real name:`, with the parameters as
the original has them, and `was:` gives the name used before.

- Real names keep the original spelling, also the mistakes (`querry`, `atack`).
- 126 of them follow from the vtable alone: an override has the name of the function it overrides.
- Templates are written `CAutoVec_CBridgePtr` for `CAutoVec<CBridge*>`. Operators keep a name of ours.
- A class that was renamed between the two versions keeps its 1.8.20 name (`PCMPlayer`, not `PCMAudioChannel`).
- `matching/` still has many methods as free functions. There `Level::EndLevel` is `Level_EndLevel`;
  `tools/matching/maps/real_names.txt` says where each one is.
- A `func` with a class name is one of those: whether the original is static is not known.

### Confidence

- **C** - confirmed: the role was traced in the original code (the notes tag it `[C]`), or it is a structural
  fact (a vtable slot, an RTTI class).
- **I** - inferred from context: the notes tag it `[I]`, or the name comes from a comment in the test program,
  or the notes list several addresses and roles and the pairing is by order. Treat as a working name.
- `Class::vf_XX` - placement only: slot 0xXX of the class's vtable; the class is certain, the role is not traced.
- `source` keeps the evidence. `| alt: a, b` lists other names the evidence used for the same address.

## Types (config/types/*.tsv)

`struct offset type field conf note`, tab-separated. Special rows: `<Struct> size 0x...` gives the object size;
`enum:<Name> <value> <> <ENUMERATOR> conf note` adds an enum value.

- types: `int8 uint8 int16 uint16 int32 uint32 int64 uint64 float bool8 ptr`, `X*`, arrays `int32[4]`, and the
  engine value types `PVector3` (16.16 fixed x, y, z), `PAABB3`, `PMatrix3D` (3x4 16.16 fixed).
- A note `enum:Name` on an `int32` field gives the field that enum type in the headers.
- Classes are flattened: a derived class repeats its bases' fields (marked `(from CEntity)`), so every struct
  shows the full object. Polymorphic classes get `vptr` at offset 0, typed as `<Class>_vtbl *`; the vtable
  structs in `include/ra/vtables.h` name each slot after the base-most class's function in that slot.
- `tools/gen_headers.py` writes explicit padding, so every offset is exact; it turns a field that would be
  misaligned into a byte array, and keeps overlapping or unrepresentable readings as comments. `ApplyTypes.java`
  checks every field offset and struct size in Ghidra against the generator's table and reports any difference.

## Source files (src/)

Generated, never edited by hand. Each function block starts with:

```c
/* 0x0001dad0  CUnit::Update  [C] combat: movement.md s0 vt+0x08
 * 1872 bytes; called by CEntity::..., ... */
```

Files are chosen in this order (tools/split.py):

1. a class's methods -> `src/<module>/<Class>.c`, module from `config/modules.txt`;
2. a free function matching a prefix rule -> the rule's file;
3. a free function inside a `file:<lo>-<hi>` address run -> the file that rule names;
4. any other function between two functions of the same file goes to that file ("file by neighbours"): gcc
   emits each translation unit's functions contiguously, so this recovers most static helpers' home;
5. the rest -> `src/<module>/text_<first address>.c`, the module of its neighbours when they agree, else the
   address range's module.

`src/index.tsv` lists every function with its status (named / placed / unnamed) and file.

## Evidence used for the names

- the binary: C++ symbols of the engine library, Obj-C metadata, Itanium RTTI (class names, bases, vtables),
  the dyld bind table (pure virtual slots, typeinfo kinds);
- the real names in the iPhone version 1.0.6 (see above);
- notes on the file formats and rules, written while tracing the program, with [C] / [I] tags. They are not part of this repository. Comments such as
  `formats/ai.md s4.2`, `audit_callsites.md s3` or `script.cpp:1757` in `config/`, `src/` and `include/` name the place in those notes, or in the
  test program written along with them, that a name came from.
