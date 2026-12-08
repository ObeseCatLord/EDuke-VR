# Revolver fanning (Ion Fury's Loverboy)

VR Setup > **Revolver fanning** (`vr_fanning`):

- **Game's fan** (`1`, the default): Ion Fury's own fan, by hand. With the Loverboy in the weapon hand, rest the off hand
  just above the revolver's hammer: the game raises its fanning hand and, while you point the **gun** at enemies, locks
  them (its own lock-on: two shots each, up to three enemies). Sweep the off hand **down** across the hammer: the game
  fires its volley, each shot from the gun's muzzle into its locked enemy. The view is never turned.
- **One shot per sweep** (`2`): each downward sweep across the hammer fires the revolver once (its own tapped Fire, at
  its own rate). The first version of this feature; kept as an option.
- **Off** (`0`): the buttons only.

The trigger fires as always, and the alt-fire button still works as in the flat game in every mode.

Code: `source/duke3d/src/vr.cpp` (`updateFanning`, `fanRegion`, `fanMode`, the `fan` profile line, the fan block of the
shot sample), `vrshoot.cpp` (game side: `G_VRFanEyeHitscan`, `G_VRFanAfterInput`, `G_VRFanScriptView`,
`G_VRFanVolleyAim`, `G_VRPlayerVarsEnter`, the one-shot press in `G_VRMeleePressInput`), hooks in `gameexec.cpp`
(CON `hitscan`, `setplayer` / `setp`, `A_Execute`), `game.cpp` (per-player loop), `player.cpp` (`P_PreFireHitscan`);
profile `package/vr/games/fury/vrgame.txt`.

## What Ion Fury has built in

Read from Ion Fury's own scripts (`fury.grp` → `scripts/`; extracted to `work/akimbo/fury/scripts`, not in git).

| | Where | What |
|---|---|---|
| Loverboy | `weapons.con` 189-206, 403-413 | Slot 1, WorksLike PISTOL, FireDelay 2, shoots the hitscan `P_LOVERBOY`; six-round cylinder (`PISTOL_CLIP 6`, `weapon1_realclip`), then a reload (kickback 8..44 plus shells). |
| Fire (the trigger) | `weapons.con` 6670-6760 | Semi-automatic and timed by the script each tic: a **tapped** Fire cycles in 8 tics (`WEAPON1_TOTALTIME 8`: the cycle ends at frame 7 when Fire is not held), a **held** Fire in 20, and **6** while the fanning hand is up (`weapon1_alt != 0`). A press while the cycle runs does nothing. |
| Alt fire: the fan | `player.con` 5626-5760, 5815-5900; `EVENT_ALTFIRE` 7205-7210 | Holding alt fire (`EVENT_ALTFIRE` sets `press_alt 3` every held tic) raises the fanning hand: `weapon1_alt` climbs 4 per tic to 15 (only with the revolver at frame 0 and raised). While it is up (>= 13) every enemy the player's **view ray** crosses within 16384 units (`W1ALT_DIST`) is locked, two cylinder slots per enemy, up to six slots (`num_targets[1..6]`, sound `S_LOVEALT_LOCK`; the hitscan is in the APLAYER actor's `do_hitscan`, `player.con` 1855-1935). On **release** with locks, `weapon1_alt = -N` and the script fans the cylinder by itself: each time the frame is 0 it turns the player's angle and horizon onto the next locked enemy (`q16ang`, `q16horiz`) and starts a shot (`kickback_pic 1`, cycle 4 tics), N shots. Release with nothing locked fires nothing (`weapon1_alt` 11, the hand comes down 3 per tic). On harder skills (2+) the lock window closes after `LOVERBOY_ALT_TIME` (20) tics without a lock. |
| HUD | `weapons.con` 9635-9790 (`draw_pistol`) | The revolver `T_LOVERBOY_IDLE` 6912 (+0..5 recoil frames, 6917-6929 reload), muzzle flash `T_LOVERBOY_MUZZLE` 6070 at frames 4-7, and while `weapon1_alt != 0` the fanning hand `T_FANNING_HAND` 5938, moved in from the left by `weapon1_alt` and down with each shot's frame (the slap). |

## The motion

Per display frame (`updateFanning`), in the gun's frame: metres from the weapon hand's grip along its aim pose
(x right, y up, z back):

- **The hammer box** (below) grown by 3 cm all round for the off hand's palm edge.
- **Above the hammer**: the off hand's grip point up to 30 cm above the box, within 6 cm of it sideways and fore/aft.
- **The sweep**: the off hand's movement since the last frame (a segment: one slow frame can span a whole sweep) passes
  down through the box at **0.7 m/s or more** relative to the gun hand (profile `speed`): the faster of the
  frame-to-frame move and the runtime's off-hand velocity minus the gun hand's over the last 120 ms, each only when at
  least half of it is downward. It must start from above the hammer (within the last 0.8 s). A sweep up, sideways, a
  hand resting on the gun or a slow lowering is never a sweep.
- Not while the off hand grips (two-handed aim, its grip button), a wheel is open, the off hand holds an akimbo gun, a
  menu or the game's cursor is up, or the player is dead.

### Game's fan (`vr_fanning 1`)

| Off hand | The game | Haptics |
|---|---|---|
| rests above the hammer for 0.12 s | alt fire held: the fanning hand comes up (4 tics), then locks what the gun points at | off hand 0.15 / 20 ms (the fan is up) |
| stays (anywhere near) | alt fire held (latched) | |
| sweeps down across the hammer | alt fire let go: the volley at the locks (nothing locked: nothing, as in the game) | locks: off hand 0.8 / 50 ms and weapon hand 0.5 / 40 ms; nothing locked: off hand 0.25 / 30 ms |
| moves away without a sweep | nothing locked: let go after 0.3 s (the hand comes down, nothing fires); locks: stays held until a sweep or a weapon change (letting go would fire; a weapon change drops the locks) | |
| (skill 2 and up) nothing locked for `LOVERBOY_ALT_TIME` (20 tics) | the game puts its fan down by itself and keeps it down while alt stays held: VR lets go, and the next dwell above the hammer raises it again | |

After a sweep, alt fire stays released for at least 3 game tics and the next fan needs the hand above the hammer again.
In co-op the client runs no script for its own player (the server does): the server sends each client its fan globals
every tic while it holds the Loverboy, and after a weapon switch until they are back at rest (`PACKET_VR_FANSTATE`,
unreliable, 14 values), so the client's HUD shows the fanning hand and the fan crosshair, and the client's decisions
above (nothing locked, the game put the fan down) use the server's state, a tic or two late. The per-player copies are
dropped on a new level, a disconnect, and for a player who joins, leaves or respawns.

What VR changes in the game (decided by the game from the synced sample, so the server does it in co-op):

- **Locks follow the gun.** While the fan state (`weapon1_alt`) is above `lock` (12), every hitscan the player's own
  script makes from its eye (Ion Fury's `do_hitscan`, which picks `player_target` and the locks) starts at the gun's
  muzzle and goes along the gun's aim (`G_VRFanEyeHitscan`); and while the fan is up the player sprite faces where the
  gun points (`G_VRFanAfterInput`), because each enemy only accepts a lock inside +-34 degrees of the player sprite's
  angle (`enemy_checkw1alt`, `W1ALT_ANG` 192).
- **The view is never turned.** While the fan is up or the revolver cycles, the script's writes to the player's angle
  and horizon (`setp[].q16ang`, `q16horiz`, `ang`, `horiz`) are dropped (`G_VRFanScriptView`). That covers the volley's
  turn onto each target (player.con 5815-5880) and the recoil kick (`fuckup_aim`, weapons.con 6601-6615).
- **Each volley shot goes to its target.** The volley's turn (written at weapon frame 0, just before the script starts the
  shot) is kept instead: the shot leaves the gun's muzzle for the point the turned view would have aimed at (a hitscan
  from the eye along the script's angle and horizon; a sprite there: its centre), without spread or autoaim
  (`G_VRFanVolleyAim` in `P_PreFireHitscan`).
- **Co-op.** Ion Fury keeps the fan in global gamevars (one player's state: `player.con` 5889-5898 even zero it for anyone
  not holding the Loverboy), so with more than one player each player's script, and each actor's (its nearest player's),
  runs with that player's own copy of `press_alt`, `weapon1_alt`, `weapon1_alt_time`, `weapon1_alt_skill`, `w1alt`,
  `face_target`, `w1_sparkle` and `num_targets[]` (`G_VRPlayerVarsEnter`, a name table for Ion Fury compiled into
  client and server; the local player's copy is live between tics for the HUD). This fixes the fan for flat co-op
  players too. An enemy's lock test uses its nearest player (Ion Fury's own rule): a team mate closer to the enemy
  than you hides it from your locks.
- The fan is a held state, not a shot: a client that sends a stale-hand placeholder sample keeps its last valid fan block
  and aim on the server (2 s), and holding alt fire for the fan is not blocked by the stale-sample trigger gate (each
  volley shot is still gated on a fresh sample when it fires).

### One shot per sweep (`vr_fanning 2`)

Each sweep sends a new sequence in the melee block (`VRMeleeFan`, input Fire); the game (`G_VRMeleePressInput`) presses
Fire once when the revolver is ready (frame 0 and raised), waiting up to 10 tics for the last shot's cycle, then until the
frame moves. Rate: the revolver's tapped cycle (8 tics). Haptics: off hand 0.8 / 50 ms, weapon hand 0.5 / 40 ms.

## The hammer region (for the modeller)

Taken from the **held model** of the current weapon (the same model the hand holds: a native or HUD-mapped MD3/voxel
model of the pack), in this order:

1. **`tag_hammer`** (preferred): an MD3 tag at the hammer spur, the point the off hand's palm strikes, in the same units
   and axes as `tag_grip` / `tag_palm_right` (64 per metre; x forward, y right, z up). The box is 7 x 6 x 7 cm about it
   (plus the palm margin). In a voxel pack spec, add a `hammer` region like `support` and emit its voxel centroid as
   `tag_hammer` (`build_weapons.py` POINT_MARKS; the Loverboy recipe has `m.mark('hammer', x=(98, 102), y=(-1, 1),
   z=(3, 6))`, merged from voxel-original).
2. **The frame's rear-top** (no `tag_hammer`): the rear 30 % of the model's length (at most 8 cm) and its top 35 % of
   height (at most 6 cm), across its whole width; frame 0 bounds, relative to the palm tag.
3. **Fallback** (sprite mode, `vr_models 0`, no held model for the weapon: the case in the lab today): a box 9 cm wide,
   from 3 to 10 cm above the grip and from 3 cm in front of it to 7 cm behind it.

`EDUKE32_XR_TEST_FAN=1` logs which one is used: `VR fan weapon: slot=1 source=tag_hammer|model rear-top|fallback box
... box=...`.

## Profile

`fan SLOT [hold FUNC state VAR lock N targets ARRAY] [input FUNC] [speed M] [when|not|above|below VAR V]...` in a game's
`vrgame.txt`: weapon slot SLOT is fanned. `hold`/`state`/`lock`/`targets` name the game's own fan (vr_fanning 1): the
function held while the off hand is above the hammer, the fan's state gamevar and its value above which targets lock,
and its lock list (-1 = empty). `input` is what a sweep presses in `vr_fanning 2` (default Fire). M is the downward
speed in m/s (default 0.7). Ion Fury:

    fan 1 hold Alt_Fire state weapon1_alt lock 12 targets num_targets input Fire speed 0.7

## Multiplayer

Ion Fury co-op works (tested below): the server decides the locks and the volley from the synced sample and runs each
player's fan with that player's own copy of the fan globals. Protocol: **NETVERSION 21** (vr-akimbo was 19; 20 was this
branch's first, unreleased version): the shot sample gained a 5-byte fan block (wire v5, 74 bytes) and the melee block's
`VRMeleeFan` bit; the server sends `PACKET_VR_FANSTATE` (206) to a client holding the Loverboy. Server and clients must be the same build.

## Tests

Hooks: `EDUKE32_XR_TEST_FAN=1` (client: `VR fan weapon/hand/hold/sweep` lines), `EDUKE32_XR_TEST_FANVIEW=1` (game: `VR fan
view` every game tic while the fan is up or the revolver cycles: view angle, horizon, sprite angle, weapon frame,
`weapon1_alt`, `press_alt`, the locks; `VR fan view write dropped`, `VR fan lock ray`, `VR fan volley shot` with the target
and its health), `EDUKE32_XR_TEST_SHOTS=1` (`VR weapon fire` per shot the game fires, `VR fan press`). Test hooks added:
server `net_god [0|1]`, `net_spawn ... [freeze|live] [side]`; scene step `face_player` takes `turn`.

Scenes `tools/vr/scenes/fury-fan.json` (single player) and `mp-fury-fan.json` (dedicated `eduke32-net` server + 1 bot,
`net_god 1`, the VR player turned away from the bot so the cultists' nearest player is the VR player), both with
`--pack voxel --cvar r_precache=0` and `r_voxels 0` (the voxel world makes lab frames slower than the 0.25 s a shot sample
is fresh for). Two live cultists (`A_CULTIST_STAYPUT` 12097) 1800 units ahead, 250-300 units to either side. Logs and
captures: `work/fan/evidence2/` (not in git).

Single player (2026-12-07):

- Fan up: `VR fan hold: up` after the dwell; `weapon1_alt` 4, 8, 12, 15.
- Gun turned to the left cultist: locked (`locks=7722,7722`), then to the right one: both (`7722,7722,7634,7634`). The view
  angle in those lines is the gun's yaw (this port's player angle follows the weapon hand), the dropped writes are the
  script's own (`ang=1067` etc.).
- Sweep: `lets go (held 19 tics, locks=4)`; the volley: 4 shots (`VR weapon fire` ammo 90 -> 87), each 3 hitscans
  (`VR fan volley shot`): target A health 53 -> 4 -> dead, target B 53 -> dead, the 4th shot at an empty spot (B already
  down). Throughout the volley the logged view angle stays 1101 and horizon 91 while the script's turns (`ang=1154`,
  `ang=1055`, `horiz=102`) are dropped. Captures: fan up, locked (the game's lock markers over both), volley, after (both
  down).
- Negatives: the fan raised with nothing in front of the gun and the hand moved away: `down (hand away, nothing locked)`,
  no shot; an empty sweep (`locks=0, empty`, light haptic): no shot. The trigger still fires (ammo 86).

Co-op (dedicated server + bot):

- Run 1 (`mp1-*`): the server locked the cultist the gun pointed at (`VR fan lock ray ... hit sprite=10839`,
  `locks=10839,10839`) and on the sweep fired the volley from the gun at it (`VR fan volley shot: player=1 ... target=10839
  health=53`, then 32), the script's turns dropped (`write dropped: player=1 ang=1154 state=-2`). The second cultist was
  not under the gun's path in that run (the start angle differs per run), so only one target was locked.
- Run 2 (`mp2-*`, the gun scanned across both): one lock, which was gone again before the sweep (probably Ion Fury's own
  unlock of an enemy outside the +-34 degree cone around where the player faces, here where the gun points, after the
  scan swung past it; not verified); the empty release fired nothing; the trigger shot fired on the server.
- Getting there: without `r_voxels 0` the client's samples were stale (placeholders) whenever they were sent, so the server
  saw no hand aim (fixed for the fan by keeping the last valid fan block and not blocking the held alt fire on a stale
  sample); with the bot nearer to the cultists than the VR player, the cultists checked the bot (Ion Fury's nearest-player
  rule); live cultists without `net_god` hurt the player, whose pain code turns the view for a tic (not dropped: it is not
  the fan).

- Run 3 (after `PACKET_VR_FANSTATE`, Ion Fury's own models built with `--fury-build`): the client's own fan state now
  follows the server's (`weapon1_alt` 4, 12, 15 in the client's log, 0 before), and its crosshair segment shows the red
  fan crosshair while the fan is up (`work/xhair/fury-coop-sheet.png`). The start angle put the cultists out of view in
  that run: no locks, no volley.
- With the Loverboy model (single player, `xhair-fury.json`, `--fury-build`): `VR fan model: source=tag_hammer model=12
  box=-0.043,0.042,-0.064..0.027,0.102,0.006` (the tag is 7 cm above and 3 cm ahead of the grip), the sweep through that
  box let go (`held 84 tics, locks=4`) and the volley hit the locked cultist (`target=8118 health=53`).

Final runs on the merged build (`work/fan/evidence3/`):

- `fury-fan-skill.json` (single player, **skill 3**, Ion Fury models): the fan raised with nothing locked was put down by
  the game after its lock window and VR let go (`VR fan hold: down (the game put its fan down)`); two trigger shots; two
  cultists locked along the gun and swept: the volley's 4 shots went to both (`target=7388` 53 -> 3, `target=7465`),
  ammo 88 -> 85 (this was not the planned "volley into a reload": only two of the three trigger presses fired, so the
  volley ended exactly at the clip); `vr_fanning 2`: one sweep, one `VR fan press`, one shot (source=2: `tag_hammer`);
  `vr_fanning 0`: a sweep fires nothing; VR Setup shows "Revolver fanning: Game's fan" (`vr-setup-menu-ui.png`).
- `mp-fury-fan.json` (dedicated server + bot moved 5 m behind the VR player, which stays on the single-player spot):
  on the server both cultists locked along the gun (`locks=10764,10764,2584,2584`); the sweep let go (`held 79 tics,
  locks=4` on the client, from the server's synced copy); the volley: 3 shots into 2584 (health 53 -> 35 -> 14), the
  other lock had dropped out (Ion Fury removes an enemy that leaves its cone) before its turn; the server's per-tic log
  shows the view angle 1101 and horizon 91 unchanged through the volley while the script's turns (`ang=1055`, `1059`,
  `horiz=101`) are dropped; the trigger fired after. The client showed the red fan crosshair while the fan was up.
  Before the client used the server's synced state it let go every few tics in co-op: Ion Fury's `draw_pistol` (a
  display event the client runs) zeroes its local `weapon1_alt`.

Regression: `mp-melee-duke.json` (Duke co-op, dedicated server + bot) passes on wire v5: quick and selected kick, pipe bomb,
hitscan from the VR client on the server.

Not tested: a volley across a reload, a real headset (the dwell, the thresholds, the haptics), left-handed aiming, Windows and ARM builds.
