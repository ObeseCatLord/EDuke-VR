# Immersive melee, throws and guards

VR Setup > **Melee: Swing** (`vr_melee 1`, the default) or **Button** (`vr_melee 0`, the trigger
attacks as before). The game's own melee code stays in charge in both modes: its weapon frames,
hit frames, damage rolls, combos, stun, costs and enemy reactions are unchanged. Swing mode only
changes three things:

1. **What starts an attack.** Swinging the weapon hand presses the game's own input (Fire, or what
   the game profile names) for that swing; the trigger no longer attacks with a swung weapon.
2. **Where the hit comes from.** When the game's own code then fires its melee shot (on its own
   hit frame), the shot leaves the swinging hand into the first enemy the swing's hit volume passed
   through, instead of the body's aim.
3. **How hard it hits.** The game's damage for that shot is scaled by how fast the weapon's tip moved
   (0 for a slow wave, 1.0 for a full swing, up to 1.25 for a very hard one).

The measured swing travels in the synced VR shot sample (NETVERSION 18, wire v3), so in multiplayer
the server decides hits and damage with the same code, from the same swing.

Code: `source/duke3d/src/vr.cpp` (`updateMelee`, `meleeWeapon`, `meleeScale`), `vrshoot.cpp`
(`G_VRMeleeAim`, `G_VRMeleeDamage`, `G_VRMeleeThrow`), the melee shot hooks in `player.cpp`
(`A_ShootHardcoded` KNEE, `A_ShootCustom` PROJECTILE_KNEE / short hitscans / timed melee projectiles /
thrown projectiles, `Proj_HandleKnee`). Per-game data: the `melee` and `gadget ... throw` lines of each
game's `vrgame.txt` (syntax at `VRGameProfile` in `vr.cpp`).

Reference: Ancient Dungeon VR (`work/melee-analysis/ANCIENT_DUNGEON_MELEE.md`, static analysis of its
`ADVR.dll`); the per-game melee analysis is `work/melee-analysis/MELEE_MODS.md`.

## What is swung, what stays on a button

| Game | Swung (hand) | Trigger only (as before) | Thrown by hand (hold trigger, swing, release) | Guard / parry |
|---|---|---|---|---|
| Duke 3D, Atomic, World Tour, DC / Nuclear Winter / Life's a Beach | — (Duke has no hand melee weapon) | mighty foot: selected kick and quick kick (they go where you look, the 3D boot swings) | pipe bomb (native immersive throw) | — (the game has none) |
| Ion Fury | Electrifryer (slot 0) | — | bowling bomb (HANDBOMB) | — (none in the game) |
| Alien Armageddon 5.66 | fists, vorpal blade / Wes's sword / Deanova's claws (slot 0) | chainsaw (slot 0 while it is on), all kicks | pipe bombs (HANDBOMB) | blade: AA's own facing block; a quick raise into a guard presses Use = AA's projectile parry |
| Demon Throne 3.03 | knight: necrosword, hammer, axe, Armageddon sword in the weapon hand; his gauntlet punches are the bare VR hand (a fist) | gunslinger kick (his boot shown) and buzzsaw; both heroes' quick kicks (their boots shown) | the knight's bow (off hand; the main hand draws the string, see Archery), hammer (trigger: hold, swing, let go), spear (charge: hold the trigger to charge, swing, release), grenades (HANDBOMB) | knight's shield worn on the **off hand**: raised in front of you, face to the front = alt fire held (BARB_BLOCKER) |
| AMC Squad 5.2.2 | every weapon that shoots an AMC melee projectile (PROJ_USERDATA 131072): fists, daggers, katanas, swords, axes, morningstar, mop ...; the loadout melee (knife, silver knife, shovel, ice axe, frying pan, Jane's arm blade) with the **off hand**, whatever the weapon hand holds | temp chainsaw, kicks | Merlijn's dagger, Kagura's throwing stars, grenades (HANDBOMB) | raise the weapon into a guard = AMC's held block (Look_Left); its parry window opens when the guard goes up |
| A.W.O.L. 1.3 | knife (key 1) | — | throwing knife (trigger with the knife out), grenades (gadget wheel arms them in the hand) | — (none in the game) |

Exceptions by design: feet/kicks and chainsaws are never swung. Charge and hold actions are on the
trigger (Fury's baton discharge is alt fire held on the trigger, Demon Throne's spear charges while the
trigger is held, the DT hammer's throw holds alt fire through its wind-up after the release).

## The swing

Per display frame (`updateMelee`):

- **Tip velocity.** The runtime's grip linear velocity plus its angular velocity crossed with the
  grip-to-tip lever (`gripVelocity + gripAngularVelocity x (tip - grip)`), falling back to finite
  differences; mean of the frames in the last 60 ms (AD VR: a 5-frame mean, about 55 ms at 90 Hz).
- **Inertia.** The weapon's tip follows the hand on a critically damped spring of natural frequency
  `omega` (below), sub-stepped at 4 ms, kept the weapon's length from the grip; its lag
  held to 25 degrees (AD VR snaps its joint at 0.3 m). The drawn held model is rotated from the
  hand's aim to the lagged axis, so a heavy weapon visibly trails a fast swing.
- **Start / end.** A swing starts when the smoothed tip speed reaches `start` = `0.4 x full`, at most 0.85 m/s,
  after it has been below `0.65 x start` (re-armed), and at least `cooldown` after the last one; it ends below
  `0.65 x start` or after 0.6 s. A stroke that turns back sharply (after 95 ms) ends too and re-arms, so a backhand
  counts as its own swing.
- **The press.** A swing presses its input (Fire, or the profile's) **in the game itself**, from the synced
  swing (`G_VRMeleePressInput`, before the game reads the tic's buttons): when a new swing sequence arrives,
  the game presses it for at least two of its own tics, then until the weapon frame or kick counter moves, at
  most six. The client never sends the button for a swing (Fire, Quick_Kick, Alt_Fire and Open; other
  functions are pressed by the client's input as before). Why: a server holds a client's buttons from its
  latest packet until the next one, so a client stall of a few tenths of a second (a hitch under load) turned
  a two-tic press into a long hold, and Ion Fury's baton chains a second strike on a held Fire (the double
  strike seen in co-op). Packet timing can now neither stretch a swing's press nor lose it (a press arriving
  while the hand sample is stale waits for a fresh one, while the swing is latched).
- **A raise is no swing.** With a weapon that also guards with the same hand (AA's blade, AMC's weapons), a
  swing start while the hand moves mostly upward (and is not yet in the guard zone) waits while the hand keeps
  rising, up to 0.35 s: if it reaches the guard zone it is a guard, not a swing (`VR melee swing: raise into
  the guard`); otherwise the swing starts then, from where the hand started.
- **Latch.** From the start, the swing (grip position, weapon axis at the start and the latest one, peak tip
  speed, damage scale, the hit volume) is sent in every shot sample for `max(0.6 s, (hit + 8) / 30 s)`
  and at least `hit + 10` game tics, long enough for the game's own hit frame however the game times it.

## Hit volume and reach

The hit volume is the **whole held model** (voxel or MD3) measured from its frame bounds and its grip
tag: `front` (grip to the far end), `back` (grip to the butt) and `radius` across. A hilt or pommel hit
counts like a blade hit; there are no strike marks. Along the weapon axis it is extended to **the game's
own reach** where the model is shorter: 1024 Build units for KNEE-type melee, the projectile's range
for a custom melee hitscan (AA's SABERPROJ 1280, DT's PUNCHPROJ 1536 ...), about `vel / 2 x lifetime`
for a short-lived melee projectile (AMC's: a 3-tic punch at vel 600 reaches 900). Without a model (sprite
mode, `vr_models 0`, a missing model) it is a reach-long volume of radius 32 units. The volume is swept
in 9 steps from the axis at the swing's start to the axis where it ended (the whole arc, not only up to the
fastest moment: the game's hit frame comes later); the first enemy it touches (in
sweep order, then nearest), and that the hand can see, is the target and the game's shot is aimed at it.
Without one the shot goes along the last axis. An AMC melee projectile is then aimed at the target the
same way (no autoaim) and given it as its impact target (it hits within 256 units of it); its hit bonks
like the others (`G_VRMeleeProjectileHit`). Team mates are never targets in co-op (friendly fire off) and
team games. So reach is never shorter than the game's normal melee reach.

## The bonk

When the game's own melee shot hits (`Proj_HandleKnee` / the hitscan's contact) in the local game (single
player; in multiplayer only when the client's own game also runs the shot, which the lab saw in one Fury run
and not in another: the server's hit itself is not sent back as a bonk), the weapon is held pointing at what it
hit for 0.15 s with a little bounce of the tip's velocity, then the spring brings it back to the hand; a
strong haptic pulse (1.0, 80 ms, AD VR: 70 ms) plays on the weapon hand, and the game's own hit effects
(sound, smoke, blood) play as always. Reach is not shortened by it: the bonk only moves the drawn weapon.
Note: the hit lands on the game's own hit frame, so the bonk comes 0.2 to 0.4 s after the swing (the
game's own wind-up, see the table).

## Weight, speed and cooldown from each weapon's own timing

From the game's numbers for the held weapon: `hit` = tics from the press to the (last) hit frame (the
weapon's FireDelay, or the profile's `hit N` where a script times it), `cycle` = tics per swing (TotalTime,
or `cycle N`), `front` = the model's length in front of the grip (0.6 m without a model):

| Quantity | Formula | Why |
|---|---|---|
| heaviness | `clamp((max(hit, cycle/2) - 5) / 15, 0, 1)` | 5 tics to strike is a flick, 20 a heavy wind-up |
| spring `omega` (rad/s) | `30 - 21 x heaviness` (lag about `1/omega`: 33 ms light .. 111 ms heavy) | a heavy weapon trails the hand more |
| full-damage tip speed `full` (m/s) | `(2.6 + 4.5 x min(front, 1.2)) x (1 - 0.25 x heaviness)` | a longer weapon's tip moves faster for the same arm swing; a heavy one needs less |
| damage scale | `0.35 + 0.65 x speed / full` up to `1.0` at `full`, then up to `1.25` at `1.5 x full` (synced as a byte, /200) | AD VR: about linear, full swing = nominal damage (the port has a floor of 35 % and allows +25 %) |
| swing start / end | `min(0.85 m/s, 0.4 x full)` / `0.65 x start` | short, quick strokes count; how fast they are decides the damage |
| cooldown | `clamp(0.6 x cycle / 30, 0.2, 1.0)` s | flailing never out-paces the game's own rhythm (Fury's stun stacking, AMC stamina); the game also refuses a press while its own swing runs |

AD VR's own thresholds (tip 7.75 m/s for zero, 17.75 m/s for full) are for a standing room-scale
sword fight; the port's are lower because the game's reach does the reaching, and seated play must be
able to land full hits.

### Per weapon

Values as logged by `EDUKE32_XR_TEST_MELEE=1` (`VR melee weapon:` lines) where a lab run measured them,
else computed from the same formula with the game's timing (`front` 0.60 m: no held model).

| Game | Weapon | hit / cycle (source) | heaviness | omega | full m/s | start m/s | cooldown s |
|---|---|---|---|---|---|---|---|
| Duke | mighty foot (kick, not swung) | 7 / 14 (WEAPON0 defaults) | 0.13 | 27.2 | 5.12 | — | — |
| Ion Fury | Electrifryer | 10 / 17 (`hit 10 cycle 17`: script strike at frame 21 of its x2 timeline, chain 7 tics later) | 0.33 | 23.0 | 4.86 | 0.85 | 0.34 |
| A.W.O.L. | knife | 10 / 19 (`hit 10 cycle 19`: FireDelay 8/10/11 by its random variant, loop 19 -> 5) | 0.33 | 23.0 | 4.86 | 0.85 | 0.38 |
| Alien Armageddon | fists | 7 / 14 (WEAPON0 FireDelay 7, TotalTime 14) | 0.13 | 27.2 | 5.12 | 0.85 | 0.28 |
| Alien Armageddon | vorpal blade / sword / claws | 9 / 16 (`hit 9 cycle 16`: first saberpos window 8-11) | 0.27 | 24.4 | 4.95 | 0.85 | 0.32 |
| Demon Throne | knight fists (the bare hand, `length 0.12`) | 7 / 14 (WEAPON0; PUNCHPROJ at frame 6) | 0.13 | 27.2 | 3.04 (lab) | 0.85 | 0.28 |
| Demon Throne | necrosword | 8 / 16 (`hit 8 cycle 16`: SWORDPROJ frames 5-8 of 16; the engine's WEAPON1 4 / 30 is the gunslinger's) | 0.20 | 25.8 | 5.04 | 0.85 | 0.32 |
| Demon Throne | hammer | 12 / 24 (`hit 12 cycle 24`: KNEE frames 6-11, quake at 12) | 0.47 | 20.2 | 4.68 | 0.85 | 0.48 |
| Demon Throne | axe | 13 / 22 (`hit 13 cycle 22`: SWORDPROJ frames 8-13) | 0.53 | 18.8 | 4.59 | 0.85 | 0.44 |
| Demon Throne | Armageddon sword | 11 / 16 (`hit 11 cycle 16`: hits on frames 8-11) | 0.40 | 21.6 | 4.77 | 0.85 | 0.32 |
| AMC Squad | fists | 7 / 17 (FireDelay / TotalTime) | 0.23 | 25.1 | 4.99 | 0.85 | 0.34 |
| AMC Squad | katana | 8 / 15 | 0.20 | 25.8 | 5.03 | 0.85 | 0.30 |
| AMC Squad | magic axe, vorpal sword | 18 / 25 | 0.87 | 11.8 | 4.15 | 0.85 | 0.50 |

With a held model, `front` is the model's own length and `full` changes with it (a 1 m sword: about
6.8 m/s light, 5.3 m/s heavy). The table's numbers are for the no-model case. Measured in the lab: Alien
Armageddon's fists and blade both measure `front` 0.23 m (the hand model only: the pack has no blade model),
so full 3.49 m/s (fists) and 3.37 m/s (blade); Fury, A.W.O.L., Demon Throne and AMC had no held melee model
(0.60 m, the table's values).

## Throws

Every throw is the pipe bomb's: hold the trigger, swing, let go. The release velocity is the fastest
hand sample of the last 120 ms (AD VR uses the velocity 2 frames before release; the pipe bomb path
already did this). A release slower than 1 m/s does not throw (or, for a charge weapon, lets the game
throw its own way). The throw is latched in the shot sample (1.2 s and 40 game tics, used once) and the
projectile the game shoots next (some games shoot it many tics later: A.W.O.L.'s knife 15 tics after the
key) leaves the hand along the release direction, its speed the game's own scaled by
`clamp(hand / 4 m/s, 0.6, 1.6)`. Hand-thrown weapons (WorksLike HANDBOMB: Duke's pipe bomb, Fury's bowling
bomb, mods' grenades) use the native immersive pipe bomb throw in Swing mode.

- `melee SLOT charge`: the trigger is Fire (hold to charge), the release throws (Demon Throne's spear).
- `melee SLOT swing ... throwkey FUNC`: with that melee weapon out, the trigger throws a separate item:
  release presses FUNC and its projectile leaves the hand (A.W.O.L.'s throwing knife).
- `gadget ... throw`: picking the gadget arms it in the hand; the trigger then throws it (A.W.O.L.'s
  grenades).
- `melee SLOT swing ... throwactor TILE [hold FUNC]`: the weapon itself is thrown as the game's own throw: the
  release presses the weapon's input with FUNC held through its wind-up (`hit + 4` tics), and the actor TILE
  the player's script then spawns (CON `espawn`) is put at the hand and sent along the release: its angle at
  once, its vertical speed after its first script tic (the script sets it from the view's pitch); its
  horizontal speed and any homing stay the script's (Demon Throne's hammer, HAMMERPROJ, spawned at frame 6
  with alt fire held). An off-hand weapon (`hand off`) throws with that hand's trigger.

## Archery

`melee SLOT bow hand off` (Demon Throne's knight, slot 4; `updateBow` in vr.cpp). The off hand holds the bow, in Button
mode as well (there the main hand's trigger draws and looses as before). In Swing mode the main hand works the string:

- Near the string (30 cm) an arrow appears on it; squeezing the trigger or grip within 22 cm takes it.
- Pulled back 12 cm, Fire is held in the game, which plays its own draw and waits at full draw. Letting go looses. Let go
  sooner than that, the string goes back and no arrow is spent. The arrow's speed and damage stay the game's.
- The arrow lies on the line from the pulling hand over the bow hand: the aim pose itself is turned (as for two-handed
  guns), so the model, crosshair and the shot sent to the server agree. The aim at the release is kept until the game
  has shot the arrow, which takes a few tics.
- The pulling hand buzzes as the draw grows, both hands on the release. That hand's trigger and grip do nothing else
  while it holds the string.
- The model blends between its frames `draw_00` and `draw_full` by the length of the draw (`tag_nock`, `tag_nock_full`:
  where the string is held in them). `package/vr/voxelpack/bow_draw.py` adds these to a bow in a built pack; a bow
  without them shows its fire_05..07 frames.
- Projectiles a script shoots in one tic for one throw all use it (Kagura's fan of three stars).
- AMC Squad: Merlijn's dagger (slot 1: `throwkey Look_Left`, AMC's alt fire throws it) and Kagura's stars
  (slot 1: `throwkey Look_Right`).

## Guard, block and parry

`melee ... block FUNC [hand other]`: holding the weapon (or the other hand: a shield) raised in front of
the face (0.12-0.6 m ahead of the head, within 0.4 m sideways, from 0.2 m below to 0.3 m above the eyes:
a weapon held ready at chest height is no guard) holds the game's own block input. With the weapon hand,
not during a swing's follow-through (0.3 s), unless the hand is moving mostly upward (a raise). A raise into
the guard is never a swing too (see "A raise is no swing"). `parry FUNC`: reaching the guard quickly (the hand
moved at 1.5 m/s or more in the last 150 ms) also presses FUNC once, for games with a timed parry (AA's Use within 1-7 tics of the impact). AMC's own parry window opens when its block starts,
so a guard raised just before a hit is its perfect parry. Duke, Ion Fury and A.W.O.L. have no block.

## Demon Throne's knight: shield, fists and kicks

What the game does (WGR2, Demon Throne 3.03):

- **Shield** (state `barbaltfire`, WGR2GAME.CON 21611): alt fire held with any weapon but the bow (4), the lightning
  gauntlets (7) and the trip bomb (8) spawns `BARB_BLOCKER` (tile 6736, the HUD shield's own tile), an invisible
  blocking actor its script keeps 512-844 units ahead of the player along the body's angle. It stops hitscans (they
  hit it: `ifhitweapon`, BLOCK1-4) and projectiles that would pass it (the projectiles' `projeffects`, 24898+:
  HITSHIELD / BLOCK sounds, an RPG bursts at quarter strength). From `barbshield` 2 on, the player takes half damage
  from anything (WGR2PLAYER.CON 5715). Attacking with any weapon frame drops it; no quick kick while it is up
  (EVENT_QUICKKICK). No shield bash. Its HUD draws the shield (6736) at the left with weapons 0-3, 5, 6.
- **Fists**: the knight's slot 0 shoots PUNCHPROJ (FireDelay 6, TotalTime 14; one right fist on the HUD, 6746-6748,
  6898-6901 with lightning). The gunslinger has no fists: his slot 0 is the KNEE kick (the buzzsaw with `gotsaw`).
- **Kicks**: both heroes' quick kick (the engine's, 14 tics); the HUD draws the gunslinger's boot 9422 / 9423 and the
  knight's sabaton 9323 / 9324 (WGR2HUD.CON draw_duke_kicks / draw_barb_kicks).

In VR (`package/vr/games/demonthrone/vrgame.txt`):

- `shield block Alt_Fire hand off weapons 0,1,2,3,5,6 when character 1 hide 6736 actor BARB_BLOCKER sounds ...`: the
  pack's shield (`games/dt/vr_shield`, rig `shieldmodel`) is worn on the off hand while the game's shield is there. It
  lies along the forearm on the back of the hand as the HUD shows it (the fist round its handle, a strap round the
  forearm), so a forearm raised across the face holds its face to the front. Swing mode: the shield hand in the guard
  zone (the guard zone above) with the shield's face within about 70 degrees of the head's forward holds alt fire
  (`VR shield guard: up hand=0 facing=0.97`); lowered or turned away it lets go. Not while the weapon hand's attack is
  pressed and its hit frames run (the game drops its shield to attack; the hammer is THROWN when Fire comes with alt
  fire held). The game's blocking actor is turned, at the script's distance and height, to where the shield faces
  (`VR shield actor`), so what the shield faces is what it stops; the half damage stays the game's (any direction). A
  blocked hit (one of the game's block sounds while the shield is shown) pulses the shield hand (1.0, 80 ms;
  `VR shield block`, `OpenXR haptic: shield block`). The 2D shield is not drawn while the 3D one is. Button mode: the
  shield is shown, alt fire blocks as bound.
- `melee 0 swing when character 1 fist length 0.12 hide 6746-6748,6898-6901`: no held object. The weapon hand's own VR
  hand closes into the rig's fist while the slot is out (the grip alone still points, for menus and panels); a swing
  of the fist presses Fire and the game's PUNCHPROJ leaves the hand into what the swing passed through, damage by
  swing speed (front 0.12 m: full speed about 3.0 m/s), out to PUNCHPROJ's reach (1536). The shield hand keeps its
  fist round the handle (not the tracked fingers).
- The knight's other weapons are in the weapon hand now (the HUD carries them right of the centre, the shield left;
  his sprites likewise). Earlier builds put them in the off hand and the shield in the weapon hand.
- `melee 0 kick when character 0` (and `melee 0 saw when character 0 when gotsaw 1` before it): the gunslinger's
  selected kick is the trigger, his boot (`games/dt/vr_boot`, on the Mighty Foot's tile) swings out like Duke's. Quick
  kicks (left trigger) show the character's boot: the knight's armoured one is `games/dt/vr_boot_knight` (rig
  `charboot 1 TILE`). `kicktiles 9323,9324,9422,9423`: the game's 2D kicks are not drawn while the boot is.

`melee ... hand off` (a melee weapon in the off hand: the held model, the swing and the shot follow it) is still
supported; no profile uses it now.

## The off hand's own melee

`melee offhand swing input FUNC [when VAR V ...] [hit N cycle N length M]`: a melee weapon of the off hand,
beside whatever the weapon hand holds (its gun keeps its trigger). Its swings are detected like the weapon
hand's (its own state, a no-model volume `length` long, weight from `hit`/`cycle`), press FUNC in the game, and
the shot sample carries whichever swing started last. Not while the off hand grips a two-handed weapon or holds
its grip button. AMC Squad: the loadout melee on Quick_Kick (GOT_KNIFE 1-5, 10; knife sweep hit 6 / cycle 14;
knife 0.3 m, pan 0.5 m, shovel and ice axe 0.7 m, Jane's beam sabre 0.9 m), whose six sweep projectiles leave
from the off hand into what the swing passed through, damage by swing speed, and bonk the off hand.

## Button mode

`vr_melee 0`: the trigger fires every weapon as the game's Fire (melee shots then use the earlier VR aim:
the head direction for KNEE, the hand for custom hitscans/projectiles in non-Duke games), grenades are
thrown by the game's own key, no guards. The shot sample then carries no melee block flags.

## Multiplayer

Required and tested for Duke 3D (its kicks, pipe bomb, guns through the new wire format); Ion Fury works
in co-op (swings, scaled damage and the bowling bomb throw are decided on the server). Alien Armageddon,
Demon Throne, AMC Squad and A.W.O.L. are single player only. Server and clients must be the same build
(NETVERSION 18; the shot sample is 50 bytes, its melee block 28): an older server refuses the new clients at
connect.

## Tests

Lab scenes (`tools/vr/smoke_xr_scene.py` under `software_xr_lab.py`, Voxel Duke pack,
`--env EDUKE32_XR_TEST_MELEE=1 --env EDUKE32_XR_TEST_SHOTS=1`). The `swing` scene step moves a hand from
one pose to another at a given tip speed; `xr_press NAME SECONDS` holds a game function, `xr_armthrow
NAME` arms a hand throw, server `net_spawn P TILE DIST freeze` spawns an inert target and
`net_spriteinfo last` prints its health/pending damage (`htextra`).

Results on 2026-12-07 (llvmpipe lab, loaded host). Final runs on the last build:

- `mp-melee-duke.json` (dedicated server + bot), Swing and `--cvar vr_melee=0` (Button): quick kick and selected
  kick hit the frozen trooper on the server (the game's own 10-17 each), the pipe bomb throw, a pistol hitscan;
  client and server logs clean. Also on a trial merge of voxel-original.
- `mp-melee-fury.json` (dedicated server + bot): baton swings decided on the server with scaled damage
  (10 -> 4 for 3 m/s, 10 -> 12 for 7 m/s), one strike per swing (`VR melee press` once per swing on the server),
  the alt-fire discharge on the trigger, the bowling bomb thrown by hand. With
  `--env EDUKE32_XR_TEST_SWING_STALL=0.5` (the client freezes 0.5 s just after every swing's press went out):
  still exactly one strike per swing, from the hand, with its damage scale (the game's latched swing).
  History: the first run picked the bot beside the player as the target (fixed: team mates are no target);
  under load, swings were lost to the stale-sample filter and one slow swing landed two strikes (the server held
  the client's last Fire through a client stall and Fury chained a strike): both fixed by the game-side press and
  latch.
- `fury-tap.json` with `--cvar vr_melee=0` (Button): a trigger tap fires the baton as before (`swing=0`).
- `fury-melee.json`: swings hit with scaled damage and bonks.
- `aa-melee.json`: fists 11 -> 3 (slow) and 14 -> 18 (hard), the blade's SABERPROJ windows each scaled with
  bonks, a raise of the blade into the guard is a guard and not a swing (`raise into the guard`), and presses Use
  (AA's parry).
- `awol-melee.json`: knife swings scaled with bonks, the throwing knife and an armed grenade leave the hand along
  the release (`VR projectile throw`).
- `amc-melee.json` (AMC binary, Megabase): fists aimed through the swept volume at the trooper (30 -> 33 and the
  frame-15 punch 37 -> 41), their projectiles bonk; a raise of the fists is a guard (block held), not a punch; with
  `GOT_KNIFE 1` a left-hand swing presses Quick_Kick in the game and AMC's six-projectile knife sweep leaves the
  off hand (15 -> 19 each), the ones the arc had reached aimed at the trooper, bonking the off hand; Merlijn's
  dagger (CHAR 2) thrown by hand (`VR projectile throw` tile 18067).
- `dt-melee.json`: the knight's sword swung from the left hand hits with scaled damage (24 -> 5 slow, 26 -> 31
  hard, several SWORDPROJ per swing) and bonks; the shield raise holds alt fire (`barbshield` 6); the hammer
  thrown by the left trigger leaves the hand (`VR actor throw` tile 2632, angle and pitch from the release); the
  spear is thrown by hand. The actor hit is the start hub's Axon (enemy-flagged, health 1500, standing in front
  of the player; the game's own swords hit him too). A skeleton knight spawned in the hub (in front of the player,
  seen in the capture) was hit neither by the swing nor by the game's own sword ray from the hand: it does not
  block hitscans in that state, so no hostile monster was hit in the lab.

Demon Throne knight / gunslinger (2026-12-09, llvmpipe lab, `voxel-original` with the shield and the knight's boot,
`--env EDUKE32_XR_FINGER_TRACKING=0 EDUKE32_XR_TEST_HELD=1 EDUKE32_XR_TEST_HANDS=1 EDUKE32_XR_TEST_KICK_HOLD=3`; the
last one, a test hook, keeps the boot at full extension 3 s after a kick so the slow lab captures it):

- `dt-shield.json` (Swing, passed): with the knight's fists out both hands close (`OpenXR shell hand: hand=0
  source=fist`, `hand=1 source=fist`: the punch hand and the shield hand). The left hand raised across the face, the
  shield's face to the front: `VR shield guard: up hand=0 facing=1.00`, the game's `barbshield=6` (its blocker up),
  the blocker turned to the shield (`VR shield actor: ... distance=511`), a hit of the spawned monster blocked
  (`VR shield block: sound=659`, `OpenXR haptic: shield block hand=0 ... applied=1`); lowered: `guard: down`,
  `barbshield=0`. Health stayed 100 in both halves (the monster fired once in 30 s), so "not blocked when lowered" is
  the game's own state (no blocker, `barbshield` 0), not a measured hit. Punches from the right hand at an evil knight
  frozen 300 units ahead: a slow swing (2.4 m/s against full 3.04) was aimed at the target in the swept volume and
  scaled `damage=17->11`, with a bonk on the right hand; a hard one (6 m/s) `16->20`. (This scene sets `character 1`
  with `xr_setvar`, which leaves the gunslinger's WEAPON0 = KNEE, tile 2521; see dt-shield2 for the knight's own
  PUNCHPROJ.) Knight's quick kick (left trigger): his armoured boot drawn
  (`OpenXR kick boot: ... counter=1`, capture). Gunslinger (`character 0`): the selected kick on the right trigger
  and his quick kick both show his boot (captures), the 2D kick art not drawn.
- `dt-shield2.json` (Swing, passed; WEAPON0 set to the knight's PUNCHPROJ / flags 256 / FireDelay 6 as his character
  state does, no god mode, an evil knight spawned 450 units ahead and left to fight): shield raised 14 s: 7 hits
  blocked (`VR shield block` with BLOCK sounds, a haptic each), health 100 -> 80 (what got through: his melee strikes
  and the game's half damage; the blocker stops projectiles and hitscans in front); the shield turned 40 degrees: the
  game's blocker turned with it (`VR shield actor: ... angle=1830 body=10`); lowered: `barbshield=0`, no block events
  (health 61 -> 56 in that 14 s: the monster's attacks vary, so the health figures are no clean comparison). Punch
  with the right fist at a frozen evil knight: `VR melee aim: ... target=... picnum=8448 front=1536`, `VR melee damage:
  tile=8832 (PUNCHPROJ) ... damage=31->39`, bonk. Hammer swung while the shield was up: `VR shield guard: down (the
  weapon hand attacks)` on the swing's first frame and the hammer struck as a melee weapon (KNEE hits, scaled), no
  throw.
- `dt-shield-nomodels.json`: with `--cvar vr_models=0` no VR hands are drawn, so the game's 2D shield and fist stay
  (the 2D fist is dropped only while the VR hand is drawn as the weapon); with models, the fists and the 3D shield.
- `dt-shield-button.json` (`--cvar vr_melee=0`, passed): the fists still a fist and the shield still worn; the
  trigger punches (`VR weapon fire: weapon=0`), alt fire by button raises the game's shield (`barbshield=6`, three
  blocked hits detected), the knight's boot shown on a quick kick.
- `dt-melee.json` (updated for the weapon hand, 2026-12-09): the necrosword swung from the right hand (`swing: start
  hand=1`), the shield raised on the left (`VR shield guard: up hand=0`), the hammer thrown by the right trigger
  (`VR actor throw ... tile=2632`), the spear thrown by hand. As on the merged build before this change, the scene's
  spawned skeleton knight takes no hit (its `VR melee damage` / `bonk` steps time out: the monster, not the swing).
- `modelview.py --weapons dt:gear=shield,dt:gear=shieldguard,dt:gear=boot,dt:gear=boot1 --hands dt:knight`: the
  shield on the knight's left fist (held, and raised across the face as the HUD shows it), both boots.

Not tested: a real headset (feel of the thresholds, the spring, the guard zone, the raise-versus-uppercut call and
the haptics), a Demon Throne hit on a hostile monster (only Axon), Kagura's star fan (only Merlijn's dagger),
AMC's shovel/axe/pan lengths, every weapon variant of every game (Fury's chained third strike, DT's hammer and axe,
AA's Wes/Deanova, AMC's ~20 character weapons), A.W.O.L.'s stealth takedown (still Use), the Duke add-on
GRPs (DC, Nuclear Winter, Life's a Beach: they have no melee beyond the stock foot, read from their CONs, not
run), Windows and ARM builds.

## Revolver fanning

Ion Fury's Loverboy is fanned by the off hand (VR Setup > Revolver fanning, `vr_fanning`): by default Ion Fury's own fan
(the off hand resting above the held revolver's hammer holds alt fire, so the game raises its fanning hand and locks
what the gun points at; a downward sweep across the hammer lets go and the game fires its volley, each shot from the gun
at its lock, the view never turned); `vr_fanning 2` presses Fire once per sweep (made by the game from the synced sample,
`VRMeleeFan`, like a swing's press but only when the weapon is ready). Works in Swing and Button melee mode. See
`docs/vr/FANNING.md`.
