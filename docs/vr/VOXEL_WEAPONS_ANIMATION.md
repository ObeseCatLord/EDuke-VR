# Held voxel weapons: how their parts move

## What Raze XR does (research)

The local `RazeXR` checkout (Team Beef's `RazeXR`, the VR glue only: `VrInputDefault.cpp`, `VrCommon.h`,
`RazeXR_OpenXR.cpp`, a launcher zip with box art) holds no weapon models and no model definitions. Its store
listing says the developers "plan to return to RazeXR once the underlying Raze engine has had additional
support for scripting and 3D weapon models added": Raze XR draws the game's own 2D weapon sprites on the
controller, so its weapons "animate" simply because the HUD sprite frames change. (The voxel weapons seen with
it are Voxel Duke's pickup voxels loaded as a mod; they are static.) So there is no part-animation scheme to
copy; what carries over is the principle: **the held weapon shows what the HUD sprite frame shows**.

This port does that in two ways:

- **Counter-keyed frames** (Duke and its add-ons): the model's MD3 frames are named after the weapon counter
  (`kickback_pic`): `rest`, `fire_NN`. The game shows the frame of the current counter, or the nearest earlier one
  the model has, so parts step exactly when the HUD sprite changes. A recipe gives each moving part
  (`Model.group` / a traced part's `group=`) its position per counter (`Model.animate`).
- **HUD-tile-keyed frames** (other games, whose scripts keep their own counters): a line of the pack's HUD-tile
  map names the model frame a HUD tile shows (`5153 30101 fire_02`), so the model follows the HUD tile on screen.
  A.W.O.L.'s map currently names `rest` for every tile (no moving parts yet).

## Per weapon (counters from `v6-original/metadata/animation_mapping.json` and the game's weapon code)

| Weapon | HUD frames | Moving parts in the traced model |
| --- | --- | --- |
| pistol | 2524 idle, 2525 / 2526 fire, 2528-2531 reload | slide: back on 1-2 (shot on 2), forward by 4; held back through the reload (6-21), released on 22; the whole gun's muzzle rises on 2-3. The magazine (the core of the grip) drops out on 6-10 and a new one goes in on 14-19. |
| shotgun | 2613 idle, 2614 / 2615 fire, 2616-2619 pump | pump and fore grip: back on 10-12, forward on 14-16; muzzle rise on 4-7 |
| chaingun | 2536 idle, 2537-2540 barrels | the three barrels kick back in turn with the shots on 3, 6 and 9 |
| RPG | 2544 idle, 2545 / 2546 fire | the launcher recoils on 4-10. No separate rocket in the traced model (the fallback hides its rocket nose on 4-14). |
| pipe bomb | 2573 / 2574 | hidden once thrown (12-19) |
| shrinker | 2556 / 2557, crystal 2558-2561 | kick on 10-12. No separate crystal in the traced model (the fallback pulses it on 1-12). |
| expander | 2554 / 2555 | kick on 3-5 |
| devastator | 2510 idle, 2511 firing | the left pod kicks on 2-4, the right on 3-5 |
| trip bomb | 2563-2565 (the hand) | hidden once placed (4-15) |
| freezer | 2548, 2550 | the front drum turns 36 degrees per counter (1-5, looping while fire is held) |
| Incinerator | 5138 idle, 5139 / 5140 fire | the flame shell pulses with the fire frames; pilot light at rest |
| Triple Poison Shooter | 2536 idle, 2537-2540 | each blowpipe jerks back in turn (3, 6, 9) |
| A.W.O.L. weapons | Beretta 5150-5195, MP5 5200-5236, SPAS-12 5280 / 5300 / 5320-5332, M4 5360-5388, AK-47 5410-5452, RPG-7 5500-5538, knife 5120-5141 | none yet: every tile shows `rest` |

Still to do: bring back the magazine, rocket and crystals as moving parts of the traced models (a traced part can
be a `group`; they need a mask that separates them from the body in the sprite), and name frames for A.W.O.L.'s
fire and reload tiles.
