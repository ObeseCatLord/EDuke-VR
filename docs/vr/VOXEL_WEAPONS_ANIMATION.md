# Held voxel weapons: how their parts move

## What Raze XR does (research)

Two different projects carry the name:

- **Team Beef's RazeXR** (the Quest build; the local `RazeXR` checkout): VR glue only, no weapon models. Its store
  listing says the team will return "once the underlying Raze engine has had additional support for scripting and
  3D weapon models": it draws the 2D HUD sprites on the controller.
- **RazeXR-PCVR** (GameOrDie007's PC VR fork; reference checkout `../RazeXR-PCVR`, read only): this is the one with
  voxel weapons, and the one meant here. How it works (`source/core/vr_weapons.cpp`,
  `wadsrc/static/vrweapons/filter/<game>/engine/*.def`):
  - `vr_weapons.def` puts one voxel per weapon on a private tile (Duke: knee, pistol, shotgun, chaingun, RPG,
    hand bomb, shrinker, devastator, trip bomb, freezer, expander ...), scaled per weapon.
  - `vr_weapon_animations.def` maps **HUD sprite tiles to posed voxel models** (`FrameToVoxel`): when the game
    draws HUD tile N the held voxel is swapped for the model posed for that frame. For Duke only the **pistol** has
    it: tiles 2524 / 2525 / 2526 (idle, the two fire frames) -> three posed models. Every other Duke weapon is one
    static voxel.
  - `vr_weapon_offsets.def` gives each weapon its placement in the hand (forward / right / up, yaw / pitch /
    roll), a pivot, a **shell casing ejection point and direction** (pistol, shotgun, chaingun) and
    `two_hand_compatible` (1 for every Duke weapon).
  - Its Duke models are Voxel Duke's and its animation frames are VRaze's (Domyoji), used there by permission and
    assembled on the user's machine. **Nothing of either is copied here**; only the behaviour is reproduced.

| Weapon | RazeXR-PCVR | This port |
| --- | --- | --- |
| pistol | 3 posed models for HUD 2524 / 2525 / 2526; casing point | slide, magazine and muzzle rise as moving parts keyed on the weapon counter (fire and the whole reload); casings leave the ejection port |
| shotgun | static; casing point | pump and fore grip run back and forward (10-16), muzzle rise; shells leave the ejection port |
| chaingun | static; casing point | the three barrels kick in turn; cases leave the receiver's right flank |
| RPG, shrinker, expander, devastator, freezer, trip bomb, pipe bomb | static | recoil / kick, pods, turning drum, hidden once thrown or placed (see below); rocket and crystals not separate parts yet |
| two-handed use | `two_hand_compatible` per weapon | every weapon: the off hand's support point per model (`tag_support`), `vr_twohand` |
| placement | per-weapon offsets and pivot in a def | the hand pose is solved per model from its grip (`solve_holds.py`), the muzzle axis is the shot ray |
| other games | per-game `filter/<game>` defs | A.W.O.L. through a HUD-tile map that names the model frame per HUD tile (same idea as `FrameToVoxel`) |

**Shell casings** (done): a recipe's `casing` mark becomes the model's `tag_casing`. The game still spawns and
moves SHELL / SHOTGUNSHELL at the body exactly as before (same on every peer, nothing new on the wire); the local
player's own fresh casings are *drawn* from the port, fly out of the side of the weapon the port is on, along the
weapon's heading, and ease back to the simulated height before they land (`G_XRShellSprite`, `updateCasingPort`
in `vr.cpp`; scenes `casings`, `mp-casings`: pistol, shotgun and chaingun, alone and on a dedicated server with a
bot). Other players' casings are still drawn where the game puts them.

**Which Duke weapons need more than the counter** (checked against `P_DisplayWeapon`): only the devastator,
whose two pods fire in turn on the same counters (`hbomb_hold_delay`). A recipe gives the second cycle with
`m.animate(part, keys, alt=True)`; the model then has `alt_NN` frames beside `fire_NN` and the game shows them
while the second pod fires (scene `devastator-pods`: frames 1-5 and 7-11 alternate). The shrinker's crystal
flickers on the clock and the freezer's nozzle picks random frames: both stay counter-keyed here.

This port shows what the HUD sprite frame shows in two ways:

- **Counter-keyed frames** (Duke and its add-ons): the model's MD3 frames are named after the weapon counter
  (`kickback_pic`): `rest`, `fire_NN`. The game shows the frame of the current counter, or the nearest earlier one
  the model has, so parts step exactly when the HUD sprite changes. A recipe gives each moving part
  (`Model.group` / a traced part's `group=`) its position per counter (`Model.animate`).
- **HUD-tile-keyed frames** (other games, whose scripts keep their own counters): a line of the pack's HUD-tile
  map names the model frame a HUD tile shows (`5153 30101 fire_02`), so the model follows the HUD tile on screen.
  A.W.O.L.'s map names the frame per tile (`recipes/awol/_gun.py`, non-overlapping ranges).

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
| devastator | 2510 idle, 2511 firing | the firing pod is pushed back on 1-5 as in the HUD (4, 12, 24, 12, 4 pixels), left pod = `fire_NN`, right pod = `alt_NN` |
| trip bomb | 2563-2565 (the hand) | hidden once placed (4-15) |
| freezer | 2548, 2550 | the front drum turns 36 degrees per counter (1-5, looping while fire is held) |
| Incinerator | 5138 idle, 5139 / 5140 fire | the flame shell pulses with the fire frames; pilot light at rest |
| Triple Poison Shooter | 2536 idle, 2537-2540 | each blowpipe jerks back in turn (3, 6, 9) |
| A.W.O.L. weapons | Beretta 5150-5195, MP5 5200-5266, SPAS-12 5280-5309 / 5320-5332, M4 5360-5388, AK-47 5410-5452, RPG-7 5500-5538, knife 5120-5141 | per HUD tile (the frame tables in each `recipes/awol/<gun>.py` docstring, from the CON's display states): slides, cocking / charging / bolt handles, pumps, magazines, the RPG-7's rocket; the knife none |

Still to do: bring back the magazine, rocket and crystals as moving parts of the traced models (a traced part can
be a `group`; they need a mask that separates them from the body in the sprite).
