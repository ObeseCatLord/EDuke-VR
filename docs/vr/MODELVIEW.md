# Model viewer: held weapons and hands in about a second

`tools/vr/modelview.py` renders held weapon models together with the VR hands holding them. It uses the
game's own VR draw path, so a modeller can check a model in seconds. Before this tool, every look went
through the software XR lab: Monado, lavapipe, a level and the game loop, one lab at a time behind the
lab lock. That took minutes per check. A lab capture is still the final proof for anything that depends
on the level or on game logic, such as firing, shot zeroing, wrist watches or multiplayer.

| | modelview | software XR lab (`smoke_xr_scene.py` + `mkscene2.py` views) |
|---|---|---|
| one weapon, 9 views + sheet | **1.6 s** (game process 0.8 s, of which drawing 0.1-0.2 s) | about 13 s of game time per weapon, after about 18 s of startup and level load, plus Monado/lab setup, behind the lab lock |
| pistol, shotgun, chaingun + Life's a Beach chaingun (two game sets, in parallel) | **4.0 s** in all (renders 1.2 s) | rb + rv runs: 141 s of game time each, one after the other |
| every base weapon + four Life's a Beach reskins (16 weapons, 144 views) | **14.6 s** in all (renders 2.3 s, the rest is PNG, sheets and pickup fits) | not done in one lab run |
| from the modeller's asset tree (`--assets`, `build_vr_pack.py` first) | + 0.3 s | the launcher's build step + the lab |

The machine was loaded by other jobs during these runs. llvmpipe was used throughout.

## Usage

```sh
# A built pack (zip or folder):
python3 tools/vr/modelview.py --pack work/release-1.0c/make_release/eduke32-vr/vrpacks/voxel-original.zip \
    --out work/mv --weapons pistol,shotgun,chaingun,vacation:chaingun
# The modeller's asset tree (the pack is built from it on each run, as the launcher does):
python3 tools/vr/modelview.py --assets work/vx/assets --pack-dir voxel-original --out work/mv --weapons chaingun --watch
# A HUD frame (fire_NN, reload_NN, alt_NN, ...: the model's frame names are listed in OUT/<weapon>.txt):
python3 tools/vr/modelview.py --pack PACK --out work/mv --weapons pistol --frame fire_03 --frame reload_08
# Other games on EDuke32 (their own data, the pack's game overlay / AA set, their HUD-tile maps):
python3 tools/vr/modelview.py --assets work/vx/assets --out work/mv --weapons fury:list,awol:list,aa:list   # what each set holds
python3 tools/vr/modelview.py --assets work/vx/assets --out work/mv --weapons fury:loverboy/210,fury:hud=6006 --frame hud:5960
python3 tools/vr/modelview.py --assets work/vx/assets --out work/mv --weapons awol:beretta,aa:glock
# Check against lab captures of the same views (lab shots are named <weapon>-fp/side/top/left/thumb/back.png):
python3 tools/vr/modelview.py --pack PACK --out work/mv --weapons pistol,vacation:chaingun --no-support \
    --compare base=work/shots/rb --compare vacation=work/shots/rv
```

- `--weapons` takes a comma list. Each entry is `pistol`, `shotgun`, `chaingun`, `rpg`, `pipebomb`,
  `shrinker`, `devastator`, `tripbomb`, `freezer`, `detonator`, `expander` or `flamethrower`. Prefix a
  name with `vacation:`, `dukedc:` or `nwinter:` for an add-on reskin. That set's process loads the
  add-on's GRP, so the pack's add-on overlay applies exactly as in the game. Use `tile=N` for any
  held-model tile. Each game set runs as its own game process, and the sets run in parallel.
- Other games: prefix `fury:` (Ion Fury), `awol:` (A.W.O.L.) or `aa:` (Alien Armageddon 5.66). The set's
  process starts that game's own data the way `eduke32-vr-play` does:
  - Ion Fury: `-j <install> -j package/vr/games/fury -gamegrp fury.grp`, so the pack's `fury` game
    overlay loads (found by `fury.def`) with its DEF, hand rig and HUD-tile map.
  - A.W.O.L.: the same with `awol.grp` (overlay found by `data/awol_names.con`).
  - Alien Armageddon: Duke's GRP plus `-j <install> -j package/vr/aa566 -g AA.grp -x eduke32_vr_aa566.con`,
    so `vrpack_aa.def`, `hand-rig-aa.txt` and `hud-model-map-aa.txt` load.
  - Install folders: `--fury-dir` (default the Steam folder), `--awol-dir` (`~/LargeGames/Games/awol`),
    `--aa-dir` (`~/LargeGames/Games/alien_armageddon_566`). They are read-only in the sandbox.
- Names in any set:
  - `NAME`: the model the set's hand rig holds as `hold_NAME`, or as the only `hold_*_NAME`
    (`fury:loverboy` is `hold_fury_loverboy`).
  - `hud=N`: the model HUD tile N shows, in the frame the HUD-tile map names for it.
  - `tile=N`: a held-model tile.
  - `/N` after any of them: the pickup sprite tile to compare in the `pickup` view (`fury:loverboy/210`).
  - `SET:list`: write `OUT/<set>-list.txt`, every hold (tile, name, model) and the HUD-tile map
    (HUD tile, model tile, frame name), without rendering.
- `--frame hud:N` shows the frame HUD tile N maps to, for the weapons whose model that HUD tile shows
  (others skip it); the report names it (`frame fire_02 2 from hud:5960`).
- `--views` lists the views to render. The default is all of them.
  - Lab views: `eye`, `side`, `top`, `left`, `back`, `thumb`. These use the lab's `mkscene2.py` head poses,
    left eye, 63 mm IPD and field of view. The `eye` view is the lab's `fp` view.
  - Auto-framed views:
    - `pickup`: the weapon alone from its left, muzzle left, at a 10 degree field of view.
    - `rear`: grip, thumb and forearm seen from behind.
    - `under`: the weapon seen from below.
  - Custom views:
    - `head:X:Y:Z:YAW:PITCH:ROLL` sets a head pose in metres and degrees, as in `smoke_xr_scene.py`.
    - `orbit:YAW:PITCH:FOV:HANDS` sets an auto-framed view.
- `--no-support` drops the off hand's support grip on two-handed models. By default the grip is shown. In
  the game it appears only while the off hand grabs, so it is absent from the lab captures.
- `--offhand` draws the off hand in the rig's relaxed pose at the lab's controller spot.
- `--trigger 0..1` sets how far the index finger curls, as the trigger pull does in the game.
- `--shade N` sets the model shade. The game uses the player sector's shade, capped at 24.
- `--size WxH` sets the image size. The default is 1280x800, the lab capture size.
- `--watch` renders again whenever the pack folder, or the asset pack directory, changes.
- `--offset X,Y,Z` moves the controller and every lab head pose together, in metres (see below).
- OUT must be a new or empty folder, or an earlier modelview output: the tool refuses any other folder,
  because it replaces files named like the views (lab capture folders use the same names).
- With `--assets`, the pack is built inside the sandbox, where only OUT is writable, so the asset tree
  cannot be changed by the tool.
- `--frame fire_NN` for a counter the model does not author shows the nearest earlier authored
  `fire_NN`, as the game holds it; the report says `frame fire_04 4 held for fire_05`.

Output in OUT:

| file | contents |
|---|---|
| `<weapon>-<view>.png` | one image per view |
| `<weapon>.png` | a sheet of all views with the numbers |
| `<weapon>-pickup-vs-sprite.png` | the level model, turned to the pickup sprite's angle, beside the sprite |
| `<weapon>-<view>-vs-lab.png` | with `--compare`: lab, viewer and their difference inside the model's silhouette (`--compare` adds about 2 s per view) |
| `<weapon>.txt` | the engine's report: frame names, the frame used, every tag in metres (model axes: +X forward, +Y right, +Z up), bounds, hold and support pose names, measurements, per-view time |
| `summary.json` | everything above plus timings and the game logs |

## Numbers

The engine measures these numbers from the hand it actually placed, not from the rig file. The terms and
signs are those of `package/vr/voxelpack/holdaxis.py`, and the results agree with
`work/vx2/holdaxis_release.json` for every base weapon. Examples: pistol dy -0.044 / dz -0.096 (-0.043 /
-0.096 there); freezer roll 90, dy -0.180, dz 0.075.

| name | meaning |
|---|---|
| `measure yaw` | the forearm against the bore seen from above. 0 means straight back. Positive means the forearm cants to the weapon's left. |
| `measure pitch` | the forearm against the bore seen from the side |
| `measure roll` | the back of the hand about the forearm. 0 means it faces right. |
| `measure dy`, `measure dz` | the wrist's offset from the muzzle-height bore line, in metres. Positive dy is left of the bore; positive dz is above it. |
| `palm_from TAG` | the palm joint's offset from the grip tags (`tag_palm_right`, `tag_grip`), in mm along the bore, to the left and up. It is an offset, not a test that the tag lies inside the hand mesh: e.g. pistol -13 / -26 / 0 means the palm joint is 13 mm behind and 26 mm right of `tag_palm_right` (the hand's own thickness). |
| `support_palm_from tag_support` | the same for the off hand against `tag_support` |
| `pickup vs sprite` | silhouette IoU of the `pickup` render against the pickup ART tile, at the sprite's size. The best turn and side are searched, and the sprite's turn is reported; for example, the pistol pickup is drawn turned 8 degrees. The traced base models score 1.00, as `spritematch.py` reports. The Poison Shooter is modelled after the HUD, so it scores lower by design. |

## How it works

The `-vrmodelview SPEC` option is parsed in `cmdline.cpp`. In `app_main` it runs after normal startup,
which loads the GRP, the CON, the pack's DEF modules (`vrpack.def`, or the add-on overlay's) and sets the
video mode. It runs before the menu or any level, and the game exits when it finishes.
`G_XRModelView` is in `source/duke3d/src/vr.cpp`, inside the VR code's own namespace, so it calls the real
functions:

- Placement uses `heldMuzzlePosition` and `heldModelTransform`. These were extracted from
  `weaponMuzzle` and `prepareHandModelFallback` and are shared with them. The palm tag sits on the
  controller grip position and the model turns with the aim pose. The lab's remote controller reports one
  pose for both grip and aim.
- Hands use `handRig()`, the pack's `hand-rig.txt`, with the hold for the model's tile and the support
  pose for the off hand. They go through `heldModelFrame`, `curlIndexFinger`, `placeHandJoints` and
  `skinHandShell`. Rig segments are used when there is no shell.
- Model frames use `md3_getframeindex`, by name.
- Cameras use `makeEye` with an OpenXR view (pose and FOV angles), then `eyeState`, and finally
  `renderDrawRoomsQ16` once for the native GL state.
- Drawing: the image is cleared to a key colour, then `renderPrepareMasksQ16`, `worldModelMatrix`,
  `polymost_xrBeginModelDraw` and `polymost_md3drawcontext` run. This is the same order as the game's
  held-model pass and `G_XRDrawDesktopBodies`. The result is read back with
  `eduke_xr::captureFramebuffer`.

The camera and model fog need a sector. The tool writes a one-sector board (85 m square, 1.4 km tall) and
loads it with `engineLoadBoard`. No actors and no game logic run. The pickup sprite is written straight
from the tile's ART with the game palette.

The engine mode starts no OpenXR session; `EDUKE32_XR` is unset, as in `--desktop` play. It sets only
`EDUKE32_XR_MODELS=1`.

## Match against the lab

The viewer ran with `--no-support --compare base=work/shots/rb --compare vacation=work/shots/rv` on the
1.0 release pack (`work/release-1.0c/.../vrpacks/voxel-original.zip`). Its pistol, shotgun, chaingun, hand
shell and Poison Shooter MD3s are byte-identical (md5) to `work/voxrel-assets`, the lab's asset tree.
Inside the viewer's silhouette the lab pixels are the same model; one brightness gain per channel is
fitted for the level's shade and fog. The table gives the mean absolute difference (0-255) at no shift,
at the best shift searched within +-8 px, and with the lab image 4 px off (for scale). All 24 views:

| weapon | eye (`fp`) | side | top | left | thumb | back |
|---|---|---|---|---|---|---|
| pistol | 6.8; 0,2: 3.0; 12.2 | 3.6; 0,1: 3.6; 12.1 | 3.3; 1,0: 2.6; 19.2 | 6.4; 0,-3: 2.3; 15.2 | 7.7; 0,-6: 3.3; 12.4 | 1.2; 0,1: 1.2; 9.8 |
| shotgun | 11.7; 0,3: 6.5; 15.4 | 4.7; 0,1: 4.6; 18.7 | 6.9; -1,-1: 3.8; 15.5 | 4.5; 0,-1: 4.4; 20.1 | 4.3; 2,0: 3.7; 8.0 | 1.6; 0,1: 0.7; 10.4 |
| chaingun | 6.4; 1,1: 5.8; 12.3 | 3.3; 0,-2: 1.6; 9.6 | 11.9; -1,-5: 2.5; 14.7 | 4.1; 0,-1: 3.7; 10.7 | 6.7; 1,-1: 6.4; 9.0 | 4.6; 0,-3: 1.1; 9.7 |
| Poison Shooter | 5.4; 0,2: 3.3; 11.0 | 2.3; -1,-1: 1.7; 8.4 | 2.3; 0,0: 2.3; 14.2 | 4.5; 1,-2: 3.3; 9.1 | 4.6; 1,-3: 4.3; 6.6 | 3.5; 0,-2: 1.4; 9.7 |

(cell: diff at 0 px; best shift y,x: diff there; diff 4 px off)

Every best shift is within 0-6 px at 1280 x 800 (none at the edge of the search). The largest are the
close views (thumb 23 cm, top), where 6 px is about 2 mm. That is the size of the game's own position
rounding: model roots and eyes are whole Build units (2.6 mm horizontally). The lab's player stood at
other sub-unit positions, so the rounding falls differently. `--offset X,Y,Z` moves the head and
controller together by less than a unit, which changes only that rounding. A 3 x 3 sweep (0 / 0.87 /
1.74 mm in x and z, pistol and shotgun, 12 views) moved individual residuals by up to 5 px, e.g. pistol
thumb 6 -> 3 -> 8 px and shotgun eye 3 -> 0 px. The best phase brought 10 of 12 views to 0-1 px, but no
phase zeroed all of them: the pistol's `left` view kept 3 px in every phase. The remainder is consistent
with the FOV (taken from a two-decimal lab log line) and the guessed 63 mm IPD. The geometry (placement,
hold, hand shell) is the game's.

These things differ from the lab by design:

- Wrist watches (`EDUKE32_XR_WRIST_HUD`): the red digits on the lab's forearm. The viewer does not draw
  them.
- The lab's off hand: Monado's static tracked hand joints, posed from finger tracking. The viewer's
  `--offhand` uses the rig's relaxed pose instead.
- The level's lighting, which the fitted gain covers.

Comparison images are written as `OUT/<weapon>-<view>-vs-lab.png`.

## GPU safety

The wrapper always re-executes itself inside bwrap:

```sh
bwrap --ro-bind / / --dev /dev --proc /proc --tmpfs /tmp --tmpfs /run/user --unshare-pid --unshare-net \
  --die-with-parent --bind OUT OUT --clearenv ...
```

- `/dev` is bare, with no `/dev/dri` and no `/dev/nvidia*`.
- `/tmp` is private, so the Xvfb socket cannot collide with the lab's `:105` or with Blender's displays.
- The network namespace is private, which also makes abstract X sockets private.
- Read-only inputs under `/tmp` are bound in explicitly.

Inside the sandbox:

- The tool refuses to start if any GPU device node is visible. Running the inner mode outside the
  sandbox prints `REFUSED` and exits 3.
- Xvfb uses `-displayfd`, so no fixed display number is needed.
- The game and Xvfb get Mesa software GL only: `LIBGL_ALWAYS_SOFTWARE=1`, `GALLIUM_DRIVER=llvmpipe`,
  `__GLX_VENDOR_LIBRARY_NAME=mesa` and the Mesa EGL vendor file. Xvfb needs these too: without them its
  GLX loaded `libEGL_nvidia`, and it crashed at the bare `/dev`.
- Every 50 ms the tool checks every process's mapped libraries and open files, as `software_xr_lab.py`
  does. It also catches `libGLX_nvidia` and `libEGL_nvidia`, through the token `_nvidia`.
- A run fails unless the game logged `OpenGL driver: llvmpipe`.

The tool never launches anything on the desktop and never needs the lab lock. Linux only.

## Limits

- The full IK body (`ikbody` rigs) is not drawn. The voxel-original rig has none; with such a rig the
  game would draw wrist-cut hands and the body's arms.
- Game start-up time differs by set: base about 0.6 s, Ion Fury and A.W.O.L. about 2.5-3 s, Alien
  Armageddon about 9 s (its scripts). Sets run in parallel. Not wired up: Demon Throne and AMC Squad
  (AMC needs the `eduke32-xr-amc` build).
- AA's other playable characters (`pchar` 1-7) have their own hands; the viewer shows Duke's (pchar 0).
- `--watch` starts a new game process for each change (about a second). Models are not reloaded inside
  a running game.
