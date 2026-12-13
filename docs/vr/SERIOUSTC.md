# Serious Sam: The Build Engine Encounter in VR

Bruno Lombard's total conversion of Duke Nukem 3D ("public test version 2026", built for EDuke32 r10669, the same base
as this port). EDuke VR ships **none** of its files (it is strictly non-commercial and holds third-party game art): the
launchers run the player's own installed copy, and `package/vr/release_gate.py` refuses a release holding its scripts,
DEF, maps or launch file.

## Co-op in v1.0.2

Use matching v1.0.2 builds, the same 2026 TC files and an Atomic 1.5 DUKE3D.GRP in
each SERIOUSTC directory. The SeriousTC handshake rejects older clients and plain Duke.
Everyone starts at Temple of Hatshepsut (E1L4), skipping the three scripted introductions.
Start the dedicated game from the SERIOUSTC directory using your platform's engine binary.

```sh
/path/to/eduke32-vr -usecwd -nosetup -noautoload -nologo -dedicated -port 26556 -c2 -v1 -l4 -s2 -j DATA -h ss3ddefs.def
```

Join from the release folder. Replace HOST with the server address and use desktop in place of vr for a flat client.

```sh
./play-game.sh "/path/to/SERIOUSTC" vr -connect HOST:26556
```

```bat
play-game.bat "C:\Games\SERIOUSTC" vr -connect HOST:26556
```

The server shares pickups by default. Set `mp_shareweapons 0` on the server for individual pickups.
Each player chooses their own variant. NETRICSA unlocks follow that player's inventory and discoveries.
Menu navigation and zoom remain personal. Server snapshots include boss references, health bar switches
and selected encounter flags. The TC uses the regular world snapshot for actor positions and health.
Maps with one start keep the first player on the original trigger and use nearby clear floor when available.
In a confined space the original start remains the fallback.

For a software XR regression run, use `tools/vr/smoke_xr_scene.py` with `--game SERIOUSTC`,
`--grp DUKE3D.GRP --level 1,4 --server 27933 --bots 1 --cvar r_precache=0` and
`tools/vr/scenes/mp-serioustc.json`. This exercises separate pickups, transfer to Sand Canyon,
shared ownership with full ammo, per-player NETRICSA data, a synthetic boss reference and VR respawn.
Run `mp-serioustc-dunes.json` at `--level 1,7` to check camera release on both peers and movement after the drop.
The companion `mp-serioustc-campaign.json` advances levels by server command. These checks do not
verify every encounter, natural exit trigger, secret route or ending. Use a fresh multiplayer game.

## Original single-player investigation

The notes below describe the initial sprite-only implementation. The current shared voxel pack
includes a SeriousTC overlay. The launcher keeps the selected pack active for this conversion.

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
### No 3D weapon or hand models

The request assumed the mod has its own 3D weapon/hand models. **It has none.** All 106 `model` blocks of
`ss3ddefs.def` are level props (Egyptian statues and torches, palms, the Sirian spaceship, crates, the computer, the
Waster, hanging corpses...; tiles 3456-3974, 7192-7193, 7744-10448); the 28 `.ms3d` / 97 `.qc` / 3 `.mdl` files are
those props' sources and the HUD head (`Tiles042/HUDHEAD/Head.mdl`). None of the weapon tiles is in a model block. Every
first-person weapon is **2D HUD art** in its ART files (1024-px-wide frames, e.g. the Schofield 6393-6411, the two
Schofields 6479-6508, the pump shotgun 6412+, the kick 7416-7428), drawn by its own `EVENT_DISPLAYWEAPON`
(`WEAPHUD.con` 1804-2030) with `rotatesprite`; the manual credits Doom mods' Serious Sam weapon sprites. Sam's gloved
hands are part of those frames.

The original VR implementation used those sprites on a card. The active voxel set now supplies the
3D models. The following table describes the TC's source artwork and slot logic.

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

- **Weapons in the hand.** The TC's own HUD frames on a card in the weapon hand (see above), cropped to their opaque
  pixels (new profile line `weaponcard opaque`: the TC draws each gun in a corner of a 1024-px transparent tile, so the
  whole rectangle centred on the hand left the gun 30-45 cm to its right); shots leave the hand: the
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
  steps too, and head look / turning are zeroed (otherwise every head nod moved the highlight).
- **The intro's avatar choice** (INTRO3, NETTIEINTROPROFILVAR) is not that list: its keys 1-6 only set
  NETTIEAVATARTYPE and Look_Down accepts it. Profile `list var NETTIEAVATARTYPE 0 5 Look_Down`: beam / stick steps
  change the choice, the trigger accepts.
- **Screens:** NETRICSA, the avatar choice, its camera cutscenes (`camerasprite`), the secret ending message and the
  D-6.GRO "cursed" screens float in front (`screen when ...`).
- **Crosshair:** the engine's own (2523, the TC only hides it in some states: `EVENT_DISPLAYCROSSHAIR`,
  `WEAPHUD.con` 4641), so VR's crosshair segment places it at the aim; two with the Schofields.
- **Wrist HUD:** the native status bar numbers go onto the wrists as for Duke (health/armour left, ammo right), and
  `wristhud rest 0.8` moves the TC's own bottom-of-screen HUD (Sam's animated head, power-up icons; EVENT_DISPLAYREST)
  onto the wrists too, except while its full-screen screens are up.
- **No VR hands:** no model set loads on this game, so there is no VR hand rig: the off hand shows nothing (except the
  second Schofield), and the weapon hand is Sam's own gloved hand when the TC's weapon frame draws one.
- **Intro movie and cutscenes:** `LOGO.ivf` is EDuke32's own startup movie (played when present), which the usual VR
  movie skip covers. The TC's in-game camera scenes (DukePlus cameras, `DPEFFECT.CON` 63-97) with ZVEL 0 skip on Use
  (`ifhitspace`): the left grip. The story intro (volume 0, INTRO1-3) cannot be skipped by the TC's own design (its
  to-do list); "CUSTOM GAME" starts at the first level.
- **Model set selection:** no Duke set loads on this game (engine, `G_LoadVRPack`), whatever VR Setup / `--pack` says.
- **Launchers:** `eduke32-vr-play --game SERIOUSTC [--grp DUKE3D.GRP]` (finds `DUKE3D.GRP` in the TC folder first),
  `play-game.sh` / `.bat SERIOUSTC [vr|desktop]` (the TC's `DUKE3D.GRP`, else the bundled / installed one). Both add
  the folder and `DATA/` and `-h ss3ddefs.def`, like `PLAY_TC.BAT`.

## Lab results

All in the Linux software-XR lab (`tools/vr/software_xr_lab.py`, private Xvfb/Monado/llvmpipe, under the shared lab
lock), `smoke_xr_scene.py --game SERIOUSTC --grp DUKE3D.GRP (Atomic 1.5) --pack voxel --cvar r_precache=0`, level
`2,1` (CUSTOM GAME, Temple of Hatshepsut) unless noted; weapons from the TC's own cheat (`xr_cheat 21`, its
"DNWEAPONS": every weapon and its GOT/SELECTED gamevars) plus `xr_weapons` for ammo. Scenes `tools/vr/scenes/serioustc-*.json`.
Captures and logs were deleted after these results were taken (disk).

| What | Scene | Result |
|---|---|---|
| Startup | any | "Total conversion on Duke's data: Serious Sam ...", "VR model pack "voxel" has no overlay for this game: not used"; 0 CON errors and 0 missing files (before the case fix: 10 CON errors, then SIGSEGV; 35 missing `DUMMYPLAYER\` hightiles). |
| Akimbo Schofields | `serioustc-akimbo`, `-weapons` | Card sprites split per frame (`tile=6479 split=320`, sides 0 and 1); shots alternate `gun=right hand=weapon` offset 132,-134 direction 10976,-30742 and `gun=left hand=off` offset -134,-132 direction -11352,-30605 (mirror images, 3 pairs per trigger hold); each revolver moves with its own hand; the left one flashes on frame 6485. |
| Two crosshairs | `serioustc-weapons` (`xr_crosshair`) | The crosshair segment changed two separate spots of the left eye, x 249-253 and 388-389 (640-px eye): one crosshair per gun. They are tiny (the TC's crosshair at its own scale). |
| Every weapon held | `serioustc-weapons`, `-projectiles`, `-colt` | Each key reached its weapon and each variant toggle worked (kick, two Schofields -> one, coach gun -> pump, minigun -> Thompson, RPG, lasergun -> RAPTOR, flamethrower, Nharre, SBC cannon -> plasma thrower, Serious Bomb). Captures show each one's own HUD art in the hand: Sam's leg for the kick, the revolvers, the shotguns with Sam's gloved hand, the minigun and the flamethrower firing, the RAPTOR with its laser sight, the huge cannon barrel, the plasma thrower. The single Schofield first hung 30-45 cm right of the hand (its pixels sit in the corner of a 1024-px tile); with `weaponcard opaque` it sits in the hand. |
| Shots from the hand | same | Native hitscans: "VR hand hitscan: from 4919,24432,-2166" (the hand, not the eye at z -3808); RPG "VR native projectile" from the hand; every TC projectile "VR custom projectile ... origin=4919,24432,-2166": SSGREENLASER 6636/6641, SBCPROJ 6646, plasma 12574, SSFLAMEGUNPROJ 7065 (20). |
| Kick hit | `serioustc-kick` | A Gnaar spawned 1 m ahead (`xr_spawn 5429 420`); trigger: "VR head kick: ... target=6671 inRange=1" twice; it is gone in the next capture. Left trigger: the quick kick with Sam's red sneaker. |
| Serious Bomb throw | `serioustc-weapons` | Hold trigger, swing, release: "VR physical throw sample speedUnits=4" -> "VR native pipebomb ... mode=2" from the hand; the bomb lies 3 m ahead, the detonator in hand. |
| NETRICSA | `serioustc-netricsa` | Left X opens it (menutoggle 1, the panel floats); beam down 4 steps: menuitem 0 -> 4; up 2 -> 2; head pitched +-15 degrees: stays 2; trigger: Open -> "inventory data files" page (menutoggle 4); left-stick flick: 23 -> 24; left Y: closed (menutoggle 0). |
| Avatar choice (intro) | `serioustc-intro`, `-avatar` (`--level 1,3`) | Camera scenes, then the avatar screen at ~27 s (NETTIEINTROPROFILVAR 1, floating, list active); beam down two steps: "VR list: choice 1", "choice 2"; trigger: NETRICSA_EXIT_MENU -> screen closed with avatar 2 kept; the camera scenes go on (camerasprite 21 -> 22) with left-grip presses. |
| Wheel variants | `serioustc-wheelpick` (`xr_wheelpick ITEM`: what committing a slice does) | From the kick: single Schofield (pistol up, DBPISTOLSSELECTED 1 -> 0), then two Schofields (0 -> 1, still slot 1), Thompson (slot 3, MINIGUNSELECTED 1 -> 0), minigun (-> 1), coach gun (slot 2, DBSHOTGUNSELECTED 1), pump (-> 0), plasma thrower (slot 9, SBCCANNONSELECTED -> 0), SBC cannon (-> 1), RAPTOR (slot 11), lasergun (slot 6): every pick ended on the right weapon and variant (the wheel presses the key until `is` holds). |
| Wheels, wrists | `serioustc-weapons`, `-projectiles` | Weapon wheel opened with 14 slots and the TC's icons (no item picked in the lab). Wrist HUD: the native numbers split (health/armour left, ammo right); with `wristhud rest 0.8` Sam's head moves next to the ammo on the right wrist ("rest HUD: band=0.80 left=empty right=drawn"). |
| Sniper zoom | `serioustc-weapons` | Right stick click: USESCOPE 1 (the TC's quote "SNIPER SCOPE ZOOM"); the TC then hides the rifle and the crosshair and draws no scope picture (its ZOOMHD tile 7635 is defined but never drawn by its scripts). |
| Stock Duke regression | `duke-regress-serioustc` (World Tour GRP, E1L1, voxel pack) | Unchanged: the Voxel Duke set loads, the held pistol with the VR hands ("OpenXR held model: weapon=1 family=1"), its shot from the hand ("VR hand hitscan"), the shell, the shotgun model, the menu laser hovers and clicks native menu entries (the "abort this game?" prompt). |
| World Tour GRP | `serioustc-akimbo` with the Steam World Tour `DUKE3D.GRP` | Starts and plays the same (TC detected, the akimbo Schofields fire right/left from their hands, cards in each hand, the single Schofield in the hand). The TC's manual asks for Atomic 1.5; nothing different was seen in this run. |
| Lab teardown | stock Duke and World Tour runs | Both logged "Caught signal: SIGSEGV" only after "Fatal IO error ... on X server :105" at the scene's end: the harness stops the launcher, the lab then removes Xvfb under the still-running game. Not a game crash (the scenes had passed); the same pair is in earlier labs of other branches (e.g. `eduke32-vr/work/lab-aa-1796609131`, `eduke32-vr-melee/work/fansp-1796701148`). |
| Title menus | `serioustc-title` (`--level title`) | The TC's restyled main menu floats; the laser hovers its entries as the beam moves (entry 4, 5, 6 logged), the trigger clicks (entry 6 opened the quit prompt, menu 500). |

## Not done / not working

- **No 3D models, so no 3D hold, sights or scope PiP** (none exist; making them was ruled out). The VR Setup option
  "Weapons without a model" (`vr_fatsprites`) does nothing here: solid pickups need a model set's hand rig, and no set
  loads on this game; every weapon is the 2D card either way. `vr_models` has nothing to switch.
- **The NETRICSA laser steps, it does not point:** moving the beam up/down by 6 % of the panel moves the highlight one
  entry; where the dot is does not pick the entry under it (the TC's list has no cursor or entry positions to aim at).
- **Sniper zoom in VR:** the TC's zoom hides the rifle and the crosshair and shows nothing in exchange (no FOV change in
  VR); it only raises the bullet's damage. Right stick click still toggles it (and the flashlight on other weapons).
- **Crosshairs are small** (the TC's own 2523 at its scale; `crosshairscale` in the game's options enlarges them).
- **Cards stick out:** big TC weapons (the SBC cannon, the flamethrower) are large cards, as on the flat screen.
- **Untested:** the full START GAME intro from INTRO1 (INTRO3 and its avatar choice were run), picking a slice by hand pose (the wheel's commit was driven by the `xr_wheelpick` test hook), the gadget wheel, the `LOGO.ivf`
  movie skip (labs start with `-nologo`), `play-game.sh` / `.bat` (syntax checked only; the launcher `eduke32-vr-play`
  ran every lab), the flashlight (right stick click with a weapon other than the RAPTOR; the TC hides its crosshair
  while the flashlight is on), the Use dot, the Nharre card (empty at its capture, mid-fire), a real headset, Windows.
- Lab weapon switches pressed during a long fire cycle (Nharre: 3 s) were ignored by the TC (it switches only at
  `weaponcount 0`), as on a flat screen.

## Merge notes

- Branch `vr-serioustc` from `vr-mod-support` f32e130. No NETVERSION change (no wire format changed).
- **Shared engine changes:**
  - `source/build/src/vfs.cpp` `findfrompath`: after every exact / lower / upper try failed, a per-component
    case-insensitive lookup (with `\` as a separator), non-Windows only, directory listings cached. Affects every game
    on Linux, only for files that were not found before.
  - `source/build/src/polymost.cpp`: `polymost_xrSpriteBoundsOpaque` (off unless a profile says `weaponcard opaque`).
  - `common.cpp` `G_DetectDukeConversion` / `g_dukeConversion` (`common_game.h`), used by `G_LoadVRPack`,
    `totalConversion()` (vr.cpp) and `G_VRCustomHandShots` (vrshoot.cpp). Duke, its add-ons and AA are unchanged
    (flag 0).
  - `vr.cpp`: profile lines `list ...` and `weaponcard opaque`; `cursorUiUp()` also holds while a list is up; the
    trigger presses the list's SELECT instead of Fire only while a list is up; `akimbo ... pair` takes ranges;
    test hooks `xr_cheat N`, `xr_wheelpick ITEM`. `player.cpp`: a `VR custom projectile` test log.
- Launchers: `eduke32-vr-play` (`--game` finds the TC by `DATA/SS3DCONS/SS3DVARS.CON`), `make_personal_bundle.py`
  (`play-game.sh` / `.bat`), `release_gate.py` refuses the TC's files (`ss3ddefs.def`, `SS3DCONS/`, `SERIOUS*.map`,
  `PLAY_TC.BAT`). `copy_games` ships `games/serioustc/vrgame.txt` with the other profiles.
- Regression: `test_fury_launch.py` 21 tests OK; `eduke32-net` and `eduke32-xr-amc` (AMCSQUAD=1) build at the final commit; stock Duke
  scene below.
