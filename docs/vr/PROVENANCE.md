# Pinned sources

- [EDuke32 archive](https://dukeworld.com/eduke32/synthesis/latest/eduke32_src_20260807-10669-ec5824db8.tar.xz): r10669, ec5824db8; SHA256 `f292e2c69f7f3453dd145d19ce1c114bd7136a8a9cf5b9b6641525fd53fa56c5`. Imported intact as Git commit `72120ae` before changes.
- [RazeXR](https://github.com/Team-Beef-Studios/RazeXR): `caa96be6d80f2ab74fce4b945d54eeda39c3fc20`; cloned with Git history. Current branch removes its Raze engine integration in `b9fb2bf`; examine the parent of that commit for historical engine reference.

New runtime code follows the OpenXR API and RazeXR's session/two-layer swapchain concepts. Direct source reuse, if introduced, must retain each original file's notices. EDuke32 includes GPLv2 code and the separate Build source license; see package/common/gpl-2.0.txt and package/common/buildlic.txt. Historical Raze files also have individual BSD/LGPL notices. Keep those distinctions when preparing a release. No proprietary GRP, map, texture, CON or audio data belongs in this repository.


Controller integration follows the pinned RazeXR
`Projects/Android/jni/RazeXR/OpenXrInput.cpp` action/subaction/space concepts and
`VrInputDefault.cpp` native-game mapping approach. The new backend checks action
activity/focus and keeps EDuke32 controls/networking authoritative. No Raze game
renderer or input protocol was transplanted.

The test-only native remote-device layout is based on Monado's
`src/xrt/drivers/remote/r_interface.h` (`mndrmt3`, BSL-1.0); no Monado source file
is copied. `smoke_action_lifecycle.py` uses the installed libmonado public API
from `/usr/include/monado/monado.h`. Runtime tests use isolated configuration and
runtime directories. Test profiles reference the user's owned GRP read-only.

Primary API references:
[xrSyncActions](https://registry.khronos.org/OpenXR/specs/1.1/man/html/xrSyncActions.html),
[xrSuggestInteractionProfileBindings](https://registry.khronos.org/OpenXR/specs/1.1/man/html/xrSuggestInteractionProfileBindings.html),
[xrGetActionStateBoolean](https://registry.khronos.org/OpenXR/specs/1.1/man/html/xrGetActionStateBoolean.html).


Tracked-orientation investigation also inspected RazeXR engine history at
`e243dda6690b703146293437a13fcc71c5f3a80a` (parent of the engine-removal commit).
`Projects/Android/jni/Raze/source/games/duke/src/player_d.cpp:1000` temporarily
replaces/restores the player struct in `shoot_d_override` using local controller
position/angle data from `VrInputDefault.cpp`. That mechanism alone does not
replicate authoritative remote aim in EDuke32. The new orientation adapter feeds
native angle updates and existing absolute player-update fields instead; it
copies no Raze renderer or temporary player-struct shot override. Independent
hand-origin authority is now an original negotiated native RPG adapter; other weapon families remain required.


### Native weapon presentation reference

At RazeXR historical `e243dda6690b703146293437a13fcc71c5f3a80a`,
`source/core/rendering/hw_entrypoint.cpp::RenderViewpoint` submits native weapon
`twodpsp` separately, and `source/common/rendering/hwrenderer/data/hw_vrmodes.cpp`
defines player-sprite projection. This supports retaining native ART rather than
transplanting the Raze scene renderer. EDuke's controller card instead uses the
already-owned OpenXR aim pose, exact located views and its existing multiview UI
program/texture. The new adapter is original code under the repository's VR
license; it copies no game art or Raze renderer implementation.

### Hand-origin authority

RazeXR's historical local shot override informed the required physical offset,
but its temporary local player replacement was not copied. EDuke's new
`vrshoot` module and optional movement-update capability are original code,
keeping native server simulation/CON and actual sector resolution. Test maps
and observation wrappers are original fixtures; owned GAME.CON/ART are read
from the caller's GRP, never redistributed. The native player-sprite binding
and sparse inventory-index fixes address failures reproduced in this pinned
EDuke baseline, independently of OpenXR linkage.

The hitscan extension is original native adapter code. It reuses EDuke's own
prefire, random sampling, CON events, impact and damage paths. The finite spread
mapping was refined by the verified Astra design review; it is explicitly a
physical pitched-ray interpretation. Initial actor-field completeness and byte
readiness-counter fixes address reproduced native networking failures without
copying a Raze protocol or adding a second simulation. Owned GAME.CON was read
locally to verify native grow's health threshold; no proprietary script is
redistributed with these test wrappers.

Freezer/shrinker support is original adapter code at EDuke32's existing native
projectile boundary. Native bounce/freeze/shrink/ammo/ownership/CON/actor policies
remain the implementation. The pure vertical backoff repair is a narrow native
zero-horizontal-speed correction demonstrated against retained before evidence.
Test wrappers include the caller's owned GAME.CON locally; they redistribute no
proprietary game scripts/assets. No new RazeXR source is copied in this slice.

The world-space reticle is original adapter code using EDuke32 hitscan,
rotatesprite scaling, native ART/crosshair controls and actual Polymost camera
matrices. It extends the existing native-segment multiview draw with depth
testing, without copying another renderer or adding a network simulation.
The private-window test flag changes only explicitly opted-in test processes;
ordinary native window/input/gamma behavior remains on its existing branches.


The PvP checkpoint reuses native pistol damage, frag/death accounting, GAME.CON
respawn and ENet. A one-offset native spawn-packet correction preserves its
existing size/receiver. New test wrappers initialize controlled positions and
weapons, then observe native state; they include the caller's owned GAME.CON
without redistributing it. Late stereo images reuse the existing acquired
projection/HUD frame. No RazeXR source was copied for this checkpoint.

## "Voxel (original)" model set

Built by `package/vr/build_original_voxel_pack.py` from the recipes in `package/vr/voxelpack/recipes`: this
project's own code and parts. It never contains Voxel Duke data (`make_release.py` refuses a set that does).
Three kinds of third-party-derived content can be in a built set, both recorded by the builder and listed by the
release tooling:

- **Alien Armageddon voxel pieces**: AA weapon recipes that call `m.aa(...)` cut pieces from Alien Armageddon
  5.66's own voxels when the set is built with `--aa DIR`. The release lists those models in
  `duke-vr-assets/voxel-original/AA-VOXELS.txt`.
- **Demon Throne voxels**: Demon Throne recipes built with `--dt DIR` use the mod's own KVX models
  (`WGR2/michaelvoxels`, records `uses_game_voxels`). Demon Throne is a free mod like Alien Armageddon, so
  `release_gate.FREE_GAME_VOXELS = ('dt',)` lets them ship; the release lists them in
  `duke-vr-assets/voxel-original/GAME-VOXELS.txt`. Every other game's voxels (Ion Fury's) are refused.
- **Traced pickup sprites**: a recipe that calls `m.trace(tile, ...)` takes its side from the game's pickup sprite
  (every sprite pixel becomes the surface voxel at its place, with its colour), read from the release builder's
  own game data (`make_release.py --game-data DIR`, default `~/.config/eduke32`: `DUKE3D.GRP` and, for the
  add-on reskins, `vacation.grp`). **By the user's decision the set shipped in releases is built this way**, so it
  contains art derived from Duke Nukem 3D's (and the add-ons') pickup sprites; the models are listed in
  `duke-vr-assets/voxel-original/SPRITE-TRACED.txt` and in `pack.json` (`sprite_traced`). The repository itself
  holds no game art: recipes name tile numbers and hand-set cross-sections. `make_release.py --hand-modelled`
  builds the recipes' hand-modelled fallbacks instead (no sprite-derived art, lower fidelity).
