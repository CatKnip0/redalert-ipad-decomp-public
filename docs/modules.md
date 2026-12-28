# Module map

`config/modules.txt` is the source; this page explains the directories. Address ranges are approximate: gcc
emits translation units in link order, so neighbouring code usually belongs together.

| src/ directory | contents | main classes / prefixes | rough address range |
|---|---|---|---|
| app | app object and game state machine, options | `CRedAlert3`, `Game_`, `Options_` | 0x02000.., 0x6c000-0x72000 |
| app/sdk | the J2ME-style SDK layer the game was ported onto | `SDKMIDlet`, `SDKCanvas`, `SDKGraphics`, `SDKTextRenderer`, `VpadDesigner` | 0x75000-0x7f000 |
| game/entity | the object hierarchy: `ISceneNode` -> `CEntity` -> `CBuilding`, `CUnit`, `CSWeapon`, `CDecorator` -> `CGarrison`, `CBridge`, `CControlBridge`, `CAnimDecorator`, `CExpansionPoint` | | 0x06000-0x1f400 |
| game/move | pathfinding, collision, orders | `cCollisionManager`, `CPriorityQueue`, `Pathfinder_`, `Order_` | 0x5c000-0x5e000, 0x83000-0x85000 |
| game/ai | computer player | `Player`, `MasterAI` | 0x59000-0x5c000, 0x91000 |
| game/script | mission script VM and its opcodes | `ScriptOp_*`, `Script_` | 0x5e000-0x64000 |
| game/economy | production, refunds | `Production*` | |
| game/level | level info, level store (saves), world | `CLevelInfo`, `CLevelStore` | 0x56000-0x58000, 0xa6000-0xab000 |
| game/util | containers and fixed-point helpers | `CAutoVec<T>`, `cStrHash`, `Vec16_`, `Matrix_` | |
| hud | in-game HUD, selection, touch input, text | `cHUD*`, `cHudMsg`, `CTextManager`, `HUD_`, `Selection_`, `Touch_` | 0x20000-0x36000 |
| menu | front-end menus and widgets | `CBaseMenu` and its subclasses, `MenuManager` | 0x92000-0xa6000 |
| render | camera, terrain, scene, particles, meshes, sprites | `CCamera`, `CTerrain*`, `CSceneManager`, `CParticle*`, `CMeshKeyFrame*` | 0x03000-0x06000, 0x64000-0x6a000, 0x72000-0x75000, 0x85000-0x90000 |
| audio | mixer, channels, music, voices | `AudioDevice`, `PCMPlayer`, `VBRFile`, `MP3Player`, `Voice_` | 0x6a000-0x6c000, 0xa0000-0xa3000 |
| net | multiplayer (Wi-Fi / Bluetooth) | `GAPI::*`, `GameClient`, `GameServer`, `OnlinePlayer` | 0xab000-0xb5000 |
| engine | EA's portable engine library, shipped with symbols | `P*` classes, `GLES` | 0xb5000-0xcf000, mixed with the libraries and Obj-C |
| lib | third-party code | TinyXML, SBJson, zlib 1.2.3 | 0xc4000-0xd4000 |
| ios | Obj-C app shell and EA online services | `iFuseAppDelegate`, `EAGLView`, `EAMTX_*`, `DMG*`, framework call stubs | 0x02000-0x03000, 0xc8000-0xca000, 0xd4000-0xe0800 |
