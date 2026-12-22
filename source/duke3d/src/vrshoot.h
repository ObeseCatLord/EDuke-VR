// SPDX-License-Identifier: GPL-2.0-only
#pragma once

// Furthest a hand shot may start from the player's eye: 2 metres (native horizontal 384/metre, Z 6144/metre).
constexpr int VRShotMaxReach=768;
#include <cstddef>
#include <cstdint>
#include "player.h"

// Immersive melee and throws (vr_melee 1, "Swing"): what the client measured, latched in every update
// until it expires so a lost packet or a game that fires some ticks later still sees it. The server
// decides the hit with the game's own shot code; this only says where it leaves from and how hard.
// Directions are unit*32767 in the same axes as VRShotInput::direction (Build X/Y, Z down, physical).
struct VRMeleeInput
{
    uint8_t flags=0;      // VRMelee* below
    uint8_t sequence=0;   // a new swing or throw changes it (a throw is used once)
    uint8_t speed=0;      // swing: peak tip speed; throw: release speed; 0.1 m/s
    uint8_t scale=0;      // swing: damage scale, /VRMeleeScaleOne (0 .. VRMeleeScaleMax)
    uint8_t front=0, back=0, radius=0;   // hit volume from the grip: whole held model, 8 Build units per step
    int16_t origin[3] {}; // grip position, Build offset from the eye anchor (like VRShotInput::offset)
    int16_t from[3] {}, to[3] {};   // weapon axis at the swing's start and where it ended (so far); a throw: to = direction
    int16_t actor=-1;     // a throw of the weapon itself: the actor tile the game's script spawns for it (-1: a projectile)
    uint8_t input=255;    // a swing: the game function it presses (pressed by the game for its tics, G_VRMeleePressInput)
    uint8_t latch=0;      // a swing: game tics from its press that the game keeps it for the weapon's hit frame
};
// Fan: the off hand fanned a revolver's hammer (vr_fanning, docs/vr/FANNING.md): `sequence` is the sweep and `input` the
// function the game presses once for it, when the weapon is ready (G_VRMeleePressInput). Sent with or without Mode.
constexpr uint8_t VRMeleeMode=1, VRMeleeSwing=2, VRMeleeThrow=4, VRMeleeBlock=8, VRMeleeFan=16;
constexpr uint8_t VRMeleeScaleOne=200, VRMeleeScaleMax=250;
constexpr int VRMeleeVolumeStep=8;
// Optional native movement-update extension, independent of OpenXR/graphics.
// Direction uses physical world X/Y/Z-down axes; offset uses native Build units.
// Akimbo (one gun in each hand, docs/vr/AKIMBO.md): the off hand's own aim, and the rule the game uses to tell
// which of the weapon's shots is the LEFT gun's (the server has no vrgame.txt: the client names the rule, the game
// state picks the gun per shot). A left-gun shot leaves from the physical left hand, the others from the right.
struct VRAkimboInput
{
    uint8_t rules=0;      // VRAkimbo* rules (0: one gun, the weapon hand only)
    uint8_t flags=0;      // VRAkimboOffValid, VRAkimboOffLeft
    int16_t var=-1, value=0;   // rule Var: the left gun fires while gamevar var == value
    int16_t offset[3] {}, direction[3] {};   // the off hand's muzzle and aim, like VRShotInput::offset / direction
};
// Rules: Burst: odd shots of a native burst (ShotsPerBurst 2: AMC's and AA's dual pistols); Script: the weapon's own
// projectile shot by the game's script (CON shoot: Ion Fury's second SMG, Demon Throne's left revolver, AMC's left
// uzi); Var: while a gamevar has a value.
constexpr uint8_t VRAkimboBurst=1, VRAkimboScript=2, VRAkimboVar=8, VRAkimboRules=VRAkimboBurst|VRAkimboScript|VRAkimboVar;
// Flags: the off hand's pose is valid; the off hand is the physical left one (else right: left-handed aiming).
constexpr uint8_t VRAkimboOffValid=1, VRAkimboOffLeft=2;
constexpr uint8_t VRAkimboSplit=4, VRAkimboLeft=8, VRAkimboRight=16, VRAkimboFlags=31;
void G_VRAkimboAfterInput(int player);
bool G_VRAkimboSingle(int player);
// Revolver fanning with the game's own fan (vr_fanning 1, docs/vr/FANNING.md): the client holds the game's alt fire while
// the off hand is above the hammer and lets go on the sweep; the game raises its fanning hand, locks targets and fires its
// volley. VR changes three things, decided by the game (the server in co-op) from this block: while gamevar `var` is above
// `lock` the player's own eye hitscans (the lock test) and the player sprite's angle (the enemies' lock cone) follow the
// gun; while `var` is not 0 or the weapon cycles, the script never turns the player's view (angle and horizon writes are
// dropped); and a volley shot (`var` below 0) leaves the gun's muzzle for the point the script aimed the view at.
struct VRFanInput
{
    uint8_t flags=0;      // VRFanBuiltin
    int16_t var=-1;       // the game's fan state gamevar (Ion Fury: weapon1_alt)
    int16_t lock=0;       // its value above which targets lock
};
constexpr uint8_t VRFanBuiltin=1;
struct VRShotInput
{
    int16_t offset[3] {}, direction[3] {};
    int16_t head[3] {}; // head forward (same axes): the mighty foot kicks where you look
    uint16_t use=0;     // off hand pointing yaw for Open/use: 1 + Build angle (0..2047), 0 = body angle
    uint8_t flags=0;
    VRMeleeInput melee;
    VRAkimboInput akimbo;
    VRFanInput fan;
};
constexpr uint8_t VRShotEnabled=1, VRShotValid=2;
// Immersive pipebombs ride spare flag bits of the same 20-byte sample:
// bits 2..5 throw speed (0 = no physical throw, n*0.75 m/s), bit 6 physical
// throwing mode, bit 7 off-hand detonate request.
constexpr uint8_t VRShotThrowShift=2, VRShotThrowMask=0x3c, VRShotPhysical=0x40, VRShotDetonate=0x80;
constexpr float VRShotThrowStep=.75f; // metres/second per speed unit
constexpr size_t VRShotWireSize=22+29+18+5;   // wire version 5: base, melee, akimbo, fan
constexpr uint8_t VRShotFeatureRPG=1, VRShotFeatureHitscan=2, VRShotFeatureFreezeShrink=4;
constexpr uint8_t VRShotFeatureHandBomb=8, VRShotFeatureTripmine=16;
constexpr uint8_t VRShotFeatureMelee=32;
constexpr uint8_t VRShotFeatureFireball=64;
bool G_VRValidateShot(VRShotInput const &input);
// ---- Melee (server and clients alike, from the synced sample) ----
// The player is in Swing mode (vr_melee 1) and has a latched swing: melee shots leave from the hand.
bool G_VRMeleeSwing(int player);
// A melee shot's damage scaled by the latched swing speed (unchanged without a swing).
int G_VRMeleeDamage(int player, int damage, int tile);
// Origin and aim of a melee shot from the swinging hand: the swept hit volume (the held model, at least
// `range` long) picks the target the swing passed through; else along the swing's peak axis. False:
// no swing, keep the game's own aim.
bool G_VRMeleeAim(int player, vec3_t &position, int16_t &sector, int &angle, int &zvel, int range, int *target=nullptr);
// A short-lived melee projectile shot during a swing (AMC Squad): remembered so that its hit bonks the weapon.
void G_VRMarkMeleeProjectile(int spriteNum, int player);
void G_VRMeleeProjectileHit(int projectile, int target);
// A thrown weapon the game spawns as an actor (Demon Throne's hammer, `throwactor`): placed at the hand and sent
// along the hand's release when the player's script spawns it (CON espawn); its first tick's vertical speed
// is replaced after the script ran (G_VRThrownActorTick, before the actor moves).
void G_VRThrownActorSpawned(int player, int spriteNum);
void G_VRThrownActorTick(int spriteNum);
// A swing's press is made by the game itself, per game tic, from the synced swing (a new swing sequence): at least
// two tics, then until the weapon frame or kick counter moves, at most six. Packet timing (a stalled client, a
// burst) can then neither lose it nor stretch it into a held button (Ion Fury chains a strike on a held one).
// The game functions it can press this way; others are pressed by the client's input.
bool G_VRMeleeGamePress(int function);
// A fan (VRMeleeFan) is pressed the same way, but only once the weapon is ready (weapon frame 0, raised): it waits up to
// VRFanWaitTics for the cycle of the last shot to end, then presses until the frame moves (at least one tic, at most six).
constexpr int VRFanWaitTics=10;
void G_VRMeleePressInput(int player, input_t &input);
// A latched throw not used yet: direction (Build units, unit length 16384 in XY, Z scaled) and speed (m/s).
bool G_VRMeleeThrow(int player, float direction[3], float &speed);
void G_VRMeleeUseThrow(int player);
// The local game's own melee shot hit something (client: bonk and haptics; set by the VR layer).
extern void (*g_vrMeleeHitHook)(int player, int sprite, int wall, vec3_t const &position);
// A sound the game starts (before its sound toggle: also with sound off), and the end of a game tic's world move
// (G_MoveWorld, after the actors ran): the VR layer's worn shield (its blocked-hit haptic, its blocking actor turned
// towards the shield). Null outside the headset.
extern void (*g_vrSoundHook)(int soundNum, int spriteNum);
extern void (*g_vrWorldMovedHook)(void);
void G_VRMeleeHit(int player, int spriteNum, int wall, vec3_t const &position);
bool G_VRDecodeShot(uint8_t const *bytes, size_t size, VRShotInput &input);
void G_VREncodeShot(VRShotInput const &input, uint8_t *bytes);
void G_VRSetShotInput(int player, VRShotInput const &input);
// The sample a shot uses: during an akimbo left-gun shot its offset/direction are the off hand's (G_VRAkimboScope).
VRShotInput G_VRGetShotInput(int player);
// The sample as received / sent (both hands), for the network and presentation.
VRShotInput G_VRGetShotSample(int player);
// ---- Revolver fanning with the game's own fan (VRFanInput) ----
// A CON hitscan from the player's own eye while the lock window is open: from the gun's muzzle along its aim instead.
bool G_VRFanEyeHitscan(int spriteNum, int playerNum, vec3_t &origin, int32_t &sector, vec3_t &vector);   // true: redirected
// After the player's input was processed: while the fan is up its sprite faces where the gun points (the lock cone).
void G_VRFanAfterInput(int playerNum);
// A script's write to the player's view angle or horizon (PLAYER_ANG/HORIZ/Q16ANG/Q16HORIZ): true = dropped (the view
// never turns while fanning); a volley's aim is kept for its shot.
bool G_VRFanScriptView(int playerNum, int label, int32_t value);
// A hitscan shot of a volley: the direction (as VRShotInput::direction, physical axes) from the gun's muzzle to the
// point the script aimed the view at. False: not in a volley.
bool G_VRFanVolleyAim(int playerNum, vec3_t const &origin, vec3_t &direction);
// Co-op: Ion Fury keeps its revolver fan in global gamevars; every player's code runs with that player's own copy.
void G_VRPlayerVarsEnter(int playerNum);
// Co-op: a client runs no script for its own player, so its HUD (Ion Fury's fanning hand, fan crosshair) would never see
// its fan. The server sends each client its copy (network.cpp PACKET_VR_FANSTATE); both sides use the same name table.
// Pack: the player's values (int32 little endian) into out (at most size bytes); returns the byte count (0: nothing).
int G_VRPlayerVarsPack(int playerNum, uint8_t *out, int size);
void G_VRPlayerVarsUnpack(uint8_t const *in, int size);
// Packed values all at rest (the vars 0, the lock list empty).
bool G_VRPlayerVarsResting(uint8_t const *in, int size);
// A co-op client: the fan state and lock count the server last sent (its display code may change the live copy in
// between: Ion Fury's draw_pistol zeroes weapon1_alt). False: nothing received in the last half second.
bool G_VRPlayerVarsSynced(int &state, int &locks);
// ---- Akimbo ----
// Set by P_FireWeapon around its native A_Shoot calls (burst index 0..n-1); -1 (the default) is a script's shot.
extern int g_vrNativeBurst;
// Around one A_Shoot: picks the hand of an akimbo weapon's shot from the synced rule and the game state.
struct G_VRAkimboScope
{
    G_VRAkimboScope(int player, int tile);
    ~G_VRAkimboScope();
    int player=-1; bool left=false;
};
// Akimbo is on for this player's weapon (a rule was sent and the off hand's pose is valid).
bool G_VRAkimboActive(int player);
void G_VRResetShot(int player, bool preserveMode=false);
// Another player takes the slot: their swing counters start again (one equal to the last player's was ignored).
void G_VRForgetPresses(int player);
void G_VRResetShots();
void G_VRResetLevelFan();
bool G_VRShotEnabled(int player);
// Physical throw speed of this sample as a native pipebomb xvel, or 0.
int G_VRShotThrowVelocity(int player);
bool G_VRShotPhysicalThrow(int player);
bool G_VRShotDetonate(int player);
// Build angle that Open/use searches along: the off hand's pointing yaw when sent, else fallback.
int G_VRUseAngle(int player, int fallback);
bool G_VRCloseUse(int player, int angle, int16_t &sect, int16_t &wallNum, int16_t &spr, int32_t &dist);
// Required firing/presentation capability, or zero for an unsupported replacement.
uint8_t G_VRHandShotFeature(int player, int tile=-1);
// Another game's (not Duke's) own CON projectiles leave from the VR hand too.
bool G_VRCustomHandShots(int player);
bool G_VRShotReady(int player);
bool G_VRShotValid(int player);
bool G_VRShotCanFire(int player);
// Native shared keys run before P_ProcessInput's release/readiness filter.
bool G_VRQuickKickBlocked(int player);
// Reuse the existing release-to-rearm latch after a rejected spatial throw.
void G_VRBlockShot(int player);
void G_VRFilterShotInput(int player, input_t &input);
// A game's own UI cursor is driven by the aim ray (vrgame.txt "cursor"): the trigger is a click, never a shot.
void G_VRSetCursorActive(bool active);
bool G_VRCursorActive();
// Revalidated on both client and authoritative server. Never move player state.
// An optional native muzzle point is constrained from the same body anchor.
bool G_VRResolveShot(int player, vec3_t &position, int16_t &sector, bool &clamped, vec3_t const *muzzlePosition=nullptr);

// Tracked body pose that other players need to draw this player's VR body: head, both hands with
// their finger pose and the held 3D weapon. Presentation only (it never changes game state): sent
// unreliably with every client update and relayed by the server to everyone else.
// Offsets are Build units from the sender's view position; frame axes are three columns of Build
// units per metre, divided by (384, 384, 6144) and stored *VRBodyAxisScale.
struct VRBodyFrame { int16_t root[3] {}; int16_t axes[9] {}; };
struct VRBodyPose
{
    uint16_t sequence=0;
    uint8_t flags=0;
    uint8_t hand[2] {};     // VRHand* finger pose source (support: the off hand on the weapon, two-handed)
    uint8_t pull[2] {};     // index finger trigger curl of a hold pose, 0..255
    uint8_t kick=0;         // mighty foot leg extension, 0..255
    int16_t bodyAngle=0;    // the body's facing relative to the player's native angle, Build angle units * 16
    int16_t eye[3] {};      // Build offset of the eye
    int16_t headForward[3] {}, headUp[3] {};   // unit*32767: Build x, y and up (isotropic)
    VRBodyFrame handFrame[2] {};   // grip frame for named poses, weapon frame for a hold
    picnum16_t weaponTile=TILE_NONE;   // a tile number: unsigned 16 bit in the AMC build (VR tiles sit above 32767 there)
    int16_t weaponFrame=0, weaponNextFrame=0;
    uint8_t weaponLerp=0;
    VRBodyFrame weapon {};  // held model frame (MD3 axes, pivot applied)
};
constexpr uint8_t VRBodyHead=1, VRBodyWeapon=2;
enum : uint8_t { VRHandNone, VRHandRelaxed, VRHandTrigger, VRHandPoint, VRHandFist, VRHandHold, VRHandSupport, VRHandKinds };
constexpr size_t VRBodyWireSize=108;
constexpr float VRBodyAxisScale=8192.f;
bool G_VRDecodeBodyPose(uint8_t const *bytes, size_t size, VRBodyPose &pose);
void G_VREncodeBodyPose(VRBodyPose const &pose, uint8_t *bytes);
// XR peers publish their pose each frame; the network sends each new one once.
void G_VRPublishBodyPose(VRBodyPose const &pose);
bool G_VRTakeBodyPose(uint8_t *bytes);
// Received poses (newest sequence wins), and the latest one no older than maxAge seconds.
void G_VRStoreBodyPose(int player, VRBodyPose const &pose);
bool G_VRGetBodyPose(int player, VRBodyPose &pose, double maxAge);
void G_VRResetBodyPoses();
