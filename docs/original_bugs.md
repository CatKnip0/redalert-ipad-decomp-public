# Bugs and quirks of the original

Found while rebuilding the game. "Matches" means that the function is byte-identical in `matching/`, so what it does is proven. What was meant instead is a
reading of the code.

## In play

- **A power plant captured by the computer gives it nothing.** Offline, `CBuilding::ChangeAllegiance` adds the plant's power for the computer in online games
  only. When that plant is later lost, sold or recaptured, its 200 are taken off the computer's supply all the same. Both functions match.
- **A script orders a group to attack one target, and only the first unit goes.** `ScriptInstructions::ExecSetGroupAction` (matches) overwrites the target's
  id with the slot of the entity it found (0x65f70 to 0x65f84). The second unit then searches with a slot number, finds nothing and goes on guard, as do all
  after it. The shipped scripts use this for Engineers only, nearly always one at a time.
- **Units under a new building.** `CBuilding::ScatterUnitsFromFootprint` (0xa5f0, matches) moves units away that stand within half the building's width in x and
  half its *height* in z (`max.y - min.y`). For a flat building a unit at its front or back edge stays where it is.
- **A new unit when the exit is crowded.** When all nine rings around the rally point are taken, `CBuilding::GetPositionNearRallyPoint` (0x8d60, matches) picks a
  random place but forgets the fixed-point shift (`mla` at 0x9004 and 0x9084). The offset is a few 65536ths, so the unit goes to the rally point itself.
- **The computer never uses `MasterAI::UseSW`.** Nothing calls this super weapon routine.
- **The computer's counter-attack switch** (script command 0x7f) is used by no shipped script.
- **Guarding units and garrisons.** `Unit_AI_Guard` has no test for units inside a building when it helps a friend.

## Frame rate

`startAppWithOptions` (0x3398) sets the frame timer to 1/60 s, and every tick runs one whole frame (`runFrame`, matches), so the game aims at 60 frames a second.
But `UpdateAttachedMeshes` (0x21b84, matches) moves an attached effect on by a fixed 30 ms per drawn frame, which is right only near 33 frames a second. The
authors probably saw about 30 in practice. It matters for what counts frames: the turning of bodies and turrets offline (`UpdateOrientation`,
`UpdateTurretOrientation`) and the wait of 100 frames between two searches for a target.

## In the drawing and the program

- `CEntity::UpdateTurretPitch` (0x11c70, matches) overshoots a barrel's target by the last gap for one frame and then comes back.
- `Sprite_DrawFrameModuleScaledFlipped` (0x81c78) combines the flip flags twice, so a plain mirror cancels itself: the module moves to the
  mirrored place, but its picture is not mirrored. Only `MenuButton` draws this way.
- `MenuManager::PushScreen` (matches): with 31 screens on the stack it means to drop the oldest 16 but moves `top - 16` bytes, not entries.
- `GameButtonCustom::Clone` (matches) calls itself for ever.
- `CMeshKeyFrame::RenderBlendFrame` and `CMeshKeyFrame_3DS::RenderFrame` (both match): the environment colour is passed as an address to the
  call that takes a number (0xbce14, not the array call 0xbcd38). Nothing to see: the colour meant is black, which is also the default.
- `SDKUtils::setLeadingSpacing` (0x7e19c): the lower limit for negative spacing joins two sizes with AND where a sum is probably meant.
- `MasterAI::EvaluateDanger` (matches): "near" is 360 and 180 as raw 16.16 numbers, a few thousandths of a unit, so in practice only the unit
  that was hit answers.
- `SDKGraphics::DrawRegion` (0x77b78, matches): a fault of Apple's compiler. For `max(left, 0) - u` with the result in the register of `u` its
  pattern `*minmax_arithsi` leaves out the second instruction, right for `u - max(..)` but not here. A negative `u` is therefore not cut off:
  `x += u; w -= u`. The part for `v` uses another register and is right. Whether the game ever passes a negative `u` was not looked at.
