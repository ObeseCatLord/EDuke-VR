# Modelling voxel weapons for the Voxel Duke pack

How the hand-modelled weapons of the Voxel Duke pack are made: the weapons Voxel Duke Nukem 3D has no
voxel for (detonator, World Tour Incinerator), the Life's a Beach reskins and the Alien Armageddon arsenal.
Every weapon is a **recipe** (`recipes/<set>/<name>.py`) that assembles a `voxmodel.Model` from

- **original parts**: MagicaVoxel files `parts/<name>.vox` (+ `parts/<name>.txt`: origin and what it is), drawn
  with code by a drawing script `parts/src/<weapon>.py` (`make_parts.py`) and editable in
  [MagicaVoxel](https://ephtracy.github.io/); the older text format `parts/*.json` still loads;
- **procedural parts**: boxes, cylinders, cones, lathes, rods, coils written in the recipe;
- **Voxel Duke parts**: boxes cut at build time from the player's own `voxel_duke3d.zip` (`m.vd(...)`),
  e.g. the shotgun's pistol grip or the freezer's side handle. They keep Cheello's colours.

`build_recipes.py` meshes the result on the held-weapon contract (see the `build_weapons.py` docstring):
MD3 v15, one surface, 64 units/m, muzzle +X, the v6 file's frames / tags / effect frames, palm tags on the
grip voxels' side faces, length matched to v6. `solve_holds.py` then solves the hand pose on the new shape. After the pack is built, `fit_grips.py PACK.zip --out NEW.zip --poses metadata/hand_poses_flat.json --assets metadata/assets` closes every hand round the finished models (rules in its header; look at the renders as well, the score does not see everything).

Sets: `base` (detonator, flamethrower), `vacation` (name = the stock weapon it reskins), `aa` (name = the
family id in `v6-original/metadata/aa_inventory.json`).

## Rules in force (they override anything older below)

1. **The pickup sprite is the model's side.** Seen from the sprite's own side (the weapon's left, muzzle to the
   left) the model must look identical to the pickup sprite: outline, parts, proportions, colours. One sprite
   pixel = one voxel in that view, so the sprite's size is the model's length and height (the game scale follows
   from that). The method is to **trace** it: `m.trace(tile, parts)` makes every sprite pixel the surface voxel at
   its place with its exact palette colour, and `parts` gives each part its hand-set cross-section across the
   width (round for barrels, tubes and grips; chamfered boxes for receivers; copies side by side for barrel
   clusters). Hand work adds what the sprite cannot show: triggers, the far side, top and underside detail, in
   the sprite's own colours (ramps sampled with `spritecolour.py`, `m.material(..., sprite=True)`). The sprite is
   read from the player's / builder's game data at build time (`EDUKE32_GAME_DATA`); the repository never holds
   it. A recipe keeps a hand-modelled fallback for builds without game data.
   Exceptions: the Life's a Beach Triple Poison Shooter follows its HUD design; items without a pickup follow
   their HUD frames.
2. **It is measured.** `spritematch.py` projects the voxel grid from the sprite's side and reports silhouette
   IoU, colour match and colour error against the sprite, and the same for Voxel Duke's model. A model is not
   done below Voxel Duke's score for the same sprite (base game baselines: about IoU 0.96-1.00, colour match
   0.92-1.00).
3. **Voxel Duke is a primary reference** wherever it has the item (for the widths of the parts, the top, the
   underside, front and back): its model goes on every reference sheet beside ours at the same angles
   (`voxview.py OUT ours.vox THEIRS.kvx`). Look, never copy its voxels. Where it and the sprite disagree, the
   sprite wins. Generated (Codex) views are a last resort for items with neither.
4. **Holds.** The trigger hand takes the rearmost real grip (the grip at or behind the trigger; the rear carry
   handle of a top-handle weapon), index finger on a modelled trigger; the off hand takes the forward grip
   (`support` mark). `validate.py` fails a model whose grip is forward of its support or whose trigger is out
   of reach. A weapon really held otherwise says why: `m.option(hold_note='...')`.
   **A closed hand comes first** (the user's review of 2026-12-07): the grip is inside a closed fist and the weapon
   points forward along the forearm. The hand may run a little into the model if that makes the grip convincing;
   what must not happen is a hand buried in the body, the gun poking out through the back of the hand, or an open
   hand with the weapon lying on it. The plain solver stops every finger where it first touches the model, so a
   palm laid against a fat body or a short stub never closes: such weapons take `hold=dict(fist={...})` (below),
   and a weapon whose sprite has no handle the hand can close on gets one that does not change the side view (a
   side handle sticking out across the width, as the Freezethrower's HUD frames show) or, failing that, a short
   peg under the rear that the fist hides.
5. **What ships.** No Voxel Duke data, ever. Alien Armageddon models built with pieces of AA's own voxels may
   ship and are listed (`AA-VOXELS.txt`, `docs/vr/PROVENANCE.md`). A pack with sprite-traced models records
   them (`pack.json` `sprite_traced`, `SPRITE-TRACED.txt`); releases ship the traced set by the user's decision
   (`make_release.py --game-data DIR`, default `~/.config/eduke32`).
6. **A set without a Duke body** leaves the third-person view, mirrors and other players as the game's sprites;
   a weapon, hand or foot it lacks is the game's sprite too (a standalone pack never borrows another set's).
7. **Sheet per model** (`modelsheet.py`, `spritematch.py`): game references | Voxel Duke at the same angles |
   Blender turntable | front view | sprite / model / difference with the scores | in-hand lab captures.

## Tracing workflow (how a model is made now)

```sh
export EDUKE32_VR_ASSETS=<scratch assets with v6-original / v7-original linked>
export EDUKE32_VOXEL_PACK=$EDUKE32_VR_ASSETS/voxel-original        # the set being built
export EDUKE32_GAME_DATA=~/.config/eduke32                         # DUKE3D.GRP, vacation.grp (EDUKE32_GAME_AWOL=<install> for A.W.O.L.)
python3 -I refsheet.py REFS sets=base,vacation                     # HUD frames and pickups to look at (scratch)
python3 -I spritecolour.py tile=22 grid=GRID.png                   # the sprite enlarged with a pixel grid: choose the parts' boxes
python3 -I voxview.py LOOK.png recipe=base/chaingun VD/22_RIPPER.kvx   # ours above Voxel Duke's, eight views each
python3 -I spritematch.py OUT vd=VD names=chaingun                 # the gate: IoU / colour match vs the sprite and vs Voxel Duke;
                                                                   # OUT/<name>.png (sprite | model | difference), OUT/<name>_style.png
python3 -I modelsheet.py SHEET.png md3=... refs=REFS/base/chaingun shots=capture.png   # turntable, HUD angle, front, captures
python3 ../build_original_voxel_pack.py --game-data ~/.config/eduke32 --update base/chaingun   # rebuild one model and its hold
```

A traced recipe:

```python
def traced(m):
    ok = m.trace(22, [                       # pickup tile; parts: the first whose box holds a pixel owns it
        dict(x=(0, 18), z=(11, 17), section='round', y=(4, 0, -4), group=('barrel_l', 'barrel_m', 'barrel_r')),
        dict(x=(19, 36), section='box', half=6.5, chamfer=2),
        dict(x=(70, 87), section='round', half=3.3),
    ])                                       # flip=True when the sprite shows the right side (muzzle to the right)
    if not ok:                               # no game data: build() falls back to by_hand(m)
        return False
    m.cyl('y', (31, 15), 1.3, (7, 22), 'grip')       # what the sprite cannot show (a side handle), in its colours
    m.animate('barrel_l', {3: dict(move=(2, 0, 0)), 5: {}})
    m.mark('grip', x=(78, 88), y=(-3, 3), z=(0, 12)); m.mark('trigger', x=(74, 77), z=(2, 5))
    return True
```

Part options: `section` ('round': each vertical run of pixels an ellipse across the width, a circle when `half` is
left out; 'box' with `chamfer`), `half`, `small` (the width of the shorter runs of a column: a grip under a tube),
`y` (copies side by side), `group` (moving part per copy), `mask` (a slanted split such as a slide), `z`. Widths
come from Voxel Duke's model (its width per column), the HUD frames and real proportions. The two side faces are
the sprite's pixels; across the width the sprite's own rows are carried round the section with a small shift from
line to line (Voxel Duke's mottled look), the underside takes the part's darkest tones. `m.stand_up()` stands a
traced item on end (pipe bomb); `m.option(pitch_deg=...)` levels a sprite drawn tilted (the pistol) so the sights
are parallel to the bore.

What the sprite cannot show is added INSIDE its outline, so the side view stays the sprite (the score stays 1.00):
`m.carve_inside(x, y, z)` cuts chambers, mouths, slots and grooves only where voxels remain on both sides (the
shrinker's crystal chamber, the devastator's launch mouths); `m.decal('top', ...)` paints the top faces after the
HUD frames (read-out windows, vents, ports, ribs); new parts go between the side faces (a crystal, crossbars).
Round sections: the voxels a row leaves uncovered from above take the sprite's rows a little further in, not its
dark outline rows (a lit crest, as on Voxel Duke's tubes); `under='mirror'` on a part gives an item that is seen
all round (pipe bomb, pineapple, conch) the same shading below as above instead of a dark underside.

`m.lay_flat()` turns a trace so the sprite faces up (a flat item seen from above: the voodoo ring's pickup).
A round part with `crest='round'` is lit along its crest only and takes the sprite's middle rows toward its sides
(the RPG: its sprite's pale highlight band otherwise covers the whole top). `m.decal(..., keep_side=True)` paints a
top / underside without touching the voxels the side view shows. A part given a `z` range splits a column: the
Freezethrower's machinery is a narrow strip (`z=(0, 12), half=5`) over the wide hull, so the plan has yellow
shoulders either side of the bay as Voxel Duke's has.

Sights: `m.iron_sights(front=dict(x=, top=), rear=dict(x=, top=), depth=, channel=, zero_m=)` cuts a front post
(the top rows narrowed to the centre line), a rear notch between two posts and, with `channel`, a groove along the
centre line between them, and marks `sight_front` / `sight_rear`. Put `top` on rows the sprite already has: sights
one row proud of the sprite cost the shotgun its score. `zero_m` pitches the model by atan(sight height / range)
so the line over the sights meets the shot at that range (`metadata/assets/<name>.json` `sights`: `zero_deg`,
`dip_deg`; `validate.py` wants them within 0.05 degrees). Lab proof: scene `sights.json` (down the sights, then
with the aiming laser on), and with `--env EDUKE32_XR_TEST_ADS=1` the log line `OpenXR sights: ... meets the shot
N m ahead`.

Feet: `build_boot.py` builds `recipes/base/_boot.py` (the Mighty Foot), `build_boot.py addon=vacation` builds
`recipes/vacation/_boot.py` into the add-on overlay (`addons/vacation/vr_boot.md3`: the sandal foot). Other games: `recipes/<game>/` with `CONTRACT = 'shotgun'` (the stock weapon it is held
like), `m.option(length_m=..., hud_tiles=[[first, last, 'rest'], ...])`; the pack carries them as a game overlay.

## The bar

- **Reference**: the weapon's own art in its game: every HUD frame (they show the weapon from behind and
  above, i.e. the top, the rear and one side) and the pickup sprite (the side view). `refsheet.py` cuts them
  from the player's game data into a scratch folder. The model must read as that weapon from the player's
  view and in the hand: silhouette, proportions, colour regions, and its telling details (tanks, gauges,
  nozzles, scopes, toy parts, labels). A reskin must not be the base weapon recoloured.
- **Really 3D**: model depth deliberately. Barrels and tanks are round, grips are narrower than receivers,
  scopes sit on top, magazines are thinner than the gun, side handles stick out sideways. A side silhouette
  extruded to one thickness is not acceptable. Check the top, rear and front views, not only the side.
- **Voxel Duke style** (compare with the stock voxel pistol and shotgun, shown in every preview):
  - density: metres per voxel = v6 length / the model's length in voxels. Stock: pistol 0.0068, shotgun
    0.0094, ripper 0.0116, RPG 0.0134. Aim at 0.006-0.008 for pistols (38-48 voxels long), 0.008-0.011
    for long guns (65-95 long), 0.010-0.013 for launchers; small throwables 0.004-0.006.
  - the Duke Nukem 3D palette only (materials are ramps of palette indices, `voxmodel.MATERIALS`);
  - chunky shading: the kit lights every material top-light / underside-dark, lightens convex edges and
    darkens creases and the lower outline. Add what a pixel artist would: fixed light highlight voxels
    along top edges, dark panel lines and grooves, rivets, a label, an LED (`shade=`, `paint`, `decal`).
  - detail level of the stock pistol / shotgun: 3-6 materials, a few accents, no noise for its own sake.
- **In the hand**: the grip must be a believable handle: 4-7 voxels wide (y), long enough for three fingers
  (>= 8 cm), with clearance around the trigger. The hold is part of the model: look at the hold views.

## Coordinates

KVX convention everywhere: **x** runs from the **muzzle (small x) to the rear**, **y** to the weapon's
**left** (model symmetric things about y = 0), **z** runs **down** (small z = top). Units are voxels, any
integers. All ranges are inclusive `(lo, hi)`.

## Recipe

```python
"""Life's a Beach water pistol (reskin of the pistol; HUD 2524-2531, pickup 21).
What it is and what the art shows; which parts are original and which come from Voxel Duke."""

def build(m):
    m.part('water_pistol_body')                         # parts/water_pistol_body.vox, where it was drawn
    m.cyl('x', (0, 4), 1.2, (-3, -2), 'white')          # nozzle: axis x, centre (y, z), radius, x span
    m.vd('weapons/28_SHOTGUN', box=[(66, 87), (0, 5), (9, 24)], at=(20, -3, 9))   # a Voxel Duke piece
    m.mark('grip', x=(26, 39), y=(-2, 2), z=(10, 21))   # required
    m.mark('trigger', x=(20, 22), z=(9, 12))
    m.mark('muzzle', x=(-3, 2), z=(2, 6))
    m.option(flash_colours=((235, 245, 255), (120, 170, 235)))
```

`voxmodel.Model` (read its docstrings):

| call | makes |
| --- | --- |
| `box(x, y, z, mat)` | solid box; `mat=None` carves |
| `cyl(axis, c, r, span, mat, r2=, hollow=, squash=)` | cylinder / cone / tube along an axis; `c` = centre in the two other axes |
| `lathe(axis, c, [(pos, r), ...], mat)` | body of revolution (nozzles, bottles, domed tanks) |
| `ellipsoid(c, radii, mat)`, `wedge(...)`, `line(p0, p1, r, mat)`, `coil(...)` | balls, slopes, rods / straps / raked grips, hoses and springs |
| `part(name, at, flip=, orient=, legend=)` | an original part (`parts/<name>.vox`); `legend` recolours it |
| `save_vox(path, x=, y=, z=)` | the model (or a box of it) as a MagicaVoxel file |
| `vd(rel, box, at, orient=, flip=, stretch=, drop=, recolour=)` | a piece of a Voxel Duke voxel |
| `paint(x, y, z, mat, shade=, only=)` | recolour existing voxels in a box |
| `decal(face, at, rows, legend)` | pixel art on the outermost voxels of a face (labels, gauges, panel lines) |
| `stripes(...)`, `mirror_y(...)` | hazard bands; copy one side to the other |
| `glow(x, y, z)`, `glow_material(name)` | fullbright voxels (LEDs, energy cells, blades) |
| `material(name, [palette indices dark..light])` | a custom ramp |
| `mark(name, x=, y=, z=)` | `grip` (required), `trigger`, `muzzle`, `support`, `led` |
| `option(...)` | `flash_colours`, `flash=False`, `handlebar=True`, `grip_axis=(dx, dz)`, `upright=True`, `muzzle='v6'`, `length_m=`, `scale_axis=2`, `palm=(x, y, z)`, `hold={...}` |

`shade=N` fixes a voxel's ramp step (0 dark .. 6 light) instead of the automatic lighting.

Marks drive the fit to the hand:

- `grip`: the voxels the trigger hand wraps. The palm tags are the centroids of its two side (±y) faces and
  the model is moved so the right palm sits where v6's does; the grip axis is the grip voxels' long
  direction in the side view (`grip_axis` overrides). Keep the box on the handle only.
- `trigger`: the trigger blade; the index finger pad goes on its front face. No trigger: all fingers wrap.
- `muzzle`: the box whose front-most slab is the muzzle (flash and shots leave there). Default: whole model.
- `support`: where the off hand holds (a fore-end, a side handle). Default: v6's point.
- `handlebar=True`: the grip is a horizontal side handle held palm-down; `upright=True`: a thrown / placed
  item held like a can (pipe bomb); `palm=(x, y, z)`: worn items (the hand sits at that point).
- `hold={...}` tunes the solver (`poses.py`): `wrap_deg` (default 0), `wrist_pitch_deg` (default 0), `slide_up` (m along the grip),
  `knuckle_gap`, `roll_deg`, `dorsal=[x, y, z]`, and two modes:
  - `fist={}` or `fist=dict(r=0.019, half=0.017, top=None, clear=None)`: the fingers close round a nominal handle
    (a box on the grip axis through the palm point, `r` half its depth, `half` half its width, in metres) instead
    of the model's triangles, and the thumb closes over them: a closed fist whatever the handle's shape. `top` /
    `clear` keep the weapon above / away from the grip as an obstacle. No trigger finger is sought. The thumb
    closes round the handle's far side (`poses.thumb_wrap`: the web on the back strap, the thumb along the far
    panel, high, pointing forward; under the bar for a side handle held palm down), against the fingers' wrap;
    `thumb='over'` keeps the older fold of the thumb over the index finger.
  - **The forearm runs straight back from the grip, parallel to the bore from above and from the side** (the user's
    review of 2026-12-07): a wrap turns the whole hand, wrist and forearm included, about the grip axis, which on
    an upright grip cants the forearm to the left; so the defaults are no wrap and a level wrist (the hand shell's
    forearm rides the wrist joint, which keeps the palm's orientation: a straight wrist). Check with
    `python3 -I holdaxis.py`: per hold the forearm's yaw / pitch / roll against the bore (target 0), its offset
    from the bore line, and how far the thumb tip has closed past the grip's centre plane (> 0 = round the far side).
  - `worn=dict(segment='middle_proximal', at=0.5)`: nothing is held; the hand is the open relaxed pose and that
    finger segment sits at the `palm` point (a ring's band). Use with `handlebar=True, dorsal=[0, 0, 1]` for the
    back of the hand up, which also serves the left hand when the model is symmetric about y = 0.

The off hand has its own pose on the `support` mark (`solve_supports.py`, run by the builder after the holds:
`support_<weapon>` for both hands): a fist on a side handle (`bar`), under a pump or fore-end (`cradle`) or round an
upright peg (`peg`), chosen from the model's shape there or named with `m.option(support_hold=dict(kind='bar'))`;
`support_hold=False` leaves the off hand at its controller. The game shows it while the off hand's grip is held
near the support (two-handed aiming).

Looking at a hold without the lab: `preview.py holds=NAME` renders the pack's stored pose with the skinned hand
shell exactly as the engine poses it (checked against lab captures: the weapon hand in the lab is `source=hold`,
`--env EDUKE32_XR_TEST_HANDS=1` logs it; only the free hand follows the lab's static tracked joints).

## Part files: MagicaVoxel (`parts/<name>.vox`)

A part is a MagicaVoxel `.vox` file (first model of the file, at most 256 voxels a side) with the **kit palette**
(`vox.py`), which MagicaVoxel shows as rows of eight colours, one row per material the part uses (the
`materials:` line of `parts/<name>.txt` names the rows, top first; add a name there to use another material):

- columns 1-7: that material at a fixed shade, dark to light (a highlight, a groove, a label pixel);
- column 8: the material, **shaded by the builder** (top light, dark underside, lit edges). Use it for almost
  everything;
- the slots after the last material row: plain colours (the builder takes the nearest Duke palette colour).

The colours you see are neutral placeholders per material (`voxmodel.DISPLAY`), not the game's: the builder goes
by the slot number and takes the real colours from the Duke palette on the player's machine. Parts must not
carry colours taken from the game palette or from Voxel Duke's files.

Axes in the file: x = muzzle (0) to rear, y = the weapon's left, z = up. `parts/<name>.txt` holds
`origin: x y z` (where the part's low-x / low-y / top corner sits in the weapon's coordinates, so
`m.part(name)` puts it back where it was drawn), `materials: ...` and a line saying what the part is.

Drawing a part with code: `parts/src/<weapon>.py` has `PARTS = {part name: (draw(m), "what it is")}`; each
`draw(m)` models one part on an empty `Model` with the calls above, standard materials only, no Voxel Duke
pieces. `python3 -I make_parts.py names=<weapon>` writes the `.vox` and `.txt`. After that the `.vox` is the part:
re-run the script **or** edit the file in MagicaVoxel (keep its palette), not both. A new material goes into
`voxmodel.MATERIALS` (its ramp of Duke palette indices) and `voxmodel.DISPLAY` (its placeholder colour).

`build_recipes.py ... vox=DIR` also writes every built model as `DIR/<set>_<name>.vox` to look at in MagicaVoxel
(scratch only: a model may hold Voxel Duke voxels). The text format `parts/<name>.json` ("voxpart 1": layers of
character rows, see `voxmodel.py`) still loads.

Keep parts small and reusable (a grip, a stock, a tank, a lashing) and give them specific names; never edit a
part another recipe uses (copy it under a new name).

## Workflow

```sh
export EDUKE32_VR_ASSETS=<scratch assets with v6-original/v7-original linked>   # never the real folder
export EDUKE32_VOXEL_PACK=$EDUKE32_VR_ASSETS/voxel-duke   # a copy of a built pack (source/ = the extracted zip)
python3 -I refsheet.py REFS                                   # reference sheets (scratch; never commit)
python3 -I make_parts.py names=super_soaker                   # parts/src/super_soaker.py -> parts/*.vox
python3 -I voxview.py look.png recipe=vacation/shotgun        # quick look while modelling: 8 voxel views
python3 -I build_recipes.py names=vacation/shotgun vox=VOX    # MD3 + record (+ a .vox of the whole model)
python3 -I solve_holds.py names=vacation_shotgun jobs=2       # hold (names: <name>, vacation_<name>, aa_<name>)
python3 -I preview.py recipes=vacation/shotgun refs=REFS shots=SHOTS
                                                              # previews/vacation/shotgun.png: turntable, stock
                                                              # weapons at the same scale, hold, reference art,
                                                              # and SHOTS/vacation_shotgun*.png (in-game captures)
python3 -I validate.py                                        # add-on reskins are checked against the base weapon
```

In game (software XR lab, one at a time): `tools/vr/smoke_xr_scene.py --pack voxel --assets $EDUKE32_VR_ASSETS
--args=-grp /abs/vacation.grp --script SCENE.json` with `xr_weapons` / `xr_select N` console steps; the log must
say `add-on overlay ... (VACA1.MAP found)`. The pack's `pack.json` needs `"addons": {"vacation": "VACA1.MAP"}`
(`build_voxel_pack.py` writes it).

Checklist per weapon: reads as the weapon next to its HUD frames and pickup (turntable and player's view);
density in range; the stock pistol / shotgun beside it look like the same artist's work; grip in the palm,
index finger on the trigger, no finger through the model, wrist level; muzzle tag (red ring) at the muzzle,
palm tags (green / blue) on the grip sides, support (yellow) on the fore-end; effect frame shows the flash at
the muzzle.

## Licensing

Parts (`.vox`, drawing scripts) and recipes are original work and are committed; a part never holds Voxel Duke,
AA or game-art voxels. Built models are never committed: they can contain
Voxel Duke voxels, and the reference art they follow belongs to the games. Never use Duke Nukem Forever
assets. Reference sheets stay in scratch folders.
