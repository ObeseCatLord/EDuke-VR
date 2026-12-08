# Voxel weapons inventory

Status ledger for the hand-modelled voxel weapons of the Voxel Duke pack: every held weapon of the official
Duke Nukem 3D add-ons and of Alien Armageddon 5.66 that Voxel Duke Nukem 3D has no voxel for. How the models
are made: `package/vr/voxelpack/MODELLING.md`. Built models are never committed (they follow the games' art
and may hold Voxel Duke / AA voxels); only recipes, parts and builder code are.

Status values: **done** (validate passes, hold solved, reference sheet + Blender turntable + in-hand lab
capture checked, committed), **draft** (recipe exists, not through the checks), **todo**, **stock** (a plain
stock weapon Voxel Duke already covers; stays as it is), **n/a**.

## Handoff note (state at the commit that carries this note; read this first on a restart)

**Demon Throne worn gear (2026-12-09, code agent on `vr-mod-support`, models + engine):** the knight's **shield**
(`recipes/dt/_shield.py`) and his **armoured kick boot** (`recipes/dt/_boot_knight.py`), built by the new
`package/vr/voxelpack/build_gear.py game=dt item=shield|boot_knight` (gear modelled in metres, voxelised at 5 mm (the
shield) / 6 mm (the boot), smooth
form shading without mottle: brightness from the voxel shape's normal and ambient occlusion, colours interpolated along
each part's ramp; the ramps are the game art's own percentile colours mapped to kit palette indices, as
`spritecolour.py` does) into `exports/eduke32/games/dt/vr_shield.{md3,png}` / `vr_boot_knight.{md3,png}`, records
`metadata/assets/dt_gear_shield.json` / `dt_gear_boot_knight.json` (no `md3` key: not held weapons).
`build_original_voxel_pack.py --dt` runs both after the gunslinger's boot; `build_vr_def.py` maps a game overlay's
`vr_boot` on the Mighty Foot tile (30020; was `if game: pass`), `vr_shield` and `vr_boot_<character>` on game model
tiles with rig lines `shieldmodel TILE` / `charboot CHARACTER TILE` (last in the rig). `validate.py` checks them
(`vr_boot_*` against the boot contract, `vr_shield`: one frame, `tag_grip`, a record).
- Shield: 0.56 m round. Back (HUD 6736): horizontal planks with grooved seams and painted grain, a steel rim wrapped
  over the edge, 24 rivets, a leather handle on two posts at the grip and a strap loop round the forearm 0.19 m back.
  Front (APLAYER 9216-9220, 9313-9317 show it): steel with a sheen, rivets and an embossed skull (cranium, sockets,
  nose, teeth). Frame: the off hand's grip in the rig's hand axes (the face out of the back of the hand).
- Knight's boot (HUD 9323 / 9324): dark cloth wrap with raised diagonal bands, a spiked steel ankle cuff, three
  instep lames, a pointed toe cap with a rivet and a side spike, a greave down the shin with two spikes; plate edges
  in the art's pale blue. vr_boot contract (ankle origin, tag_toe). validate.py: `games/dt/vr_boot_knight` ok (9458
  vertices), `games/dt/vr_shield` ok (13146).
- Viewer: `tools/vr/modelview.py ... --weapons dt:gear=shield,dt:gear=shieldguard,dt:gear=boot,dt:gear=boot1 --hands
  dt:knight` (the shield on the left fist as held and raised across the face; the boots ankle-up).

**For the Ion Fury engine agent (`vr-fury-models`), names fixed by the model side (2026-12-07 evening):**

- **Shelly's hands** (rig `shelly`, `build_hands.py chars=shelly`): the pack's
  `exports/eduke32/games/fury/hands/vr_hand_{left,right}_shell.{md3,png,skin}`, the same skeleton, skin format and
  frame `bind` as Duke's `exports/eduke32/hands/vr_hand_*_shell.*` (so every hold / support pose applies unchanged).
  **How they are picked up (the engine agent's contract on `vr-fury-models`, checked 2026-12-07):**
  `recipes/fury/_hands.py` says `HANDS = 'shelly'` (commit `12622df`); `build_fury_pack.hand_chars()` reads it with its
  regex and finds `'shelly':` in `build_hands.py`, so it runs `build_hands.py chars=duke,shelly` (tested into a scratch
  stage: writes Duke's `exports/eduke32/hands/*` and Shelly's `exports/eduke32/games/fury/hands/*`, records
  `duke_hands.json` / `fury_hands.json`); pack.json gets no `game_hands` (that is only set for
  `characters/<char>/hands`, which Shelly does not use), so `build_vr_def.py` takes its default
  `games/fury/hands` for the fury overlay (`vr_hand_<side>_shell_fury`). The main voxel-original pack also carries
  them (`build_original_voxel_pack.py` runs `build_hands.py chars=all`, which includes `shelly`; constants only).
- **Loverboy hammer**: MD3 tag `tag_hammer` on `games/fury/loverboy.md3` (also `tags_m.tag_hammer` in
  `metadata/assets/fury_loverboy.json`), at the hammer spur on the rear top of the frame behind the cylinder, on
  voxels that never move (present in every frame). Done (`2359ea5`): `m.mark('hammer', x=(98, 102), y=(-1, 1), z=(3, 6))`
  in `recipes/fury/loverboy.py` (the spur's own voxels: a 3-voxel fin rising to z 3 at x 98-102 of the 121-long voxel),
  written out by the kit as `tag_hammer` (`build_weapons.POINT_MARKS` now has `hammer`; any recipe's `hammer` mark
  becomes that tag, the same in every frame). Built: `tag_hammer` = (-0.024, 0.000, +0.014) m in the MD3's axes
  (same units / axes as `tag_grip` = (-0.053, +0.008, -0.058); +X forward, +Y right, +Z up): 2.9 cm ahead of and
  7.2 cm above the grip tag, 0.7 cm above the bore. The vr-fanning engine side's 7 x 6 x 7 cm box round it covers the
  spur and the frame top behind the cylinder (0.40 m over 121 voxels = 3.3 mm a voxel: the cylinder's rear face,
  x 89, is 11 voxels = 3.6 cm ahead of the spur's centre, x 100, i.e. just outside the box's front face at 3.5 cm;
  the cylinder swings out to the left on the reload frame only).

**PART 3 ADDENDUM (after review; `ee071f2`..HEAD):**
- **Bows now use `m.option(palm_offset=N)`** (build_weapons / build_recipes, shared): each palm point N voxels further
  out from its own grip face, the LEFT one mirrored (the earlier `palm=` put both palm tags on the right of the riser,
  so a left-handed hold had the riser outside its fist). versa_bow `palm_offset=7.0`, fist half 40 mm: string clear of
  the shared hands by 13.8 mm / Wes's by 20.9 mm at rest, Wes's sleeve grazed 2 mm at fire_05, fire_06 / 07 past the
  shell's end. DT bow `palm_offset=5.5`, half 42 mm: the knight's shell clear at rest (20 mm) and at every draw frame
  (fire_05..07: 4.2 / 4.2 / 0.2 mm; DT frame indices 5-7, not AA's 4-6). Both hands seen in `preview.hold_sheet`
  (`work/vx4/hs_versa_bow.png`, `hs_dt_bow.png`): fists closed, the riser in the curled fingers on the thumb side
  (not centred in the palm: that is the price of clearing the string with yaw / roll 0). `bowshell.py` takes MOVF=<frame
  index that shows the string drawn> and FRAME=<index>.
- energy_saber's HUD map skips 10934 (its pickup tile); no HUD tile is claimed twice (AA 396 tiles, DT 140).
- Without the AA install the seven full-resolution recipes raise RuntimeError, which build_recipes counts as skipped.
- Holds of carbonite_rifle, annihilator and juicer re-seen with `--no-support`: closed fists on their grips.
- **Pickup IoU (viewer, `/<pickup tile>`):** plasma 0.99, railgun 0.98, incinerator 0.99, disintegrator 0.93, penetrator
  0.88, laser minigun 0.86, rolly 0.96, freezer_beam 0.75 (the added handle), chronolator 1.00, goop 1.00, carbonite
  0.99, eviscerator 1.00, cluster 1.00, thermal 1.00, ice 0.95, circular_saw 0.87, chainsaw 0.80, versa_bow 0.47 and
  spider_mine 0.44 (AA's own voxels against their sprites), juicer 0.57 and energy_saber 0.32 (their pickups are the
  can / the hilt alone: deviations by design). DT: cannon 0.91, hammer 0.79, axe 0.78, buzzsaw 0.74, bow 0.73,
  shadowblade 0.68, greatsword 0.54 (the swords are pitched -50 in the model, the sprites upright; outline glow peeled).
- Not run: a from-nothing `--dt` pack build (only `--update dt/...` and `build_boot.py game=dt`).
- Shared files touched this session (the mods branch has its own copies): `build_recipes.py` (AATRACE skip, release
  gate for aa, palm_offset), `build_weapons.py` (palm_offset), `build_boot.py` (game=), `validate.py` (overlay boot),
  `build_original_voxel_pack.py` (--dt).

**SESSION OF 2026-12-08, PART 3 (models only, viewer `--hands dt:knight`, no lab): DEMON THRONE KNIGHT DONE.** Commits
`3e0f8af`..`a3a9d0f` (+ this note). Build: `build_original_voxel_pack.py ... --dt "<install>/Demon Throne v3.03"` (or the
WGR2 folder; sets EDUKE32_GAME_DT, adds set dt, builds `games/dt/vr_boot` with `build_boot.py game=dt`); `--update
dt/a,dt/b` works with it (replaces `work/vx4/updt.sh`). New `recipes/dt/` (all `RELEASE = True`, validate ok):
- **bow** (BOW.KVX): `_gun.rotate_y` stands the diagonal voxel up (-45 degrees; the dotted one-voxel string closed at
  x 52); archer's hold as versa_bow (`palm=(39.5, -6.5, 49.5)`, fist half 45 mm: the knight's vambrace is thick);
  string drawn 6 / 12 / 18 voxels on 6763-6765; `bowshell.py`: string clear of the knight's shell by 24.6 mm at rest and
  8.6 mm at fire_06 / 07 (a sign error had drawn the string forward into the fist: fixed). HUD 6760-6767.
- **cannon** (CANNON.KVX): a raked iron pistol grip + trigger under the breech (`_aavox.handle`), off hand under the
  barrel; HUD 6880-6883, 6891-6896 (smoke 6884-6888 / 6897 unmapped).
- **shadowblade** (pickup NECROSWORD 18; HUD 6737-6743), **hammer** (HAMMERSPRITE 19; 6731-6735), **axe** (AXESPRITE 36;
  6783-6794), **greatsword** (Armageddon sword, SWORDSPRITE 14; 6751-6759): these DO have pickup sprites (WGR2DEFS.CON),
  so they are traced (`_gun.pickup`: crop, turn tip-forward, peel the pickup glow: colours living only within 4 px of
  the edge; `_gun.melee`: hand-set sections, one-handed, pitched -50 point-up as AA's swords; `length_m` is the pitched
  length, about 0.65 of the weapon's). **morningstar** (slot 5, thrown; no pickup of its own: 9137 is the ammo sheaf)
  modelled from HUD 9141-9144 with kit primitives.
- **buzzsaw** (gunslinger's weapon 0 with `gotsaw`; BUZZSAW.KVX, pickup 35): handle under the engine, off hand on the top
  bar, disc turns on 270-272; HUD 270-275, 277-279.
- **The gunslinger's kick**: HUD 9422 / 9423 show his foot (blue cloth boot, steel toe cap and instep lames, tan shin
  strap): `recipes/dt/_boot.py` -> `exports/eduke32/games/dt/vr_boot.{md3,png}` (`build_boot.py game=dt`, record
  `metadata/assets/dt_boot.json`). **Needs the code agent:** `build_vr_def.py` writes no boot for a game overlay (`if game:
  pass`), so it must map `games/<game>/vr_boot` on tile 30020 for that overlay before the foot shows.
- **Not modelled (no held object; the fat sprite / the hands cover them):** slot 0 gauntlet punches (6744-6748, the
  glowing 6898-6901: the knight's own hands), slot 7 gauntlets (6870-6875, a tiny spell sprite), slot 8 (6782, the hand
  setting a mine), the knight's shield on the off hand (6736, drawn with weapons 0-3, 5, 6) and his armoured kick
  (9323 / 9324).
- Viewer proofs: `work/vx4/dbow.png`, `dcan.png`, `dbz.png`, `dkm_0.png` / `dkm_1.png` (melee), `dboot.png`.

**SESSION OF 2026-12-08, PART 2 (models only, viewer of `../eduke32-vr-mods`, no lab): ALIEN ARMAGEDDON DONE.**
Commits `f05da69`..`fd38b4b` (+ this note). All 58 AA recipes say `RELEASE = True` and the release filter now reads it
for set `aa` too (`build_recipes.recipes`: `s in GAMES + ('aa',)`; `EDUKE32_VOXEL_RELEASE=1` lists all 58). The 25 that
were short:
- **versa_bow**: an archer's hold. A roll about the bore cannot clear the string (its nocking point is on the bore
  line behind the grip, the forearm runs along it: tried, roll 45 left the string 19 mm from the forearm's axis), so the
  riser sits on the thumb side of the fist: `palm=(3, -9, 0)` (palm point 5.5 voxels = 3 cm right of the riser's right
  face) with `hold=dict(fist=dict(half=0.033))` so the fingers still close round the riser's far face; yaw / pitch /
  roll 0, thumb 85 mm past centre. `work/vx4/bowshell.py NAME [chars]` (FRAME=n) tests the string against the posed
  hand shells: rest clear by 11.7 mm (Duke's / shared) and 18.1 mm (Wes); fire_05 grazes Wes's sleeve by 4 mm; fire_06 /
  07 draw past the shell's end. Same lever for any bow (Demon Throne's).
- **AA's own voxels at full resolution** (were resampled / 2x2x2 + primitives, kept as `resampled()`): disintegrator,
  plasma_rifle (bullpup: fist on the front pistol grip with the trigger, the rear block is the butt), penetrator
  (casing), railgun, incinerator, freezer_beam (+ `_aavox.handle` under the rear: the voxel has no grip),
  dea_laser_minigun (barrel cage turns 30 / 60 / 90 on 21935-21937), rolly_turret (fist on the rear cone, HUD 7725).
- **No AA voxel -> the pickup traced with hand-set sections** (new: recipe `AATRACE = <tile>` + `_aavox.trace(m, tile,
  parts, flip, down)`; build_recipes skips the generic auto trace for it, the record keeps `traces_sprites`):
  chronolator, goop_gun, carbonite_rifle, eviscerator (loop handle's rear bar), cluster_bomb (round, stood up),
  thermal_detonator, ice_bomb (one ball as the pickup, its 70-px sprite at 4:1). Checked: no `.def` of the install maps
  a voxel to 13004 / 19915 / 20717 / 22245 / 22262 / 20960 / 22276 (22262 is a tilefromtexture PNG only).
- **AA voxel pieces under drawn parts** (`_aavox.paste_scaled(m, kvx, up, down, at, box, orient, flip)`: resampled to
  the drawn parts' density): energy_saber (hilt 10934_vorpal 3:5 under the drawn blade; pitched -50 as wes_blade;
  one-handed), mando_wrist (mando_glove's sleeve without its fist 2:3 under the drawn hood), juicer (17660_spray can laid
  along the bore 3:5 on the drawn frame). These recipes now say `AAVOX` (skip the auto trace).
- **Revisited, own voxel already full size**: circular_saw (handle added under the engine, disc spins 15 / 30 on
  8860 / 8861, off hand on the top bar), duke_chainsaw, spider_mine (off hand on the stem: both hands on the rim as
  the HUD), doll_bomb; **no pickup / no voxel, follow the HUD**: annihilator, dea_claw.
- **HUD tiles mapped per family** (all at rest unless named): disintegrator 21190-21197, plasma 10420-10422,
  penetrator 8187-8190 / 19907-19908, railgun 5335-5339, incinerator 7792 / 10399, freezer_beam 10395-10396,
  rolly 7725 / 7776, chronolator 22246-22247, goop 22278-22283, carbonite 20962-20963, eviscerator 22263-22266,
  cluster 13006-13007, thermal 20713, ice 19914, saber 10928-10939 / 10940-10945 / 20705-20710, wrist 20647-20650,
  juicer 17656-17659 / 19675-19676 / 20968-20969 / 22274-22275, saw 8859-8861, chainsaw 7642-7644, spider 10704-10705 /
  19913 / 20675 / 22139, doll 22005, annihilator 21240-21246, claw 21921-21926. Overlays (flames, scopes, heat,
  glows) are not mapped.
- Holds (viewer): yaw 0.0 and roll 0.0 on all but dea_claw (handlebar, roll 90) and mando_wrist (worn); pitch
  -0.3..+0.4. Proof montages `work/vx4/g6_*.png` (full res), `g8_*.png` (traced), `g9_*.png` (the rest), `bow3.png`.
- Known compromises: the saber's one model keeps the drawn pale-yellow blade (the HUD's blade is yellow / red / green
  per character); carbonite_rifle's thumbhole struts run along the forearm; versa_bow's fire_05 grazes Wes's sleeve.

**SESSION OF 2026-12-08 (models only, model viewer of `../eduke32-vr-mods`, no lab; read this first).** Commits
`ec1f8cf`..HEAD. Tools (scratch, `work/vx4/`): `upd.sh aa/a,aa/b` (rebuild with `--aa` + holds into `work/vx/assets`,
then `solve_supports.py` for those AA names: the builder solves no AA supports), `mv.sh OUT WEAPONS [viewer args]`
(the mods worktree's viewer on the dev tree), `vside.py OUT names S` (side / top / front of the built voxel model with
grid ticks in model coordinates, the marks and the moving parts), `tiles.py OUT 8177-8185,...` (AA tile sheets),
`hudscan.py` / `hudwin.py` (which HUD tiles a family's `weapons_hud.CON` states draw), `gripchk.py` (voxels inside
each mark), `mont.py` (montages).

- **Alien Armageddon queue (1)-(4) done for 33 families, flagged `RELEASE = True`** (glock, dea_crossbow, wes_blade,
  duke_combat_shotgun, double_d, blade_launcher, commgun, bmfg, duke_minigun, shelly_pistol, shelly_heavy_pistol,
  shelly_spas, shelly_smg, shelly_smg_upgrade, shelly_rpg, wes_revolver, wes_benelli, wes_uzi, wes_scar, wes_rpg,
  mando_pmp, mando_wstem8, mando_slugthrower, mando_rpg, dea_shotgun, dea_quad_launcher, dea_pistol,
  duke_heavy_pistol, duke_atomic_double, executioner, smart_launcher, nuke_launcher, alien_blaster). NOTE: the
  release filter (`build_recipes.recipes`) only reads `RELEASE` for `GAMES` (awol, dt, amc, fury); set `aa` is not
  gated, so the flag is a record until `aa` joins that check (a one-word shared change, not made: it would drop
  the unflagged AA families from release builds).
  - **(1) Grips by hand** (`marks=` in model coordinates; `vside.py` views): every hold yaw 0.0, pitch -0.4..+0.5
    (incinerator -2.1), roll 0.0, thumb 20-57 mm past the grip's centre (`holdaxis.py`). Glock: fist on the pistol
    grip, the wire stock moved 20 voxels (6.8 cm) to the right on a bar from the butt (`_aavox.move` / `fill_like`),
    as HUD 8179 shows it beside the forearm. Combat shotgun: a bullpup, fist on the grip ahead of the drum. Double D:
    each hand on its own launcher's rear handle (`hold_note`). dea_crossbow on its short pistol grip. wes_blade:
    pitched 50 degrees point-up (`pitch_deg`) so the handle lies in the fist like a raked grip, off hand on the
    pommel (`hold_note`). versa_bow now AA's voxel at FULL resolution (`aavox(at=(0, 0, -74))`, was 2x2x2 blocks),
    fist on the riser, off hand on the string (`hold_note`, validate passes). Revolver on its raked grip (validate's
    "trigger 0.13 m from the grip" gone). Uzi on the grip the magazine runs through (was the stock). Benelli on the
    stock's wrist. alien_blaster, nuke_launcher, smart_launcher, executioner on their pistol grips (were loops,
    plates or the stock). Shelly's RPG: AA's voxel lay on its side and back to front: `orient='xzy', flip=(0, 2)`.
    Shelly's M4s are now AA's pickup voxels pasted whole at full resolution (were half-resolution receivers plus
    primitives, kept as `half_res()`): IoU 0.57 -> 0.78 (smg), 0.68 (upgrade).
  - **(4) Handles**: `_aavox.handle()` adds a raked oval pistol grip coloured like the voxel's own dark parts
    (`fill_like`: the source box's colours tiled, no speckle) plus a trigger blade: blade_launcher (8.5 cm),
    commgun (8.6 cm), bmfg (8.9 cm). duke_minigun: the fist on the rear bar of its D handle; double_d and versa_bow
    on their own rear handles / riser (above). The side view gains the handle (IoU commgun 0.84, bmfg 0.61,
    blade_launcher 0.40: its pickup sprite is a top view).
  - **(2) Per-HUD-tile animation** (shared plumbing, see below): glock slide back (8178 / 8183) and magazine out
    (8180 / 8185); crossbow arms swing out 25-90 degrees (22254-22257); bow string drawn back 8 / 16 / 24 voxels
    (8933-8936, 19283-19286); combat shotgun drum lowered / out (8914 / 8915); Double D shell pods turn (7782 /
    7783); saw disc spins and is shot (19921-19926); minigun barrels spin (10368-10373); Shelly pistols' slide and
    magazine; SPAS and Benelli fore-ends on the pump stroke; M4 / Uzi / SCAR magazines; revolver cylinder turns and
    swings out; Wes RPG warhead gone while empty (19698-19703); Mando RPG drum; Dea quad tubes tip open (21991 /
    21992); Dea laser minigun barrels; heavy pistol slide / magazine; atomic double breaks open (18674-18685); shock
    rifle (executioner) barrels through its 9-tile spin. Frame numbers 5 and up (never the contract's flash 1-2).
    Families whose HUD shows no moving part say so in the recipe and map every tile to `rest` (mando_pmp / wstem8 /
    slugthrower, dea_shotgun, dea_pistol, commgun, bmfg (lights only), shelly_rpg, smart_launcher, nuke, wes_blade).
    Checked with `--frame fire_NN` in the viewer (`work/vx4/f1..f3`, `r8..r10`); the HUD map itself checked by
    building the pack (`build_vr_pack.py`): `8178 30104 fire_05` etc.
  - **(3) Casings** (`casing` mark on the ejection side): glock, both Shelly pistols, SPAS, both M4s, combat
    shotgun, Benelli, Uzi, SCAR, minigun, mando_pmp, slugthrower, dea_shotgun, heavy pistol, penetrator. None on
    revolvers, energy weapons, launchers, bows.
  - Proof renders: `work/vx4/r1..r10`, `all1` (every family: pickup, side, thumb), montages `work/vx4/m3..m8.png`
    (copies `work/sheets/aa/session1208_m*.png`); every animated family at rest and fire_05..09 side by side:
    `work/vx4/frg1..frg4.png` (`fr1..fr5`, `frgrid.py`). No HUD tile is claimed by two models (AA ranges against
    every family's reference tiles, DT ranges against each other).
- **Demon Throne (started; the gunslinger's arsenal done, the knight's not).** Data: `WGR2/` of the install (loose
  `tiles*.art` in both cases, `michaelvoxels/*.KVX` mapped to pickup tiles by `michaelvoxels.def`), on top of
  DUKE3D.GRP. Two heroes (`character`: gunslinger 0, knight 1) with separate HUD code (`WGR2HUD.CON` states
  `dukeweapdisplay` / `barbweapdisplay`) and separate HUD tiles per slot.
  - **Gunslinger, 10 weapons, `recipes/dt/*.py`, `RELEASE = True`**, each from the game's own pickup voxel
    (`recipes/dt/_gun.py`: read from `EDUKE32_GAME_DT` = the WGR2 folder, copied once into
    `~/.cache/eduke32-vr/gamecache/dt/voxels` with a lower-case `.kvx`; never shipped): shotgun (SHOTGUN, HUD
    5453-5464; pump back on 5460-5463, fire_05..08), sawedoff (SAWED-OFF, 352-368; barrels drop open on 354-367,
    fire_06; 351 is the muzzle flash weapons 1-3 share, left unmapped), minigun (MACHINEGUN, 2536-2540; barrels spin 15 degrees a tile), launcher (RLAUNCER, 2544-2547),
    pipebomb (PIPEBOMB, 2573-2575, upright), bfg (BFG, 5376-5387), gauss (GAUSSRIFLE: weapon 7, the pickup
    FLAMETHROWERSPRITE 29 gives DEVISTATOR_WEAPON; its gun bodies 2510 / 2511, 2676 / 2677), lasergun (LASERGUN:
    weapon 9, PLASMASPRITE 24 gives FREEZE_WEAPON; 3547-3553), tripmine (TRIPMINE, 2563-2565, upright), pistols (PISTOLS, the pair: a revolver
    in each hand, `hold_note`; 2680-2686, 5434 / 5435). Casings on the shotgun and minigun. Viewer (`dt:` of the mods
    worktree, Demon Throne's shared hands): every hold yaw 0.0, pitch 0.0..+0.5, roll 0.0; pickup IoU shotgun 0.99,
    launcher 0.95, tripmine 0.95, bfg 0.94, lasergun 0.94, pipebomb 0.86, minigun 0.80, sawedoff 0.73, gauss 0.72,
    pistols 0.47 (a pair seen from the side). Sheets `work/sheets/dt/weapons_inhand.png`, `frames.png`; renders
    `work/vx4/d1..d4`. Build: `work/vx4/updt.sh a,b` (build_recipes names=dt/..., solve_holds / solve_supports
    names=dt_...); `build_original_voxel_pack.py` has no `--dt` here (the mods branch's pack tools know the overlay).
  - **Hands:** the gunslinger's forearm outline smoothed (`build_hands.FOREARM_SMOOTH`: occupancy blurred along the
    forearm, single voxels across it in runs of 4 slices instead of 2x2x2 blocks; voxel 3.5 mm, was 3.25; proof
    `work/sheets/hands/dt_forearm_smooth.png`, `dt_forearm_outline.png`). The knight's HUD arms differ (dark-steel
    spiked gauntlets, a steel vambrace to mid-forearm, tan arm above: HUD 6746 / 6782 / 6898 / 9141), so he has his
    own hands: `build_hands chars=dt_knight` -> `games/dt/hands/knight` (`HAND_SUBDIR`, record
    `metadata/assets/dt_knight_hands.json`), knuckle plate, vambrace rim; voxel 4.0 mm (`work/sheets/hands/dt_knight.png`;
    the viewer's `--hands dt:knight`).
  - **(Done in part 3 above.)** Was still to do for Demon Throne: the knight's weapons: slot 4 bow (BOW.KVX, pickup 16: a 2-voxel-thick
    diagonal bow, needs standing up 45 degrees, HUD 6760-6767 with the string drawn), slot 9 hand cannon (CANNON.KVX,
    pickup 6879, no handle: HUD 6880-6897 carry it on the forearm), and the melee / thrown ones with no voxel and no
    pickup, to follow their HUD frames (slots 1 6737-6743, 2 6731-6735 / 8919, 3 6783-6788, 5 the morning star
    9141-9144, 6 6751-6757, 7 6870-6875, 0 the gauntlet punches); the gunslinger's slot 0 kick and the BUZZSAW.KVX
    pickup (35: which slot draws it was not found). The knight's HUD tiles are not mapped to any model yet.

- **Shared changes this session** (small): `aaart.Art` reads `tiles*.art` of either case; `build_hands.py`
  (`FOREARM_SMOOTH`, `HAND_SUBDIR`, the `dt_knight` character); `recipes/aa/_aavox.py` (game-specific: `hud` / `frames` / `poses` /
  `parts`, `after=`, `at=`, `orient=` / `flip=`, `move`, `fill_like`, `handle`, `animate`); `build_recipes.py` copies an
  AA recipe's option `hud_frames` into its record; `build_vr_def.py`'s AA branch writes those ranges as
  `tile model fire_NN` lines before the reference tiles (the game keeps the first line per tile). The mods worktree
  has its own `build_vr_def.py`, so its viewer's `--frame hud:N` does not see AA frames until it merges this.
- **AA still short:** not flagged: versa_bow (the string runs through the forearm with a straight wrist: a real
  archer cants the bow; the hold is otherwise right; IoU 0.47), dea_laser_minigun (still AA's voxel at half
  resolution plus primitives), the 7 sprite-traced families with generic depth (cluster_bomb, ice_bomb,
  thermal_detonator, chronolator, eviscerator, carbonite_rifle, goop_gun), the energy / melee / thrown families not
  revisited (annihilator, disintegrator, freezer_beam, incinerator, juicer, plasma_rifle, railgun, circular_saw,
  duke_chainsaw, energy_saber, dea_claw, mando_wrist, doll_bomb, spider_mine, rolly_turret: holds measured fine,
  their HUD tiles seen to show lights / glows only, recipes not annotated), the circular saw's spinning blade.

**SESSION OF 2026-12-07 EVENING (models only, model viewer, no lab; read this first).** Commits `18627a3`..HEAD.

- **Alien Armageddon holds re-solved** (`build_recipes.py`: AA families default to `fist={}` unless the recipe names a
  hold mode / handlebar / palm; all 58 solved families rebuilt with `--aa`, the solve took ~4 min with `jobs=14`, the
  ~95 min figure is stale). Viewer / `holdaxis.py` on `work/vx/assets`: every gun yaw 0.0, pitch -0.3 (Glock was
  -33.7 / 6.7), roll 0.0; thumb past the grip's centre on all (Glock 48 mm; lowest: nuke launcher 14.8, railgun 20.0,
  goop gun 20.3, bowling-ball-like holds); dea_claw keeps roll 90 (handlebar), mando_wrist its worn hold. The
  automatic trace (`auto_trace_aa`) put the grip on the butt / a magazine on 15 families: recipe `AUTO_MARKS`
  (grip / support / grip_axis in the traced sprite's pixels) now sets them by hand (bmfg, carbonite_rifle,
  dea_crossbow, duke_combat_shotgun, mando_rpg, penetrator, shelly_rpg, smart_launcher, wes_rpg, wes_scar,
  executioner, eviscerator, mando_wstem8, wes_benelli, duke_atomic_double), seen in the viewer (`work/vx3/aa-fix-*.png`,
  sprite + boxes `work/vx3/g1..g9.png`, tool `work/vx3/gripdbg.py`).
  **Alien Armageddon: what is short (the set is NOT done):** (1) 50 families are generic-depth sprite traces (a
  chamfered box, no hand-set cross-sections, no top / underside detail), not "built from AA's own voxels" as the
  user's 1.0 condition says; (2) `spritematch.py` has no AA support, so no score; (3) no moving parts / HUD-tile frames;
  (4) off-hand supports: the builder skips aa_*, but `solve_supports.py` (no names) solved `support_<family>` for the
  AA families with a support mark (fists, reach thumb 55-57 mm) in the dev tree; not looked at one by one; (5) the viewer draws Duke's hands for every AA character
  (the AA character hands are paused); (6) no real grip in the sprite for blade_launcher, commgun, bmfg (a peg under
  the rear), duke_minigun, double_d, versa_bow (the fist sits on a limb tip): the fist sits on a body edge;
  mando_wrist (worn) and dea_claw (handlebar) keep their own modes: mando_wrist's hand stays open (finger reach
  -2.1 mm). Glock and wes_uzi also got `AUTO_MARKS` (the trace took the Glock's stock butt and an Uzi edge; the
  Glock's fist is now on its pistol grip, viewer `work/vx3/aa-fix2.png`), 17 families in all; stale
  `support_glock` / `support_wes_uzi` poses dropped from the dev tree. (7) A.W.O.L. (out of 1.0): its holds were
  re-solved in the dev tree with the current defaults (yaw 0.0, pitch -0.3..0.0, thumb 26-33 mm past centre on all 7);
  not looked at in the viewer.
- **Shelly's hands, her own shape (user feedback "too bulky, Duke reskin"; `5896495`):** only the widths of the
  shared skeleton's shell change (so every hold and support pose stays valid, numbers unchanged): palm 0.80, fingers
  0.78, wrist 0.73, forearm 0.67 of Duke's (Duke's shell in units of its wrist-knuckle length L = 94 mm: palm 0.96 L,
  wrist 0.80 L, forearm one L up 1.14 L; hers now 0.86 / 0.64 / 0.77 L, volume 57 % of Duke's), measured against her
  HUD arms (6943 palm on, 6984 side on, `work/vx3/armprof.py`, `shellprof.py`). Painted like the voxel weapons:
  five-step ramps sampled from her HUD tiles per region (glove, bare skin, nails, strap, sleeve, sleeve folds, glove
  stitching), and every character's hands (Duke included) are now mottled one ramp step per voxel. Proof:
  `work/sheets/hands/shelly_vs_duke_fury.png` (Shelly vs Duke on the Loverboy and Penetrator, her HUD sprites
  below), `shelly_grips_fury.png` (grip close-ups: fingers round the grip, thumb over, straight wrist).
- **Duke's hands painted (base ships in 1.0):** the pack without Voxel Duke used a flat three-colour skin in clean
  bands; now a five-step ramp sampled from his own HUD hands (DUKE3D.GRP 2563-2565, 2570-2572; constants) and the
  same per-voxel mottle. Shape unchanged (the v7 shell). Proof `work/sheets/hands/duke_painting.png` (before / now /
  his HUD hands). The dev tree's `exports/eduke32/hands` holds the new shells; the release pack needs a rebuild.
- **Alien Armageddon to the full bar: IN PROGRESS (user's order 2026-12-08: AA's own voxels where AA has them).**
  Done: 45 families are now built from AA's own pickup voxels (`AAVOX = '<kvx>'` in the recipe; new helper
  `recipes/aa/_aavox.py`: paste centred, automatic grip from the voxel's side view unless `marks` set it; the recipe's
  old body is `by_hand()`, used without the AA install); 13 of them were already hand rebuilds that paste AA voxels and
  now simply skip the sprite trace. Shared change: `build_recipes.model` skips `auto_trace_aa` for a recipe with
  `AAVOX` when the AA install is there (one condition). Oversize voxels (versa_bow) fall back to 2x2x2 blocks.
  Families without an AA voxel keep the sprite trace (cluster_bomb, ice_bomb, thermal_detonator, chronolator,
  eviscerator, carbonite_rifle, goop_gun) or their hand recipe (annihilator, dea_claw, dea_pistol, juicer,
  energy_saber, mando_wrist). Holds re-solved: all yaw 0.0, pitch -0.4..+0.3 (incinerator -2.1), thumb past centre
  on all but blade_launcher (-40.6: not round the grip). Scores (viewer, pickup silhouette IoU vs the pickup tile; for
  an own-voxel model the gap is the game's own voxel vs its sprite, as Ion Fury's chaingun 0.68): 0.38 blade_launcher,
  0.42 versa_bow, 0.44 spider_mine, 0.54 duke_heavy_pistol, 0.57-0.70 shelly_smg(_upgrade), ice_bomb, bmfg, juicer,
  wes_blade, double_d, shelly_rpg, glock; 0.70-0.87 most; 0.90-1.00 the rest. Sheets `work/sheets/aa/ownvoxel_a.png`,
  `ownvoxel_b.png` (pickup | left | right with hands), renders `work/vx3/mv-aa3`.
  **Still to do for AA (queue, in order):** (1) grips from the voxels' own side views: the automatic choice sits at
  the rear / stock on glock, commgun, duke_combat_shotgun, double_d, blade_launcher, dea_crossbow (and versa_bow:
  grip forward of support, wes_blade 0.04 m); the old `AUTO_MARKS` are sprite pixels and do not apply to the voxels:
  give `marks=` per family after a `gripdbg`-style look at each voxel; (2) per-HUD-tile animation: AA's HUD-tile map
  comes from `build_aa.hud_tiles`; reloads need the magazine as a moving part per family (`parts=`/`frames=` of
  `_aavox.aavox`); (3) casing marks; (4) the six families with no real grip (blade_launcher, commgun, bmfg,
  duke_minigun, double_d, versa_bow): model a handle or choose the HUD's hand position; (5) `RELEASE = True` per family
  only after (1)-(4). Demon Throne after AA (its HUD tiles: WGR2 ART; the hero's hands are done).
- **Hands, third pass: sculpted details (`build_hands.RELIEF`, shared tool change).** Voxels added proud of the
  surface after voxelising (the source shell's sparse rings left no vertices for the old normal offsets to move):
  Shelly's brown wrist strap (2.5 mm), sleeve hem and four sleeve folds (2 mm), glove stitching down the back and
  across the knuckles (1.5 mm); Bombshell's rolled glove cuff and back seam; Wes's folded coat cuff (5 mm) and two
  straps (3 mm); Mando's blue armour cuff (5 mm), knuckle plate (3 mm) and sleeve folds; Dea Nova's two bangles
  (5 mm) and the opera glove's top hem; the Demon Throne hero's glove cuff. Shaded by their shape (lit top edge,
  occluded underside). On the forearm / wrist and the back of the hand only, so the grip side is untouched (holds
  unchanged). Proof: `work/sheets/hands/relief_closeups.png` (side / behind close-ups) and every character sheet
  re-rendered. Voxel size after the relief: women 2.75-3.0 mm, Wes 3.75, Mando 4.0 (the vertex cap).
- **Hands, second user pass (2026-12-08): slender women, no speckle.** Shelly, Bombshell and Dea Nova (the women)
  now: wrist 47 mm wide (Dea 49) x 27-28 mm 2.5 cm past the wrist joint, forearm 58 / 65 / 67 mm (Dea 61 / 67 / 69)
  at 10 / 15 / 20 cm, depth 43 / 49 / 51 mm (an oval), palm about 68 mm (was Shelly 55 / 68 / 72 / 70 mm, Duke 76 /
  107 / 122 / 128 mm); factors palm 0.76, fingers 0.74, wrist 0.63, forearm 0.54, elbow 0.97 (Dea 0.78 / 0.76 /
  0.65 / 0.56). Checked against the forearm-to-hand ratio of her HUD arm (6943 palm on: the sleeve by the wrist is
  0.81 of the palm; 68 mm x 0.81 = 55 mm). Voxel size: the builder already takes the finest that fits the vertex
  cap: 2.75 mm for the women (Duke 3.25, Wes / Mando 3.5), 17-24 voxels across a forearm. Painting: the mottle is
  gone for every character; smooth form shading only (a continuous position on the five-step ramp from the light
  and a broad occlusion term, interpolated between the steps), painted details only from the regions (stitching,
  straps, cuffs, folds, nails, bangles); the faint forearm rings were the shading normals following the voxel steps
  (now from a 3-voxel smoothed shape). Holds unchanged (shared skeleton); `shelly_grips_fury.png` shows the fingers
  round the grips. All sheets in `work/sheets/hands/` re-rendered (`work/vx3/allhands.sh`, `handsheets.py`).
- **Hands per character (user's expansion; `9bbc652`, `a0e0125` and the A.W.O.L. / Demon Throne commit):** every
  hand is now form-shaded (light from the thumb side and over the back, from the smoothed voxel shape; broad
  occlusion in the creases), no mottle (second pass, above), with five-step ramps sampled from that character's own HUD
  hands (constants measured once; nothing of any game is read). Proportions per character from its HUD hands
  (`work/vx3/armprof.py`), as width factors on the shared skeleton (holds and supports stay valid):
  Shelly (Ion Fury; forearm tapered toward the elbow, near-black sleeve with folds), Bombshell (AA: slim, black
  gloves, bare tan forearm), Wes, Mando (armour cuff wider than the glove), Dea Nova (AA), the Demon Throne hero
  (`dt`: his HUD hands are Duke's drawings in black gloves, so Duke's proportions; bare tan forearm;
  `games/dt/hands`), A.W.O.L.'s soldier (`awol`: brown skin, a lean forearm; `games/awol/hands`,
  `recipes/awol/_hands.py HANDS = 'awol'`). Proof sheets, each beside its HUD art, in `work/sheets/hands/`:
  `shelly_vs_duke_fury.png`, `shelly_grips_fury.png`, `duke_painting.png`, `aa_bombshell.png`, `aa_wes.png`,
  `aa_mando.png`, `aa_deanova.png`, `awol.png`, `dt.png` (viewer renders with that hand set swapped in:
  `work/vx3/mkchar.sh`, `mkgame.sh`). Wiring: Ion Fury via `_hands.py` (engine branch); A.W.O.L. / Demon Throne
  hands are picked up by the engine branch's `build_vr_def.py` default `games/<game>/hands` (not on this branch);
  the AA characters' `characters/<name>/hands` were already the AA rig's (`charshell` lines).
  **Not done: AMC Squad** (17 playable characters: Bombshell, Cultist, Geoffrey, Highwire, James, Jane, Kagura, Maartn,
  Merlijn, Micky, Mikko, Rosa, Rusty, Sang, Snowfall, Wheaton, Zaxtor; `CODE/WEAP_DISP/WEP_<NAME>.CON`, art in
  `AMCART.GRP`, extracted for reading to `work/vx3/amc-art`; James's bare-arm melee tile 5186 is a black glove and a
  dark sleeve; most characters' arms are inside their weapon tiles). The port has no AMC Squad recipes, overlay or
  per-character hand slot yet, so nothing would draw them.
- **Ion Fury:** Shelly's hands (`build_hands.py chars=shelly` -> `games/fury/hands`; a from-nothing pack build runs
  `chars=all`, which includes `shelly`, so every built pack carries them: constants only, nothing read from fury.grp, record `metadata/assets/fury_hands.json`;
  navy-black fingerless gloves, bare tan fingers and thumb from the middle joint, brown wrist strap, dark navy sleeve;
  colours measured once from HUD 6983-6985, constants only). Seen in the viewer by swapping them into a scratch tree
  (`work/vx3/mkshelly.sh`, `work/vx3/shelly1.png`, `fury2-a.png`). The engine side must load them (names above).
  Loverboy `tag_hammer` (hammer spur, voxels x 98-102, z 3-6; MD3 tag at -0.024 / 0 / +0.014 m: the viewer's .txt lists
  only its known tags, the MD3 and `tags_m` have it). New recipes `fury/bowlingbomb` (232_BOMB, HUD 6938-6941, fist
  r = half = 4.5 cm round the ball: thumb 11.6 mm past centre) and `fury/clusterpuck` (222_LAM stood on edge, HUD
  5777-5781 / 5783-5786, the fist round the rear of the rim: thumb 47.3 mm). Chaingun: hand-modelled carry handle
  on the receiver (x 105-128), support kind `carry` (new in `solve_supports.py`: palm down on a fore-aft bar, the
  forearm from the hand's own side, as HUD 6034). Penetrator: the off hand on the magazine (peg) now
  `wrist_pitch_deg=-30` (the forearm runs down-back clear of the gun; level it lay along the left side, +30 ran
  through the gun); it stays at the magazine through the reload (the magazine drops out of it on 6013-6020).
  **Bug fixed:** `_gun.gun` wrote overlapping HUD ranges ("later lines win") but the map took the first, so every
  reload tile showed `rest`; now non-overlapping (`hud_ranges`). Reload poses moved to frames without the muzzle
  flash (Loverboy cylinder `fire_10`, Penetrator magazine `fire_06`-`08`). Viewer `--frame hud:N`
  (`work/vx3/frames.png`): 6918 / 6925 -> fire_10 (cylinder out), 6013 / 6017 / 6021 -> fire_06 / 07 / 08 (magazine
  down / gone / going in); measure yaw 0.0 pitch 0.0 (Loverboy) / 0.3 (Penetrator) identical on every frame: only the
  part moves. **Per-tile animation of the rest (later the same evening, coordinator's list):** every frame used is
  outside its contract's muzzle-flash frames (Loverboy fire_10, Penetrator fire_06-08: the engine agent's fire_02 /
  fire_04 report is fixed by these). Disperser: the drum's four shell tubes turn about the bore on the shot (HUD
  5957-5961, 15 deg a tile, frames 5-10) and while the shells go in (5969-5975, frames 11-16). Chaingun: the six
  barrels spin with the barrel overlays 6036-6041 (60/7 deg a step, frames 1, 2, 5, 8, 11, 12); 6035 is rest (Ion
  Fury draws it while idle too: the engine agent's lab run); the belt overlays 6042-6048 stay at rest. Electrifryer: the shaft twirls round the side handle on
  6988-6992 (45, 90, 135, 180 = the guard along under the forearm, 270), forward again for the jab 6993; the strike
  (button melee) overlays 6971-6981 sweep it in from the right (90, 68, 47, 35, 22 deg: the overlay's drawn length
  = 320 px * sin(turn)), ahead on 6976-6978, through to the left (-26, -10) on 6979-6981 (frames 8-24; the VR swing
  melee will supersede this, the mapping stays right for button melee). Proof `work/sheets/fury/_strike_idle.png`. Ion Bow: the
  string (two halves pivoting on the limb tips) snaps straight on 6061 and is drawn back over 6062-6067. Bowling Bomb:
  the fuse-lighting tiles 6932-6937 are mapped to the bomb (it is what is being lit); from 6935 a fullbright spark
  burns at the fuse's free end (part `spark`, hidden inside the ball at rest; NOTE for any such trick: KVX voxels are
  hollow shells and the exporter gives interior cells the nearest voxel's part, so a hidden part needs a solid block
  of the body round it, else the interior round it moves too). Not animated, with the reason: Clusterpuck (nothing on
  the puck moves in HUD 5776-5788), grenade launcher (no HUD tiles of its own: Ion Fury fires its grenades from the
  Disperser's HUD). Proof (model viewer, Shelly's hands): `work/sheets/fury/_frames.png` (20 tiles; the measure line
  is the same on every frame of a weapon: the hands never move), `_frames_offline.png` (Chaingun from the front,
  Ion Bow from above), `_frames_disperser.png` (the drum from the front and the side). The Chaingun's barrel
  overlays are drawn together with the base tile 6034: the engine side must let the overlay tile pick the frame.
  Still unmapped (the game's 2D art shows): 6942-6943 / 5782 / 5787 (the empty hand after a throw); no second (forearm) strap on Shelly's sleeve (HUD 6941 has one).

- **Base + expansions, 1.0 sheets re-rendered from the current models (checked: base + vacation rebuilt from HEAD into
  a scratch copy `--no-holds`, every MD3 md5-identical to the dev tree's) with the model viewer** (dev tree
  `work/vx/assets`, its base / Life's a Beach / Ion Fury / A.W.O.L. holds and every support re-solved from HEAD
  first: they were stale, e.g. the pistol without the palm sink): `work/sheets/1.0/_inhand_base.png`,
  `_inhand_vacation.png` (player | right | left), `_wrist_base.png`, `_wrist_vacation.png` (top | right | behind |
  player), `_thumbs.png` (lab thumb view | rear, every base and LaB weapon), `_thumbs_close.png` (the two missing
  close-ups: the base chaingun's raised grip from behind-left above / front-left / above, the thumb over the grip's
  left side and its tip under the grip head; the Poison Shooter's side handle, off hand, from below-left with the
  thumb curled under the bar and from above-left); renders in `work/vx3/mv-10`, `mv-thumbs3`, `mv-thumbs4`; the
  1.0c sheets moved to `work/sheets/1.0/old-1.0c/`; `work/sheets/1.0/vacation_chaingun.png` is now the 1.0b
  (current) model sheet. Support poses are drawn in these sheets (the lab captures had none). Viewer numbers (=
  `holdaxis.py`): every base / LaB rear-grip gun yaw 0.0, pitch -0.3..+0.5, roll 0.0, dy -2.0..-5.0 cm (pistol -2.8,
  chaingun -3.9, RPG -4.5 with finger reach 55.7 mm); freezer / Incinerator / LaB shrinker / expander roll 90 by
  design; thumb past the grip's centre 20-44 mm on every fist hold (pipe bomb 20.1) except the LaB pineapple's open
  hold (-49.1, by design: a fist clips into it). `_twohand_base.png` and `_sights_shot.png` are still the lab ones
  (1.0c). Composer: `work/vx3/sheet10.py`.

**The base game + official expansions set has been taken through its pass (2026-12-07) and the work is STOPPED
there for the user's release decision.** What was done, what passed and what is still short of the bar is in
"Checks" below (the table and "Known gaps"). The user cuts the release; do not push, tag or upload.

**SECOND REVIEW OF 2026-12-07 (the user's three 1.0 blockers; fourth session): all three fixed in recipes / hold data
(head `a71da78` and later ledger commits). PAUSED by the coordinator mid-gates (no new lab runs): a fast engine-based
model viewer is being built on branch `vr-modelview` (`../eduke32-vr-modelview`); resume with it, and run the full
in-game gate + capture pass only once, at the end.**

State of the builds and gates (keep this current):

- **Release pack `work/release-1.0d`** (from nothing, `make_release.py ... --awol <missing>`, at `a71da78`: 34 models,
  8.9 MB, no A.W.O.L. / AA), synced to `work/voxrel-assets`. On it, passed: `validate.py` (34 ok, 0 errors),
  `holdaxis.py` (below), lab `pack-all` (+ wheels), `pack-all` `vacation.grp`, World Tour `incinerator`, `sights`,
  `sights-shot`, `voxel-slice`, `casings`, `devastator-pods`, `missing-model`, `mirror` (all waits true,
  `work/vx2/waits.py`). **Not yet run on 1.0d:** `mp-other-player` (stopped mid-run), `mp-wheels`, `mp-casings`,
  `smoke_xr_aa_weapons.py`, the close looks (`final.sh looks`) and the proof scenes (`mkscene2.py` ->
  `work/shots/rb`, `rv`, `rw`), hence the sheets.
- **Release pack `work/release-1.0c`** (at `6e887b4`: the same models, holds without the 15 mm palm sink): every
  gate passed, mp-* included (server logs: clients joined, only the usual .voc format and stock CON warnings), AA
  gate passed on the dev pack. The sheets in `work/sheets/1.0/` (`_inhand_base`, `_inhand_vacation`,
  `_twohand_base`, `_sights_shot`, `_wrist_base`, `_wrist_vacation`, `_thumbs`, `_thumbs_close`) are from 1.0c;
  `work/sheets/1.0b/vacation_chaingun.png` and `_poison_vs_chaingun.png` show the final Poison Shooter model.
  `work/sheets/1.0/vacation_chaingun.png` is still the OLD 0.42 m sheet: replace it (modelsheet with `shots=`).
- **Still to check** (with the viewer, then once in game): the holds after the palm sink (pistol / shotgun looked
  right offline; the RPG's index and middle fingers end "tucked" after the solver slid up 12 mm: a closed curl,
  look at it); the pipe bomb fist (r = half = 4 cm) now wraps the thumb; base chaingun thumb from above (the gun
  body hides it from the left: `mkscene2.py` view `thumbup`); the off hand's thumb on the Poison Shooter's side
  handle (views `2h-below` / `2h-above`; `holdaxis` reach says closed: thumb 55 mm below the palm surface);
  hands piercing models on freezer / flamethrower / tripbomb / devastator at wrap 0; the Incinerator's top / side.

1. **Wrist cant** (every held gun: the forearm canted ~33 degrees to the left of the bore). Cause: the hold solver's
   default 35-degree wrap turns the whole hand, wrist and forearm about the grip axis. The engine places hold joints
   as stored (`vr.cpp`: `placeHandJoints(hold->joints, ...)` in the weapon frame, `source=hold`) and the shell's
   forearm is skinned to the wrist joint, which keeps the palm's orientation, so hold data alone fixes it: wraps
   now default to 0 and the wrist is levelled to 0 (`poses.py`); side-handle supports lose their 10-degree wrap.
   Measured with `holdaxis.py` (wrist joint +z against the bore), release 1.0d: every base and Life's a Beach gun
   held by a rear grip yaw 0.0, pitch -0.4..+0.5, roll 0.0 degrees (was yaw -27 to -35, pitch 5-10); the freezer and
   Incinerator (side handles, palm down by design) yaw 0.0, pitch 0.0, roll 90, the forearm 18 cm right of the bore.
   In line: fist holds press the palm 15 mm into the grip (`palm_sink`), so the forearm axis sits 2.0-3.9 cm right of
   the bore line (pistol 2.8, was 4.3 without the sink; with the old wrap it crossed the bore under the wrist and
   diverged); the LaB RPG and freezer (non-fist holds, no sink) 4.2-4.3.
   Not touched: the full IK body (`vr_duke_ik`) draws its own forearm from the IK; A.W.O.L. / AA holds were not
   re-solved (they pick up the new defaults on their next solve; AA's take ~95 minutes).
2. **Thumb**: fist holds closed the thumb over the index finger. New `poses.thumb_wrap`: the thumb closes round
   the nominal handle's far side (web on the back strap, thumb along the far panel, high, pointing forward; under
   the bar on a side handle). `holdaxis.py` "thumb" = how far past the grip's centre plane the thumb tip is
   (1.0d: pistol 33 mm, shotgun 28, chaingun 22, Poison Shooter 31); "reach" (hand frame, any grip): thumb tip
   32-51 mm below the palm surface on every fist hold, 55-57 on every off-hand support (a thumb left beside the grip,
   e.g. the LaB pineapple's open hold, 18). Pipe bomb and LaB devastator now fist holds too; the pineapple keeps
   its open hold (a fist clips deep into it).
3. **Triple Poison Shooter**: back to the chaingun's length (1.02 m; bounds 1.02 x 0.41 x 0.36 m vs the chaingun's
   1.02 x 0.37 x 0.28), cross-section slimmed (ring A 11 -> 9), reeds in HUD 2536's dark browns (ramp
   99/192/193/194/144/145/146; HUD bundle mean rgb 72/53/24), rope one step darker. Held like the chaingun: a
   cane grip rising from the top of the rear (the base chaingun's grip axis; HUD 2536 draws the hand on top), the
   bundle 16 cm below the forearm, out of the face; a cane side handle out of the left for the off hand.
   Reeds ramp 99/192/192/193/194/144/145 (median 43 vs the HUD bundle's 46; skin texels mean rgb 79/56/15 vs the
   HUD bundle's 73/54/24; the daylit lab map shows it brighter, as every model). Hand-modelled after the HUD, so
   spritematch against the lighter pickup scores IoU 0.79 (0.81 before the rework; no Voxel Duke model).

**Model viewer pass (`vr-modelview`, `tools/vr/modelview.py --pack work/release-1.0d/.../voxel-original.zip`, all 22
base + Life's a Beach weapons, 18.8 s; output `work/mv-1.0d`, frames in `work/mv-1.0d-frames`):** the engine's own
measurements of the hand it places agree with `holdaxis.py`: every rear-grip gun yaw 0.0, pitch -0.4..+0.5, roll 0.0;
freezer / Incinerator / ring roll 90 by design; pickup IoU 1.0 for every traced base gun. Fire / reload frames
(pistol fire_17: the magazine out; shotgun fire_11: the pump back; Poison Shooter fire_06: a pipe kicks back): only
the moving part moves, the hands stay. The RPG's index and middle fingers ended tucked with the 15 mm palm sink:
`recipes/base/rpg.py` now has `palm_sink=0.0` (finger reach back to 55.7 mm, as 1.0c) at `17946aa`, so **release 1.0d
is no longer the candidate: rebuild from nothing before the final run**. Opened in the viewer so far: pistol, RPG,
trip bomb, Poison Shooter (the rest rendered in `work/mv-1.0d`, not yet looked at one by one). Not yet rebuilt from the
viewer: the `work/sheets/1.0` sheets (from 1.0c; `vacation_chaingun.png` there is still the old 0.42 m model; the
current one is `work/sheets/1.0b/vacation_chaingun.png`). Close-ups still to take with `head:` / `orbit:` views:
the thumb on the base chaingun's raised grip, the off-hand thumb on the Poison Shooter's side handle.

**Ion Fury in the viewer** (`fury:<name>/<pickup>`, `work/mv-fury`, from the dev assets): yaw 0.0 and pitch <= 0.3 on
all seven, pickup IoU 0.99-1.00 (Chaingun 0.68: the game's voxel differs from its sprite and has the added grip;
Electrifryer 0.79 likewise). The Penetrator's off hand on the magazine (peg) lays its forearm along the gun's left
side: look again. Ion Fury still draws Duke's hands (no Shelly hands yet). **Open questions for the user (ANSWERED 2026-12-07: Ion Fury models are built at launch from the player's own
fury.grp, no Ion Fury art shipped):** shipping
models built from Ion Fury's own voxels (`make_release.py --fury` is opt-in until answered; nothing marks such a
pack non-redistributable); the engine's `FURY` early returns (`player.cpp`) that keep the held models from showing
in the game (no source edits in this pass). A.W.O.L. and AA holds are still the old canted ones (viewer: AA Glock yaw
-33.7, A.W.O.L. AK-47 -19.3): re-solve them with the current `poses.py` (AA: `solve_holds.py aa=all`, ~95 min).

Sheets (scratch, `work/sheets/`): `1.0/_inhand_base.png`, `1.0/_inhand_vacation.png`, `1.0/_twohand_base.png`,
`1.0/_sights_shot.png` (regenerated), new `1.0/_wrist_base.png`, `1.0/_wrist_vacation.png` (top / side / behind /
player per gun), `1.0/_thumbs.png`, `1.0/_thumbs_close.png`, `1.0b/vacation_chaingun.png` (modelsheet: HUD angle vs
HUD 2536, front, colour check), `1.0b/_poison_vs_chaingun.png` (one scale beside the base chaingun, both HUD 2536
and pickup 22). Captures: `work/shots/rb`, `rv` (release pack; `mkscene2.py` views), `fin-*`.
Short of the bar / open: the off hand's thumb on the Poison Shooter's side handle is inside the fist and hard to
see in the captures; the pipe bomb's 9 cm can is too thick for the thumb to reach round (it folds over the
fingers, `thumb='over'` fallback); the LaB pineapple keeps its open grip (a fist clips deep into it); the forearm
sits 2-4 cm right of the bore line (parallel, straight wrist; 15 mm palm sink). A.W.O.L. / AA holds still carry the old wraps.

Tools of this session in `work/vx2/` (not committed): `try.py NAME[:json|:cur]` (solve / show one hold, five
views, holdaxis numbers), `mkscene2.py` (fp / side / top / left / thumb / back captures, `twohand=W:x,y,z`),
`cmpcg.py` (Poison Shooter vs base chaingun at one scale with both HUD 2536 and pickup 22), `timeholds.py`.
Never `pkill -f` / `pgrep -f` a pattern that is in your own command line (it matches and kills the shell).

**REVIEW OF 2026-12-07 (coordinator, after looking at `_inhand_base.png` / `_inhand_vacation.png`): NOT 1.0-ready.
Fix these first, then re-capture, rebuild the release pack from nothing (`--awol <missing folder>`) and rerun every gate:**

1. Life's a Beach shrinker / expander show an EMPTY hand (the ring is not seen at all): find out why (record, tile
   mapping, scale) and fix.
2. LaB Triple Poison Shooter fills half the view with the hand through its top; LaB Conchanator is a huge blurry
   blob; the Ice Crusher is a featureless white block. Scale against the pickup / HUD, sprite colours, top detail.
3. LaB trip bomb: the hand clips through it. Base chaingun and devastator: hands pierce the model. Grips must close
   round the rear grip without clipping.
4. Base pistol, shotgun, RPG, freezer, Incinerator: the weapon sits ON an open palm; the grip must be inside the
   closed hand, the gun pointing forward along the hand.
5. Base freezer reads as a yellow blob; the RPG's top is pale / white: sample the sprite.
6. Voodoo ring: trace it from pickup 25 / 32.
7. Sights: a higher-resolution (1280 x 800 or zoomed) capture down the pistol's and shotgun's sights with a shot
   visibly landing on the post / bead.
Also: fix `mp-casings`' held-model waits; new in-hand sheets for base and vacation.

State of that list (second session, 2026-12-07; keep this current). **All seven items are fixed in the recipes and
seen in the lab on the working pack; what remains is the final from-nothing build, its gates, the sheets and the
archives (see "Checks" for which of those are done).**

- **Third session (2026-12-07 afternoon, takes over from the second, which was cut off).** The second session's
  from-nothing build (`work/release-1.0b`, started 11:47 on `9c4d7b1`) had in fact finished (12:42). On it:
  validate 0 errors, spritematch all at / above Voxel Duke, 1280 x 800 close looks of every base, Life's a Beach
  and World Tour weapon and the two-hand scene looked at: items 1-4 and 6 hold up (ring visible on the middle
  finger with charms and eye; fists round every rear grip; freezer / Incinerator fists across their side handles,
  checked offline with `tryhold.py freezer cur`). Item 5: the freezer reads right (dome, bay strip, hazard marks,
  dark drum), the RPG's top was still near-white in the hand: new trace option `crest_shift` (`b61fc8a`; top 101 ->
  90, HUD 2544's tube top 91, score still 1.00 / 1.00), seen in the lab on the dev pack. `mkscene.py`: the
  devastator's left camera moved out of the left pod. **Done since:** the release pack rebuilt from nothing at
  `b61fc8a` (14:26), every gate rerun on it (table under "Checks"), new sheets `work/sheets/1.0/_inhand_base.png`,
  `_inhand_vacation.png`, `_twohand_base.png`, `_sights_shot.png` (14:49). **STOPPED here for the user's review.**
  By the coordinator's later instructions: models only (no `source/` edits, no binary rebuilds; lab captures use
  the existing Linux `eduke32-xr`), no `make_github_release.py` (no archives were made this session), Linux only,
  nothing may open the real GPU (lab runs only through `software_xr_lab.py`; Blender only as `modelsheet.py` runs it
  in bwrap). Weakest left: the Ice Crusher (vent slots read thin from the player's angle); the pistol's front post
  is not distinguishable from the rear notch at the eye in `_sights_shot.png` (the hit's smoke sits over the gap).
- **Item 4's cause.** `EDUKE32_XR_FINGER_TRACKING` is NOT it: with `--env EDUKE32_XR_TEST_HANDS=1` the log says
  `OpenXR shell hand: hand=1 source=hold`, the weapon hand is posed by the solved hold in the lab too (only the free
  hand is "tracked"). The holds really were open hands: the solver stops each finger where it first touches the
  model, and a palm against a fat body or a stub never closes. The offline hold sheet (`preview.py holds=NAME`,
  `work/vx/tryhold.py`) matches the lab, so holds are iterated offline.
- **Fix for items 3 + 4:** hold mode `fist` (`poses.py`, opt-in per recipe): the fingers close round a nominal
  handle at the grip, the thumb over them. Used by every base and Life's a Beach gun (pistols included). The user
  then said a little clipping is fine if the grip is convincing. The freezer and the Incinerator got a right rear
  side handle inside the outline (HUD 2550 shows a fist on a handle each side; `handlebar`); the RPG's strut was
  narrowed to 4 cm; the Poison Shooter got a cane peg the fist hides.
- **Off hand:** the voxel set had no support poses at all (the off hand stayed at its controller). New
  `solve_supports.py` (run by the builder): `support_<weapon>` for both hands, a fist on the side handle / under
  the pump / round a peg (`support_hold=dict(kind=...)`). Seen in the lab with a two-hand scene made from the tags
  (`--env EDUKE32_XR_TEST_TWOHAND=1` logs `OpenXR two-hand: engaged`). The Ice Crusher's support mark held no
  voxels (a NaN `tag_support` in the earlier pack): fixed, and `validate.py` now fails such a tag.
- **Items 1 + 6:** the voodoo ring is traced from pickup 25, laid flat (`Model.lay_flat`), worn on the open hand's
  middle finger, back of the hand up (hold mode `worn`). **Item 2:** Poison Shooter 0.42 m, Conchanator 0.34 m,
  Ice Crusher with the HUD's bold vent slots. **Item 5:** freezer top (dome, bay strip, hazard marks), RPG top
  (`crest='round'`); the Incinerator's plan likewise. **Item 7:** scene `sights-shot` (1280 x 800, a shot per gun,
  the smoke of the hit over the front sight). `mp-casings`' waits: step option `"mark": true`.
- **Tools of this session** live in `work/vx/` (not committed): `dev.sh upd [--no-holds] set/name` (rebuild in
  `work/vx/assets/voxel-original`, sync to `work/voxdev-assets`), `dev.sh lab NAME SCENE` (flock, captures to
  `work/shots/NAME`; `ASSETS=` picks the pack), `mkscene.py` (close looks: first person / right / top / left at
  1280 x 800), `tryhold.py NAME ['{json hold}']` (solve one hold with other settings without writing it),
  `trysup.py` (hold + support), `sheet.py`, `inhand.py` (the in-hand sheets), `gates.sh` (every lab gate against
  `work/voxrel-assets`), `mkrel.sh DIR` (make_release from nothing, no A.W.O.L.). Never `pkill -f` / `grep` a
  pattern that is in your own command line: it kills the shell (put it in a script file).

**Next, when resumed (the user's order):**

1. Whatever the user wants fixed in the base + expansions set first (candidates: trace the voodoo ring from pickup
   25; rework the Triple Poison Shooter's end faces; darker tops if they still read pale in the headset).
2. **A.W.O.L. sights and picture-in-picture scopes.** Committed work in progress (`dbed73e`): hand-set iron sights
   with a zero per gun (`irons=` in `recipes/awol/*.py`), moving parts keyed on HUD tiles (`G.poses`, `frames=`),
   the RPG-7's PGO-7 optic with `scope` / `scope_eye` marks, and the engine's scope pass (`updateScope`,
   `G_XRScopeView`, `G_RenderViewToTile` in `vr.cpp` / `sector.cpp`, profile line `scope 2.7`). It builds and is
   inert without `tag_scope`; nothing of it has been rebuilt into a pack or seen in the lab. `iron_sights` changed
   since (the front post now takes `depth` rows, sights belong on rows the sprite has): re-check each A.W.O.L.
   recipe's `top=` rows against `spritematch`-style outlines, rebuild (`--awol`), then prove each gun with scene
   `sights.json`'s method (the engine's report gives the eye's offset from the sight line: put the controller
   where it is zero).
3. Alien Armageddon to the bar, then Demon Throne, AMC Squad, Ion Fury (see the older steps kept below).

**Lab notes from this pass:** scenes that wait for `held model: weapon=1` must select another weapon first (the
pistol is already held: no new log line); `--map` needs an absolute path; World Tour needs `-j WT -j <folder with
maps/*.map links in lower case>`; fire tests fail when a build loads the machine (shot freshness), so run builds
`nice` or wait; the lab is shared with the melee agent through `flock ../xr-lab.lock`. No held-weapon code in
`vr.cpp` was refactored: the additions are `updateScope` / `G_XRScopeView` and the sights report inside
`updateAutoAds` (both next to `updateCasingPort`).

**Working set-up** (scratch paths are examples; the scratch folder of the last session may be gone, rebuild it):

```sh
A=<scratch>/assets; mkdir -p $A; for d in v6-original v7-original v7-original-lowres; do ln -s ../../duke-vr-assets/$d $A/$d; done
python3 package/vr/build_original_voxel_pack.py --assets $A --out <scratch>/vrpacks --no-pack \
    --game-data ~/.config/eduke32 --awol ~/LargeGames/Games/awol --aa ~/LargeGames/Games/alien_armageddon_566
#   everything from nothing: about 2.5 hours, nearly all of it hold solving (base 20 min, Life's a Beach 10,
#   A.W.O.L. 30, Alien Armageddon 95). Afterwards: --update set/name[,..] rebuilds single models (add --no-holds
#   when only colours changed).
# Lab (one at a time): copy $A/voxel-original (without .gamecache) to work/voxdev-assets/voxel-original beside
# symlinks to the three original sets, then
python3 tools/vr/software_xr_lab.py --deps $PWD/work/software-xr/deps --work-dir $PWD/work/lab-NAME-$(date +%s) --child-timeout 600 -- \
    /usr/bin/python3 $PWD/tools/vr/smoke_xr_scene.py --binary $PWD/eduke32-xr --grp ~/.config/eduke32/DUKE3D.GRP \
    --work-dir <same> --script $PWD/tools/vr/scenes/pack-all.json --pack voxel-original --assets $PWD/work/voxdev-assets
#   scenes: pack-all (every weapon), voxel-slice (hold, sights, fire, pump, vr_models 0), missing-model, mirror
#   (--map work/mirror.map from mirror_fixture.py --start-x 7400), mp-other-player and mp-wheels (--server PORT
#   [--bots 2], --env EDUKE32_XR_TEST_WHEEL=1), awol-models / awol-ads2 (--game-link ~/LargeGames/Games/awol
#   --cvar r_precache=0 --env EDUKE32_XR_TEST_ADS=1), Life's a Beach: pack-all with --args=-grp ~/.config/eduke32/vacation.grp
# AA gate: tools/vr/smoke_xr_aa_weapons.py --pack voxel-original --assets work/voxdev-assets (passes: 12 slots).
# Scores: python3 -I package/vr/voxelpack/spritematch.py OUT vd=<duke-vr-assets>/voxel-duke/source/voxels/weapons
#   (EDUKE32_GAME_DATA, EDUKE32_VR_ASSETS, EDUKE32_VOXEL_PACK set); sheets: modelsheet.py; refs: refsheet.py.
# Quick in-hand looks in about a second, no lab or lock (the engine's own VR model path, GPU-safe sandbox; docs/vr/MODELVIEW.md):
#   python3 tools/vr/modelview.py --assets $A --pack-dir voxel-original --out work/mv --weapons chaingun,vacation:chaingun [--watch]
```

**Older next steps (written before the base + expansions priority; items 1-2 are superseded by the note above):**

0. **In-game look and RazeXR-PCVR behaviour (asked for before the sheets).** Done: traced tops no longer shift the
   texture from line to line (it read as pale camouflage in the hand), the shotgun has an explicit grip axis. To
   check next in `work/shots/all`: the RPG / shrinker / expander tops are still light grey from above (they use
   the lightest of the sprite's top rows, like Voxel Duke's 97-99 brightness: compare an in-hand capture with the
   sprite and darken if the user still finds them pale); the devastator is 39 cm across (Voxel Duke's would be
   47) and is held under the right pod; the freezer. Then reimplement RazeXR-PCVR's behaviour that is missing
   here (`docs/vr/VOXEL_WEAPONS_ANIMATION.md`): shell casings from a `casing` mark on the model. A second agent
   works on VR melee / throwing in `../eduke32-vr-melee` (branch `vr-melee`): wrap every lab run in
   `flock ../xr-lab.lock`, and note any refactor of the held-weapon code in `vr.cpp` here.
1. **A.W.O.L. sights, properly.** Today: the sprite's own one- or two-voxel sights, bore-parallel, parallel zero;
   automatic aim-down-sights works (`vr_ads`, `ads Look_Down sighting`). To do: (a) model real sights by hand on
   top of the trace in `recipes/awol/*.py` (a rear notch / aperture with a clear gap, a thin front post; mark them
   `sight_rear` / `sight_front`); (b) a converging zero: tilt the sight line down by atan(sight height / zero
   range) (e.g. `m.option(sight_zero_m=25)` handled in `build_weapons.py` next to `pitch_deg`, or lower the rear
   mark), and relax `validate.py`'s 0.3 degree bore check to "within 0.05 degrees of the zero angle"; (c) the eye
   must be able to reach the line: in the lab the M4's sight line sits 18 cm above the controller pose, check the
   hold (`tag_palm_right`) against a natural cheek position; (d) lab proof per gun: a capture at the eye with
   the hands hidden or lowered, and a shot on the post (`xr_shotprobe` exists in `vr.cpp`). MP5 and RPG-7 were
   never selected in the lab (set `wepslot_1 2`, `wepslot_3 6`). The knife's hold comes from above
   (`grip_axis=(1, 0)` in `recipes/awol/knife.py`: try the default axis with `upright`-style options).
   Moving parts: name frames in the HUD map (`hud_tiles=[[first, last, 'fire_01'], ...]`, tile ranges in
   `work/awol-profile/NOTES.md`) and give the traced parts `group=` (slide, bolt, magazine).
2. **Picture-in-picture scopes:** nothing exists. Needs a second render of the world from the scope axis into a
   texture shown on the model's lens (look at how the mirror pass re-renders the scene in `vr.cpp` / polymost),
   a profile line for the magnification, and the reticle. A.W.O.L.'s only optic is the RPG-7's (icon 5605, x 96-106,
   rows 0-2). AA / AMC / DT / Ion Fury have not been checked for scoped weapons (AA: `penetrator` is a scoped rifle).
3. **Codex top / bottom references and full sheets** for every model (only the chaingun has them:
   `work/chaingun-exp/refs/codex/prompt_topbottom.txt` is the prompt pattern; `codex exec -i IMG ... - < prompt`).
   Style misses left: pistol top (streaky), pipe bomb top (a round section's crest is the outline row), freezer
   underside (too light), trip bomb far face (plain). RPG rocket and shrinker / expander crystals are not moving
   parts in the traced models (the hand-modelled `by_hand` versions have them: port them as `m.assign` / groups).
4. **Drafts:** voodoo ring (trace pickup 25 / 32 of vacation.grp; it is a worn item: keep `palm=`), sandal foot,
   detonator and Mighty Foot (`recipes/base/detonator.py`, `_boot.py`; Voxel Duke's `voxels/player/1536_BOOT.kvx`
   is the reference for the boot).
5. **Alien Armageddon to the bar:** `build_recipes.auto_trace_aa` gives 50 families a generic depth and an
   automatic grip. Per family: a `traced(m)` in `recipes/aa/<family>.py` with hand-set parts (then make
   `auto_trace_aa` skip families whose module has `traced`), the right grip (the Glock takes its stock), AA voxel
   fill-in (`m.aa`), moving parts, `spritematch.py` support for the AA set (it only knows the base pickups), sheets.
6. **Demon Throne, AMC Squad, Ion Fury:** no recipes. Pattern = A.W.O.L.'s: `recipes/<game>/` traced from the
   game's side-view icons, `CONTRACT`, `hud_tiles`, `GAME_SIGNATURES` in `build_original_voxel_pack.py`,
   `build_recipes.game_art` (EDUKE32_GAME_<NAME>), launcher / `play-game` templates keep the model set for the game.
   Ion Fury (`~/.local/share/Steam/steamapps/common/Ion Fury/fury.grp`, a zip; icons `I_*` tiles 209-232) also
   needs the `FURY` early returns removed from `P_XRWeaponFamily` / `P_XRWeaponBaseReady` (`player.cpp`).
7. **Release:** `make_release.py OUT --aa <AA dir>` from nothing (about 2.5 hours), then
   `make_github_release.py` and `make_personal_bundle.py` locally. So far only the `--voxel-prebuilt` path and
   the GitHub tool were run.

## A.W.O.L. and AMC Squad models (branch `vr-voxel-awol`, worktree `../eduke32-vr-awol`; crash-recovery ledger, keep current)

Own section of the A.W.O.L. / AMC modeller so merges with `voxel-original` stay easy. Scratch tools in `work/t/`
(not committed). **Shared-tool changes (merge with care): one, `build_hands.py`** (commit "AMC Squad: James's own
hands"): after `OFFSETS` it reads `recipes/<game>/_hands.py` `CHARACTERS = {name: CHARS entry + glove_end, offsets,
gloss, rig}` into `CHARS` / `GLOVE_END` / `OFFSETS` / `GLOSS` / `GAME_RIGS`; a rig value with a `/`
(`amc/hands/james`) is the folder under `exports/eduke32/games` as it is (else `games/<rig>/hands` as before), and
its record is `metadata/assets/<rig with / -> _>_hands.json`. **Two, `build_hands.py` again** (commit "AMC Squad: every
character's own hands"), data-driven and backward compatible (James rebuilt byte-identical): a CHARS entry may carry
`paint` (a list of dict(region, z=(m, m) along the arm in the wrist frame, dorsal, x=(m, m), fingers); the first rule
that matches a voxel names its region, before the built-in rules) and `bare_from` ('middle' as before, or 'knuckle':
the `skin` ramp on whole fingers and the thumb), and an `OFFSETS` item may have a 4th member, an x range (m), for a
small raised plate or stud. No `name ==` branches added. **Three, `poses.py`** (coordinator's decision 2026-12-08, commit
"A.W.O.L. M4: wrist pitch 27"): the wrist levelling of `_solve_hold_once` still searches the in-grip turn in +-45 deg
first and keeps that turn whenever it reaches the target within 0.5 deg; only an unreachable target (a steep grip with
the forearm pitched down) widens the search to +-75. `work/t/turncheck.py` over all 194 built holds (base, Life's a
Beach, Ion Fury, AA, A.W.O.L., AMC): only the M4 changes (45 -> 54 deg); off-hand supports only level on pegs, whose
targets are within reach. Nothing else in the shared tools changed.

**Tag contract with the engine side (`vr-mod-support`, A.W.O.L. sights / ADS / PiP; the names of `dbed73e`):**

- `tag_sight_rear`, `tag_sight_front`: from the recipe marks `sight_rear` / `sight_front`
  (`build_weapons.py`: x / y = the mean of the mark's solid voxels, z = the TOP FACE of its highest voxel). The line
  through the two tags IS the sight line: the eye on it sees the front post's top centred in the rear notch /
  aperture. For a notch (Beretta, AK-47) the line runs over the rear posts' tops; for an aperture (MP5 drum, M4 A2
  sight, SPAS-12 ghost ring) the hole is 1 voxel wide and 2 rows tall and the rear mark takes the ring's sides on the
  hole's lower row, so the tag sits at the hole's CENTRE. Each gun is zeroed (`sight_zero_m`: the model is pitched so
  the line meets the shot there; `metadata/assets/awol_<gun>.json` `sights.zero_m`, `zero_deg`, `dip_deg`).
- `tag_scope` / `tag_scope_eye`: **no A.W.O.L. gun has one.** None has an optic in its art: the icons 5600-5606 and
  every HUD tile show iron sights only (the RPG-7's "optic" at icon x 96-105 is its iron rear sight frame; HUD
  5500-5538 draw no PGO-7). The hand-added PGO-7 of `dbed73e` is removed (it covered icon pixels on the visible
  left side). `package/vr/games/awol/vrgame.txt` still says `scope 2.7`: inert, may be dropped. If a scoped weapon
  comes (AMC Squad has scoped rifles), it gets `tag_scope` at the objective lens and `tag_scope_eye` at the eyepiece,
  as `dbed73e`'s `updateScope` reads them.
- `tag_casing` (ejection port, right side) on every A.W.O.L. gun that ejects (not the RPG-7 or knife).
- **Muzzle flash:** the HUD-tile map can only key the flash on guns with a shot tile of their own (Beretta 5151 /
  5161, MP5 5201 / 5203 / 5205 / 5211 / 5213 / 5215 -> `fire_01`). The SPAS-12, M4 and AK-47 draw the shot on their
  idle tile (`w_count_corr` 0 adds nothing to `w_pic`), so the engine must trigger their flash from the shot itself.

**State per gun (models only, checked with the model viewer `awol:<gun>`, `work/t/sightpic.py` = the exact sight
picture from the voxels, `work/t/framediff.py` = what moves per MD3 frame):**

| Gun | Sights (sight radius, line over the bore, zero) | Frames per HUD tile (what moves) | Viewer yaw / pitch / roll, pickup IoU; holdaxis thumb | RELEASE |
| --- | --- | --- | --- | --- |
| Beretta | notch 1 vox in a 5-wide blade, post 1 vox (15.3 cm, 1.7 cm, 15 m) | slide (shot, recoil, empty lock, racking), magazine (drop, gone, in) | 0.0 / -0.3 / 0.0, 1.00; 41.8 mm; hold lowered 2026-12-08 (grip mark z 21-35, was 18-35: the hand 4.6 mm lower so the thumb wraps below the slide line, the code agent's sight proof; viewer `--views sights` clear before and after, `work/t/amchs/beretta_sights_cmp.png`) | True |
| MP5 | hooded post + drum aperture 1x2 (37.1 cm, 4.7 cm, 25 m) | flash on the shot tiles, cocking handle back / slapped, magazine | 0.0 / -0.3 / 0.0, 0.99; 43.1 mm | True |
| SPAS-12 | post + ghost ring 1x2 on the receiver's rear between the folded stock's arms (65.2 cm, 3.6 cm, 25 m) | pump half / full back | 0.0 / -0.3 / 0.0, 0.999; 39.4 mm | True |
| M4 | A2: post between ears + aperture 1x2, carry-handle groove (40.4 cm, 5.6 cm, 50 m) | magazine, charging handle | 0.0 / **27.0** / 0.0 (wrist pitch, see below), 0.998; 29.6 mm | True |
| AK-47 | post between ears + U-notch in a 5-wide leaf (31.2 cm, 5.2 cm, 50 m) | bolt handle (right side, recoil and racking), magazine rocked out / in | 0.0 / **12.1** / 0.0 (wrist pitch), 0.998; 32.3 mm | True |
| RPG-7 | post between the frame's ears + loop aperture 1x2 (26.5 cm, 4.8 cm, 100 m) | rocket gone after the shot, pushed in on the reload | 0.0 / **4.9** / 0.0 (wrist pitch), 0.995; 45.2 mm (forward trigger grip: exception) | True |
| knife | - | none (fixed blade) | 0.0 / 0.0 / 0.0 (blade up out of the fist: exception), 0.998; 36.1 mm | True |

Every recipe is `RELEASE = True` on the offline bar (viewer numbers above, `validate.py` ok, every `zero_deg` -
`dip_deg` < 0.001 deg, `work/t/sightpic.py`: the front post is the first voxel seen through the rear sight on the
line and nothing stands on the line, `framediff.py`: only the named part moves, the knife nothing). Rule 1 from the voxels (`work/t/sidecheck.py`: the outermost
left-side voxel of every (x, z) against the icon pixel): 0 missing, 0 extra, 0 colour differences on all seven (the
viewer's 0.99-0.998 IoU is its render, not the shape). Not proven in game yet (coordinator's final run).
**Wrist pitch on stocked long guns (coordinator's decision 2026-12-08, done):** yaw and roll stay 0, the trigger
hand's wrist pitches as on a real pistol grip so the forearm runs down-back under the stock: the recipe passes
`grip_axis` = the grip's rake measured on the icon (`work/t/rake.py`, the grip's mid line: AK-47 12 deg, M4 27 deg,
RPG-7 5 deg) and `hold=dict(fist={}, wrist_pitch_deg=WRIST_PITCH)` (negative = forearm down at the elbow; the
viewer / holdaxis then read pitch > 0). AK-47 -12 -> pitch 12.1, the stock cleared (`work/mv/ak1/awol-ak47-side.png`);
M4 -27 -> 27.0 (the hand turns 54 deg within the grip, past the old 45-deg limit: shared-tool change three below;
`work/mv/m4p2`, fist on the grip, stock cleared); RPG-7
-5 -> 4.9, the forearm runs under the heat shield clear of it (`work/mv/rpgp2`). Thumbs still closed round the grip
(holdaxis thumb 32.3 / 29.6 / 45.2 mm past the centre). Re-checked after the change: the fist still closes round the rear grip (viewer left / thumb / under views), side check 0 / 0 / 0 on all three,
sight pictures unchanged (the RPG-7's 3 voxels "on the line" at x 186-188, the tube's rear end far behind the rear
sight, were there at 29cafe0 too), validate: no errors on any of the three (zero_deg - dip_deg -0.0005 / -0.0004 / -0.0011). **The non-zero viewer pitch on these three is intended, not a
regression.** The same rule applies to every stocked AMC gun. **SPAS-12 pump:** the
off hand's support is on the pump, which runs 6.5 cm back on the pump tiles: the closed hand stays put (hands never
move), so the pump slides through it;
the muzzle flash cannot be keyed by HUD tile on the SPAS-12, M4, AK-47 and RPG-7 (shot drawn on the idle tile); the
knife sheet's colour check is 5.6 / 255 (its pickup render is the knife pitched 65 degrees for the hold, so the
strips do not line up; the voxel side check is exact), the others <= 0.9. The knife is drawn by A.W.O.L. only
while it swings (display_knife: 5120-5141, three slash / stab sets by sideflag, some in a reverse grip); the model is
the forward-slash grip of 5124-5127. Sheets (scratch):
`work/sheets/awol/<gun>.png` (references, Blender turntable in bwrap, HUD angle, colour check); viewer renders
`work/mv/all2` (final models; `all1` before the SPAS-12 / RPG-7 / AK-47 fixes), frames `work/mv/bf`, `mp1`, `ak2`; sight pictures `work/t/sp_all.png`.

Working set-up: `work/vx/assets` (copy of `../eduke32-vr/work/vx/assets/voxel-original` + links), rebuild
`work/t/upd.sh awol/<gun>[,..] [--no-holds]` (about a minute with the hold), view `work/t/mv.sh OUT awol:<gun>/<icon>
[--frame hud:N]` (the mods worktree's viewer; it retries the occasional Xvfb "Cannot write display number" start).

### AMC Squad (5.2.2, `recipes/amc/`; engine side `vr-mod-support` 756d697: overlay `amc`, AMC tiles +20400 in its build)

Where things are: weapon display code `CODE/WEAP_DISP/WEP_<CHAR>.CON` (one `draw_*` state per gun, `display_<char>_weapons`
picks them per slot and `SPECIALIST_EQUIPMENT[]` / upgrade flags); side-view pictures (the trace source) are each gun's pickup picture: `WEAPON_TILE[slot]` in
`CODE/PLAYER/CHAR/<NAME>.CON` (shown on pickup by the generic slot pickups of `ACTORS/ITEMS/WEAPONS.CON`,
`picked_up_tile`) and the same tile in the loadout screens `CODE/GUI/LOADOUT/<CHAR>_LO.CON` (`rotatesprite 288 148 ... <tile>`, e.g.
James's Glock 5210); HUD weapon tiles show the gun only, the character's hands are separate tiles set per look in
`CODE/PLAYER/CHAR/<NAME>.CON` (`C_PISTOL_R`, `C_PUNCH`, `C_ARM_1..3`, `CHOLDING_R`). Art: `AMCART.GRP` (a Build GRP, not
a zip): its 156 `tiles*.art` extracted to `work/amcart` with the install's `PALETTE.DAT`; builds set
`EDUKE32_GAME_AMC=work/amcart` (`work/t/upd_amc.sh amc/<name>`; the builder's `--update` path passes the env through).
Viewer: `work/t/mv.sh OUT amc:<name>/<picture> --hands amc:<character>` (AMC set start about 15-20 s).

Inventory (draw states per character, from WEP_<CHAR>.CON; a few are helper states, not guns): James 49, Highwire 22,
Mikko 26, Sang 26, Rusty 32, Micky 30, Zaxtor 29, Geoffrey 25, Merlijn 22, Kagura 21, Wheaton 19, Snowfall 16, Jane 11,
Cultist 11, Rosa 9, Bombshell 8, Maartn 7, thrown items (WEP_THROW) 9: about 370 guns in all, each with its own HUD
tiles. Scoped guns (will need `tag_scope` / `tag_scope_eye`): at least Bombshell's M99, Kagura's PSG1, Rosa's AWM,
Mikko's AWMS, Wheaton's photon DMR, Highwire's Pribor; not yet checked one by one.
Default hand tiles (C_PISTOL_R / C_PUNCH): James 8988 / 5186 (bionic-arm and Abyssal looks 8991), Zaxtor 8993 / 5965,
Merlijn 32268 or 8992, Highwire 8990 / 5961, Sang 8994 / 23895, Rusty 38237 or 8995, Geoffrey 8997 / 12234, Mikko
8989 / 12240, Cultist 8987 / 12237, Bombshell 8999 / 12243, Maarten 38282 / 38278, Jane 8998 / 15089, Micky 38325,
8990 or 16621, Snowfall 8996, Rosa 9000 / 32342, Kagura 27300 / 27294, Wheaton 35920 / 35925 (several characters
switch tiles with suits: read the CHAR file's branches).

**AMC weapons: how to continue (handoff, 2026-12-08, head after James's default loadout).** Per gun: (1) the
character's default WEAPON_TILE per slot = the last `else` branch of `setarray WEAPON_TILE[slot]` in
CODE/PLAYER/CHAR/<NAME>.CON; the draw state per slot from `display_<char>_weapons` in CODE/WEAP_DISP/WEP_<CHAR>.CON
(the last `else` / default branch); (2) the HUD tiles: grep the draw state for `rotatesprite ... <tile>` and
`set tilenum`, sheet them with `ARTDIR=../amcart SC=1 python3 work/t/handsheet.py OUT.png label:t1,t2 ...`; (3) the
picture's mask (ASCII dump, see any recipe's docstring for x/z ranges), `work/t/rake.py TILE x0 x1 z0 z1` for the grip
angle; (4) a recipe in `recipes/amc/<char>_<gun>.py` after `james_mp7` / `james_m4_masterkey` (irons cut from the
picture's top row, or hand-built aperture / reflex as in `james_m4_masterkey` / `james_xm8`, scope marks `scope` /
`scope_eye` as in `james_aug`, thrown items as `james_pipebomb` / `james_proxbomb` with a whole-item part hidden),
`m.animate('all', {1: {}, 2: {}})` for a flash frame with nothing moving (`'all'` cannot hide); (5) build
`work/t/upd_amc.sh amc/<name>` (add `--no-holds` for shape-only changes), check `work/t/sidecheck.py amc/<name>=TILE`,
`work/t/sightpic.py OUT.png amc/<name>`, `work/t/framediff.py <md3>`, `python3 -I holdaxis.py names=amc_<name>`,
`python3 -I validate.py` (then read `metadata/validation.json` `games/amc/<name>` errors), viewer
`work/t/mv.sh OUT amc:<name>/<picture> --hands amc:<char>` (side / eye / left views; `--views sights,scope`);
(6) stocked guns: wrist pitch = the grip's rake, or the least pitch that clears the stock (coordinator 2026-12-08);
(7) RELEASE = True, ledger row, commit; delete the viewer output dir after looking (disk is nearly full).
Pitfalls met: a trigger / casing mark on transparent pixels or outside the section's half-width fails the build
(`zero-size array`) or validate (`not a point`); a commit right after a failed python edit carries the file unfinished.
**Next (coordinator's order, 2026-12-08):** the default loadouts of Zaxtor, Merlijn, Highwire, Sang, Rusty, Geoffrey,
Mikko, Bombshell, Maarten, Jane, Micky, Snowfall, Rosa, Kagura, Wheaton, Cassandra, Cultist (skip a gun already built),
then James's alternatives; report per character. Session tools added: `work/t/asc.py TILE [x0 x1]` (the picture as
letters a-p by brightness, '.' transparent, with an x ruler: pick part boxes from it), `work/t/chk.sh NAME TILE` (side
check, sight picture to `work/t/sp_NAME.png`, framediff, holdaxis, validate's entry in one go). View every non-rest
frame once (`work/t/mv.sh OUT amc:NAME/PIC --hands amc:CHAR --frame hud:N --views side`) and the fist once per
character (`--no-support --views rear,thumb`). Measure the rake with the grip box only (leave the guard junction out).
Zaxtor (ZAXTOR.CON last branches; WEP_ZAXTOR.CON states): **all 9 done** (rows below). **Stopped here (2026-12-08, the coordinator paused AMC work):** next are the two open checks (Zaxtor SMG fist from behind with `--no-support --views rear,thumb`; the shotgun pump order on 11110-11112, measured per tile), then Merlijn, Highwire, Sang, Rusty, Geoffrey, Mikko, Bombshell, Maarten, Jane, Micky, Snowfall, Rosa, Kagura, Wheaton, Cassandra, Cultist, then James's alternatives. New tool: `work/t/topcheck.py amc/NAME=TILE:W2` (a flat-laid trace seen from above vs the picture; sidecheck is meaningless on one). Lesson: a non-handlebar grip box needs exposed faces on both sides (palm_l), else build_weapons crashes on an empty argmin; an end-of-slab hold is a `handlebar` (palm down) instead. Zaxtor's mapped tiles (2510-2511, 2524-2530, 2544-2545, 2549-2557, 2573-2576, 5581-5586, 5625-5626, 11108-11112) appear in no other WEAP_DISP file (only as sound / define numbers): no map collisions. Overlay-flash tiles (drawn after the gun tile) never pick fire_01 in game: the first mapped tile drawn wins (James's Protecta / AUG / M4 / MGL too). Coordinator's rulings (2026-12-08): overlay muzzle-flash tiles stay mapped to the flash frame as if they will work,
and AMC akimbo (the mirrored left gun) is routed to the code side; the held object wins over a differing pickup.
Lessons from Zaxtor: the hold solver turns the hand at most 75 deg minus the grip axis's rake, so a grip_axis raked
45 deg caps the wrist pitch at 30 (use the rake you can defend, <= 37); `length_m` scales the picture's WIDTH unless
`m.option(scale_axis=2)` (an upright item's height: `james_pipebomb` lacks it and is built 2x its documented size,
flagged in its row, not changed); a part that is hidden at rest cannot exist (rest shows everything), so a deploying
part (the canister's spikes) is housed inside the body at rest and moved out on its tiles.

| AMC item | State |
| --- | --- |
| `amc/_gun.py` | done: trace from the loadout picture, HUD-tile map, picture colours restored on cut sights (`side_colours`) |
| James's Glock 18 (`james_glock`, picture 5210, HUD 5120-5124) | done, RELEASE: viewer yaw 0.0 / pitch 0.2 / roll 0.0, pickup IoU 1.0; side check 0 / 0 / 0; sights notch + post cut from the flat slide top, zero 15 m (`zero_deg` 0.0959 / `dip_deg` 0.0971); slide on 5121 (flash) / 5122 / 5123; the magazine cannot move (one tilted tile for the whole reload); short: the upgraded Glock (same slot after JAMES_UPGRADE 8; pictures 5251-5253, HUD 5165-5166 / 5183-5185) is not modelled, its tiles are unmapped (the game draws them) |
| James's hands (`amc_james` -> `games/amc/hands/james`) | done: black fingerless leather gloves (smooth, no gloss streaks), pale bare fingers, raised wrist strap, charcoal sleeve flush with the glove (palm 0.95, wrist 0.97, forearm 0.90 of Duke's: 5186 side on, wrist 0.93 of the fist's thickness); ramps from 5186 / 8988; viewer `work/mv/amc4/f.png` beside 5186. **For the engine side:** once a pack carries James's hands, what does James show when he holds a gun that has no model yet (all but the Glock)? If that is a gun-less pair of VR hands, gate it (e.g. only map characters whose loadout is modelled) |
| every other character's hands (`recipes/amc/_hands.py`, `games/amc/hands/<name>`) | done, all 19 folders the engine names (james zaxtor merlijn highwire sang rusty geoffrey mikko cultist bombshell maarten jane micky snowfall micky_nosuit rosa kagura wheaton cassandra), each from its default look (CHAR_APP 0) and its own C_PUNCH / C_PISTOL_R / C_ARM_1 tiles (listed per entry); ramps from `work/t/samp.py` (positions along the arm); proportions: shared bases (James's, A.W.O.L.'s lean bare arm, Shelly's slender) adjusted from the `work/t/prof2.py` side profiles against James's 5186 where its wrist landed right (5965, 6054, 6725, 12234, 12237, 12240, 20872, 35925), by eye on 4971, 38278, 16445 (prof2 put the wrist too far forward there); the women measured on their own C_PUNCH tiles with hand-picked knuckle / wrist points (`work/t/prof3.py`, calibrated on James's 5186: palm 0.64 L, wrist / palm 1.0, the arm 0.5 L on / palm 1.2 -> his factors; numbers in each entry's comment); women (P_GENDER FEMALE: Bombshell, Jane, Rosa, Kagura, Cassandra) on Shelly's slender base. Sculpted: Zaxtor's strap and lengthened claws, Merlijn's flared gauntlet cuff and plate edge (bronze finger plates), Highwire's wrapped cuff, Rusty's cuff and two straps, Geoffrey's knuckle pad and flared cuff, Mikko's device box and bracer, Bombshell's wrap, Maarten's gold vambrace with four pearl studs, Jane's cuff ring and rivet, Micky's cuff, Snowfall's cuff, Wheaton's stud and armour bracer, Cassandra's double bangle. Viewer `work/mv/h1_<name>` .. `h4_` (Glock held), sheets `work/t/amchs/cmp*.png` beside the tiles. All under 16384 verts (voxel 2.75-3.5 mm), one closed shell each. Sang: his C_PISTOL_R / C_PUNCH are the Cultist's bare-hand tiles, but every held-gun arm in WEP_SANG.CON (C_ARM_1 16056, C_ARM_2 9003, CHOLDING_R 9430) wears his wide black robe sleeve with a red trim: modelled (bare tan hand, flared sleeve, raised trim). Short: relief past 2 cm from the wrist is voxelised in 2x2x2 blocks (5.5-7 mm), so straps / bangles / studs there are raised 5-7 mm and read as soft steps (`work/mv/h5_*` top / under views); the double bangle is one raised band with a painted groove; Snowfall's C_PISTOL_R 8996 is a blue suit unlike his white C_PUNCH / C_ARM_1 (the white look is modelled); light materials are tuned a step darker than the tiles' ramps because the lit tops take the lightest step; the palette has no saturated gold, so Maarten's vambrace reads pale gold; scales (Zaxtor), hex weave (Mikko), ribs (Snowfall), mail (Maarten) and the bracer's black panel lines are left smooth (speckle rule). Alternate looks: done (next row). |
| AMC alternate looks (`games/amc/hands/<character>_<look>`, coordinator's decision 2026-12-08: the engine picks the folder from the game's state) | done, 7 folders, each from that look's own tiles (the CON branch that sets C_PISTOL_R / C_PUNCH / C_ARM_1). **Which variable picks each** (all `CHAR_APP`, a bit field, `var CHAR_APP 0 0` in DATA/VARIABLES.CON, set per VOLUME / LEVEL in CODE/PLAYER/CHAR_APP.CON at level start: 0 in episodes 1-2; 1 / 3 in episode 3; 3 + quest bits in 4; 503 in 5 plus 8 / 512 / 32768 / 65536 / 131072 on some levels; `stream_mode 1` -> 503): `james_abyssal` CHAR 0 and CHAR_APP & 512 (JAMES.CON, checked first); `james_bionic` CHAR 0 and CHAR_APP & 1 (not 512): only the right hand is the robot arm (C_PISTOL_R 8991; C_PUNCH / C_ARM_1 stay 5186 / 5182), so its left files are James's own (`left_from`, byte-identical); `sang_crusader` CHAR 4 and CHAR_APP & 2 (SANG.CON); `merlijn_berserker` CHAR 2 and CHAR_APP & 131076 (bit 4 Berserker or 131072 Slayer: the same tiles; MERLIJN.CON); `highwire_smart` CHAR 3 and CHAR_APP & 16 and TIMEZONE != 23 (the prison level keeps the regular look; HIGHWIRE.CON; drawn through `arm_pal 11`, DISPLAY.CON EVENT_DISPLAYWEAPON: Micky's suit tiles 8990 / 16445 turned olive, sampled through LOOKUP.DAT pal 11); `rusty_slick` CHAR 5 and CHAR_APP & 65536 (RUSTY.CON); `micky_smart2` CHAR 13 and CHAR_APP & 256 (MICKY.CON). Bits that change no hand tile (no folder needed): 8 Neo Mikko, 32 Rusty's hunter outfit (RUSTY.CON tests only 65536), 64 Ringworld James (CKNEE only), 128 bearded Micky, 32768 Coat Kagura; Snowfall on TIMEZONE 6 draws C_PUNCH 12237 (the Cultist's bare fist) for one level only: not modelled. Shared-tool change four: `build_hands.py` `left_from` (a CHARS entry's left hand built from another entry). Shared-tool change five: `build_hands.py` copies `recipes/<game>/looks.txt` to `exports/eduke32/games/<game>/hands/looks.txt` (the engine's / viewer's look list: `FOLDER CHARACTER GAMEVAR is|not|below|above|bits VALUE`, first match wins; `recipes/amc/looks.txt` holds the 7 looks, Merlijn's twice for bits 4 and 131072; Highwire's prison-level exception TIMEZONE 23 cannot be expressed in one line). The viewer now takes `--hands amc:<look>` directly (`lookview.sh` no longer needed). Viewer: it knows only base names, so `work/t/lookview.sh LOOK BASE` swaps the folder in for one run (`work/mv/hl_<look>`, sheet `work/t/amchs/cmp7.png`). Short: Crusader Sang's white ring left out (a paint rule cannot pick one finger) |
| AMC weapons | AMC ships no weapon voxels (its 209 KVX are props / items; only `WEAPONS/TRIPM.KVX`, tile 2566), so every gun is traced from its pickup picture. Next: weapons character by character, most-used loadouts first. Scope tags (coordinator's decision 2026-12-08): `tag_scope` at the front lens, `tag_scope_eye` at the eyepiece, on M99, PSG1, AWM, AWMS, photon DMR, Pribor and any other real optic |
| James's MP7 (`james_mp7`, slot 3 default, picture 5211, HUD 5155-5161) | done, RELEASE: viewer yaw 0.0 / pitch 0.5 / roll 0.0, pickup IoU 0.993; side check 0 / 0 / 0; front post + rear notch cut from the flat rail top (x 12-13 / 57-60, the real rotary aperture given as a notch of the same line), zero 25 m (`zero_deg` 0.1067 / `dip_deg` 0.1066), nothing on the line; fire_01 on 5156 (the flash, nothing moves: the reload tiles 5157-5158 tilt the whole gun with the magazine in its grip); the suppressed set 5159-5161 mapped like the plain one (the model has no suppressor); casing port right; off hand cradles the front (thumb reach 61 mm); holdaxis thumb 46 mm. Viewer `work/mv/mp7a` |
| James's Protecta-12 (`james_protecta`, slot 2 default, picture 5216, HUD 5360 / 5361 / 5348) | done, RELEASE: viewer yaw 0.0 / pitch 0.5 / roll 0.0, pickup IoU 0.998; side check 0 / 0 / 0; front sight = the picture's muzzle bead (x 4), rear notch cut in the receiver's top at its back (x 92-94), the folded stock a U frame open in the middle so the line runs under / through it (sightpic: nothing above or on the line), zero 25 m (0.0578 / 0.0585); fire_01 keyed to the flash overlay 5361 (drawn over 5360 on the shot); the reload tile 5348 turns the whole gun while a separate hand tile feeds shells (rest); off hand on the vertical fore grip (peg); holdaxis thumb 39.7 mm. Viewer `work/mv/prot` |
| James's Steyr AUG (`james_aug`, slot 7 default, picture 5218, HUD 12146-12150) | done, RELEASE: viewer yaw 0.0 / pitch **20.0** / roll 0.0 (bullpup: the grip's 8-deg rake leaves the forearm inside the stock; 20 deg is the least that runs it under), pickup IoU 0.997; side check 0 / 0 / 0; **scoped**: `tag_scope` at the 1.5x optic's front (x 47-48, tube axis row 2), `tag_scope_eye` at its eyepiece (x 81-82), and the A1 housing's emergency irons cut from the tube's top row (post x 50-51, notch x 79-81, zero 50 m, 0.1027 / 0.1044, line clear); fire_01 on the flash overlay 12147; recoil / reload tiles move nothing (rest); 12145 is the sling (unmapped); off hand on the fore grip (peg); holdaxis thumb 25.1 mm. Viewer `work/mv/aug2` |
| James's M4 + Masterkey (`james_m4_masterkey`, slot 9 default, picture 5213, HUD 5167-5173) | done, RELEASE: viewer yaw 0.0 / pitch 29.2 (the grip's measured 29-deg rake: stock cleared) / roll 0.0, pickup IoU 0.998; side check 0 / 0 / 0; A2 sights as A.W.O.L.'s M4 (post x 26-27 between ears, aperture plate x 80-82 with a 1 x 2 hole, the line cut through the carry handle), zero 50 m (0.0583 / 0.0589), line clear; fire_01 on the rifle's flash overlay 5168; the rifle reload 5169 and the Masterkey tiles 5170-5172 turn the whole gun (rest); the upgrade's drum overlays 5174 / 5240-5242 unmapped; off hand cradles the handguard over the Masterkey; holdaxis thumb 26.0 mm. Short: the Masterkey has no separate flash / muzzle tag (one tag_muzzle, the rifle's). Viewer `work/mv/m4mk` |
| James's XM8 laser rifle (`james_xm8`, slot 6 default, picture 5214, HUD 5254-5256 / 5231) | done, RELEASE: viewer yaw 0.0 / pitch 14.0 (the grip's measured rake; the forearm under the deep stock, a little clipping at its bottom edge) / roll 0.0, pickup IoU 0.995; side check 0 / 0 / 0; reflex sight (unmagnified: no scope tags): the window opened between the frame's sides, a red dot voxel at the front glass, the rear mark on the frame's sides at the same row, zero 50 m (0.1096 / 0.1092); sightpic flags only the window's roof above the line (expected for a reflex housing); fire_01 on the shot tile 5255; the battery pack hidden on the reload tile 5231 (fire_06; drawn apart as 5259); no casings (laser); holdaxis thumb 28.8 mm. Viewer `work/mv/xm8b` |
| James's grenade launcher (`james_mgl`, slot 4 default, picture 5212, HUD 5162-5164 / 5628-5630) | done, RELEASE: a six-shot MGL (drawjgrenadel; the upgrades draw_40MMlauncher / draw_abyssal_rpg are other guns); viewer yaw 0.0 / pitch 20.2 (the grip's front edge; stock cleared) / roll 0.0, pickup IoU 0.995; side check 0 / 0 / 0; the green-lensed reflex sight on top (unmagnified: no scope tags) opened on the centre with its dot at the front lens, zero 50 m (0.1135 / 0.1134), only the housing's roof above the line; fire_01 on the flash overlay 5163; the reload tiles turn the launcher (rest); off hand on the front grip (peg); no casings; holdaxis thumb 23.9 mm. Viewer `work/mv/mgl` |
| James's pipe bomb (`james_pipebomb`, slot 5, picture 5215, HUD hand tiles 1498 / 1502-1510) | done, RELEASE (2026-12-08, the coordinator: the documented 56 x 110 mm via `scale_axis=2`, it had been built 110 x 215; held in the fingers round its lower third, grip rows 27-40, most of it above the hand like a can to throw: viewer side / thumb / rear checked, rest bounds z -41..+69 mm about the palm): the squared charge traced standing as held (110 mm: the size the hand tiles draw it in the fist), viewer yaw / pitch / roll 0 / 0 / 0, pickup IoU 1.0; side check 0 / 0 / 0; held (1498, 1502, 1503; bionic 1506-1508: rest), gone once thrown (1504-1505, bionic 1509-1510: fire_10, the bomb hidden; `'all'` cannot hide, so the whole bomb is one part); 1499-1501 are the other hand (unmapped); holdaxis thumb 49.5 mm. Viewer `work/mv/pipe2` |
| James's proximity charge (`james_proxbomb`, slot 8 default, picture 5217, HUD 5470-5472 / 5175 / 1504 / 1509-1510 / 19865) | done, RELEASE: the dynamite bundle traced lying, stood up and held upright in the fist as HUD 5470 shows it (200 mm), viewer yaw / pitch / roll 0 / 0 / 0, pickup IoU 0.998; held with its blinking-light overlays (rest), hidden once placed (fire_10); holdaxis thumb 80 mm (wrapped round the bundle). |
| James's batch (default loadout, WEAPON_TILE "else" branches of JAMES.CON) | default loadout done (all 9 RELEASE); next: the loadout alternatives (slot 1 1911 / Beretta / FN57 / OTs-33 / Jericho / PPK, slot 2 Jackhammer / KSG / CAWS / Auto-5, slot 3 MP5 / PP19 / UMP / plasma SMG, slot 6/7/9 the rest) |
| Zaxtor's assault rifle (`zaxtor_rifle`, slot 1 default, picture 5388, HUD 2524-2525 / 2528-2530) | done, RELEASE (its sight line rises a row from the rear to the post, so the zero turns the body about 1 deg): viewer yaw 0.0 / pitch 29.2 (the grip's measured 29-deg rake, the guard junction left out; stock cleared) / roll 0.0, pickup IoU 0.995; side check 0 / 0 / 0; winged front post (x 31, row 0) and the rear block's notch (x 80, row 1, its centre above row 2 opened), zero 50 m (0.1026 / 0.1029), line clear; fire_01 on the shot tile 2525; the magazine below the well's lip hidden on 2530 (fire_06, the reload's magazine-out tile, viewed side on at --frame hud:2530: the well stays; 2529, the magazine drawn over it, is never first); trigger blade x 85-86; the GL / glow upgrade tiles 5431-5440 unmapped; off hand cradles the handguard; holdaxis thumb 24.4 mm (closed fist in Zaxtor's clawed hand, rear / thumb views) |
| Zaxtor's pump shotgun (`zaxtor_shotgun`, slot 2 default, picture 11107, HUD 11108-11112) | done, RELEASE: a pistol-grip pump gun with a box magazine; viewer yaw 0.0 / pitch 37.1 (no stock: the grip's measured 37-deg rake) / roll 0.0, pickup IoU 0.999; side check 0 / 0 / 0; front bead (x 6-7, row 0) and a notch at the receiver top's back (x 111-113), row 0 grooved between, zero 25 m (0.0622 / 0.0626), line clear; flash keyed to 11109 (fire_01; 11108 is drawn first on the shot, so in game the shot shows rest); the pump stroke 11110 / 11111 / 11112 = fire_05-07 (4 / 8 / 12 voxels back, up to 67 mm), a gunmetal core fills the tube under the forend; off hand cradles the forend at rest; holdaxis thumb 49.0 mm |
| Zaxtor's flame SMG (`zaxtor_smg`, slot 3 default, picture 5389, HUD 5625-5626 / 5581-5586) | done, RELEASE: viewer yaw 0.0 / pitch 37.1 (no stock; the wedge grip's rake taken as 37 deg: the hold solver turns the hand at most 75 deg minus the axis's rake, so a 45-deg axis capped the pitch at 30) / roll 0.0, pickup IoU 1.0; side check 0 / 0 / 0; box reflex sight (unmagnified: no scope tags) opened between its walls, red dot at the front glass (x 36, row 3), zero 25 m (0.1521 / 0.1519), only the box's roof above the line; fire_01 on every shot tile (5582 / 5584 / 5586 / 5626); the upgrade recolour (ZAXTOR_UPGRADE 16) and akimbo tiles mapped to the same model; **akimbo**: the left gun is the same tile mirrored and drawn first, a second gun in the left hand is the engine's side (vr-akimbo); off hand on the fore grip (peg); casings right; holdaxis thumb 44.8 mm. 4248 verts (over the Q3 limit, EDuke32 loads it; validate warns only) |
| Zaxtor's laser RPG (`zaxtor_laser_rpg`, slot 4 default, picture 5443, HUD 2544-2545) | done, RELEASE (contract rpg): viewer yaw 0.0 / pitch 15.8 (the grip's measured 16-deg rake; the forearm runs under the shoulder brace) / roll 0.0, pickup IoU 0.972 (the render; side check 0 / 0 / 0, the pickup-vs-sprite pair matches); sights moved forward (the rear trough is 0.5 m behind the grip, behind the eye): the front post on the emitter's crown (x 8-9, row 0), the rear notch in the tall post's top (x 65-66, row 1; tag_sight_rear 0.27 m behind the palm), zero 50 m (0.0818 / 0.082), line clear; pickup IoU 0.997; no scope mode in draw_z_rpg (no scope tags); fire_01 on the shot tile 2545; the MAGIC_UPGRADE orb 12003 unmapped; off hand on the blue fore grip under the emitter (peg); a laser, no casings; holdaxis thumb 23.0 mm |
| Zaxtor's spike canister (`zaxtor_pike`, slot 5, picture 5387, HUD 2573-2576) | done, RELEASE (contract pipebomb): traced standing, 150 mm tall (`scale_axis=2`: length_m along the picture's rows), round; side check 0 / 0 / 0, pickup IoU 1.0; held (2576, raised: rest); spikes out on 2573 (held) / 2574 (drawn back): fire_05, 16 black rods in two rings (under the flange, at the base) housed inside the body at rest and pushed 7-8 voxels past its surface; 2575 the empty hand: all hidden (fire_10); 12701 verts (over the Q3 limit, loads; validate warns only); holdaxis thumb 63.7 mm. **Found on the way:** `james_pipebomb` had no `scale_axis=2` (built 110 x 215 mm): fixed, see its row |
| Zaxtor's shrink ray (`zaxtor_shrinker`, slot 6, picture 5386, HUD 2554-2557) | done, RELEASE (contract pistol): viewer yaw 0.0 / pitch 14.9 (the grip's measured 15-deg rake) / roll 0.0, pickup IoU 0.998; side check 0 / 0 / 0; no drawn sights: a post cut at the top prong's tip (x 1-2, row 0) and a notch in the bulb's crown (x 67-69), zero 15 m (0.279 / 0.2789), line clear; 2556 / 2557 rest (2557, the pushed gun, shows on the shot and the reload's end, so it cannot carry a flash; the glow 2555 is mapped fire_01 but never drawn first); one hand; no casings; 6638 verts (validate warns only); holdaxis thumb 33.8 mm |
| Zaxtor's rocket pistol (`zaxtor_devastator`, slot 7 default, picture 5464, HUD 2510-2511) | done, RELEASE (contract pistol): viewer yaw 0.0 / pitch 4.9 (the near-upright grip) / roll 0.0, pickup IoU 1.0; side check 0 / 0 / 0; front post (x 6-7, row 0) and the rear hump's notch (x 62-64), zero 25 m (0.1703 / 0.1719), line clear; fire_01 on the lit shot tile 2511; **akimbo always** (the left gun the same tiles mirrored, drawn second: the right gun picks the frame; a left-hand gun is the engine's side); rockets, no casings; holdaxis thumb 44.4 mm |
| Zaxtor's petrify ray (`zaxtor_petrify`, slot 9 default, picture 5385, HUD 2550-2553) | done, RELEASE (contract pistol): viewer yaw 0.0 / pitch 3.1 (the near-upright grip) / roll 0.0, pickup IoU 0.998; side check 0 / 0 / 0; no drawn sights: a post at the housing crown's front (x 45-46, row 1) and a notch on the same row in the hump at its back (x 56-58, the hump's centre above opened: a level line, so the gun is not pitched by it), zero 25 m (0.1823 / 0.182), line clear; the claw turns about the emitter's axis on the idle spin tiles (2551 fire_05 40 deg, 2550 fire_06 80 deg; 2552 rest); fire_01 on the lit shot 2553. three claw arms (the top one centred, the picture's lower arm as two at y +-4), so the 40 / 80-deg steps loop; one hand; no casings; holdaxis thumb 38.9 mm |
| Zaxtor's radioactive charge (`zaxtor_charge`, slot 8, pickup 5450 the briefcase; held object 5449, HUD 5449 / 5489-5491) | done, RELEASE (contract pipebomb; the held object wins over the pickup): 5449 traced as a heightmap (one box part per height, the symmetric trace's underside cut flat) and turned (recipe-local `turn`: columns across, left end to the holder's left; rows fore-aft; face up), 0.40 m across (`scale_axis=1`), 35 mm slab, boss frustum +9, panel +2, canisters half round +8 with the strap +1, red cells +1; top check (`work/t/topcheck.py`) 0 / 0 / 0; two hands palm down on the front corners (`handlebar`, fist r 0.02; holdaxis yaw 0 / pitch 0 / roll 90 by design of a palm-down grip; off hand `bar` on the left corner); 5449 / 5489 rest, 5490-5491 fire_10 (hidden; they are also Zaxtor's keycard-use hands in DISPLAY.CON: using a key with the charge out hides it); no sights, no casings; 5758 verts (validate warns only). Viewed: eye / top / rear; not viewed before the pause: the fist from behind / thumb and the fire_10 frame (same hide pattern as `james_proxbomb`) |
| the other ~360 guns | todo |

## Done per game (what the 1.0 release may ship; keep this current)

"Done" = spritematch at / above the reference, `validate.py` ok, hold checked offline (`holdaxis.py`: forearm
yaw / pitch about 0, thumb round the grip; `try.py` / `sup.py` views). In-game checks follow with the model viewer
(`vr-modelview`) and one final lab pass. The user's rule (2026-12-07): every done model ships in 1.0, mods included;
A.W.O.L. stays out until its sights / scope are proven.

| Game | Done | Not done | How the release build takes it |
| --- | --- | --- | --- |
| Duke Nukem 3D (`recipes/base/`) | all 12: pistol, shotgun, chaingun, RPG, pipe bomb, shrinker, expander, devastator, trip bomb, freezer, Incinerator (World Tour), detonator; Mighty Foot | - | always (`make_release.py --voxel-sets base,vacation`, the default) |
| Life's a Beach (`recipes/vacation/`) | all 10 + sandal foot | - | always (same) |
| Ion Fury (`recipes/fury/`) | all 9: Electrifryer, Loverboy, Disperser, Penetrator, Chaingun, Bowling Bomb, grenade launcher (231), Ion Bow, Clusterpuck: Ion Fury's OWN pickup voxels (fury.grp `voxels/*.kvx`, read from the player's install at build time, the user's rule: no Ion Fury art shipped) with moving parts on the HUD tiles (Loverboy cylinder on frame fire_10, Penetrator magazine on fire_06-08, Disperser drum, Chaingun barrel spin, Electrifryer shaft twirl, Ion Bow string, Bowling Bomb fuse spark; none on the Clusterpuck / grenade launcher: frames without the muzzle flash; HUD-tile ranges without overlaps), casing ports (Penetrator, Chaingun), Loverboy `tag_hammer`, holds yaw 0 / pitch <= 0.3 / thumb past the grip's centre (model viewer), supports: Disperser / grenade launcher fore grips, Penetrator magazine (forearm down-back 30 deg), Chaingun hand-modelled carry handle (kind `carry`, palm down, forearm from the left as HUD 6034); the Chaingun's rear grip and carry handle are hand-modelled (the voxel has neither). Shelly's own hands (rig `shelly`, `games/fury/hands`) | in game: the engine side (`vr-fury-models`) must load Shelly's hands for the overlay and remove the `FURY` early returns | `make_release.py --fury <Ion Fury folder>` builds them at launch / build time from the player's fury.grp; a release build takes only `RELEASE = True` recipes (all 9 say so) |
| A.W.O.L. (`recipes/awol/`) | all 7 on the offline bar, `RELEASE = True` (branch `vr-voxel-awol`; see "A.W.O.L. and AMC Squad models"): Beretta, MP5, SPAS-12, M4, AK-47, RPG-7, knife, with real sights and zeros, per-HUD-tile moving parts, casing ports, no optics | in-game proof (coordinator's final run) | `make_release.py --awol <folder>`; a release build takes them (all say `RELEASE = True`) |
| Alien Armageddon (`recipes/aa/`) | - (not to the bar; holds fixed 2026-12-07 evening: every family a closed fist, yaw 0 / pitch -0.3..0.5 / thumb past the grip's centre, the trigger hand on the pistol grip / stock wrist; except
mando_wrist (worn, open hand) and dea_claw (handlebar)) | all 66: see "Alien Armageddon: what is short" in the handoff note | only with `--aa <folder>` (not passed for 1.0) |
| Demon Throne, AMC Squad | - | no recipes | - |

## Voxel (original) pack: state (branch `voxel-original`)

The port's own voxel set (`package/vr/build_original_voxel_pack.py`, the default model set), built by the rules in
`package/vr/voxelpack/MODELLING.md` ("Rules in force"): every weapon with a pickup sprite is **traced** from it
(the side view is the sprite; hand-set cross-sections; the sprite's texture carried round them in Voxel Duke's
style), scored against the sprite with Voxel Duke's model as the baseline (`spritematch.py`), held by its rear
grip (`validate.py`). Releases ship the traced set (the user's decision; `docs/vr/PROVENANCE.md`).

Statuses: **traced** = traced, scores at or above the baseline, hold solved, seen in the hand in the lab;
**traced, unchecked** = traced and scored, not yet seen in the lab / no sheet; **draft**; **todo**.
What no row here has yet: top / underside references from Codex per weapon and the per-model sheet with every
panel (only the chaingun has both), and a hands-on check in a headset.

### Base game (`recipes/base/`): silhouette IoU / colour match against the pickup (Voxel Duke's in brackets)

Scores are `spritematch.py`'s on the recipes as committed (2026-12-07). "Inside the outline" = cut or painted
between the two side faces (`carve_inside`, `decal('top')`), so the side view is still the sprite.

| Model | Pickup | Status | Score | Moving parts (counter-keyed frames) | Hold | What the sprite cannot show (HUD frames, Voxel Duke's plan, Codex top / bottom) |
| --- | --- | --- | --- | --- | --- | --- |
| pistol | 21 (36 x 20) | traced | 1.00 / 1.00 (0.68 / 0.38) | slide back on 1-3 and locked through the reload; the magazine (the core of the grip) drops on 6-10 and a new one goes in on 14-19: nothing else moves on the reload; muzzle rise on the shot | grip, index on the trigger | real sights cut from the sprite's own top rows (front post, rear notch at the slide's end, a groove between), zeroed at 15 m; ejection port on the right of the top, grip serrations; casings leave the port. The sprite is drawn tilted: levelled 7.6 degrees |
| shotgun | 28 (88 x 25, right side: flipped) | traced | 1.00 / 1.00 (1.00 / 0.94) | pump back on 10-12, forward on 14-16; muzzle rise 4-7 | a closed fist round the pistol grip (`fist`); off hand on the pump | bead at the muzzle, notch in the receiver, the rib grooved between them, zeroed at 15 m; shells leave the port on the right |
| chaingun | 22 (88 x 24) | traced (regular and an HD density) | 1.00 / 1.00 (0.96 / 0.94) | three barrels kick on 3, 6, 9 | a closed fist round the rear grip (`fist`); off hand on the side handle | top and underside after Voxel Duke's layout and the HUD (the first model with Codex references); cases leave the right flank |
| RPG | 23 (77 x 24) | traced | 1.00 / 1.00 (1.00 / 0.92) | recoil 4-10 | a closed fist round the raked strut behind the tube, narrowed to 4 cm for it (`fist`); off hand on the side handle | round tube with the sprite's bands carried round it. No separate rocket: neither the pickup nor the HUD frames show one (the front is the launcher's own cone) |
| pipe bomb | 26 (86 x 38) | traced | 0.94 / 0.69 laid back down (0.69 / 0.58) | hidden once thrown | held upright in the fist | round all the way (`under='mirror'`), the crest lit instead of the sprite's outline row; the sprite draws the pipe slanted, so it stands a little slanted |
| shrinker | 25 (99 x 30) | traced | 1.00 / 1.00 (0.73 / 0.70) | the crystal (its own part) pulses on 1-12; kick 10-12 | a closed fist round the rear under-grip (`fist`); off hand under the body | an open cradle as in HUD 2556: two rails with lamps, three crossbars, the green crystal in the chamber, a dark control panel with lit keys toward the player, the emitter's mouth, the rear tubes as two loops; all inside the outline |
| expander | 32 (99 x 50) | traced | 1.00 / 0.99 (0.79 / 0.75) | the crystal pulses on 1-5; kick 3-5 | as the shrinker | the shrinker's cradle with a red-orange crystal and red lamps; the dish is a thin disc on a stalk on the left rail |
| devastator | 29 (79 x 25) | traced | 1.00 / 0.99 (0.96 / 0.99) | the two pods kick in turn (`fire_NN` / `alt_NN`), each with its own stock | a closed fist round the guard's rear post under each pod (`fist`; noted exception: side by side) | two pods 42 apart on round couplings, each with its own rear stock (Voxel Duke's plan); pod tops after HUD 2510: ribbed coil, hazard mark, the red read-out window, amber marks, vent slots; launch mouths in the front faces |
| trip bomb | 27 (35 x 12) | traced | 1.00 / 1.00 (1.00 / 1.00) | hidden once placed | the fist holds the plate by its rear half (`fist`) | both faces are the sprite (Voxel Duke's far face is blank) |
| freezer | 24 (71 x 27) | traced | 1.00 / 0.99 (0.98 / 0.94) | the front drum turns 36 degrees a counter | a fist on each of two side handles, as HUD 2550 shows it held: the trigger hand on a right rear handle added inside the outline (`handlebar` + `fist`; the weapon sits to the left of the hand), the off hand on the left one | oval hull in plan; the top after Voxel Duke's plan and the HUD: the warning dome round and in the middle, the machinery a narrow strip with the hull's yellow shoulders either side, hazard marks behind it; dark underside |
| Incinerator | 5134 (71 x 35) | traced | 1.00 / 0.99 (Voxel Duke has none) | flame (the pack's own shapes) | as the freezer: a fist on each side handle | World Tour only (weapon 12) |
| detonator | none | hand-modelled after HUD 2570-2572 (no pickup, no Voxel Duke model) | - | LED | in the fist | a black block with the red button under the thumb; the antenna the first draft had is gone (the HUD shows none) |
| Mighty Foot (`_boot.py`) | none | hand-modelled after HUD 2521 / 2522, Voxel Duke's `1536_BOOT` as the reference | - | - | - | black lace-up boot under the jeans' hem, tread lugs under the sole and heel |
| Duke's hands | - | built | - | skinned shells, fingers posed per hold | - | voxelised from the original set's hand shell; not traced from a sprite (a skinned hand has no side sprite) |
| Duke's body | - | none, by design | - | - | - | third person, mirrors and other players are the game's sprites (checked: mirror and multiplayer captures) |

No sights: chaingun, RPG, pipe bomb, shrinker, expander, devastator, trip bomb, freezer, Incinerator. Their sprites
show none and none are invented; they aim along the bore (the shot ray is the muzzle axis; `vr_laser` shows it).

**Style check against Voxel Duke** (`spritematch.py`, `<name>_style.png`: mean brightness / contrast of the top,
underside and front, ours vs Voxel Duke's; recipes as committed on 2026-12-07):

| Model | Top (ours vs VD) | Underside | Front | Verdict |
| --- | --- | --- | --- | --- |
| pistol | 69 / 61 vs 95 / 31 | 34 / 23 vs 41 / 16 | 43 / 48 vs 50 / 26 | top darker and streakier than Voxel Duke's (the slide's dark chamfer lines and the sight groove) |
| shotgun | 36 / 37 vs 52 / 30 | 24 / 47 vs 44 / 45 | 27 / 28 vs 52 / 30 | top darker (the grooved rib); underside and front darker |
| chaingun | 69 / 37 vs 56 / 24 | 25 / 20 vs 17 / 17 | 50 / 41 vs 39 / 31 | close |
| rpg | 102 / 48 vs 99 / 38 | 33 / 26 vs 33 / 22 | 72 / 49 vs 74 / 50 | close |
| pipebomb | 35 / 24 vs 60 / 28 | 61 / 30 vs 48 / 23 | 51 / 22 vs 34 / 14 | measured standing: its "top" is the end cap; the tube itself now has a lit crest |
| shrinker | 99 / 56 vs 97 / 51 | 26 / 26 vs 31 / 19 | 43 / 41 vs 29 / 38 | close; the plan is now a cradle with the crystal |
| devastator | 74 / 43 vs 76 / 36 | 18 / 24 vs 16 / 23 | 50 / 53 vs 53 / 40 | close; own stocks, pod tops detailed |
| tripbomb | 77 / 31 vs 54 / 32 | 13 / 4 vs 34 / 28 | 48 / 19 vs 47 / 24 | the far face is the sprite again (Voxel Duke's is blank), the edge plain |
| freezer | 96 / 58 vs 114 / 59 | 39 / 57 vs 8 / 18 | 89 / 62 vs 62 / 47 | top close; the underside keeps the sprite's yellow rim (Voxel Duke's is black) |
| expander | 94 / 49 vs 96 / 47 | 27 / 26 vs 31 / 20 | 51 / 49 vs 63 / 60 | close |

Codex top-down and bottom-up references now exist for every base and Life's a Beach model and both feet (scratch
only; the prompt pattern is in the session's batch script: the item's parts front to back, its HUD / pickup sheet
and Voxel Duke's eight views attached). The image tool refused the shotgun's underside (one of 44 views).

### Life's a Beach (`recipes/vacation/`, add-on overlay)

| Weapon | Pickup | Status | Score | Moving parts | Notes |
| --- | --- | --- | --- | --- | --- |
| Water Pistol | 21 | traced | 1.00 / 1.00 | the water clip (the core of the grip) drops and a new one goes in on the reload; nothing else moves | a toy: no sights |
| Super Soak'em | 28 (flipped) | traced | 1.00 / 1.00 | the ribbed pump handle is pulled forward and pushed home with the pump frames | round tank on top; no sights |
| Triple Poison Shooter | (HUD design, by the user's rule) | hand-modelled after HUD 2536 | - | each blowpipe jerks back in turn (3, 6, 9) | twelve separate round reeds with node rings round the three blowpipes; 0.42 m long, 15 cm across (it was built at 1.02 m). A short cane peg under the rear, hidden in the closed fist, lets the forearm lie behind it (a hand on the bare bundle has to come from the side) |
| Coconut Launcher | 23 | traced (scaled to a 13 cm bundle) | 0.93 / 1.00 | - | the sprite shows no handle: bamboo stubs added for both hands (the 0.07) |
| Pineapple | 26 | traced | 0.68 as scored standing and flipped (the trace is exact) | hidden once thrown | stood on end, leaves up; shaded all round |
| Voodoo Ring (shrinker / expander) | 25 (39 x 13: the ring from above; Life's a Beach leaves pickup 32 as the stock expander's) | traced, laid flat (`lay_flat`) | the trace is the sprite, seen from above | the eye lights (green / red) | a worn item (`hold worn`): the open relaxed hand, back up as in HUD 2556, the bezel on the middle finger's first phalanx, the two bone charms on their cords over the back of the hand; a band round the finger is added under the bezel. 2.6 mm a voxel (the bezel 3.4 cm). The hand-modelled ring remains as the fallback without game data |
| Conchanator | 29 | traced, 0.34 m long (it was 0.70 m) | 0.97 / 1.00 | - | a handle stub added, held in a fist; shaded all round |
| Voodoo Trip Bomb | 27 | traced | 1.00 / 1.00 | hidden once placed | |
| Ice Crusher | 24 (flipped) | traced (scaled to a 17 cm appliance) | 0.94 / 0.98 | - | the black handle of HUD 2548 added under the rear (the 0.06), held in a fist; the HUD's bold black vent slots on the top (four, two voxels wide) inside a grey panel line, a seam round the rear panel |
| sandal foot (`_boot.py`) | none | hand-modelled after HUD 2521 / 2522 | - | - | a bare right foot (five toes with nails, skin sampled from the HUD) on a leather sole: toe strap, ankle strap with a buckle, side and heel straps, the bare shin. `build_boot.py addon=vacation` -> `addons/vacation/vr_boot.md3` |

### Other games

| Game | State |
| --- | --- |
| A.W.O.L. (`recipes/awol/`) | **traced, shown in the game**: Beretta, MP5, SPAS-12, M4, AK-47, RPG-7 and the knife, traced from the loadout icons (tiles 5600-5606, the game's side views); rear and front sights marked on one line parallel to the bore (0.0 degrees off, `validate.py`); holds solved (trigger hand on the pistol grip; the RPG-7's forward trigger grip and the knife are noted exceptions). The pack carries them as a game overlay (weapons on the HUD-mapped tiles, a HUD-tile map naming the model frame, found by `data/awol_names.con`), and the launcher keeps the model set for A.W.O.L. Lab captures: Beretta, M4 (also down the sights with Aim_Down_Sights held), AK-47, SPAS-12, knife, and the 2D mode. Still to do: the MP5 and RPG-7 were not selected in the lab; moving parts (every HUD frame shows the model at rest; the HUD tile ranges per frame are known, the frame names are not mapped yet); the knife's hold comes from above; the player's own skin tone on the hands; top / underside references. |
| Alien Armageddon (`recipes/aa/`) | **50 of the 58 families are traced from their own pickup sprites** by the builder (`build_recipes.auto_trace_aa`, when the set is built with `--aa DIR`): the side view is the sprite; the depth is generic (a chamfered box about an eighth as wide as the sprite is high, thinner for a column's second run); the sprite is turned so the part hanging lowest is the rear grip, which the trigger hand takes (an automatic choice: it picks a stock instead of the pistol grip on some, e.g. the Glock). None has hand-set parts, AA-voxel fill-in, moving parts, a score sheet or a style check yet. The other 8 (annihilator, dea_claw, dea_pistol, doll_bomb, ice_bomb, juicer, mando_wrist, shelly_heavy_pistol: no pickup sprite, or an upright item) use the inherited hand-modelled recipes. Character hands build (`build_hands.py chars=all`: voxelised from the original hand shell in each character's colours; not traced). |
| Demon Throne, AMC Squad | todo: no recipes. |
| Ion Fury | unblocked: installed at `~/.local/share/Steam/steamapps/common/Ion Fury` (`fury.grp`, a zip). The port's profile (`package/vr/games/fury/vrgame.txt`) names resolve in its scripts and the launcher detects `fury.grp`; not launched in the lab; no recipes. Comes last. |

### Sights and scopes: the engine's contract (branch `vr-mod-support`, 2026-12-08)

Tags the engine reads on any held model (any game), in the MD3's own axes (+X forward, +Y right, +Z up):

- `tag_sight_rear`: the centre of the rear notch (aperture) at the height of the sight line; `tag_sight_front`: the
  top centre of the front post (bead). The line rear -> front is the sight line.
- `tag_scope_eye`: the centre of the eyepiece's rear face; `tag_scope`: the centre of the objective lens. The line
  eyepiece -> objective is the scope's axis: the reticle's centre lies on it (keep it parallel to the bore). The lens
  picture is a 4.2 cm disc drawn at `tag_scope_eye`, facing the eye: leave the eyepiece's rear face open there.
  Magnification: the game profile's `scope M` line (default 2.7). A.W.O.L. has no scope (its `scope` line is gone);
  AMC Squad's scoped rifles (M99, PSG1, AWM, AWMS, photon DMR, Pribor) use this once modelled.
- Zero: the engine aims the shot at whatever the sights are on while an eye is on them (from the eye over the
  front post, or along the scope's axis): a shot lands on the post / reticle centre at every range. A recipe's own
  converging dip (`irons=` zero) is harmless (the correction is capped at 5 degrees).
- Muzzle flash on the shot: a HUD-mapped model whose HUD frame is `rest` when the local player shoots (A.W.O.L.'s
  SPAS-12, M4, AK-47, RPG-7 draw the shot on their idle tile) shows its `fire_01` frame for two game tics, so a
  gun whose shot has no tile of its own keeps its flash on `fire_01`.
- A game whose 2D weapon sprites draw the character's arms (AMC Squad, Demon Throne, A.W.O.L., Ion Fury): while the
  current weapon has no model the game's sprite is drawn and the hand holding it has no VR mesh; with a model, VR
  hands and the model.
- Solid pickups (`vr_fatsprites 1`, the default; VR Setup > Weapons without a model: Solid pickup / 2D sprite): any
  held weapon without a model, in any game, is held as its pickup picture extruded at run time (`vrfat.cpp`): the
  picture is the wheel's icon for the weapon (the game profile's per-weapon / per-loadout pickup tile, AMC's
  `WEAPON_TILE`; Duke's pickup sprites), the muzzle at its slimmer end, the grip at the centroid of the rear lower
  part, about 0.18-1 m long from the picture's aspect, 0.8-3.5 cm thick; built once per picture into the user's
  cache (nothing of any game shipped), drawn with the rig's pistol hold and VR hands; its `fire_01` frame (a flash)
  on the shot. `vr_models 0` still draws the 2D sprites.
- Aim down sights: an eye within 3.5 cm of a sight line and 3-75 cm behind its start turns automatic ADS on, off
  past 7 cm (`vr_ads 1`, VR Setup > Aim down sights: Automatic; `vr_ads 0` = Button, the left trigger). While the
  game's ADS mode is on (A.W.O.L.'s `sighting`) the weapon is moved (not turned) so that the nearer sight line,
  iron sights or scope, runs through the nearer eye (eye relief kept within 6-30 cm, a scope 5-10 cm).

### Sights (from the built models: `metadata/assets/*.json` `sights`, tags `tag_sight_rear` / `tag_sight_front`)

| Weapon | Sight line above the bore | Sight radius (rear to front) | Off the bore | Voxel size | Zero | Eye relief |
| --- | --- | --- | --- | --- | --- | --- |
| awol awol_ak47 | superseded: see the A.W.O.L. section (`vr-voxel-awol`) for the hand-cut sights and zeros | | | | | |
| awol awol_beretta | superseded: see the A.W.O.L. section (`vr-voxel-awol`) for the hand-cut sights and zeros | | | | | |
| awol awol_m4 | superseded: see the A.W.O.L. section (`vr-voxel-awol`) for the hand-cut sights and zeros | | | | | |
| awol awol_mp5 | superseded: see the A.W.O.L. section (`vr-voxel-awol`) for the hand-cut sights and zeros | | | | | |
| awol awol_spas12 | superseded: see the A.W.O.L. section (`vr-voxel-awol`) for the hand-cut sights and zeros | | | | | |
| duke pistol | 1.7 cm at the muzzle | 23.2 cm | converging: dips 0.066 deg | 7.3 mm | 15 m (the engine's own report in the lab: meets the shot 14.8 m ahead; drawn bore 0.000 deg from the shot direction) | no aim-down-sights mode in Duke: the eye simply looks along the slide |
| duke shotgun | 2.1 cm at the muzzle | 61.1 cm | converging: dips 0.081 deg | 9.4 mm | 15 m (lab: meets the shot 14.8 m ahead; drawn bore 0.000 deg from the shot direction) | as the pistol |

**Base game (2026-12-07):** the pistol and the shotgun have real sights cut out of the sprite's own top rows
(`Model.iron_sights`: a front post one voxel thick, a rear notch between two posts, a groove between them), with a
converging zero (`sight_zero_m=15`: the model is pitched by atan(sight height / 15 m)). Proof in the lab, scene
`sights.json` with `EDUKE32_XR_TEST_ADS=1`: the engine reports the drawn model's bore against the direction the game
really shoots in, the sight line against it, where they meet, and the left eye's offset from the sight line for each
capture. No other base or Life's a Beach weapon has sights (their sprites show none). The A.W.O.L. rows below are
the state before `dbed73e` (its hand-set sights are committed but not rebuilt or proven yet).

The sights are the traced sprite's own shapes at one voxel per sprite pixel (3.7-6.5 mm), so a notch or a post is
one or two voxels: readable from behind the gun in the lab captures, but **not yet modelled as real sight
geometry** (a notch with a clear gap, a thin post centred in it, a converging zero). No picture-in-picture scope
exists: A.W.O.L.'s only optic is the RPG-7's, and scopes need a second magnified render that is not written.
A.W.O.L.'s aim-down-sights mode follows the eye automatically (`vr_ads`, profile `ads Look_Down sighting`): in
the lab `sighting` went 0 -> 1 as the eye came within 3.3 cm of the M4's sight line, back to 0 at 8 cm, stayed 0
at the eye with `vr_ads 0`, and 1 again with the left trigger (`awol-ads2` scene).

### Checks

**Second review, 2026-12-07 (fourth session; release 1.0c, recipes at `6e887b4`, before the palm sink; for 1.0d see the handoff note; the existing Linux `eduke32-xr`, no engine change).**
Release pack = `make_release.py work/release-1.0c/make_release --awol <missing>` from nothing (34 models, 8.9 MB; no
A.W.O.L. / AA entries), synced to `work/voxrel-assets`. Lab runs through `software_xr_lab.py` under the lab lock.

| Gate | Pack | Result |
| --- | --- | --- |
| `holdaxis.py` (forearm vs bore, thumb) | release | every trigger hand yaw 0.0, pitch -0.4..0.5, roll 0.0 degrees; thumb past the grip centre 24-44 mm on every fist hold |
| `spritematch.py` | recipes | base: all at / above Voxel Duke (IoU 1.00 except pipe bomb 0.94 vs 0.69); LaB unchanged except the Poison Shooter (HUD-modelled, 0.79) |
| `validate.py` | release | 34 models ok, 0 errors |
| `pack-all` (+ wheels), `pack-all` `vacation.grp`, World Tour `incinerator` | release | passed |
| `sights`, `sights-shot` 1280 x 800 | release | passed |
| `voxel-slice`, `casings`, `devastator-pods`, `missing-model`, `mirror` | release | passed |
| `mp-other-player`, `mp-wheels` (server, 2 bots), `mp-casings` (server, 1 bot) | release | passed; server logs: clients joined, only the usual .voc format and stock CON warnings |
| `smoke_xr_aa_weapons.py` | dev | passed |
| two-hand captures (base + LaB chaingun side handle, `EDUKE32_XR_TEST_TWOHAND=1`) | release | `two-hand: engaged=1` |

**Final pass of the review list, 2026-12-07 (third session; recipes at `b61fc8a`, the existing Linux `eduke32-xr` of
09:16's source; no engine change).** Release pack = `make_release.py work/release-1.0b/make_release --awol <missing>`
from nothing (finished 14:26; 34 models, 9.0 MB, no A.W.O.L. / AA entries in the zip), synced to `work/voxrel-assets`.
All lab runs through `software_xr_lab.py` (GPU denied, llvmpipe) under `flock ../xr-lab.lock`.

| Gate | Pack | Result |
| --- | --- | --- |
| `spritematch.py` | recipes | every traced model at / above Voxel Duke (base IoU 1.00 except pipe bomb 0.94 vs 0.69; RPG 1.00 / 1.00 with the darker top) |
| `validate.py` | release | 35 records, 0 errors (only the MD3-spec size notes) |
| `pack-all` (+ wheels), `pack-all` with `vacation.grp`, World Tour `incinerator` | release | passed |
| `sights` (`EDUKE32_XR_TEST_ADS=1`) | release | passed: pistol meets the shot 15.4 m ahead, bore 0.000 degrees from the shot |
| `sights-shot` 1280 x 800 | release | passed; shotgun: the hit's smoke on the bead; pistol: over the rear notch's gap (the post is inside the notch from the eye) |
| `voxel-slice`, `casings`, `devastator-pods`, `missing-model`, `mirror`, `mp-other-player` | release | passed |
| `mp-wheels` (server, 2 bots) | release | passed; server log (`work/shots/g-mpwheels/server/game.log`, now kept by `dev.sh`): 3 clients joined, only the usual .voc format and stock CON warnings |
| `mp-casings` (server, 1 bot) | release | passed, all six waits true (the `mark` option fixed the held-model waits) |
| `smoke_xr_aa_weapons.py` | dev | passed |

**Base + expansions pass, 2026-12-07** (binary = this commit; captures in `work/shots/`, sheets in `work/sheets/1.0/`,
none committed). "Release pack" = the set `make_release.py` built from nothing in that run (34 models, 8.9 MB
zipped, base + Life's a Beach, no A.W.O.L. and no Alien Armageddon); "dev pack" = the working set with the same
recipes plus the earlier A.W.O.L. and Alien Armageddon models.

| Check | Pack | Result |
| --- | --- | --- |
| `spritematch.py`, every traced model against its pickup and against Voxel Duke | recipes | all at or above Voxel Duke's score (table above); pistol, shotgun, chaingun, RPG, shrinker, expander, devastator, trip bomb, freezer, Incinerator IoU 1.00 |
| `validate.py` (holds on the rear grip, trigger reach, sight zero within 0.05 degrees) | release | 36 records, no errors |
| `pack-all`: every stock weapon in the hand, detonator, kick, both wheels (`--env EDUKE32_XR_TEST_WHEEL=1`) | release | passed; captures looked at |
| `pack-all` with `vacation.grp` (overlay found by `VACA1.MAP`): every reskin, the sandal foot kick | release | passed; captures looked at |
| `incinerator` on World Tour (`--args="-j WT -j <folder with lower-case maps/*.map>"`, `--cvar r_precache=0`): held, firing | release | passed (World Tour's CONs ask for `/maps/E1L1.map`; its files are upper case, so the lab needs links) |
| `sights` (`--env EDUKE32_XR_TEST_ADS=1`): pistol and shotgun with the left eye on the sight line (0.0-0.9 mm off) | release and dev | passed: drawn bore 0.000 degrees from the shot direction, sight line 0.063 / 0.081 degrees, meeting it 15.4 / 14.8 m ahead |
| `voxel-slice`: hold, fire, the pistol's slide, the shotgun's pump, `vr_models 0` and back | dev | passed |
| `casings`: pistol, shotgun and chaingun casings from the ejection port | dev | passed |
| `mp-casings` (dedicated server, a bot) | dev | the three casing checks pass; the scene's own "held model" waits miss lines logged before they start (a scene timing fault, not looked into further) |
| `devastator-pods`: the pods fire in turn | dev | passed |
| `missing-model`: a set without `vr_rpg.md3` draws the game's 2D RPG, the others keep their models | dev | passed |
| `mirror` (`--map` must be an absolute path), `mp-other-player` (server, two bots): the game's sprites with this body-less set | dev | passed |
| `mp-wheels` (dedicated server, two bots, `EDUKE32_XR_TEST_WHEEL=1`): weapon and gadget wheels | release and dev | passed; the server log has only its usual sound-format lines |
| `smoke_xr_aa_weapons.py` (Alien Armageddon's start flow, 12 slots) | dev (it has the AA models) | passed |
| `make_release.py OUT --awol <missing>` from nothing: build (22 minutes, hold solving), gates, tree | - | done: `vrpacks/voxel-original.zip`. The kept tree (`work/release-1.0-local/`) is that set with the Poison Shooter's later colour-only fix (`--update vacation/chaingun --no-holds`, then `make_release.py --voxel-prebuilt`). **Without `--awol <missing>` the tool also builds A.W.O.L.'s weapons, whose new sights and scope are unproven: leave them out of 1.0 or prove them first** |
| `make_github_release.py OUT --version v1.0.0 --windows-dir ... --release OUT` (portable Linux binaries and the MinGW build of this commit) | - | done: Linux 35.7 MB, Windows 39.1 MB archives; nothing uploaded |

Not done: a hands-on check in a headset; `make_personal_bundle.py` (bundles are on hold); the Linux ARM64 archive.

Known gaps of the base + expansions set, for the release decision:

- **Voodoo ring**: still the hand-modelled worn item after the HUD frames, not traced from pickup 25.
- **Triple Poison Shooter**: hand-modelled after the HUD (the user's rule), no score. Its rear end, which the player
  looks at, was a yellow disc with black gaps; it is now cut cane in the reeds' own tones. Still a plain bundle
  with the hand lying on it: the weakest-looking model of the set in the hand.
- **Detonator, Mighty Foot, sandal foot, Duke's hands**: no pickup sprite exists, so they are hand-modelled after
  the HUD frames (with Voxel Duke's boot and the Codex views as references) and have no score.
- **Sights**: only the pistol and the shotgun. The other sprites show none.
- **Pipe bomb**: the sprite draws the pipe slanted, so the traced model stands a little slanted in the fist
  (Voxel Duke's is a straight tube, and scores 0.69 against the sprite).
- **No capture of a shot landing on the front post.** The proof of the zero is the engine's own report (the drawn
  bore is the shot direction; the sight line meets it 15 m ahead) and captures with the left eye on the sight line:
  the rear notch and the shotgun's bead read clearly, the pistol's front post is hard to pick out at the lab's
  640 x 400. A small white mark left of the gun in those captures is not the aim point (it does not move with the
  gun and is there with the laser off); it was not identified.
- **Reloads** (checked in the built models, vertex by vertex): on the reload frames the water pistol moves only its
  clip (24 of 1170 vertices), the pistol only its magazine and its slide (locked back, as the HUD draws it); the
  pump frames of both shotguns move only the pump. The whole weapon moves only for the recoil of a shot.
- **Tops**: brightness follows Voxel Duke's (the RPG's top is light grey in the hand, like Voxel Duke's 99).

### Episode 4 enemy experiment

`package/vr/voxelpack/sprite_voxels.py` (not part of the pack): voxels carved from the sprites' rotations, built
on the player's machine. Voxel Duke has a model of the Pig Cop Tank only (`voxels/monsters/TANK`), none of the
Protector Drone or the Alien Queen; a Voxel Duke column for the tank is still to be added to that comparison.

## Official add-ons

How the game selects a reskin: the official add-ons add no weapons and no weapon tiles. An add-on reskins a
weapon by shipping `TILES*.ART` that replace the art of the *stock* tile numbers, so the game cannot tell a
reskin from the base weapon by tile. The VR pack therefore carries one overlay per add-on
(`vrpack/addons/<name>/`: its own `vrpack.def` + `hand-rig.txt`, the reskin models on the stock weapons'
model tiles with their own `hold_<addon>_<weapon>` poses); `pack.txt` names a file only that add-on has
(`addon=vacation VACA1.MAP`) and the game puts the overlay in front of the pack when that file is in the
loaded game data (`G_LoadVRPackAddons`, `source/duke3d/src/common.cpp`).

| Add-on | GRP | Weapon art changed | Result |
| --- | --- | --- | --- |
| Life's a Beach (Duke Caribbean) | `vacation.grp` | TILES000/003/005-010/012/014.ART: every weapon except the detonator (see below) | 10 reskins + the sandal |
| Nuclear Winter | `nwinter.grp` | none. Its ART (tiles 1280-4090) changes no weapon HUD, pickup, ammo or projectile tile (2502-2504 are title screens); NWDEFS/NWINTER/NWACTOR/NWUSER.CON keep the stock weapon numbers and tiles | n/a: stock weapons |
| Duke It Out in D.C. | `dukedc.grp` | none. TILES009/014.ART (tiles 2304-3779) change no weapon tile; DEFS/GAME/USER.CON are stock for weapons | n/a: stock weapons |
| World Tour (episode 5) | loose `TILES020.ART`, `FLAMETHROWER.CON` | adds weapon 12, the Incinerator (`FLAMETHROWER_WEAPON`) | 1 new weapon |

### Life's a Beach (`recipes/vacation/<stock weapon>.py` -> `exports/eduke32/addons/vacation/vr_<weapon>.md3`)

| # | Stock weapon | Reskin (its pickup quote) | Pickup tile | HUD tiles changed | Other tiles | Plan | Status |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | Mighty Foot (`vr_boot`) | sandal on a bare foot | - | 2521, 2522 | - | original: bare foot + leather sandal (Blender: organic) | see the state table above |
| 1 | pistol | Water Pistol: blue moulded squirt gun | 21 | 2524-2526 idle/fire, 2528-2531 reload (2532 hand unchanged) | ammo 40 (water clip) | original parts: `water_pistol_body`, `water_pistol_grip` | see the state table above |
| 2 | shotgun | Super Soak'em: grey pump gun, blue tank on top, hoops, coiled hose, label | 28 | 2613 idle, 2614/2615 splash, 2616-2619 pump | ammo 49 | original parts: `super_soaker_gun`, `super_soaker_tank` | see the state table above |
| 3 | chaingun | Triple Poison Shooter: three lashed bamboo blowpipes | 22 | 2536 idle, 2537-2540 barrels + splash (2541-2543 stock flash) | ammo 41 | procedural recipe, handheld design: thick round bundle | see the state table above |
| 4 | RPG | Coconut Launcher: bundle of bamboo, rope lashings, leaf | 23 | 2544 (2545/2546 stock fire frames) | ammo 44, coconut 2605-2611 | original parts (shares bamboo parts with the chaingun) | see the state table above |
| 5 | pipe bomb | Pineapple | 26 | 2573, 2574 (2575 hand unchanged) | ammo 47 | original (Blender: organic) | see the state table above |
| 6 | shrinker | Voodoo Ring: skull ring worn on the hand, two bone charms, green eye | 25 | 2556, 2557 (2558-2561 stock crystal) | - | original, worn item (`palm=`) | see the state table above |
| 7 | devastator | Conchanator: a conch shell | 29 | 2510, 2511 | ammo 42 | original (Blender: organic spiral) | see the state table above |
| 8 | trip bomb | Voodoo Trip Bomb: carved mask on a plank | 27 | none (2563-2565 hands unchanged) | placed 2566, beam 2567 | original (Blender: face) | see the state table above |
| 9 | freezer | Ice Crusher "Mr. Ice Maker": white kitchen appliance, vents, glass window, three buttons | 24 | 2548, 2550 | ammo 37 | original parts | see the state table above |
| 10 | detonator | not reskinned (2570-2572 unchanged) | - | - | - | the base detonator | n/a |
| 11 | expander | Voodoo Ring, red eye | 32 (unchanged stock pickup) | 2554, 2555 | ammo 45 | the shrinker ring with a red eye | see the state table above |

### Life's a Beach Duke (`build_duke_skinned.py style=vacation` -> `exports/eduke32/addons/vacation/vr_duke*`)

The add-on redraws the player (APLAYER 1405-1519, all five view angles of stand / walk / jump / crouch / swim
and the death frames): the same Duke (red tank top, sunglasses, jetpack) in cut-off denim shorts with bare legs
and leather sandals. HUD arm art (2521/2522 the kicking leg, the weapon hands) shows bare skin as in the base
game.

| Variant | Files | How selected | Build | Status |
| --- | --- | --- | --- | --- |
| VR full body (IK skeleton, first-person body, own hands) | `vr_duke_ik.{md3,png,skel,skin,anim,headverts,fphide,handverts_*}` | add-on overlay: `ikbody` + model tile 30067 as `vr_duke_ik_vacation.*` | the voxel Duke's assembled body restyled before meshing (`duke_styles.vacation`): legs below the shorts' hem and the feet recoloured to the skin ramp and slimmed by one voxel, a cuff row, sandal sole and straps; skeleton, weights and hands unchanged | first pass |
| Third person (other players, mirrors, desktop players) and first-person body shell | `vr_duke.md3`, `vr_duke_body.md3` (v7's 28 native frames) | add-on overlay: APLAYER tiles -> `vr_duke_vacation.md3`, tile 30066 -> `vr_duke_body_vacation.md3` | same mesh | first pass |

### World Tour and the detonator (`recipes/base/<name>.py` -> `exports/eduke32/vr_<name>.md3`)

| # | Weapon | Pickup tile | HUD tiles | Other | How selected | Plan | Status |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 12 | Incinerator (`flamethrower`) | 5134 | 5138 idle, 5139/5140 fire; pilot 5174 | ammo 5135, flame 1891 | weapon 12, model tile 30032 | redo of the `build_expansion.py` kitbash (recoloured freezer hull) as a recipe; Voxel Duke fire voxels for the flame | todo (kitbash in place) |
| 10 | Remote detonator | - (comes with the pipe bomb) | 2570-2572 | - | weapon 10, model tile 30030 | redo of the `build_expansion.py` kitbash (trip bomb panel + mic parts) as a recipe | todo (kitbash in place) |

## Alien Armageddon 5.66

How the game selects: AA draws each weapon with its own HUD tiles; the VR port maps a HUD tile to a family
model (`hud-model-map-aa.txt`, written by `build_vr_def.py --aa` from `v6-original/metadata/aa_inventory.json`).
Recipes go to `recipes/aa/<family>.py` -> `exports/eduke32/aa/<family>.md3` (contract = v6's AA file).
"Current" is what `build_aa.py` does today: `reuse` = the stock voxel weapon (stays), `aavox` = AA's own pickup
voxel meshed as it is, `sprite` = pickup sprite extruded / lathed, `v6vox` = the v6 mesh voxelised, `kit` /
`saber` = small code kitbashes. Everything but `reuse` is to be redone as a recipe to the MODELLING.md bar
(AA's own voxels may be used as parts).

| Family | Weapon | Characters | Slot | HUD reference tiles | Pickup tile | Current (build_aa.py) | Status |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `duke_pistol` | Duke standard pistol | Duke | 1 | 2524 | - | reuse pistol | stock |
| `duke_heavy_pistol` | Duke upgraded heavy pistol | Duke | 1 | 10384 | 10377 | aavox 10377_Duke_Pistol_Up | todo |
| `shelly_pistol` | Shelly silver pistol | Shelly | 1 | 7680 | 7678 | aavox 7678_pistolS | todo |
| `shelly_heavy_pistol` | Shelly upgraded pistol | Shelly | 1 | 10378 | - | aavox shellly_gun | todo |
| `glock` | Glock18 | Duke/Shelly | 1 | 8177,8182 | 8176 | aavox 8176_glock | todo |
| `wes_revolver` | Wes revolver | Wes | 1 | 19684 | 19681 | aavox 19681_Wes_gun | todo |
| `mando_wrist` | Mando wrist blaster | Mando | 1 | 20649 | - | aavox mando_glove | todo |
| `dea_pistol` | Dea corrosive pistol | Dea | 1 | 21970 | - | v6vox  | todo |
| `alien_blaster` | Alien laser blaster | Duke/Shelly/Wes/Mando/Dea | 1 | 5861,5863,19955,20966,22272 | 5860 | aavox 5860_alienpistol | todo |
| `commgun` | Commando gun | Duke/Shelly/Wes/Mando/Dea | 1 | 17495 | 17494 | aavox 17494_torpedo | todo |
| `duke_defender` | Duke Defender shotgun | Duke | 2 | 2613 | - | reuse shotgun | stock |
| `duke_combat_shotgun` | Duke combat shotgun | Duke | 2 | 8910 | 8909 | aavox 8909_Atom_sht | todo |
| `duke_atomic_double` | Duke atomic double barrel | Duke | 2 | 18671 | 18669 | aavox 18669_DB | todo |
| `shelly_spas` | Shelly SPAS12 | Shelly | 2 | 7700 | 7707 | aavox 7707_Spas-12 | todo |
| `wes_benelli` | Wes BenelliM3/stake shotgun | Wes | 2 | 19691,19690,19455 | 19689 | aavox 19689_wes_sg | todo |
| `mando_pmp` | Mando PMP shotgun | Mando | 2 | 20656 | 20655 | aavox mando_sg | todo |
| `mando_wstem8` | Mando WSTE-M8 shotgun | Mando | 2 | 20681 | 20680 | aavox mando_secondgun | todo |
| `dea_shotgun` | Dea twin shotgun | Dea | 2 | 21946 | 21945 | aavox 21945_dea_sg | todo |
| `dea_crossbow` | Dea blastball crossbow | Dea | 2 | 22253 | 22251 | aavox 22251_deaxbow | todo |
| `versa_bow` | Versabow | Shelly/Wes | 2 | 8930,19280 | 8938 | aavox 8938_bow | todo |
| `duke_ripper` | Duke Ripper chaingun | Duke | 3 | 2536 | - | reuse chaingun | stock |
| `duke_minigun` | Duke upgraded minigun | Duke | 3 | 10367 | 8958 | aavox 8958_chaingun_upgrade | todo |
| `shelly_smg` | Shelly SMG | Shelly | 3 | 7692 | 7709 | aavox 7709_M4 | todo |
| `shelly_smg_upgrade` | Shelly upgraded SMG | Shelly | 3 | 10359 | 8957 | aavox 8957_dualM4 | todo |
| `wes_uzi` | Wes Uzi | Wes | 3 | 19709 | 19673 | aavox 19673_uzi | todo |
| `mando_slugthrower` | Mando Slugthrower | Mando | 3 | 20692,20696 | 20690 | aavox mando_chaingun | todo |
| `dea_laser_minigun` | Dea laser minigun | Dea | 3 | 21934 | 21932 | aavox dea_chaingun | todo |
| `executioner` | Executioner shock rifle | Duke/Shelly/Wes/Mando/Dea | 3 | 15482 | 15480 | aavox 15480_executioner | todo |
| `duke_rpg` | Duke RPG | Duke | 4 | 10228 | - | reuse rpg | stock |
| `smart_launcher` | Smart launcher | Duke/Shelly | 4 | 9973,9966 | 9965 | aavox 9965_sl | todo |
| `shelly_rpg` | Shelly rocket launcher | Shelly | 4 | 7715,7716 | 7714 | aavox 7714_N64_RPG | todo |
| `wes_rpg` | Wes rocket launcher | Wes | 4 | 19697 | 19696 | aavox 19696_wes_rl | todo |
| `mando_rpg` | Mando multiboom launcher | Mando | 4 | 21206 | 21205 | aavox mando_rpg | todo |
| `dea_quad_launcher` | Dea quad launcher | Dea | 4 | 21989 | 21987 | aavox 21987_dea_rpg | todo |
| `nuke_launcher` | Nuclear launcher | Duke/Shelly/Wes/Mando/Dea | 4 | 10353 | 10357 | aavox 10357_atomic_launcher | todo |
| `pipebomb` | Duke pipebomb | Duke | 5 | 2573 | - | reuse pipebomb | stock |
| `cluster_bomb` | Duke cluster bomb | Duke | 5 | 13006 | 13004 | sprite tile 13004 | todo |
| `rolly_turret` | Shelly held rolly turret | Shelly | 5 | 7725,7776 | 7727 | aavox 7727_turret | todo |
| `ice_bomb` | Wes ice bomb | Wes | 5 | 19914 | 19915 | sprite tile 19915 | todo |
| `thermal_detonator` | Mando thermal detonator | Mando | 5 | 20713 | 20717 | sprite tile 20717 | todo |
| `doll_bomb` | Dea doll bomb | Dea | 5 | 22005 | - | aavox doll | todo |
| `detonator` | Duke remote detonator | Duke | 10 | 2570 | - | reuse detonator | stock |
| `tripmine` | Laser tripmine | Duke/Shelly/Wes/Mando/Dea | 8 | 2566 | - | reuse tripbomb | stock |
| `spider_mine` | Spider/deathbeam mine | Duke/Shelly/Wes/Mando/Dea | 8 | 10704,10700,10705,19913,20675,22139 | 8904 | aavox spidermine | todo |
| `shrinker` | Shared Shrinker | Duke/Shelly/Mando | 6 | 2556 | - | reuse shrinker | stock |
| `expander` | Shared Expander/babifier | Duke/Shelly/Mando | 11 | 2556 | - | reuse expander | stock |
| `bmfg` | BMFG | Duke/Shelly/Mando | 6 | 13011,13017 | 13010 | aavox 13010_bmfg | todo |
| `wes_scar` | Wes SCAR/transfusion rifle | Wes | 6 | 19901 | 19899 | aavox 19899_wescar | todo |
| `chronolator` | Dea chronolator | Dea | 6 | 22246 | 22245 | sprite tile 22245 | todo |
| `eviscerator` | Dea eviscerator | Dea | 11 | 22263 | 22262 | sprite tile 22262 | todo |
| `plasma_rifle` | Shared plasma rifle | Duke/Shelly/Wes/Mando/Dea | 9 | 10420 | 10423 | aavox 10423_plasma_rifle | todo |
| `devastator` | Duke/Wes Devastator module | Duke/Wes | 7 | 2510 | - | reuse devastator | stock |
| `double_d` | Shelly DoubleD module | Shelly | 7 | 7780 | 7790 | aavox 7790_grenade_launchers | todo |
| `annihilator` | Mando/Dea Annihilator module | Mando/Dea | 7 | 21246 | - | v6vox  | todo |
| `railgun` | Railgun | Duke/Shelly/Wes | 7 | 5335 | 5329 | aavox 5329_railgunstriker | todo |
| `penetrator` | Penetrator scoped rifle | Duke/Shelly/Wes | 7 | 8187,8189,19907 | 8186 | aavox 8186_sniper | todo |
| `disintegrator` | Mando/Dea disintegrator | Mando/Dea | 7 | 21190,21195 | 21188 | aavox 21188_mando_desintegr | todo |
| `freezer` | Duke classic freezer | Duke | 9 | 2548 | - | reuse freezer | stock |
| `freezer_beam` | Duke freeze beam | Duke | 9 | 10395 | 8956 | aavox 8956_freezer_upgrade | todo |
| `incinerator` | Shelly incinerator/firebeam | Shelly | 9 | 10399,7792 | 7791 | aavox 7791_Incinerator | todo |
| `blade_launcher` | Wes blade launcher | Wes | 9 | 19925 | 19931 | aavox 19931_ripsaw | todo |
| `carbonite_rifle` | Mando carbonite rifle | Mando | 9 | 20962 | 20960 | sprite tile 20960 | todo |
| `goop_gun` | Dea goop gun | Dea | 9 | 22278 | 22276 | sprite tile 22276 | todo |
| `energy_saber` | Energy saber | Duke/Shelly/Mando | 0 | 10928,10940,20705 | 10934 | saber 10934_vorpal | todo |
| `wes_blade` | Wes sword | Wes | 0 | 19458 | 19674 | aavox 19674_daywalker_sword | todo |
| `dea_claw` | Dea energy claw blade | Dea | 0 | 21921 | - | v6vox  | todo |
| `duke_chainsaw` | Duke chainsaw | Duke | 0 | 7642 | 7641 | aavox 7641_saw_smart | todo |
| `circular_saw` | Shelly/Mando circular saw | Shelly/Mando | 0 | 8859 | 36 | aavox 0036_chainsaw | todo |
| `juicer` | Shared held juicer | Duke/Shelly/Wes/Mando/Dea | - | 17656,17658,19675,20968,22274 | 17660 | kit 17660_spray | todo |
