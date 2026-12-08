# Serious Sam: The Build Engine Encounter in VR

Bruno Lombard's total conversion of Duke Nukem 3D ("public test version 2026", built for EDuke32 r10669, the same base
as this port). EDuke VR ships **none** of its files (it is strictly non-commercial and holds third-party game art): the
launchers run the player's own installed copy, and `package/vr/release_gate.py` refuses a release holding its scripts,
DEF, maps or launch file. Everything below was read from the install (`SERIOUSTC/`, read-only) and tested in the
GPU-safe software-XR lab only.

## What the mod is

- **Layout.** No GRP of its own: loose `GAME.CON`, `USER.CON`, `DEFS.CON`, `TILES000-053.ART` and maps in the folder,
  `DATA/` with `EDUKE.CON`, `SS3DCONS/*.CON` (52 script files), `ss3ddefs.def` (4079 lines), `MUSIC/`, `SOUND/`,
  `TILES/` (5900 PNG hightiles). `PLAY_TC.BAT`: `eduke32 -jDATA -hss3ddefs.def -nosetup` from the folder. It needs
  **Duke 3D Atomic 1.5's `DUKE3D.GRP`**, which its setup (`README/1_FOREWORD_&_SETUP.pdf`) says to copy into the folder.
  On the Steam World Tour GRP it may work (the PDF is unsure); the lab used Atomic 1.5.
- **Game type.** Duke (the GRP is Duke's), so grpscan cannot tell it apart. The engine now knows it by
  `DATA/SS3DCONS/SS3DVARS.CON` (`g_dukeConversion`, `common.cpp`, logged "Total conversion on Duke's data").
- **Windows-cased paths.** Its scripts include `DATA/SS3DCONS/WEAPHUD.CON` (file `WEAPHUD.con`), `STEPS.CON`,
  `DUKEBOSS.CON`; its DEF names `TILES/tiles000/...` for `Tiles000`, `models/` for `Models/` and
  `DUMMYPLAYER\DUMMYPLAYER_7827.PNG` (a backslash). On Linux the CON did not compile (10 errors, then a crash).
  `findfrompath` (`source/build/src/vfs.cpp`) now tries each path component in any case, with `\` as a separator too,
  after every exact try failed (non-Windows only; directory listings cached). After it: 0 "not found" lines, 0 CON errors.
- **Levels.** Volume 0 "START GAME" (intro maps INTRO1-3 with NETRICSA's introduction, then the campaign), volume 1
  "CUSTOM GAME" (the campaign from Temple of Hatshepsut, `-v2 -l1`), volume 6 Duke's own episodes (USER.CON 241-292).
- **Multiplayer:** not supported by the mod (single-player scripts, global gamevars everywhere; nothing about it in
  its manual). Not done.

### No 3D weapon or hand models

The request assumed the mod has its own 3D weapon/hand models. **It has none.** All 106 `model` blocks of
`ss3ddefs.def` are level props (Egyptian statues and torches, palms, the Sirian spaceship, crates, the computer, the
Waster, hanging corpses...; tiles 3456-3974, 7192-7193, 7744-10448); the 28 `.ms3d` / 97 `.qc` / 3 `.mdl` files are
those props' sources and the HUD head (`Tiles042/HUDHEAD/Head.mdl`). None of the weapon tiles is in a model block. Every
first-person weapon is **2D HUD art** in its ART files (1024-px-wide frames, e.g. the Schofield 6393-6411, the two
Schofields 6479-6508, the pump shotgun 6412+, the kick 7416-7428), drawn by its own `EVENT_DISPLAYWEAPON`
(`WEAPHUD.con` 1804-2030) with `rotatesprite`; the manual credits Doom mods' Serious Sam weapon sprites. Sam's gloved
hands are part of those frames.

So, as asked ("its own models ... instead of any new models being made"), no models were made: in VR each weapon is
**the TC's own HUD art on a card in the hand** (the port's sprite path, `vr_models` has nothing to switch), which keeps
its own animation frames (firing, reload, the kick) and Sam's hands. The Duke model sets are left out (the engine
suppresses them for this game: "VR model pack ... has no overlay for this game"), so neither Duke's hands nor Duke's
models appear, whatever set is chosen. The solid-pickup fallback (`vr_fatsprites`) needs a model set's hand rig, so it
does not apply here. There are no sights to line up and no scope to picture-in-picture (the RAPTOR's zoom is a
full-screen 2D overlay, below). The fast model viewer has nothing to load for this mod (no models), so no `ss:` set was
added to it.

## Weapons (slots, keys, variants)

`WEAPHUD.con` 1804-2030 (display), `WEAPDISPL.CON` 2400-2684 (timings, projectiles), `SS3DDEFS.CON` 2960-2981 (key
names). Several Serious Sam weapons share a Duke slot; pressing the slot's key again toggles the variant (a gamevar).

| Key | Slot | Weapon | Fires | Variant var |
|---|---|---|---|---|
| 1 | 0 KNEE | Serious sneaker kick | KNEE | — |
| 2 | 1 PISTOL | Schofield .45 / **two Schofields** | SHOTSPARK1 (native hitscan) | DBPISTOLSSELECTED |
| 3 | 2 SHOTGUN | pump shotgun / double barrel coach gun | SHOTGUN x8 / x24 | DBSHOTGUNSELECTED |
| 4 | 3 CHAINGUN | Thompson / XM214 minigun | CHAINGUN | MINIGUNSELECTED |
| 5 | 4 RPG | XPML21 rocket launcher | RPG | — |
| 6 | 5 HANDBOMB (10 detonator) | Serious Bomb | thrown, then detonated (screen-wide blast) | — |
| 7 | 6 SHRINKER / 11 GROW | XL2 lasergun / RAPTOR sniper (key 7 toggles, as Duke's) | SSGREENLASER / SSRAPTORGUNBULLET | — |
| 8 | 7 DEVISTATOR | XOP flamethrower | SSFLAMEGUNPROJ | — |
| 9 | 8 TRIPBOMB | Nharre's Nightmare (secret) | NHARRE_PROJ | — |
| 0 | 9 FREEZE | SBC cannon / plasma thrower | SBCPROJ / GABBAPLASMA | SBCCANNONSELECTED |

There is **no knife** in this TC: its only melee weapon is the kick (slot 0) and the quick kick (its own HD art
7416-7428).

## What VR does with it

All in `package/vr/games/serioustc/vrgame.txt` (comments cite the CON) unless noted.

- **Weapons in the hand.** The TC's own HUD frames on a card in the weapon hand (see above); shots leave the hand: the
  native hitscans (Schofields, shotguns, Thompson, minigun) as for Duke, and its custom projectiles (lasergun,
  flamethrower, cannon, plasma, sniper, Nharre) now too (`G_VRCustomHandShots`, `vrshoot.cpp`: a Duke-data conversion
  counts as a total conversion).
- **Akimbo Schofields** (`akimbo 1 script when DBPISTOLSSELECTED 1 pair 6479-6508`): Fire fires the right revolver as
  the engine's shot (FireDelay 2) and the left one as the script's `shootvar WEAPON1_SHOOTS` at kickback 11
  (`GAME.CON` 5738-5752); the HUD frames show both guns in one image, and frame 6480 flashes the right gun, 6485 the
  left one, so the script's shot is the left gun's. Each revolver is cut out of the frame into its own card in its
  own hand, each fires from its own hand along that hand's aim, each has its own crosshair, and the left trigger fires
  too (docs/vr/AKIMBO.md). Only this weapon is paired (the double-barrel shotgun is one gun).
- **Weapon wheel:** every weapon with the TC's own pictures (its "weapon icons" HUD mode tiles; for the variants it
  has none for, its pickup sprites' side view). Variants use `is VAR V owned GOTxxx 1`: the wheel presses the slot's key
  until the variant is in hand.
- **Gadget wheel:** the Serious artifacts are Duke's inventory slots under their stock keys: health (FIRSTAID / MedKit),
  Serious speed (STEROIDS), Holosam (HOLODUKE), Serious wings (JETPACK), Serious eyes (HEATSENSOR / NightVision); plus a
  slice for the Sam head HUD toggle (`Holster_Weapon`).
- **Controls.** Left X (Index: left A) opens NETRICSA (`Look_Up`, EVENT_LOOKUP), left Y closes it (`Look_Down`),
  right stick click is the RAPTOR zoom / flashlight (`TurnAround`, EVENT_TURNAROUND). Previous/next weapon leave X/Y
  (the wheel has every weapon). Everything else is the usual VR mapping (trigger fire, left grip Open, A jump, B crouch,
  left trigger quick kick, right stick down flick quick kick).
- **Kick:** slot 0 stays a kick on the trigger (the default without a `melee` line): the TC's kick is a leg, there is
  nothing to swing. The quick kick is unchanged.
- **Serious Bomb:** WorksLike HANDBOMB, so with VR Setup > Melee: Swing it is thrown from the hand (hold the trigger,
  swing, release), as Duke's pipe bomb; it then goes off as the TC scripts it.
- **NETRICSA** (its in-game data menu, `NETTIE.CON` 2402-2470 `menucode`) is a key-driven list: Move_Forward /
  Move_Backward (or a look up / down, the TC's mouse navigation) move the highlight one entry per press, Open chooses.
  New profile line `list UP DOWN SELECT when ...` (`vr.cpp`): while it is up, the panel floats in front, the menu laser
  shows on it, **moving the beam up or down steps through the entries** (one step per 6 % of the panel's height, as the
  mouse does on a flat screen; it is relative, not "point at the entry"), the **trigger chooses**, a left-stick flick
  steps too, and head look / turning are zeroed (otherwise every head nod moved the highlight). The intro's avatar
  choice (NETTIEINTROPROFILVAR) is the same list.
- **Screens:** NETRICSA, the avatar choice, its camera cutscenes (`camerasprite`), the secret ending message and the
  D-6.GRO "cursed" screens float in front (`screen when ...`).
- **Crosshair:** the engine's own (2523, the TC only hides it in some states: `EVENT_DISPLAYCROSSHAIR`,
  `WEAPHUD.con` 4641), so VR's crosshair segment places it at the aim; two with the Schofields.
- **Wrist HUD:** the TC uses the native status bar numbers, which VR's wrist HUD already splits onto the wrists
  (health/armour left, ammo right).
- **Intro movie and cutscenes:** `LOGO.ivf` is EDuke32's own startup movie (played when present), which the usual VR
  movie skip covers. The TC's in-game camera scenes (DukePlus cameras, `DPEFFECT.CON` 63-97) with ZVEL 0 skip on Use
  (`ifhitspace`): the left grip. The story intro (volume 0, INTRO1-3) cannot be skipped by the TC's own design (its
  to-do list); "CUSTOM GAME" starts at the first level.
- **Model set selection:** no Duke set loads on this game (engine, `G_LoadVRPack`), whatever VR Setup / `--pack` says.
- **Launchers:** `eduke32-vr-play --game SERIOUSTC [--grp DUKE3D.GRP]` (finds `DUKE3D.GRP` in the TC folder first),
  `play-game.sh` / `.bat SERIOUSTC [vr|desktop]` (the TC's `DUKE3D.GRP`, else the bundled / installed one). Both add
  the folder and `DATA/` and `-h ss3ddefs.def`, like `PLAY_TC.BAT`.

## Lab results

RESULTS

## Not done / not working

NOTDONE

## Merge notes

MERGE
