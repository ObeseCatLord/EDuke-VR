# Crosshairs in VR: each game's own, on the gun's aim

Every supported game draws its own reticle art; VR shows that art, not a replacement, on the surface the weapon hand
points at (and, for akimbo guns, a second one on the off hand's aim). This page lists what each game draws, how VR
places it, and what the lab showed (2026-12-08).

## How VR places a game's crosshair

`vr.cpp`: `G_XRBeginCrosshair` / `G_XREndCrosshair` wrap the game's crosshair drawing (the engine's own crosshair and
everything a game draws in `EVENT_DISPLAYCROSSHAIR`) in a **crosshair segment**: the preceding HUD is flushed at its own
depth, the segment's 2D sprites are measured (`crosshairBounds`) and drawn as a quad in the world where the aim ray hits
(`OpenXR world crosshair`, from the weapon model's muzzle when one is held, else the hand's shot ray), anchored at the
logical screen centre (a mod's reticle drawn off-centre keeps its offset). Akimbo guns (`docs/vr/AKIMBO.md`) draw the
same segment again on the off hand's aim (`OpenXR akimbo crosshair`). A game that draws its reticle outside that event
names its tiles in its profile (`crosshair TILE... [scale N]`, `vrgame.txt`): those sprites are recorded while the HUD
is built and replayed inside the segment (`G_XRProfileCrosshairFilter` / `G_XRCrosshairReplay`).

So every state change a game makes **inside** its crosshair drawing (per-weapon art, spread marks, a lock-on variant,
hit markers, a colour change) shows on the VR crosshair as it happens, because VR draws whatever the game drew this
frame. World sprites a game uses as markers (Ion Fury's lock icons) are part of the 3D world and need nothing.

## Per game

| Game | What the game draws | Where (its scripts) | VR | Lab |
|---|---|---|---|---|
| Duke 3D (stock, Atomic, World Tour) | tile `CROSSHAIR` 2523, scaled by `crosshairscale` | engine (`G_DrawCrosshair`) | the segment, at the gun's aim | pistol, shotgun, shrinker: the 2523 mark at the aim point |
| Duke add-ons (Duke It Out in D.C., Nuclear Winter, Life's a Beach) | the stock crosshair | engine (their CONs add none) | as Duke | **not run** (their GRPs are not installed here) |
| Alien Armageddon 5.66 | per weapon: pistol dot / cross, spread marks for shotguns and automatics, zoom reticles, the hand icon when something is usable (`handicon`), all in `EVENT_DISPLAYCROSSHAIR` | `scripts/weapons_hud.CON` 2358-2800 | the segment; Duke's dual pistols: one crosshair per gun | pistol (cross), shotgun (two spread marks), dual pistols: the off hand's crosshair shows on its aim (`OpenXR akimbo crosshair`); the weapon hand's aimed through the rooftop's chain-link fence and is not visible in the capture (likely hidden behind the fence wires; not re-run) |
| Demon Throne 3.03 | the stock 2523 crosshair, hidden during cutscenes, help and some states; "headshot!" text on the revolver | `WGR2/WGR2HUD.CON` 62-110 | the segment; the gunslinger's revolvers: one per gun | revolvers (two crosshairs, one per hand, in one segment), weapon 2 |
| AMC Squad 5.2.2 | per weapon type: four-part spread crosshairs (tiles 13520-13557, 15101-15103) that open with spread, special-fire marks (3233), the hit indicator (13555), the laser sight (12285/12287), all in `EVENT_DISPLAYCROSSHAIR` | `CODE/DISPLAY/CROSSHAIR.CON` 4-360 | the segment; akimbo pistols: one per gun | weapon 2 (spread crosshair), Micky's akimbo pistols (both crosshairs) |
| A.W.O.L. 1.3 | two marks of tile 5627 that spread with the weapon, drawn in `EVENT_DISPLAYWEAPON` (its 2523 is empty) | `data/awol_weapons.con` 2031-2052 | profile `crosshair 5627 scale 3`: recorded and replayed in the segment | pistol: both marks around the aim point (`OpenXR profile crosshair: recorded=… replayed=… lost=0`) |
| Ion Fury | tile 2523 (shaded/red when a shot hits), the ammo ring sized by the clip (`DrawTile640x480Screen_Windowed`); **while fanning** (`weapon1_alt >= 11`) a red spinning fan crosshair that grows and fades with the lock window (`draw_pistol_alt_cross`); lock markers are world sprites `A_TARGET_ICON` (6801) spawned by each locked enemy | `scripts/player.con` 2484-2665, `enemies.con` 1998-2010 | the segment, so the fan crosshair appears and goes with the game's own state; the lock icons are in the world | Loverboy (white), fan up (red fan crosshair), locked (red; the lock icon over the locked cultist in the world: `xh-fury-locked-full`, both cultists in `fury-fan.json`'s capture), during the volley (back to white); two Penetrators with the Fury models: one crosshair per gun (a second run; the first run's capture showed one); with `vr_models 0` the capture showed one Penetrator and one crosshair (the second gun was not up in that capture) |

Ion Fury in co-op: the client's HUD draws from its own copy of the fan globals, and a client runs no script for its own
player. The server now sends each client its fan globals every tic while it holds the Loverboy (`PACKET_VR_FANSTATE`,
`docs/vr/FANNING.md`), so the fanning hand and the fan crosshair show in co-op too. The lock icons are world sprites
and reach clients with the world.

## Gaps found and what changed

- Ion Fury co-op: no fan crosshair or fanning hand on the client (above): fixed by the fan state packet (co-op capture:
  the red fan crosshair on the client while the fan is up).
- Akimbo, unresolved: per-hand crosshairs are confirmed in captures for Demon Throne and AMC Squad (sprite cards) and Ion
  Fury (models, second run); Alien Armageddon's dual pistols (models) showed only the off hand's crosshair, and the AA
  run was not repeated with `vr_models 0` or against a plain wall, so whether the weapon hand's reticle is hidden by the
  fence or missing is open.
- Nothing else needed code: every game draws its reticle in `EVENT_DISPLAYCROSSHAIR` (VR's segment) except A.W.O.L.,
  whose profile already replays its tiles.
- Not covered (not crosshairs in the game's sense): full-screen scope overlays (AMC's `scope`, AA's zoom vignettes) are
  drawn as HUD, not at the aim point; the native crosshair is small in the lab's 640x400 eyes (the game's own
  `crosshairscale` applies).

## Lab method

`xr_crosshair PREFIX` (console request) writes the eye images just before and after the next frame's crosshair segment;
`tools/vr/crosshair_diff.py DIR PREFIX... --sheet OUT.png` boxes what changed (the reticle as VR placed it) and makes a
sheet of crops. Scenes `tools/vr/scenes/xhair-{duke,aa,dt,amc,awol,fury}.json`; sheets in `work/xhair/` (not in git).
Runs: Duke with the World Tour GRP; AA via `--aa`; DT `--game`; AMC with `eduke32-xr-amc --game-link --level 1,4`;
A.W.O.L. `--game-link`; Ion Fury `--game --fury-build` (its own voxel weapon models built from fury.grp). All with
`--pack voxel --cvar r_precache=0`, one at a time under the shared lab lock.

Observed in passing (not a crosshair issue, not changed here): in the first Ion Fury akimbo capture with the Fury
models, a third Penetrator model appears right of centre besides the two in the hands (akimbo + vr-fury-models
together; see the merge notes in the report).
