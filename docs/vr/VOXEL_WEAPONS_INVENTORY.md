# Voxel weapons inventory

Status ledger for the hand-modelled voxel weapons of the Voxel Duke pack: every held weapon of the official
Duke Nukem 3D add-ons and of Alien Armageddon 5.66 that Voxel Duke Nukem 3D has no voxel for. How the models
are made: `package/vr/voxelpack/MODELLING.md`. Built models are never committed (they follow the games' art
and may hold Voxel Duke / AA voxels); only recipes, parts and builder code are.

Status values: **done** (validate passes, hold solved, reference sheet + Blender turntable + in-hand lab
capture checked, committed), **draft** (recipe exists, not through the checks), **todo**, **stock** (a plain
stock weapon Voxel Duke already covers; stays as it is), **n/a**.

## Voxel (original) pack: state (branch `voxel-original`)

The port's own voxel set (`package/vr/build_original_voxel_pack.py`, the default model set). **Nothing is "done"
under the rules now in force** (`package/vr/voxelpack/MODELLING.md`, "Rules in force"): a model is done when its
side projection scores at least Voxel Duke's against the pickup sprite (`spritematch.py`), its hold passes
`validate.py`, and its sheet (references, Voxel Duke, turntable, sprite / model / difference, in-hand capture) has
been looked at. Statuses: **traced** (pickup traced, scores at or above the baseline), **draft** (hand-modelled
before the trace rule: builds, loads, animated, but below the baseline; to be redone by tracing), **todo**,
**blocked**.

Open decision (the user's): a sprite-traced pack carries art derived from the game's sprites. Ship it with
releases (`make_release.py --game-data DIR --allow-sprite-traced`), build it on the player's machine, or ship
the hand-modelled fallbacks. Until then releases build the fallbacks.

### Base game (`recipes/base/`), scores = silhouette IoU / colour match against the pickup (Voxel Duke's in brackets)

| Model | Pickup | Status | Score | Moving parts | Notes |
| --- | --- | --- | --- | --- | --- |
| chaingun | 22 | **traced** (regular and HD density) | 1.00 / 1.00 (0.96 / 0.94) | three barrels kick on 3, 6, 9 | rear grip + red trigger; off hand on the side handle; hold to re-solve; fallback 0.89 / 0.73 |
| pistol | 21 | draft | 0.50 / 0.41 (0.68 / 0.38) | slide, magazine, muzzle rise | 46 long, the sprite is 36: redo by tracing; sights marked |
| shotgun | 28 | draft | 0.48 / 0.48 (0.50 / 0.45) | pump, muzzle rise | 83 long, the sprite is 88; sights marked |
| RPG | 23 | draft | 0.70 / 0.55 (1.00 / 0.92) | rocket in the muzzle, recoil | |
| pipe bomb | 26 | draft | 0.17 / 0.17 (0.69 / 0.58) | hidden once thrown | modelled upright; the sprite lies on its side |
| shrinker | 25 | draft | 0.59 / 0.48 (0.73 / 0.70) | crystal, kick | |
| expander | 32 | draft | 0.50 / 0.48 (0.79 / 0.75) | crystal, kick | |
| devastator | 29 | draft | 0.67 / 0.59 (0.96 / 0.99) | two pods kick | |
| trip bomb | 27 | draft | 0.40 / 0.72 (1.00 / 1.00) | hidden once placed | |
| freezer | 24 | draft | 0.78 / 0.37 (0.98 / 0.94) | front drum turns | |
| Incinerator | 5134 | draft (inherited recipe) | 0.59 / 0.24 (no Voxel Duke model) | flame (original shapes) | |
| detonator | none | draft (inherited recipe) | HUD only | LED | no pickup: follows HUD 2570-2572 |
| Mighty Foot (`_boot.py`) | none | draft | HUD only | - | HUD 2521 / 2522 |
| Duke's hands | - | built | - | skinned shells | voxelised from the original set's hand; shell-only rigs now draw (engine fix) |
| Duke's body | - | none by design | - | - | third person, mirrors and other players are sprites |

### Other sets

| Set | State |
| --- | --- |
| Life's a Beach (`recipes/vacation/`) | Triple Poison Shooter redone to the handheld design (thick round bundle, three large reeds in a ring of small ones, lashings): draft, hold to re-solve, sheet with front view pending. The other nine reskins are the inherited recipes (no Voxel Duke or AA data in them); all are to be re-checked against their sprites and traced. |
| Alien Armageddon (`recipes/aa/`) | 58 inherited recipes build (44 original shapes, 14 with pieces of AA's own voxels, built with `--aa`): all draft; character hands build (`build_hands.py chars=all`). Not re-checked against sprites or Voxel Duke. |
| A.W.O.L., Demon Throne, AMC Squad | todo. Engine groundwork: a HUD map line may name the model frame its HUD tile shows; any game's overlay may bring `vrpack/hud-model-map.txt`. No models, no per-game overlay in the pack, the launcher still starts these games without a model set. |
| Ion Fury | blocked: no `fury.grp` found on this machine. |

### Checks still to run

Hold check captures (chaingun, shrinker, RPG, shotgun), mirror and multiplayer captures with the body-less set,
a missing-model fallback capture, `smoke_xr_aa_weapons.py`, a multiplayer weapon / wheel scene, `make_release.py`
end to end. Seen in the lab so far with this set: every base weapon held with voxel hands, counter-keyed frames
advancing while firing and reloading, the 2D sprite mode (`vr_models 0`) and back.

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
| 0 | Mighty Foot (`vr_boot`) | sandal on a bare foot | - | 2521, 2522 | - | original: bare foot + leather sandal (Blender: organic) | todo |
| 1 | pistol | Water Pistol: blue moulded squirt gun | 21 | 2524-2526 idle/fire, 2528-2531 reload (2532 hand unchanged) | ammo 40 (water clip) | original parts: `water_pistol_body`, `water_pistol_grip` | draft (kept; to re-check against the sprite) |
| 2 | shotgun | Super Soak'em: grey pump gun, blue tank on top, hoops, coiled hose, label | 28 | 2613 idle, 2614/2615 splash, 2616-2619 pump | ammo 49 | original parts: `super_soaker_gun`, `super_soaker_tank` | draft (kept; to re-check against the sprite) |
| 3 | chaingun | Triple Poison Shooter: three lashed bamboo blowpipes | 22 | 2536 idle, 2537-2540 barrels + splash (2541-2543 stock flash) | ammo 41 | procedural recipe, handheld design: thick round bundle | draft (redone) |
| 4 | RPG | Coconut Launcher: bundle of bamboo, rope lashings, leaf | 23 | 2544 (2545/2546 stock fire frames) | ammo 44, coconut 2605-2611 | original parts (shares bamboo parts with the chaingun) | todo |
| 5 | pipe bomb | Pineapple | 26 | 2573, 2574 (2575 hand unchanged) | ammo 47 | original (Blender: organic) | todo |
| 6 | shrinker | Voodoo Ring: skull ring worn on the hand, two bone charms, green eye | 25 | 2556, 2557 (2558-2561 stock crystal) | - | original, worn item (`palm=`) | todo |
| 7 | devastator | Conchanator: a conch shell | 29 | 2510, 2511 | ammo 42 | original (Blender: organic spiral) | todo |
| 8 | trip bomb | Voodoo Trip Bomb: carved mask on a plank | 27 | none (2563-2565 hands unchanged) | placed 2566, beam 2567 | original (Blender: face) | todo |
| 9 | freezer | Ice Crusher "Mr. Ice Maker": white kitchen appliance, vents, glass window, three buttons | 24 | 2548, 2550 | ammo 37 | original parts | todo |
| 10 | detonator | not reskinned (2570-2572 unchanged) | - | - | - | the base detonator | n/a |
| 11 | expander | Voodoo Ring, red eye | 32 (unchanged stock pickup) | 2554, 2555 | ammo 45 | the shrinker ring with a red eye | todo |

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
