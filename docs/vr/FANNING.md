# Revolver fanning (Ion Fury's Loverboy)

VR Setup > **Revolver fanning: On** (`vr_fanning 1`, the default) or **Off** (`vr_fanning 0`: the revolver's buttons
only). While the Loverboy is in the weapon hand, bring the off hand above the revolver's hammer and sweep it **down**
across it: each sweep fires the revolver once, through the game's own Fire, at the game's own rate. The trigger and the
alt-fire button keep working as before in both settings.

Code: `source/duke3d/src/vr.cpp` (`updateFanning`, `fanRegion`, the `fan` profile line), `vrshoot.cpp`
(`G_VRMeleePressInput`: the game-side press), `package/vr/games/fury/vrgame.txt` (`fan 1 input Fire speed 0.7`).

## What Ion Fury has built in

Read from Ion Fury's own scripts (`fury.grp` → `scripts/`; extracted to `work/akimbo/fury/scripts`, not in git).

| | Where | What |
|---|---|---|
| Loverboy | `weapons.con` 189-206, 403-413 | Slot 1, WorksLike PISTOL, FireDelay 2, shoots the hitscan `P_LOVERBOY`; six-round cylinder (`PISTOL_CLIP 6`, `weapon1_realclip`), then a reload (kickback 8..44 plus shells). |
| Fire (the trigger) | `weapons.con` 6670-6760 | Semi-automatic and timed by the script each tic: a **tapped** Fire cycles in 8 tics (`WEAPON1_TOTALTIME 8`: the cycle ends at frame 7 when Fire is not held), a **held** Fire in 20, and **6** while the fanning hand is up (`weapon1_alt != 0`). A press while the cycle runs does nothing. |
| Alt fire: the fan | `player.con` 5626-5760, 5815-5900; `EVENT_ALTFIRE` 7205-7210 | Holding alt fire (`EVENT_ALTFIRE` sets `press_alt 3` every held tic) raises the fanning hand: `weapon1_alt` climbs 4 per tic to 15 (only with the revolver at frame 0 and raised). While it is up (>= 13) every enemy the player's **view ray** crosses within 16384 units (`W1ALT_DIST`) is locked, two cylinder slots per enemy, up to six slots (`num_targets[1..6]`, sound `S_LOVEALT_LOCK`; the hitscan is in the APLAYER actor's `do_hitscan`, `player.con` 1855-1935). On **release** with locks, `weapon1_alt = -N` and the script fans the cylinder by itself: each time the frame is 0 it turns the player's angle and horizon onto the next locked enemy (`q16ang`, `q16horiz`) and starts a shot (`kickback_pic 1`, cycle 4 tics), N shots. Release with nothing locked fires nothing (`weapon1_alt` 11, the hand comes down 3 per tic). On harder skills (2+) the lock window closes after `LOVERBOY_ALT_TIME` (20) tics without a lock. |
| HUD | `weapons.con` 9635-9790 (`draw_pistol`) | The revolver `T_LOVERBOY_IDLE` 6912 (+0..5 recoil frames, 6917-6929 reload), muzzle flash `T_LOVERBOY_MUZZLE` 6070 at frames 4-7, and while `weapon1_alt != 0` the fanning hand `T_FANNING_HAND` 5938, moved in from the left by `weapon1_alt` and down with each shot's frame (the slap). |

### Why a sweep is a Fire press and not the alt-fire volley

Ion Fury's fan is a hold-lock-release volley, not one hammer slap per shot: a release fires nothing unless enemies were
locked by the view ray, and its shots turn the player's view onto each target (in VR the script's angle change turns the
body: the world would swing). One shot per sweep, aimed where the gun points, is the revolver's own tapped Fire: so each
sweep presses Fire once in the game, and the game's own cycle (8 tics; 6 if its fanning hand happens to be up) is the rate
limit. The lock-on volley stays on its button (alt fire: VR Setup's left trigger or right stick click, `vr_lefttrigger`).

## The motion

Per display frame (`updateFanning`), in the gun's frame: metres from the weapon hand's grip along its aim pose
(x right, y up, z back):

- **The hammer box** (below) grown by 3 cm all round for the off hand's palm edge.
- **Armed from above**: the off hand's grip point is above the box (up to 30 cm above it, within 6 cm of it sideways and
  fore/aft). It must have been there within the last 0.8 s.
- **The sweep**: the off hand's movement since the last frame (a segment: one slow frame can span a whole sweep) passes
  through the box, downward, at **0.7 m/s or more** relative to the gun hand (profile `speed`). The speed is the faster of
  the frame-to-frame move (when at least half of it is downward) and the runtime's off-hand velocity minus the gun hand's
  over the last 120 ms (when at least half of it is downward). So walking or swinging both hands together never fans.
- **One press per sweep**: a fan disarms; the next needs the hand above the hammer again. Passing below the box without
  a fan (too slow) also disarms. A sweep up, sideways, a hand resting on the gun or a slow lowering never fans. 80 ms
  minimum between fans (jitter).
- **Not** while the off hand grips (two-handed aim, the grip button held), a wheel is open, the off hand holds an akimbo
  gun, a menu or the game's cursor is up, or the player is dead.
- **Haptics** on contact: off hand 0.8 for 50 ms (the palm on the hammer), weapon hand 0.5 for 40 ms.

### The press (synced, game-side)

The sweep is not a button the client holds. It travels in the VR shot sample's melee block as `VRMeleeFan` with a new
sequence number and the function (Fire), latched 0.5 s and at least 14 game tics, in Swing and in Button melee mode
alike. The game itself (`G_VRMeleePressInput`, before it reads the tic's buttons; on the server in co-op) makes **one**
press per new sequence, **when the weapon is ready**: frame 0 and raised. If the last shot's cycle is still running it
waits up to 10 tics (`VRFanWaitTics`) without pressing, then presses until the frame moves (at least one tic, at most
six). A sweep that comes while the revolver reloads (longer than 10 tics) is dropped (`VR fan press: dropped` in the
test log). So sweeping faster than the revolver cycles fires at the game's own rate, a packet stall can neither lose a
sweep nor stretch it into a held Fire (a held Fire is Ion Fury's slow 20-tic cycle), and a co-op server fires exactly
one shot per sweep. The shot is the revolver's normal shot from the weapon hand. `VRMeleeFan` never sets `VRMeleeSwing`,
so the melee aim and damage scaling never touch the revolver's hitscan.

## The hammer region (for the modeller)

Taken from the **held model** of the current weapon (the same model the hand holds: a native or HUD-mapped MD3/voxel
model of the pack), in this order:

1. **`tag_hammer`** (preferred): an MD3 tag at the hammer spur, the point the off hand's palm strikes, in the same units
   and axes as `tag_grip` / `tag_palm_right` (64 per metre; x forward, y right, z up). The box is 7 x 6 x 7 cm about it
   (plus the palm margin). In a voxel pack spec, add a `hammer` region like `support` and emit its voxel centroid as
   `tag_hammer` (the builder does not do this yet: `package/vr/voxelpack/build_weapons.py` writes `tag_muzzle`,
   `tag_palm_left/right`, `tag_support`, `tag_grip`, `tag_sight_*`).
2. **The frame's rear-top** (no `tag_hammer`): the rear 30 % of the model's length (at most 8 cm) and its top 35 % of
   height (at most 6 cm), across its whole width; frame 0 bounds, relative to the palm tag.
3. **Fallback** (sprite mode, `vr_models 0`, no held model for the weapon: the case in the lab today): a box 9 cm wide,
   from 3 to 10 cm above the grip and from 3 cm in front of it to 7 cm behind it.

`EDUKE32_XR_TEST_FAN=1` logs which one is used: `VR fan weapon: slot=1 source=tag_hammer|model rear-top|fallback box
... box=...`.

## Profile

`fan SLOT [input FUNC] [speed M] [when|not|above|below VAR V]...` in a game's `vrgame.txt`: weapon slot SLOT is fanned;
FUNC is pressed (default Fire; Fire, Alt_Fire, Quick_Kick and Open are pressed by the game itself, others by the client
for 0.1 s); M the downward speed in m/s (default 0.7). Ion Fury: `fan 1 input Fire speed 0.7`.

## Multiplayer

Ion Fury co-op works: the server makes the press from the synced sample (tested below). The new flag bit is a protocol
change: **NETVERSION 20** (vr-akimbo was 19); the sample size is unchanged (wire v4). Server and clients must be the same
build.

## Tests

`EDUKE32_XR_TEST_FAN=1` (`VR fan weapon/hand/no fan/sweep` lines), `EDUKE32_XR_TEST_SHOTS=1` (`VR fan press` from the game,
and `VR weapon fire: player weapon frame ammo` for every shot the game fires). Scenes `tools/vr/scenes/fury-fan.json`
(single player) and `mp-fury-fan.json` (dedicated server + bot), run with `work/akimbo-lab.sh` (software XR lab, Voxel
Duke pack, Ion Fury install via `--game`). The weapon hand is posed level and straight ahead (yaw, pitch, roll 0) so
the gun's frame is the room's; the off hand starts 25 cm above the fallback hammer and sweeps to 8 cm below the grip in
1 s while the runtime reports 1.6 m/s down (the lab's frames are 0.4 s apart: the slow pose and the reported velocity
stand in for a quick real sweep).

Results 2026-12-07 (llvmpipe lab, loaded host):

- `fury-fan.json` (single player): 4 sweeps -> 4 `VR fan press` -> 4 shots (`VR weapon fire: player=0 weapon=1`, ammo
  90 -> 87); the first press waited 2 tics for the weapon to be ready. Negatives, no shot: a slow sweep (0.33 m/s), a fast
  sweep **up** through the hammer, a fast sideways sweep across it at hammer height, the hand resting on/at the hammer
  for 4 s, and a sweep with `vr_fanning 0`. The trigger still fires (ammo 86). After `vr_fanning 1` a sweep fires again
  (85). Captures: `work/fan/evidence/` (not in git).
- `mp-fury-fan.json` (co-op: dedicated `eduke32-net` server + 1 bot, `--cvar r_precache=0`, the VR player moved 900
  units in front of the bot): server log, 4 sweeps -> 4 `VR fan press: player=1` -> 4 `VR weapon fire: player=1
  weapon=1` (ammo 90 -> 87), one shot each; the slow and the upward sweep pressed nothing; the trigger shot (ammo 86) on
  the server too. Lab notes: without `r_precache=0` the client waits out the server's two-minute game-state timeout
  (the same with the vr-akimbo build: not this change), and at the co-op start spot the server refused every shot
  (`VR shot origin: nothing clear near the gun`: the gun was inside a wall), hence the move.

Not tested: a real headset (the feel of the 0.7 m/s threshold, the box placement on a real controller, the haptics),
a held Loverboy model (no pack has one yet: only the fallback box ran), left-handed aiming, Windows and ARM builds.
