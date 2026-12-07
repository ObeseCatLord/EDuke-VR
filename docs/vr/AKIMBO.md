# Akimbo: a gun in each hand

VR Setup > **Akimbo guns: Both hands** (`vr_akimbo 1`, the default) or **Weapon hand** (`vr_akimbo 0`: both guns'
shots leave from the weapon hand, as before). With Both hands, while a weapon that is one gun in each hand is out:

- the **off hand holds the second gun** (the same 3D model as the weapon hand's when the weapon has one; else the
  game's own HUD sprite of that gun, split from the other gun's, on a card in that hand: see "Sprites");
- **each gun's shots leave from its own hand along that hand's aim**, decided per shot from the game's own state
  (which of its two guns it is firing), on the client and on a multiplayer server alike;
- **each gun has its own crosshair** (the game's crosshair drawn a second time where the off hand points) and its own
  laser (`vr_laser`);
- **the left trigger fires too** (it presses Fire, or the profile's `trigger` function, instead of its usual mighty
  foot; with VR Setup > Left trigger: Alt fire, `vr_lefttrigger 1`, the left trigger keeps alt fire unless the line names
  the left gun's own key with `trigger`, because Ion Fury raises and lowers its second SMG with alt fire); the game
  still fires the pair its own way (see the table: none of the surveyed weapons has a
  separate key per gun except AMC's dual shotguns, whose left gun is on AMC's secondary fire);
- the off hand's other jobs pause: two-handed aiming, AMC's off-hand loadout melee.

Only weapons that really are one gun per hand are akimbo. **Duke's Devastator is not**: it is one weapon with two pods
held in both hands (the native alternation of its pods is unchanged; it keeps its two-handed hold).

## Survey

Sources: the games' own CON (file:line), as installed here (Duke 3D World Tour GRP and its add-ons, Alien Armageddon
5.66, Ion Fury `fury.grp`, Demon Throne 3.03 `WGR2/`, AMC Squad 5.2.2 `CODE/`, A.W.O.L. 1.3 `awol.grp`). "Native" is the
engine's own weapon shot (`P_FireWeapon`, the weapon's `Shoots` at its `FireDelay`, `ShotsPerBurst` shots per burst);
"script" is a CON `shoot` of the same projectile.

| Game | Weapon (slot) | How the two guns fire | HUD (what draws each gun) | Ammo | Before (VR) | Now |
|---|---|---|---|---|---|---|
| Duke 3D, Atomic, World Tour, DC, Nuclear Winter, Life's a Beach | — | no akimbo weapon (pistol, shotgun, chaingun, RPG, pipe bomb, shrinker/expander, Devastator, trip bomb, freezer; WT incinerator / freezethrower; the add-ons reskin these). The Devastator is one weapon with two pods (`hbomb_hold_delay` alternates the pod) | `W_DEVISTATOR_LEFT/RIGHT` are the two pods of one weapon | — | one weapon, two-handed hold | unchanged |
| Ion Fury | Penetrator SMG ×2 (3), once a second one is picked up (`other_smg`, pickups.con 1049-1070) | Alt fire raises / lowers the second SMG (`other_smg_toggle` 12 → 1 up, -11 → 0 down; weapons.con 8048-8075). Fire fires both: the first is native (`WEAPON3_SHOOTS P_SMG2`, FireDelay 1), the second follows 4 tics later on its own counter `kickback_other` as a script `shoot P_SMG2` (state `fury_smg_shoot`; Aftershock's `ashock_smg_shoot` calls the same state, exp/weapons.con 103) with `PROJ_OFFSET` -448 (the left side) and its own recoil (weapons.con 8332-8480) | `draw_smg` draws `draw_smg_each` twice, the second mirrored (`weapon_mirrored`, weapons.con 10896-10914): two separate sprites | shared `ammo_amount[3]`, the second gun takes 2 per burst | both from the right hand | **script** rule: the script's P_SMG2 is the left gun's. Co-op: yes |
| Demon Throne | Dual revolvers (11, the gunslinger, key 7) | Fire: the right revolver is native (`WEAPON11_SHOOTS REVOLVERBULLET`, FireDelay 4), the left one a script `shoot REVOLVERBULLET` at kickback 8 (WGR2PLAYER.CON 5461-5540; smoke at ang+90 / ang-90) | WGR2HUD.CON 4117-4285: right pistol `rotatesprite` (hud id 124), left pistol a second, mirrored `rotatesprite` 65 px left (hud id 125), each with its own firing frames | shared `ammo_amount[11]`, `revolver_clip` | both from the right hand | **script** rule |
| AMC Squad | Akimbo pistols (1) of most characters, `gun_firemode` & 64 (a second pistol owned: `guns_akimbo` & 4; weapon key 2 toggles, INPUT.CON 1815) | native burst: `WEAPON1_SHOTSPERBURST 2` (e.g. MICKY.CON 568-600): the burst's second shot is the left gun | per character `draw..._left` states (WEAP_DISP/*.CON): separate sprites | shared, 2 per shot pair | both from the right hand | **burst** rule |
| AMC Squad | Doubled SMGs / uzis (3), `gun_firemode` & 1024 (`guns_akimbo` & 2, key 4 toggles, INPUT.CON 2441) | right uzi native; the left one a script `shoot` of the same projectile on its own counter `kickbackpic_2` (SANG.CON 240-275, `NINEMM_SHELL_LEFT`) | separate `_left` sprites | shared | both from the right hand | **script** rule |
| AMC Squad | Micky's / Snowfall's dual shotguns (2), `gun_firemode_two` & 64 (`guns_akimbo` & 8) | right shotgun native on Fire; the left one fires on **secondary fire** (`BITS_PRESS` 64 = Look_Left, AMC's SECONDARY FIRE) as 7 script `shoot SHOTGUN` on `kickbackpic_2` (MICKY.CON 985-1040) | separate `_left` sprites | shared `ammo_amount[2]` | both from the right hand | **script** rule, the left trigger presses Look_Left (`trigger Look_Left`) |
| Alien Armageddon | Duke's dual pistols (1), `dukeupgrades[1]` & 4 | native shot (right) + a script `shoot` at kickback 5 (left; SHOTGUN, or SHOTSPARK1 with the Glock upgrade, AAPLAYER.CON 12115-12135); the dual Glock also has `WEAPON1_SHOTSPERBURST 2` (AAPLAYER.CON 1556-1570) | `draw_dual_glock` (weapons_hud.CON 3538-3610): right pistol, then left pistol: separate sprites | shared | both from the right hand | **script** + **burst** rules |
| Alien Armageddon | Bombshell's dual pistols (1), `shellyupgrades[1]` & 4 (shop: "DUAL WIELDING", weapons_hud.CON 17668) | as Duke's (script `DEAGLEBULLET` / `SHOTSPARK1`, AAPLAYER.CON 12160-12200; Glock: burst 2) | `draw_dual_glock` for the Glock (weapons_hud.CON 3710); the plain pistols' right/left data at weapons_hud.CON 9994+ (not read in full) | shared | both from the right hand | **script** + **burst** rules |
| Alien Armageddon | Wes's dual pistols (1), `wesupgrades[1]` & 4 (weap_owned 203 "Wes dual pistol") | native + script `shoot WESBULLET` | draw code not read | shared | both from the right hand | **script** rule |
| Alien Armageddon | Wes's dual uzis (3), `wesupgrades[3]` & 1 ("pick up a 2nd uzi and Wes will dual wield them", AAUSER.CON 2950-2954; weap_owned 221 "Wes dual uzi") | native burst `WEAPON3_SHOTSPERBURST 2` (AAPLAYER.CON 786-788) | draw code not read (one gun per hand per AA's own text) | shared | both from the right hand | **burst** rule |
| Alien Armageddon | Mando's dual slugthrowers (3), `mandoupgrades[3]` & 1 ("hold one in each hand for 2x ROF", AAUSER.CON 2256-2258; the shop calls it "DUAL WIELDING", weapons_hud.CON 19238) | native burst `WEAPON3_SHOTSPERBURST 2` (AAPLAYER.CON 1320) | draw code not read | shared | both from the right hand | **burst** rule |
| Alien Armageddon | Deanova's WSTE-M8 shotguns ("use both primary and alt triggers for left and right", AAUSER.CON 3330-3334), Dual Blitz Shotty (AAUSER.CON 3460), Wes's revolver (dual "if a second one is found", AAUSER.CON 2960-2964) | not traced (AA's per-character weapon code is large; see "Not done") | — | — | both from the right hand | not configured |
| A.W.O.L. | — | no akimbo weapon (knife, Beretta, MP5, SPAS-12, M4, AK-47, RPG-7: one gun each) | — | — | — | unchanged |

Other multi-barrel weapons that are ONE weapon and stay one-handed / two-handed as before: Duke's Devastator (two
pods), AMC's sawn-off / double-barrel shotguns (`gun_firemode` 256 = both barrels), Ion Fury's Disperser, AA's
double-barrel shotgun and its per-character Devastator variants (AA's `devside` alternates pods, not hands).

## Which shot is which gun (the rules)

The server has no `vrgame.txt`, so the client names the rule in its shot sample and the game applies it per shot from
its own state (the same code on the client and on a multiplayer server):

- `script`: the weapon's own projectile (`Shoots`) shot by the game's script (CON `shoot`, not the native weapon) is the
  left gun's. Fury's second SMG, DT's left revolver, AMC's left uzi and shotgun, AA's left pistols.
- `burst`: the odd shots of a native `ShotsPerBurst` burst are the left gun's (AMC's and AA's burst-2 duals).
- `var VAR V`: while gamevar VAR is V the weapon's shots are the left gun's (for a game that keeps the side in a variable).

A left-gun shot leaves from the physical left hand (the off hand when aiming right-handed; with `EDUKE32_XR_AIM=left`
the weapon hand), every other shot of the weapon from the right hand. Shots of other tiles (shells, the kick) are not
touched. If the off hand's tracking is lost, its gun's shots leave from the weapon hand (never from the body).

Code: `G_VRAkimboScope` around every `A_Shoot` (`vrshoot.cpp`), `g_vrNativeBurst` set by `P_FireWeapon` and the delayed
burst (`player.cpp`); the off hand's pose and the rule in the shot sample (`VRAkimboInput`, wire version 4, 18 more
bytes, **NETVERSION 19**: servers and clients must be rebuilt together).

## Profile (`vrgame.txt`)

```
akimbo SLOT RULE... [when|not|above|below VAR V] [bits VAR MASK] [clear VAR MASK] [array NAME INDEX MASK] [sync] [trigger FUNC] [pair TILE...]
```

RULE: `burst`, `script`, `var VAR V` (several allowed). Conditions all must hold; the first line that holds is used.
`sync`: the rule is sent to the game even while the conditions fail on this client (multiplayer: the state may live only
on the server; the off hand then shows no gun but the server still fires the left gun from it). `trigger FUNC`: what the
left trigger presses (stock function name; default Fire). `pair TILE...` (last on the line):
HUD tiles that show both guns in one image, cut between the guns in sprite mode (see below).

## Models and sprites

- **3D models** (a held model exists, `vr_models 1`): the off hand draws the same model as the weapon hand (each gun of
  the surveyed weapons is one gun; the mods' held models are mapped from their HUD tiles), posed and resolved against
  walls like the weapon hand's (`prepareOffWeaponVisual`), with the hand rig's hold on it. Each moves with its own hand.
  It plays the weapon hand's animation frame (the games keep one weapon counter; the left gun's recoil is not its own
  in 3D; the sprite cards do show each gun's own frames). Only Alien Armageddon has held models for akimbo weapons (its
  HUD-mapped pistol); Ion Fury, Demon Throne and AMC Squad have none, so their guns are always sprite cards.
- **Sprites** (no model, or `vr_models 0`): every sprite the game draws for its weapon that frame is held back, measured
  (where it would land on the screen, `polymost_xrBoundsOnly`) and drawn again into the card of its side: sprites left
  of the screen centre into the left hand's card, the others into the right's. Each gun's own frames (firing, recoil,
  reload) therefore move with its own hand. A sprite that shows both guns in ONE image is cut between the guns, by the
  tile's own pixels (the middle of the widest band of empty columns in its middle 60%; for a `pair` tile, the emptiest
  column there): its left part goes to the left card, its right part to the right one (with the sprite's own mirroring
  taken into account). Per weapon: all surveyed akimbo weapons draw each gun as its own `rotatesprite` (Fury: two
  `draw_smg_each`; DT: hud ids 124/125; AMC: `_left` states; AA: `draw_dual_glock` and the per-character right/left
  data), so they are split by side and no `pair` lines were needed. The cut is used automatically for a sprite that
  straddles the screen centre and has such a gap. The cut itself ran in the lab only through the test hook
  `EDUKE32_XR_TEST_AKIMBO_PAIR=TILE` (cuts that tile, in half when it has no gap) on AA's one-pistol tile 2524: each half
  went to its own card (`split=164` / `484` logged).

## Multiplayer

The off hand's aim and the rule travel in every client update (`VRAkimboInput`), validated like the weapon hand's
(reach 2 m, unit direction); the server fires each gun from its hand with the game's own code. Duke 3D and its
add-ons have no akimbo weapon (nothing changes there but the protocol version). Ion Fury co-op: tested (below), with a
caveat: Ion Fury keeps the second SMG in GLOBAL gamevars (`other_smg`, `other_smg_toggle`) and the multiplayer port sends
no gamevars to clients, so in real co-op the server fires the second SMG (from the off hand, thanks to `sync`) while the
client's own HUD may never show it (its local copy stays 0; the same is true without VR). The co-op lab set the
variables on the server (`net_setvar`) and on the client (`xr_setvar`) by hand. AA, DT, AMC: single player (as required). Remote players still see only the weapon hand's gun on others (`VRBodyPose` carries
one weapon).

## Test hooks

`EDUKE32_XR_TEST_SHOTS=1` logs `VR akimbo shot: ... gun=left|right hand=off|weapon`; `EDUKE32_XR_TEST_AKIMBO=1` logs the
sprite cards and both crosshairs' rays. Console requests: `xr_setarray NAME INDEX VALUE` (client, e.g. an AA upgrade);
server: `net_setvar NAME VALUE [PLAYER]`. Scenes: `tools/vr/scenes/akimbo-*.json`, `mp-akimbo-fury.json`; runner
`work/akimbo-lab.sh` (one lab at a time, under the shared lock).

## Lab results (Linux software-XR lab, Voxel Duke pack, 2026-12-07)

Hands posed 0.7 m apart, each turned 20 degrees outward and 10-15 degrees down; then moved independently. Captures and
the shot logs are kept in `work/akimbo/evidence/` (not in git).

| Game / weapon | Scene | Result |
|---|---|---|
| Ion Fury, two Penetrators, single player | `akimbo-fury.json` | Fire: 6 shots `gun=right hand=weapon` (native), 6 `gun=left hand=off` (script, 4 tics later). Sprite cards: each SMG (tiles 6007/6029) in its own hand, both firing; moving the hands moves each SMG on its own; bullet impacts in two places, one per hand. |
| Ion Fury, co-op (dedicated server + 1 bot) | `mp-akimbo-fury.json` | Server log: 36 `VR akimbo shot: player=1 ... gun=left hand=off` and 36 `gun=right hand=weapon` (the server fires the second SMG from the left hand, `sync`); client capture: two impact clusters, each with its own crosshair. |
| Alien Armageddon, Duke's dual pistols (`dukeupgrades[1]` 4) | `akimbo-aa.json` | 12 right (native) / 11 left (script) shots; right offset 202,157 direction +10825 sideways, left 202,-157 direction -10825: mirror images. Models: the pistol model in each hand; sprites (`vr_models 0`): each pistol sprite (tile 2524) in its hand with its own muzzle-flash frame. |
| Demon Throne, dual revolvers | `akimbo-dt.json` | 8 right (native) / 8 left (script at kickback 8) shots, directions 40 degrees apart about the body's forward. Sprite cards (tile 2680 twice) move with each hand. (The revolvers render dark: the scene forces DT's intro `cutscene` off, which leaves the player sprite's shade dark; the flat mirror shows them dark too.) |
| AMC Squad, Micky's akimbo pistols (`gun_firemode` 64) | `akimbo-amc.json` | One burst: shot 0 `gun=right hand=weapon`, shot 1 `gun=left hand=off`, directions 40 degrees apart. Sprites in each hand (tiles 16478, 8990 split by side). Micky's dual shotguns: the left trigger presses SECONDARY_FIRE (logged) but the lab's Micky never raised the second shotgun (it needs AMC's specialist equipment), so its left shot is untested. |
| Ion Fury, `vr_akimbo 0` | `akimbo-fury-off.json` | Second SMG up (`other_smg_toggle=1`), trigger held: ammo 320 → 319 → 316 → 315 → 312 (both guns firing), zero `VR akimbo shot` lines: both from the weapon hand as before, the HUD as one card. |
| Alien Armageddon, weapon switch with models | `akimbo-aa.json` | After switching to the shotgun and back the pistol model returns in the hand (the cards' replay now feeds the HUD-tile model map inside the weapon segment, before its prediction updates). |
| Duke 3D co-op regression (NETVERSION 19) | `mp-melee-duke.json` | passed: server-side kick, pipe bomb, hitscan from the VR client. The Devastator code is unchanged. |
| (earlier, reverted) Duke Devastator as akimbo | — | Worked, but the Devastator is one weapon with two pods: reverted. |

## Not done

- Remote players' bodies show only the weapon-hand gun (`VRBodyPose` has one weapon).
- AA: Deanova's WSTE-M8, the Dual Blitz Shotty, Wes's dual revolver: not traced or configured.
- AMC's dual shotguns (left gun on secondary fire) and dual SMGs/uzis, AA's Bombshell/Wes pistols, Wes's uzis and Mando's
  slugthrowers: configured from the scripts, not run in the lab (only AA Duke's pistols, AMC's pistols, Fury and DT were).
- Off-hand tracking lost mid-burst (designed to fall back to the weapon hand) and left-handed aiming (`EDUKE32_XR_AIM=left`)
  were not run in the lab.
- Real headset, Windows, ARM: not tested (Linux lab only, as asked).

## Merge notes

- `vr-akimbo` is `vr-melee` (fda050f) plus 4 commits: it fast-forwards onto `vr-melee`. Against `voxel-original`
  (`git merge-tree`) the only conflicts are the two `vr-melee` already has (`package/vr/games/awol/vrgame.txt`: both sides
  append, keep both; `tools/vr/smoke_xr_scene.py`). No new conflicts from akimbo.
- **NETVERSION 19** (vr-melee was 18): the shot sample grew by 18 bytes (wire version 4). Clients and the dedicated
  server (foundry) must be rebuilt together with the release.
- Engine change outside the game: `polymost_xrBoundsOnly` in `source/build` (measure a rotatesprite without drawing).
- New test hooks: `xr_setarray` (client console request), `net_setvar` (server console).
