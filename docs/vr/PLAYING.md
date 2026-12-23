# Playing EDuke32 VR

**Version 1.0**: stable and tested, with a complete set of 3D models included and optional Voxel Duke
support. Single-player and native multiplayer use the same binary; a dedicated server needs no XR runtime.

What 1.0 brings together:
- **Voxel (original)**, the included model set: weapons, hands and the Mighty Foot for Duke Nukem 3D and its
  expansions, Alien Armageddon, Demon Throne (both heroes), A.W.O.L. and AMC Squad (James's and Zaxtor's weapons,
  every character's own hands); animated with the game, real iron sights, shell casings (below).
- **Fat sprites** ("solid pickups", VR Setup > Weapons without a model): any weapon still without a model
  (most of AMC Squad's guns, a mod's custom weapons) is held as its pickup picture made solid.
- **Ion Fury**'s weapon models (and Shelly's hands) are built at launch from your own `fury.grp` (below).
- **Swing melee and hand throws** (VR Setup > Melee), **akimbo guns** in both hands (VR Setup > Akimbo guns),
  **Ion Fury's revolver fanning** by hand (VR Setup > Revolver fanning) and **automatic aim-down-sights**
  (VR Setup > Aim down sights), each with a button fallback.
- **Voxel Duke** stays an option: build it from your own download for Duke's full 3D body (below).

## Build

```sh
make -j8 NETCODE=1 USE_OPENXR=1 obj=obj-xr duke3d_game=eduke32-xr eduke32-xr
```

## Launch

Start your OpenXR runtime (Monado/WiVRn/SteamVR), then:

```sh
package/vr/eduke32-vr-play --grp /path/to/DUKE3D.GRP
package/vr/eduke32-vr-play --aa /path/to/alien_armageddon_566
```

### Desktop play (no headset)

```sh
package/vr/eduke32-vr-play --desktop --grp /path/to/DUKE3D.GRP
```

The same game on the monitor, played with keyboard, mouse or gamepad as usual: no OpenXR session
and none of the VR settings. The model set still loads, so the Voxel Duke world is voxels on
the desktop too. `--desktop` works with every other launcher option (`--aa`, `--pack`, `-- ...`).
Running `eduke32-xr` directly without `EDUKE32_XR` is also flat play. In multiplayer a desktop
player sees the VR players' full bodies (below), the same as a VR player does.
`tools/vr/smoke_desktop.py` checks desktop play (walk, turn, fire, menu) and
`tools/vr/smoke_mp_desktop_body.py` a desktop player seeing a VR player's body.

### VR play

The launcher sets `EDUKE32_XR=play`, links the held-weapon/hand models from the
sibling `duke-vr-assets` checkout into `~/.local/share/eduke32-vr/` and passes a
generated DEF. Installed game files are never modified. It always plays the GRP
you pass (an add-on selected in EDuke32's own setup, e.g. Life's a Beach, is not
picked up), skips the setup window (`-- -setup` brings it back) and uses an X11
(XWayland) window, which OpenXR's GL binding needs. Options:
`--left` (left-handed weapon), `--no-models`, `--assets DIR`, `--binary FILE`,
`--glow` (model glow maps: brighter emissive bits, but every VR model is then
drawn once per eye instead of once for both), `--pack NAME` (a model pack folder
beside `v6-original` in `duke-vr-assets`; files it lacks come from
`v6-original`; a pack can ask for unfiltered textures in its `pack.json`);
anything after `--` goes to EDuke32 (e.g. `-- -map E2L1.MAP`). A personal default
pack can be set in `~/.config/eduke32-vr/launcher.conf` (`pack=NAME`); `--release`
refuses packs marked not redistributable. A pack's `pack.json` may also list game data
to autoload (`autoload`, for the games in `games`); its `duke3d.def` is then included,
e.g. a voxel world. Personal packs seen so far: `dnf-private` (Duke, hands, body, foot
and all weapons incl. AA and Caribbean variants) and the built Voxel Duke pack (`voxel`, see
below; it replaces the older hand-made `voxel-private`, which is no longer listed once it is
built). Neither may ever be redistributed.

### Two-handed aiming

Every weapon works one-handed, the devastator included. To use both hands:
- Put your off hand on the weapon's support point and squeeze its grip. Support points: the
  shotgun's pump grip, the devastator's second launcher, the ripper's carry handle, the RPG and
  freezethrower brackets, the shrinker and expander under-grips, a cupped hand under the pistol.
- The off hand then holds the weapon, and the weapon turns about your main hand so the support
  follows your off hand: raise it to aim up, swing it to aim sideways. The roll stays your main
  hand's.
- Shots, the laser and the crosshair follow, and other players see your off hand on the weapon.
- While it holds the weapon, that grip does not also use doors (or toggle running for left-handed
  aim). Release the grip to let go.
- Thrown and placed items (pipebomb, tripbomb, detonator) and the mighty foot stay one-handed.
- Options > VR Setup > Two-handed aiming (`vr_twohand`) turns it off.

### Model packs are mods

A VR model pack is an ordinary EDuke32 mod, a folder or a `.zip`:

| file | content |
| --- | --- |
| `vrpack.def` | the models (an EDuke32 DEF) for Duke Nukem 3D and its add-ons |
| `vrpack_aa.def` | the models for Alien Armageddon (optional) |
| `vrpack/pack.txt` | `name=`, `title=`, `filter=` (`nearest` = unfiltered skins), `redistributable=`, `autoload_games=`, `supersedes=` (packs it replaces in the menu) |
| `vrpack/hand-rig.txt`, `hand-rig-aa.txt` | hand rig, weapon holds, full IK body (names are files in the pack) |
| `vrpack/hud-model-map-aa.txt` | AA HUD tile → held model |
| `vrpack/autoload/*.zip` | game data the pack brings (e.g. a voxel world), loaded with it for the listed games |
| `vr_*.md3`, `.png`, `.skin`, ... | the model files |

Put packs in a `vrpacks/` folder anywhere the game looks for data, e.g. `~/.config/eduke32/vrpacks/`.

The packs are:
- **Voxel (original)** (`voxel-original`, the default; ships with the port): the port's own voxel
  set, made from scratch for it (below).
- **Voxel Duke** (`voxel`): made on your machine from your copy of Voxel Duke Nukem 3D (below).
- **Original 3D (low-res)** (`original-lowres`): the original set with Quake-style 8-bit,
  low-resolution skins.
- **Original 3D** (`original`, from `duke-vr-assets/v7-original`): the redistributable set.
  - Duke and the vanilla weapons are remodelled to the proportions and designs of the original
    sprites and the Voxel Duke voxels.
  - Single solid shells, low poly, clean painted skins.
- **Personal packs**, never redistributed: Duke Nukem Forever 2001 (`dnf-private`) and Voxel Duke.

With no pack chosen the game loads Voxel (original), else Voxel Duke if it is built, else the low-res
original set; the others are a VR Setup > Models choice away. A chosen pack that is missing falls back
the same way.

#### Voxel (original): the set that ships with the port

- **What it is:** chunky voxel weapons, hands and the Mighty Foot modelled from scratch for this port
  (code recipes in `package/vr/voxelpack/recipes`, see `package/vr/voxelpack/MODELLING.md`), in the
  kit's own colours. It contains no Voxel Duke data and no game art. Some Alien Armageddon weapons
  are built with pieces of Alien Armageddon's own voxels, and most Demon Throne weapons from Demon Throne's own
  voxels (both free mods); the release lists them (`duke-vr-assets/voxel-original/AA-VOXELS.txt`,
  `GAME-VOXELS.txt`, `docs/vr/PROVENANCE.md`). Ion Fury's are never shipped (built at launch).
- **Animated:** held weapons have moving parts that follow the weapon's own animation: slides,
  pumps, magazines, barrels, drums, the rocket in the RPG's muzzle.
- **Sights:** a gun's rear and front sight sit on a line parallel to the barrel: raise the weapon to
  your eye and aim along them.
- **What it lacks is a sprite:** the set is standalone. A weapon, hand or foot it has no model for is
  drawn as the game's own floating sprite, never as a model from another set. It has **no Duke
  body**: the third-person view, mirrors and other players in multiplayer are the normal game
  sprites (a set with a full body, e.g. Voxel Duke, draws models there).
- **2D sprites (no models)** (`vr_models 0`) uses nothing from any set.
- **Traced from the game's sprites:** a weapon's side view is its pickup sprite, pixel for pixel, so a
  release's set carries art derived from the game's sprites (`docs/vr/PROVENANCE.md`). The release
  builder gives `make_release.py` the game data (`--game-data DIR`, default `~/.config/eduke32`).
- **A.W.O.L.:** the set has its Beretta, MP5, SPAS-12, M4, AK-47, RPG-7 and knife (traced from its
  loadout icons, with iron sights on the eye line when you raise the gun); `eduke32-vr-play --game DIR`
  and the release's `play-game` keep the model set for it. Ion Fury has its own set (below). Demon Throne
  has all of its weapons (the gunslinger's and the knight's), both heroes' hands, the knight's shield on the off hand and both heroes'
  boots for kicks; AMC Squad has James's default loadout, 8 of Zaxtor's 9 weapons and every character's own hands (per look); its other
  guns are fat sprites.
- **Aim down sights** (games that have such a mode, e.g. A.W.O.L.): **Options > VR Setup > Aim down sights**.
  - **Automatic** (the default, `vr_ads 1`): the game's aim-down-sights mode switches on by itself when you
    bring an eye to the held weapon's sights (within 3.5 cm of the line through the rear and front sight,
    3 to 75 cm behind the rear sight) and off when the weapon moves away (beyond 7 cm), so accuracy, recoil
    and movement speed follow what you are actually doing. It needs a model with sights (the voxel set's).
  - **Button** (`vr_ads 0`): only the game's own binding does it (A.W.O.L.: hold the left trigger).
  - A game's profile names the function with `ads FUNCTION` in its `vrgame.txt`.
- **Coverage per game:** `docs/vr/VOXEL_WEAPONS_INVENTORY.md`.
- **Building it:** releases carry it ready-made (`vrpacks/voxel-original.zip`). From a checkout:
  `python3 package/vr/build_original_voxel_pack.py` (Python 3 with numpy, scipy and Pillow; most of
  the time goes into solving the hand poses; `--update base/pistol` rebuilds one model).

#### Voxel Duke pack (build it yourself)

The release ships no voxel art, only the code that makes it. Download **Voxel Duke Nukem 3D v1.0**
by Daniel Peterson ("Cheello") (`voxel_duke3d.zip`) and put it next to the game, in
`~/.local/share/eduke32-vr/` or in `~/Downloads/` (or name it with `--voxel-zip ZIP` or
`voxel_zip=` in `launcher.conf`). `eduke32-vr-play` then builds the pack by itself before the game
starts: once, and again after an update that changes the builder. `--no-voxel-build` skips that,
`--build-packs` builds the packs and quits. By hand:

```sh
python3 package/vr/build_voxel_pack.py ~/Downloads/voxel_duke3d.zip
```

A build that fails (e.g. Python's numpy is missing) is reported and not retried until the zip or
the builder changes; the game then uses the original models.

- **What it builds:** first-person weapons meshed from the mod's voxels, with hand poses solved for each. The weapons are the pistol, shotgun, ripper, RPG, pipe bomb, shrinker, expander, devastator, trip bomb and freezer.
- **Kitbashed:** the detonator and the World Tour Incinerator have no voxel in the mod, so they are assembled from its other voxels. The detonator uses the trip bomb panel and the microphone; the Incinerator uses the freezer's hull in red and orange with a gauge, the shotgun grip and the fire.
- **Also built:** Duke's voxel hands, in Voxel Duke's own skin colours, shown when the full body is off; and the Mighty Foot boot. The pack also loads the mod itself, so the world is voxels too.
- **Alien Armageddon:** not covered yet. AA's weapons and character hands come from the original set. (An unfinished `--aa-experimental` option exists; it is paused.)
- **Duke himself:** one connected, skinned voxel body on the original set's skeleton, with his own voxel hands, used for the third-person Duke, the first-person body and the full IK body (his fingers follow your hands; first person hides only his head).
- **Not covered by the voxels:** the laser and wheel. These come from the original set.
- **Requirements:** Python 3 with numpy, scipy and Pillow. It runs on the CPU only and takes about half an hour, most of it solving the hand poses.
- **Version check:** the zip is checked against v1.0's checksum. `--any-version` tries another release.
- **Where it goes:** the pack lands in `duke-vr-assets/voxel-duke/` (its `pack.json` records the builder version), so the launcher lists it. A ready-made copy goes to `~/.local/share/eduke32-vr/vrpacks/voxel` (or `voxel.zip` with `--zip`).
- **Choosing it:** pick **Voxel Duke** in VR Setup > Models, or run `eduke32-vr-play --pack voxel` (the default set is Voxel (original)).
- **Sharing:** the built pack is third-party art. Keep it to yourself. Its `pack.json` marks it non-redistributable, so release builds refuse it.

- **Options > VR Setup > Models** lists the installed packs (their titles), plus **2D sprites (no models)** (`vr_models 0`), which applies at once.
- Choosing a pack saves it in the game config (`[Setup] VRModelPack`) and loads it on the next start, like any mod. Launched through `eduke32-vr-play`, the game offers to restart right away.
- `-vrpack NAME` picks a pack for one run, and `-vrpack none` loads none.
- A pack added like any other mod (`-g pack.zip`, `-j packdir`, or the `autoload` folder) is used as it is.

`eduke32-vr-play` builds every pack in the sibling `duke-vr-assets` checkout into
`~/.local/share/eduke32-vr/vrpacks/` (symlinked, so it takes a moment) with
`package/vr/build_vr_pack.py`; `build_vr_pack.py ASSETS DIR OUT --zip` makes a shareable zip, and
`make_release.py` ships the original set as `vrpacks/original.zip`. Your `launcher.conf` `pack=`
is only the default until you choose one in the menu; `--pack NAME` overrides for one run.

### What `EDUKE32_XR=play` enables

| Variable | Preset | Meaning |
| --- | --- | --- |
| `EDUKE32_XR_UI` | `2` | HUD, menus and console composited over the stereo world |
| `EDUKE32_XR_SINGLE_PASS` | `1` | multiview world rendering (falls back per frame when needed) |
| `EDUKE32_XR_AIM` | `right` | weapon hand (`left`, `right` or `head`) |
| `EDUKE32_XR_HAND_SHOTS` | `1` | shots leave the tracked hand, replicated in multiplayer |
| `EDUKE32_XR_WEAPON` | `1` | a weapon without a 3D model shows its 2D ART on the hand (never on the HUD) |
| `EDUKE32_XR_MODELS`, `EDUKE32_XR_AA_MODELS` | `1` | held MD3 pistol/RPG when a model is defined |
| `EDUKE32_XR_WEAPON_MOUNT` | `1` | palm-calibrated muzzle from model tags |
| `EDUKE32_XR_HAND_LEFT_TILE` / `_RIGHT_TILE` | `30010` / `30011` | floating hand models |
| `EDUKE32_XR_MOVE` | `head` | stick movement direction: `head`, `hand` (left controller) or `body` |
| `EDUKE32_XR_STICK_PITCH` | `0` | right stick Y does not pitch the world (head tracking owns pitch) |
| `EDUKE32_XR_SNAP_TURN` | unset | degrees per right-stick flick (e.g. `45`); unset = smooth turning |
| `EDUKE32_XR_HAPTICS` | `1` | weapon-hand pulse when firing, both hands when damaged |
| `EDUKE32_XR_RESOLUTION` | `auto` | game/eye render size from OpenXR's recommended per-eye size (`WxH` to force, `window` to keep the config) |
| `EDUKE32_XR_RENDER_SCALE` | unset (1.0) | multiplies the OpenXR size, 0.25–2.0 (e.g. `0.8` for speed, `1.4` to supersample) |
| `EDUKE32_XR_PHYSICAL_THROW` | `1` | pipebombs: hold trigger, swing, release to throw with your hand's real speed/direction; the detonator then comes up in the same hand |
| `EDUKE32_XR_FINGER_TRACKING` | `1` | OpenXR hand tracking drives the hands when available |
| `EDUKE32_XR_PIXELATED` | `1` | unfiltered world ART; model skins nearest up close, mipmapped at a distance |
| `EDUKE32_XR_WEAPON_WHEEL` | `1` | weapon wheel and gadget wheel |
| `EDUKE32_XR_ALWAYS_RUN` | `1` | always run; the right grip walks |
| `EDUKE32_XR_WRIST_HUD` | `1` | status bar as two watches: health/armour on the left wrist, ammo/items on the right (VR Setup **HUD: In front** turns it off) |
| `EDUKE32_XR_BODY_TILE` | unset | `1405` shows the third-person Duke model as your first-person body (head/arms hidden) |
| `EDUKE32_XR_RETRY` | `1` | restart a stopped XR session (1, 2, 4, 8, 16 s backoff, 8 attempts); a held-model receipt mismatch drops one frame instead of stopping |

Any variable you export explicitly overrides the preset. `EDUKE32_XR=1` keeps
the old behaviour (everything off unless set), which the test harnesses use.
If a weapon has no held model defined, its shots come straight from the
controller aim pose instead of being suppressed.

## Controls (default)

| Control | Action |
| --- | --- |
| Left stick | move/strafe |
| Right stick | turn (x; smooth or snap); flick down: quick kick |
| Right stick click (Index: rest your thumb on the right trackpad) | hold: weapon wheel |
| Left stick click (Index: rest your thumb on the left trackpad) | hold: gadget wheel; quick tap: wrist map on/off |
| Right trigger | fire |
| Left trigger | game default (Quick Kick in Duke, Alt Fire in Ion Fury, ADS in AWOL). Set `vr_lefttrigger` to 1 for Alt Fire or 2 for Quick Kick |
| Left grip | use / interact (doors, switches); on Index, squeeze the grip (holding the controller doesn't count) |
| Right A / B | jump / crouch |
| Right stick click (Index: trackpad click) | game default (Alt Fire in Ion Fury). Set `vr_stickclick` to 1 for Alt Fire or 2 for Quick Kick |
| Right stick down | `vr_stickdown 0` uses the game default (disabled in Ion Fury). Choose 1 for Alt Fire, 2 for Quick Kick or 3 to disable |
| Left X / Y (Index: left A / B) | previous / next weapon; Y is voice push-to-talk when `voice_mode 1` |
| Right grip | walk (you always run; `EDUKE32_XR_ALWAYS_RUN=0` makes the grip run instead) |
| Menu button | menu |
| Both stick clicks together | recenter the view and measure your height again (rescale): stand up after starting seated and click both |

In menus: triggers/A advance, B back, sticks navigate. Text fields (names, server, port, save
names, chat, the console) take typing from a keyboard or an on-screen keyboard. With SteamVR, its
keyboard opens by itself when a field starts taking text, types into it (backspace works) and Done
submits it; a chat line goes to everyone. Close the keyboard to leave the field to a real keyboard.
`vr_steamvr_keyboard 0` stops it opening. Other runtimes have no keyboard to open.

**Recenter and rescale.** Click both sticks at the same time: the view recentres on your head and
your world scale is measured again from your current eye height, so Duke's eyes are at yours. A
single stick click waits a moment (0.15 s) for the other stick before doing its own job. Shrunk by
the shrinker, your whole VR scale shrinks with Duke (reach, steps, the distance between your eyes),
so the world towers over you; it grows back with him.

Bound profiles: Oculus Touch, Valve Index, HTC Vive (trackpad as stick, right
menu = crouch, right pad click = jump, hold the right pad up for the weapon
wheel, left pad click = gadget wheel), WMR (right stick click = weapon wheel,
left stick click = gadget wheel, right pad click = jump, right menu = crouch),
and the KHR simple controller.

## Body, hands, kicks and pipebombs

- **True full body** (`vr_fullbody 1`, the default when the model pack has it):
  look down and you see Duke's whole body. It stands under the headset, turns
  with you (45 degree deadzone, lines up while you move), leans and crouches with
  your head, its arms reach your tracked hands by IK and its legs walk; the
  mighty foot is its own right leg. Your hands (cut from the same body, fully
  articulated) attach at its wrists. `vr_fullbody 0` switches to floating hands
  and the floating boot. In Alien Armageddon the body is used only while playing
  Duke; the other characters have their own floating hands.
- **Mirrors** show your VR body (head included) with your hands and weapon,
  instead of the native player sprite; no black frame around mirrors.
- **Hands**: one continuous skinned mesh per hand, deformed on the CPU from the
  tracked joints or the weapon's hold pose; the older 16-part segmented hands are
  only a fallback. Close to your face they are no longer sliced open (near plane
  16x closer).
- **Other players and third person**: Duke players use the third-person Duke
  model; characters without a model (e.g. Alien Armageddon's Bombshell) keep
  their sprites, in multiplayer and in mirrors.
- **Old first-person body**: `EDUKE32_XR_BODY_TILE=1405` (only without the full
  body) shows the torso/legs model under you.
- **Mighty Foot**: kicks (selected foot or quick kick) leave your body and go
  where you **look**, not where your hand points, and Duke's 3D boot (with a
  jeans cuff) swings out in front of you. No 2D foot or hand ever appears on
  the HUD: while a weapon has a 3D model, the native 2D weapon display
  (including Duke's 2D hands, the kick knee and the lower/raise animation when
  switching) stays hidden.
- **Pipebombs**: hold the trigger, swing and let go; the bomb flies with your
  swing (a firm 4 m/s throw reaches about 8 m, a hard one 20+ m). In remote
  mode Duke's detonator then comes up in the same hand: pull the right trigger
  to set the bombs off, and the next bomb returns.
- **Melee** (VR Setup > Melee: **Swing**, the default, or **Button**): in games with hand melee
  weapons (Ion Fury's Electrifryer, Alien Armageddon's fists and blades, Demon Throne's knight weapons,
  AMC Squad's fists and blades, A.W.O.L.'s knife) you swing the held weapon instead of pulling the
  trigger; the game's own hit then leaves your hand into what the swing passed through (never less than
  the game's normal reach), damage scales with how hard you swung, and the weapon lags heavy swings and
  bonks on a hit. Kicks and chainsaws stay on the trigger; every throw (grenades, throwing knives, Demon
  Throne's spear) is the pipebomb's hold-swing-release; raise a weapon or shield in front of you to block
  where the game has a block. Duke 3D itself has only the mighty foot, so nothing changes there.
  Demon Throne's knight wears his shield on the off hand (raise it in front of your face, its face to the front,
  to block; lower it to let go) and fights with the weapon hand; his gauntlet punches are your own hand, closed
  into a fist and swung. His bow is in your off hand: squeeze the trigger or grip of your main hand at the string,
  pull the arrow back and let go. Both hands aim it. Both heroes' kicks show their boots like the mighty foot.
  Details and per-weapon tuning: [MELEE.md](MELEE.md).
- **Tipping** ("shake it baby"): use on a dancer and your off hand holds a wad
  of bills, made at launch from the game's own MONEY art in your GRP.

## Sky, sprites and flat screens

- The sky stays fixed in the world when you turn, look up or down, or tilt your head. Native Build
  maps the sky in screen space (rows pinned to the screen, the horizon shifted by the view's look
  angle, panels laid out for a flat 90-degree screen); in a headset the sky is mapped in the
  un-pitched view space and rotated with the view like every wall, each panel as narrow flat
  facets with perspective-correct texturing, like a sky dome. The drifting clouds of CLOUDYSKIES
  (E4L1) drift one fixed way instead of the way you face. Every sky of the official episodes
  (E1-E4 and World Tour's E5) is checked by `tools/vr/sky_rotation_suite.py`: lab captures at
  known head orientations, the sky and the world must move by the same rotation.
- World Tour's episode 5 skies are full eight-panel panoramas (before, each showed its first
  panel all the way round).
- Enemies and other sprites are upright cards that face your head, the same for
  both eyes, instead of turning with each eye's view (`EDUKE32_XR_FACE_BILLBOARD=0`
  restores the old screen-aligned sprites).
- Intermission/bonus screens, loading screens, logos and cutscenes, and the
  menus, appear on a virtual screen fixed in the world in front of you (it
  re-centres when you look well away); controller buttons advance them.

## Wrist HUD

The status bar is drawn as two watches (`EDUKE32_XR_WRIST_HUD`, on in the
preset): turn your **left** wrist toward you to read health and armour, your
**right** wrist for ammo and the selected item. They hide while a wheel is open.
In multiplayer the mic state (`MIC READY` / `MIC LIVE`) and who is talking sit on
the left watch, just above health. Pickup messages appear above the centre of your view and follow head turns with the same delay as the menu.

VR Setup **HUD** (`vr_hudmode`) switches between **On wrists** (default) and **In front**, which
keeps the whole status bar on the panel in front of you, for players who prefer it and for mods
whose HUD does not split well onto the wrists.

**Wrist map.** A quick tap of the gadget wheel button (left stick click; Index: a quick touch of
the left trackpad), without picking a gadget, shows the game's map on your left forearm, 13 cm
square on a dark backing, just above the health watch: the areas you have seen, you in the middle facing up, and in multiplayer the
other players with their names. Tap again to hide it. VR Setup **Wrist map** (`vr_wristmap`)
turns it on and off too.

## Other EDuke32 games (Ion Fury, Demon Throne, AMC Squad, A.W.O.L., Serious Sam TC)

**All games in one folder:** put the release and your game and mod folders in one folder (links are
followed). The main menu's **Mods** entry lists every game and mod found there (and in folders you add, and installed copies)
and switches to one; `play-game.sh` / `play-game.bat` with no arguments prints the same list (the game's own
`eduke32-vr -modlist`, from `data/games.txt`) and starts the one whose number you type (`-modstart N`); `play-game.sh N [vr|desktop]`
starts number N, `--list` only lists, `--dry-run` prints what would start. From source, `eduke32-vr-play --pick`
does the same for the folder that holds the checkout (`--games-dir DIR` for another).

`play-game.sh GAME_FOLDER [vr|desktop]` (Windows: `play-game.bat`), or `eduke32-vr-play --game
GAME_FOLDER` from source, runs another game built on EDuke32 from its own install folder: Ion Fury
(`fury.grp`), Demon Throne (`WGR2.grp`), AMC Squad 5.2.2 (`AMCSQUAD.GRP`) and A.W.O.L. v1.3 (`awol.grp`, on the normal engine build; the engine starts it as a standalone game by its CRC, without a Duke add-on and without `DUKE3D.GRP`, and its extra options are in Game Setup). The game keeps its own scripts, HUD, menus and art; the
Duke model sets and the Hit Feedback mod are left out.

**Alien Armageddon 5.66** is a Duke add-on: point `play-game.sh`/`.bat` at its folder (the one holding
`AA.grp`; your `DUKE3D.GRP` is found as for Duke) and it runs with its VR profile (`data/games/aa`: its
weapon and gadget wheels, its own screens on the menu laser, its actions on VR controls) and Duke's model
sets. From source: `eduke32-vr-play --aa AA_FOLDER`.

**Ion Fury's 3D weapons** are made on your computer from your own copy of Ion Fury: Ion Fury is a
commercial game, so none of its art is in EDuke VR's download. The first time you start Ion Fury,
`play-game` (or `eduke32-vr-play --game`) builds "Voxel (Ion Fury)" from the game's own weapon voxels in
`fury.grp` (Loverboy, Penetrator, Disperser, grenade launcher, Chaingun, Ion Bow, Electrifryer, with their
moving parts following the game's HUD animation and Duke's hands until Shelly's are made) into
`data/vrpacks/voxel-fury.zip` and then starts the game. The console says so: "Building Ion Fury VR weapon
models from your copy of Ion Fury (first launch only, about 4 minutes; the game starts after)", with each
step and its time (on Linux also as a desktop notification). It needs Python 3 with numpy, scipy and
Pillow (`pip install numpy scipy pillow`), the same as Voxel Duke. It is built again when EDuke VR's Ion
Fury recipes or your `fury.grp` change. When it cannot be built (no Python, a failed build: the console
says why) Ion Fury plays with its own 2D weapons, and a failed build is not retried until EDuke VR or
`fury.grp` changes (or you delete `data/vrpacks/voxel-fury.failed`). `EDUKE32_VR_FURY_BUILD=0` skips it.
In the game, the log and console say which set Ion Fury got ("Ion Fury VR weapon models: model set
"voxel-fury"" or "...: none; the game's own 2D weapon sprites are drawn (the reason)"); VR Setup >
Models lists only that set while Ion Fury runs, and 2D sprites turns them off. The models are local
only: in co-op the other players see the game's own sprites, as before.

In VR:

- Weapons without a 3D model are held as cards from the game's own art, and their shots (the game's
  own projectiles) leave from your hand.
- The HUD is split onto the wrists: Ion Fury's (drawn in its status bar event) by screen half,
  Demon Throne's (drawn with the rest of its screen) from the bottom band of the screen, while its
  messages and pictures stay in front.
- The weapon and gadget wheels show the game's own weapons and items, from a VR game profile,
  `vrgame.txt` (in `data/games/NAME/`): weapon slots with their icons and keys, per-character
  arsenals, several weapons sharing one slot (up to 24 on the wheel), usable items and where the HUD
  is drawn. The format is described at the top of `gameProfile()` in `source/duke3d/src/vr.cpp`;
  a mod or game can ship its own `vrgame.txt` the same way. `gadget var:NAME ICON FUNCTION FULL` lists an item a game keeps in a CON variable (carried while it is above 0,
  the ring is NAME / FULL), and `bind CONTROL GAMEFUNC` makes a controller control press a stock game
  function (by its stock name, such as `Look_Up`) while held instead of its default one. CONTROL is
  `right_grip` (also replaces run), `left_trigger`, `right_stickclick`, `left_grip`, `right_primary` (A),
  `right_secondary` (B), `left_primary` (X), `left_secondary` (Y) or `right_stickup` (one press per upward
  flick of the right stick, on controllers whose weapon wheel has its own button).
  `action GAMEFUNC ICON|none LABEL` adds a gadget-wheel slice that is always there and presses that game
  function (stock name) when picked, drawn with the icon or the label; a `gadget` line may end in
  `select N` to select inventory item N (inven_icon) before its press. Besides a tile number or define, a
  weapon's icon can be `array:NAME` or `array:NAME[INDEX]`, read at draw time from that CON gamearray
  (element INDEX, default the weapon slot), with `fallback ICON` as the static tile when it holds nothing
  valid; `wristhud rest Y unless VAR [is V | not V | below V | above V]` leaves the HUD whole in front
  (floating, like the menus) while a game variable says a full-screen terminal or menu is up;
  `cursor XVAR YVAR [pixels] when VAR [is V | not V | below V | above V | between A B] [when ...]` names the two gamevars
  (16.16 fixed, 320x200 screen space; `pixels`: whole 320x200 pixels) of a game's own mouse cursor: while a
  `when` condition holds the screen floats in front, the menu laser shows from the pointing hand and places
  the cursor where it meets the screen (the right stick moves it too), turning and look input are zeroed and
  the trigger is Fire (the click), never a shot; `screen when VAR ...` names other full-screen screens (a
  title card) that float in front like the menus; `crosshair TILE [TILE...]` (numbers or CON defines) names the tiles of a reticle the game
  draws itself with `rotatesprite` (marks that spread apart with the weapon's spread): in the headset those
  sprites are not drawn on the weapon hand's card or the HUD but at the point your aiming hand points at,
  around the screen centre, so the marks keep their spacing. `scale N` on the line (0.25 to 8) draws them N times bigger, spacing included, for reticles too small to aim with in a headset. Without the line the game's reticle is
  unchanged. Up to 256 weapon lines are read.
- Its own crosshair is placed where your hand points.

**AMC Squad** needs engine changes of its own (a larger tile range, new script commands, 67 video
cutscenes through libvpx), so it runs on a second build of the engine, `eduke32-vr-amc`
(`eduke32-vr-amc.exe` on Windows), which `play-game.sh`/`.bat` (and `eduke32-vr-play --game`, which looks for
`eduke32-xr-amc` next to `eduke32-xr`, or `--binary-amc`) start for a folder holding `AMCSQUAD.GRP`. The
game runs from its own folder, where it keeps savegames and progress (the scripts start it there), so
that folder must be writable, as AMC Squad itself requires. Its profile (`data/games/amc/vrgame.txt`) has one weapon wheel per character, with each
slot's icon read from the loadout the player bought, and keeps the game's full-screen terminals, menus
and character select whole in front instead of splitting them onto the wrists.

**Serious Sam: The Build Engine Encounter** (Bruno Lombard's total conversion; point `play-game` at its `SERIOUSTC`
folder) runs on Duke's `DUKE3D.GRP` (Atomic 1.5), which its own setup tells you to copy into that folder; else your
usual `DUKE3D.GRP` is used. The shared voxel pack includes a SeriousTC overlay. To join a co-op server,
run `./play-game.sh "SERIOUSTC_FOLDER" vr -connect HOST:26556` or use `play-game.bat` on Windows.
Start at E1L4 and use the same TC files and EDuke VR version on every machine.
NETRICSA (left X opens it, left Y closes it) floats in front: move the laser up or down to step through it, pull the
trigger to choose. Details: `docs/vr/SERIOUSTC.md`.

**A.W.O.L.**'s profile (`data/games/awol/vrgame.txt`) gives it a weapon wheel (the knife and the guns you
carry), a gadget wheel (bandages, grenades and throwing knives, with their counts) and its own controls:
**right stick click reloads, the left trigger aims down sights** (hold, or toggle, as its ADS mode option
says), **the right grip sprints** (hold; A.W.O.L. has no run key) and **left X (Index: left A) gives your
squad its next order** (follow, aggressive, stealth, recall). Fire, jump, crouch, use and the
wheels keep the usual VR controls.

**Mod actions on VR controls.** Each mod's own actions have a control or a gadget wheel slice; the
weapon wheel lists every weapon, so left X/Y (Index: left A/B) do mod actions instead of previous/next
weapon:

| | Alien Armageddon | Demon Throne | AMC Squad | A.W.O.L. |
|---|---|---|---|---|
| Left X (Index: left A) | reload | POW on/off | reload | squad orders |
| Left Y (Index: left B) | swap characters | switch character | secondary fire | next weapon |
| Right stick up (flick) | dash | dash | holster weapon | — |
| Right grip | walk | walk | sprint (hold) | sprint (hold) |
| Left trigger | alt fire (kick: right stick down) | kick | melee | aim down sights |
| Gadget wheel slices | buy menu, sub-weapon, deployable cover (with the usual items) | superjump, teleport (while charged), medkit | voice menu, fire mode, PDA, use item, last weapon, cycle slot (with the usual items) | drop weapon (with bandages, grenades, knives) |

The buy menu also opens by facing a vendor and pressing the left grip, as Interact.

**Demon Throne**'s own screens (the title, character and power selection, and the tips, stats, arms,
items and quests pages) float in front whole, and its cursor follows the menu laser or the right stick;
the trigger clicks. **Alien Armageddon**'s screens work the same way: the episode and character select,
the vendors' buy screens, the VR trip and match menus and game over. Its reticle (two marks that spread with the weapon) is drawn where your
hand points, on the surface it meets.

## Menus

- **Menu laser pointer** (`vr_menupointer 1`, default; VR Setup **Menu laser pointer**): with a menu up, a beam from the controller shows where it points. The item under it highlights and the trigger selects it (sliders drag). The other hand's trigger takes the pointer over. A / X still select the highlighted item, and the sticks still move through menus.
- **Floating screen**: menus, the console, movies, loading screens and a mod's own full-screen screens
  (shops, terminals, character select) float about 1.5 m in front of you. Look around them freely; once
  you look more than about 25 degrees to the side (20 up or down) away, the screen glides back in front of
  you. Clicking both sticks puts it straight in front again.
- The laser ends on the screen with a dot, so you can see exactly what it points at.
- **Movies** skip with A, B, the left grip, the menu button or the trigger (AMC Squad: not the trigger,
  as in the game itself).
- **Button prompts** name the controller button in VR: "press LEFT GRIP to restart", a mod's
  "[LEFT GRIP] to pick up" (Touch: A/B/X/Y; Index: A/B and LEFT A/LEFT B).
- **Off hand Use dot** (`vr_usedot 1`, default; VR Setup **Off hand Use dot**): a small dot where your
  left hand points, on the surface it meets. It turns green when Use (the left grip, which acts where the
  left hand points) would open or press something there.
- Menus, the crosshair and other 2D art keep their true proportions on square or tall eye images (Bigscreen Beyond, Index), shown in a centred 4:3 band as on a 4:3 monitor.

## Aiming, 3D models and the 2D fallback

- **Projected crosshair**: Duke's own crosshair is placed on whatever surface
  the weapon hand's aim ray hits (`crosshair`, `crosshairscale` as usual).
- **Laser pointer** (`vr_laser 1`, default off): a thin glowing beam from the
  weapon's muzzle (or the hand when the weapon has no 3D model) to the aim
  point.
- **`vr_models`** (default 1): `vr_models 0` turns every VR model off at
  runtime: held weapons, hands, first-person body, other players' 3D Duke and
  the 3D pistol pickup. Everything falls back to the native 2D art like
  RazeXR: the weapon's HUD sprite (with Duke's 2D hand), cropped to the sprite
  itself, is held in your hand and the weapon wheel becomes a ring of pickup
  sprites in front of you. `eduke32-vr-play --no-models` starts without
  loading any VR models.
- **Fat sprites** (`vr_fatsprites 1`, the default; VR Setup > Weapons without a model: **Solid pickup**):
  a weapon that has no 3D model in the model set (e.g. a mod's custom gun) is held as its pickup picture
  extruded into a solid object (`vr_fatwidth` / Solid pickup width sets its thickness), with the VR hands
  and its muzzle flash on the shot. It is made at run time from the game's own picture (nothing is
  shipped). With **2D sprite** (`vr_fatsprites 0`) such a weapon gets the 2D HUD sprite on the
  controller instead, and that hand's 3D model hides so there are never two hands. Verified with
  `tools/vr/smoke_xr_models_toggle.py` (also with `--assets` lacking a model).

## Monke movement

VR Setup **Monke movement** (`vr_monke`, off by default) lets you move like in Gorilla Tag or Ancient
Dungeon VR: put a hand on the floor, a wall or the ceiling and it holds on there; move it and your body
moves the other way. Push down on the floor to rise, pull yourself along walls, and let go while moving
to fling yourself. A strong floor push gives roughly 10% more height than the current game's
normal jump. When you push off from a crouch, the lift compensates for your lower starting position
so you can reach the same ledges. Ion Fury still has a shorter jump than Duke. Lighter pushes give
lower jumps.
Holding still before release lets the push fade. Turning or losing tracking releases the grip
without launching you. The stick still moves you at 20% speed.
It is off while you are dead, swimming, on the jetpack, in a security camera or a menu.

In multiplayer it works only where the server allows it: `mp_monke 1` (default) on the server allows it,
`mp_monke 0` turns it off for everyone, even players who have it on. Servers older than this version count
as not allowing it. When a server does not allow it, the VR Setup entry is greyed out.

## Weapon wheel and gadget wheel

Like Q3VR's controller selector. Hold the right stick click (Valve Index: just
rest your thumb on the right trackpad; HTC Vive wands: hold the right pad up): a
ring of your weapons (their 3D models, each in its own bubble) opens in front of
and above your weapon hand, facing you, and the held weapon hides. A blue beam
runs from your hand to a pointer bead on the ring; turn your wrist about 20
degrees toward a weapon to move the bead onto it: its bubble lights up yellow
and grows, the weapon spins and the controller pulses. Let go to switch; move the bead off every weapon (or back to the middle) and let go to keep
what you have. Only weapons you have picked up are on the ring; one out of ammo sits in a
dark bubble and can't be picked. Around every weapon an ammo ring (after the
Serious Sam VR wheels) fills clockwise from 12 o'clock with its ammo: green, yellow
below two thirds, red below one third (a sliver stays while any is left), with the
count under it; the hovered weapon's count (else the one in your hand) is shown
large in the middle. Shrinker/Expander and Freezer/Flamethrower each have their own slot; the
switch goes through the normal weapon keys, so it works in multiplayer. Turning
is paused while the weapon wheel is open. The ammo rings lie on the bubbles in the world, behind
the weapons, so they also line up on the desktop view.

**Teleport to a teammate (co-op).** With other players in the game, their names are listed to the
right of the weapon ring under TELEPORT. Turn your wrist further right, past the ring, onto a name
(it lights up and the controller pulses) and let go: you appear next to that player, facing the
way they face. The server can turn it off with `mp_teleport 0`.

To open the **gadget wheel**, hold the left stick click or rest your thumb on the left
trackpad on Index controllers. Turn your wrist toward an item and release to use it.
In Ion Fury, point up toward the medkit at the top of the wheel. Empty slots stay
dimmed and cannot be selected. Release over the centre to cancel. A quick tap without
a selection toggles the wrist map.

`EDUKE32_XR_WEAPON_WHEEL=0` disables both. Without VR models the weapon wheel
shows the pickup sprites, on the ring in front of you rather than on the HUD.
Verified with `tools/vr/smoke_xr_wheel.py` and `tools/vr/scenes/wheels.json`.

## Voice chat (multiplayer)

Built in when libopus is available. In VR your microphone transmits by voice
activation as soon as you join a game (`voice_transmit 2`, the default, means
on in VR, off on desktop); the HUD shows `MIC READY` / `MIC LIVE` and
`> name` for whoever is talking (in VR on the left wrist watch). Other players' voices come from where they
are: louder and panned when near, fading to a centred "radio" level beyond
`voice_spatial_distance` (about 24 m), following your head in VR.

Everything below is in **Options > Sound Setup > Voice Chat Setup** (also linked from VR Setup):
- voice chat on/off and microphone off/on/auto;
- **Input device**: system default or any recording device, switched immediately;
- **Transmit**: voice activation or push-to-talk.
- **Push-to-talk key**: opens Key Configuration on the new **Push To Talk** action (default `V`; it is also assignable to mouse and controller buttons).
- **VR push-to-talk button**: left Y / Index left B (instead of next weapon), left X / Index left A (instead of previous weapon), or right B (instead of crouch).
- **Hand to head talks (radio)** (on by default): in push-to-talk mode, hold either hand up by your ear or at your mouth, as with a walkie-talkie. A chirp and a light buzz mark the microphone opening and closing. A hand held out in front (aiming down the sights) does not count.
- activation sensitivity, microphone and voice volumes, distant talkers;
- **Hear myself** (mic test) and the talker HUD.

A live microphone level meter at the bottom shows whether your voice opens the gate (or push-to-talk is held). It works outside a game too.

Voice chat sits over the game, which ducks under it like a radio mix with a sidechain
compressor: while someone talks, the game's speech frequencies (a wide cut centred on 1.4 kHz,
about 10 dB at the centre, little below 250 Hz or above 6 kHz, so explosions keep their weight)
and, a little, the whole game come down, quickly as the talker starts and smoothly after they stop
(`voice_duck` 10 dB and `voice_duck_overall` 3 dB; 0 turns either off). Its level (`voice_volume`)
is independent of the sound effects volume, and the first time the game runs in VR, sound effects and music still at their stock
levels come down (effects 170, music 130 of 255) so talkers stay clear. A volume you set yourself is
left alone.

| Command / cvar | Default | |
| --- | --- | --- |
| `voice_transmit` | 2 | 0 off, 1 on, 2 auto (VR on, desktop off) |
| `voice_mode` | 0 | 0 voice activation, 1 push-to-talk (the Push_To_Talk binding; VR: `vr_ptt_button`) |
| `vr_ptt_button` | 0 | VR talk button: 0 left Y (Index left B), 1 left X (Index left A), 2 right B |
| `vr_ptt_radio` | 1 | in push-to-talk mode, a hand held up to your head talks |
| `voice_vad_sensitivity` | 55 | 0-100 |
| `voice_input_gain` / `voice_volume` | 1 / 1 | voice chat has its own level, not the sound effects' |
| `voice_radio_volume` | 0.45 | distant talkers |
| `voice_duck` / `voice_duck_overall` | 10 / 3 | dB the game's speech band / whole game ducks while someone talks (0 off) |
| `voice_device` | "" | recording device (`voice_devices` lists them) |
| `voice_enable`, `voice_hud` | 1 | |
| `voice_loopback` | 0 | hear yourself (mic test) |
| `voice_mute <name\|slot>`, `voice_status`, `voice_restart` | | |

Opus 24 kbps (~3 kB/s per talker) on its own unreliable channel, relayed by
the server to every other client. Opus is BSD-licensed (system library). Verified with
`tools/vr/smoke_voice.py` (test tone, relay, 440 Hz decode, head-tracked pan).

## Duke-sized world

Everyone sees the world from Duke's height, whatever their own: the game measures how high your
eyes are above the floor when you stand (from the headset's floor level) and scales your head
movement, eye separation, hands and held weapons so your standing eyes are at Duke's (about
1.58 m). A tall and a short player get the same view, and every player's body is Duke-sized to
the others. Sitting down for more than a few seconds is taken as your new standing height. With no
floor level from the runtime the world is 1:1 real metres.

## VR bodies in multiplayer

Each VR player sends its raw tracking about 30 times a second (about 3 kB/s):
- head pose;
- each hand's grip or weapon frame and finger pose (relaxed, trigger, point, fist or the weapon's hold, with the trigger curl);
- the held 3D model and its animation frame;
- the mighty foot leg extension.

This is presentation only. It rides its own unreliable channel and the server relays it like voice.

Every client solves the other players' full IK bodies locally, using the same rig as its own body:
- arms reach the tracked wrists (stretching when needed);
- the head follows the headset;
- legs step and kick;
- hand shells grip the weapon each player is holding.

Desktop (flat) players draw them too: a desktop client solves and draws the VR players' bodies in its own view the same way, with its model set.

Players without a fresh pose (flat players, the dead, a stalled connection) keep the native Duke sprite. Remote bodies need a model set with the IK body (the original sets, Voxel Duke and the DNF pack all have it); without one, and in the pure desktop build `eduke32-net`, VR players show as the native sprite.

On a dedicated server, the server's own player 0 is not in the game: it is invisible, never blocks, never takes shots and is never targeted.

Verified across a real network with `tools/vr/smoke_xr_remote_coop.py`. That test uses two independent simulated headsets (`software_xr_lab.py --share-net --second-runtime`) against a dedicated aarch64 server on another machine.

## Co-op

- **Shared keycards** (`mp_sharekeys 1`, default; host menu **Share Keys**; set on the server): a keycard one player picks up opens doors for everyone, including players who join or respawn later on that level.
- **Pickups**: a weapon lying in the level (pistol, shotgun, chaingun, RPG, pipebombs, tripmines...) can be taken once by each player and stays for the others; after you die you can take it again. Items such as medkits and ammo try every player standing at them, not only the nearest, so a full teammate no longer blocks you.
- **Shared weapons** (`mp_shareweapons 1`, default; set on the server): a weapon one player picks up from the level (pistol, shotgun, chaingun, RPG, pipebomb box or lying pipebomb, tripmine...) is given to every other living player too, with the same ammo, and counts as taken by all of them. Ammo boxes and items are not shared. `mp_shareweapons 0` on the server: each picks up their own.
- **Respawn in place** (`mp_respawninplace 1`, default; set on the server): a dead player comes back where they last stood safely a few seconds before dying (dry floor that does not hurt, room to stand; a fall into a pit or lava goes back to the ledge), not at a start spot. With no such spot yet (just joined, or the level just started) it is the usual start. `mp_respawninplace 0` on the server: start spots.
- **Kills and secrets** on the HUD and the bonus screen are the team's, the same on every player's screen.
- **Cutscenes** (`mp_cutscenes 1`, default; set on the server): everyone sees the episode endings and episode 4's opening, as in single player, and voice chat keeps working through them. Any key or trigger skips one for you alone; in multiplayer the pictures that wait for a key move on by themselves after a few seconds. `mp_cutscenes 0` on the server skips them for everyone. (A player who is also the server never sees them: the game would stop for everyone.)
- **Name tags** (`cl_nametags 1`, default; VR Setup **Name tags (multiplayer)**): other players' names over their heads, in their colour, shown as ((Name)) while they talk, also over VR players' tracked bodies. Walls hide them. Multiplayer only. The name is your multiplayer name: **Options > Player Setup > Name**, the console's `name NEWNAME`, or `-name NEWNAME` after the Linux join command (`./join.sh HOST vr -name NEWNAME`). A new install is called `Player`; a player whose game sends no name (older versions could) is shown as `Player N`. Names also show on the map (Tab, or the wrist map) above other players' markers.
- **Friendly fire** is off by default in co-op (and between teammates in team games): players' shots and explosions do not hurt each other. `-ffire` on the server's command line, or `mp_friendlyfire 1` in its console, turns it on (clients follow from the next level); the host menu's **Friendly Fire** sets it for a game started from the menu.
- **Server commands** (dedicated server console, e.g. `echo net_givekeys > console.fifo`): `net_givekeys` (every player gets all three keycards), `net_giveall` (all weapons, ammo and items), `net_kill N`, `net_endlevel [episode]`.
- **Security cameras** show the camera's view to the player using the screen; their body stays at the screen. In multiplayer, Use while watching leaves the camera (single player cycles the screen's cameras first).
- **Doors, lifts and platforms** move the server's way on every player's game (the moves in progress ride with each world update).
- **Tested by bots:** `tools/vr/mp_sweep.py` (`mp_sweep_all.py` for many levels) has a player walk up to every switch, keycard scanner, security screen, door, lift, teleporter, touch plate and crane of a level on a dedicated server and use it, while the server and both players' games are compared (positions, cameras, doors and lifts, switch states, cranes on their rails). Episode 1 passes.
- **Cranes** (Toxic Dump) run on their rails through players and ride smoothly between server updates.
- **The whole campaign**: the end of an episode goes on to the next episode (wrapping to the first after the last one the server has), every player back to the pistol and full health. Each player sees the episode's ending; the server does not wait.

## Multiplayer compatibility

Only identical, current builds play together. The network protocol (NETVERSION 21 in 1.0: the swing melee, akimbo and revolver fanning blocks; 17 from v0.1.15) always carries the VR shot sample (hand ray, head direction, the melee block: swing, throw, guard, the akimbo off hand's aim and the fan state) in every input update; flat clients send it inactive. It also has voice and VR body pose channels. There is no negotiation and no support for older clients or servers, which are refused at connect.

## Hit Feedback mod

A small gameplay mod shipped with the game and loaded by default (play/join scripts and the
launcher): enemies taking damage throw extra blood (more for harder hits), now and then a scrap of
gibs and a splat on a nearby wall; machines (drones, recon cars, tanks, turrets) throw sparks and
smoke, ricochet and sometimes shed scrap. Damage, health and AI are unchanged. Set
`EDUKE32_VR_HITFEEDBACK=0` to play without it. It is an ordinary EDuke32 CON module
(`mods/hitfeedback/hitfeedback.con`, `-mx hitfeedback.con`), so it also works in other EDuke32
builds. In multiplayer the server decides damage and must load it too; the brief sparks and puffs may not
reach other players before they fade; the gibs, splats and scrap reach everyone.

## Known limits

- The desktop window mirrors the left eye at the eye resolution; a window
  manager may clamp it to the monitor, which does not affect the headset.
- Mirrors render per eye from the front pass camera (not in the back half of a
  steep-pitch split view); frames with a visible mirror use the per-eye path.
- Steep head pitch and room-over-room maps render through the per-eye path
  instead of multiview (see FULL_PITCH.md).
- Weapons without a mapped held model (and tinted HUD palettes) use the
  controller-attached 2D ART card.
- No headset comfort/performance qualification yet.

## Performance notes

- While an OpenXR session runs, `xrWaitFrame` paces the game: the native
  `r_maxfps` limiter, desktop vsync and `r_glfinish` are bypassed so the game
  can run at the headset's refresh rate.
- Ordinary frames render both eyes with one multiview submission. Steep-pitch,
  room-over-room and mirror frames use the per-eye path (about 2x draw calls).
- The flat desktop mirror pass is skipped in XR; mirrors are drawn per eye.
- Lower `EDUKE32_XR_RENDER_SCALE` first if the headset drops frames.

### Foveated rendering

Foveated rendering is set in **Options > VR Setup**: **Foveated rendering** (`vr_foveation`) and **Foveation strength** (`vr_foveation_level`).

**Modes:**
- **Off** (the default). In the lab, foveation cost more than it saved (see the measurements below).
- **Auto** uses eye-tracked foveation on a Steam Frame and is off on other headsets.
- **Fixed** keeps full detail around each lens centre.
- **Eye tracked** keeps full detail where you look, using `XR_EXT_eye_gaze_interaction`. It falls back to fixed when there is no eye tracker, or after half a second without a tracked gaze.

**How it works:**
- Single-pass frames render each eye twice in the same multiview pass. One view covers the whole field of view at reduced resolution; the other is a full-resolution inset around the gaze or lens centre.
- The two are blended into the headset image: a full-detail circle with a soft edge, and the upscaled periphery outside it.
- Inside the circle, pixels are identical to unfoveated rendering.

**Strength:** Low, Medium and High render the periphery at 60%, 50% or 40% of the resolution per axis. The inset is the same fraction of each view, so about 72%, 50% or 32% of the pixels are rendered.

**When it applies:**
- Per-eye frames (steep pitch, room over room, mirrors) are drawn unfoveated.
- HUD and menus are drawn after the blend, at full resolution.

**On the Steam Frame:**
- **Detection:** the Frame is detected from the SteamVR system name, or from SteamVR reporting an eye tracker. This covers standalone and streamed play. `EDUKE32_XR_HEADSET=frame` (or `=other`) overrides the detection.
- **Streaming:** SteamVR's foveated streaming is separate and automatic. This setting reduces the game's own rendering cost.

**Method** (`vr_foveation_method`, console only):
- **0, inset views** (the default): as described above.
- **1, masked**: radial density masking. Each eye renders once at full resolution with the usual two views, so there is no extra geometry. Outside the full-detail circle, a depth mask culls 2×2-pixel blocks before anything is drawn: every other block, then three in four beyond twice the radius. The blend pass fills them from their neighbours.
  - Masked also stands in automatically when the GL driver lacks four-view multiview.
  - It saves shading only where the GPU rejects masked pixels before shading them. The game's shaders can discard pixels, which keeps some GPUs from rejecting early.

Measured in the software-rendering lab at 1920×1440 per eye (supersampled; the modes interleaved in one run, 15 samples each): off 62.7 ms per frame, inset 72.2 ms, masked 107.7 ms.
- The inset method saves about 14 ms of scene shading, but its resolve (upscale blits plus the circular blend over the inset) costs about 24 ms.
- Polymost's per-pixel shading is cheap, so the fixed full-resolution resolve outweighs the savings there.
- Whether a real GPU, such as the Steam Frame's, comes out ahead is untested.

`EDUKE32_XR_RESOLUTION=WxH` beyond the runtime's view limit supersamples: the game renders at that size and each frame is filtered down into the largest swapchain the runtime allows.

Foveation trades extra vertex work (four views instead of two) and a blend pass for fewer shaded pixels. It pays off when the GPU is fill-limited, as on a standalone headset at native resolution.

## Held weapon models

Every stock weapon can be held as a 3D model. The pistol keeps its calibrated
family on its pickup tile (21); the others use reserved tiles `30020 + weapon
index` (2 shotgun … 12 flamethrower), so world pickups keep their sprites. The
launcher maps `duke-vr-assets/v6-original`: original, redistributable models
built from primitives in a chunky Duke 3D style with palette-quantised,
unfiltered skins (Duke Nukem Forever was used only as visual reference). Older
private packages are used only if v6 is missing and never with `--release`.
Models need `tag_muzzle` and `tag_palm_left`/`tag_palm_right` (or `tag_grip`);
frames are chosen from the native weapon counter as `fire_NN`, holding the
nearest earlier authored frame, else `rest`. An optional `<skin>_glow.png`
becomes a DEF glow map (muzzle flash), drawn by the explicit held-model path
(multiview collection falls back to per-eye for that model). While a held
model is shown the native 2D weapon/hand ART for that weapon is suppressed;
tinted HUD palettes (underwater, night vision) fall back to the 2D card.
Verified with `tools/vr/smoke_xr_weapons.py`: every weapon drawn in hand,
counter-keyed fire frames advancing, native shots and haptics for each.

Hands: 16 segments per hand follow OpenXR hand-tracking joints when available
(`EDUKE32_XR_FINGER_TRACKING=1`), otherwise button poses (fist, point,
trigger, relaxed); with a weapon they take that weapon's solved `hold_*` pose.

Mods / Alien Armageddon: `EDUKE32_XR_HUD_MODEL_MAP` (lines `hudTile modelTile`)
selects a held model from the HUD weapon tiles a frame draws; the choice holds
through animation tiles until the selected weapon changes (one-frame latency on
switches). The launcher builds this map for AA from v6's
`metadata/aa_inventory.json` (69 families on tiles 30100+). Verified through
AA's real start flow with `tools/vr/smoke_xr_aa_weapons.py`: the controller A
button advances AA's opening screens, and AA's character-select cursor follows
the weapon hand's pointing (tracked yaw/pitch feed the native look input) or
the right stick.

Other players (and you, in mirrors) are drawn with the `vr_duke` model on the
native APLAYER action tiles and hold their current weapon: its held model is
placed with `tag_grip` on the model's animated `tag_weapon_right` instead of
the classic pickup icon over the head. This also works in flat (non-XR)
builds that load the same DEF. The first-person body is the same model with
the head and arms hidden. VR assets are authored with MD3 +Y to the model's
right, so the native sprite path draws tagged player models x-flipped.

World models in XR: native sprite models (third-person players, HRP props)
are placed in camera-relative Build units and mapped with the world pass's
own rotation in XR views; previously any head pitch sheared them. Verified in
multiplayer with `tools/vr/smoke_xr_mp_body.py` (dedicated server, flat peer,
XR peer: the flat player is drawn holding his weapon at level and -20 deg
pitch, and the XR player's swing throw spawns the pipebomb on the server).

Trigger gating: a frame hitch no longer re-arms the trigger release gate
(only invalid tracking or a gap over 2 s do), and held models stay visible on
slow frames; firing itself still needs a fresh tracked sample.

## Redistributing

`package/vr/make_release.py OUT` assembles a redistributable tree: launcher,
DEF builder, AA compatibility CON, docs, GPL text, the binary and a source
archive of the current commit, plus only the v6-original models, skins, hand
rig and metadata. The asset manifest's `release_excludes` (private reference
tiles and comparison sheets) are enforced, and the DEF builder must succeed
with `--release` on the assembled tree. No game data is included; players
supply their own DUKE3D.GRP or AA install. Nothing is uploaded. The Voxel Duke builder ships as
code only (`build_voxel_pack.py`, `voxelpack/`): players who put their own `voxel_duke3d.zip`
next to the game get it built and loaded as the default model set by `eduke32-vr-play`.

Tracked pitch note: with `EDUKE32_XR_STICK_PITCH=0` native view centering
(hard landings, auto-centering) is cancelled instead of locking tracked aim;
previously it could disable VR shots and held models indefinitely.

## Immersive pipebombs

With the pipebomb selected, hold the weapon-hand trigger, swing and let go:
the bomb leaves your hand with the controller's measured velocity (peak of the
last 120 ms; releases under 1 m/s don't throw). The native pipebomb actor,
bounce, fuse, damage and multiplayer replication are unchanged: the swing
speed (0.75 m/s steps up to ~11 m/s) and direction travel in spare bits of
the existing hand-shot sample, and the host releases the bomb on that tick.
In remote-detonation mode the detonator replaces the bomb in the throwing hand
(native flow); its trigger detonates. Verified with
`tools/vr/smoke_xr_throw.py`.
