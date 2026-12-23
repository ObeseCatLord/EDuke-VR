// SPDX-License-Identifier: GPL-2.0-only
// Copyright (C) 2026 EDuke32 VR contributors
#ifdef USE_OPENXR
#include "duke3d.h"
#include "sdlayer.h"
#include "voice.h"
#include "vr.h"
#include "vrshoot.h"
#include "vrfat.h"
#include "network.h"
#include "menus.h"
#include "anim.h"
#include "savegame.h"
#include "mdsprite.h"
#include "modswitch.h"
#include "colmatch.h"
#include "../../vr/eduke_xr.h"
#include "../../vr/steamvr_keyboard.h"
#include <algorithm>
#include <chrono>
#include <thread>
#include <cfloat>
#include <atomic>
#include <csignal>
#include <ctime>
#ifndef _WIN32
# include <dlfcn.h>
# include <execinfo.h>
# include <sys/syscall.h>
# include <unistd.h>
#endif
#include <array>
#include <cmath>
#include <cstdlib>
#include <vector>
#ifdef __linux__
#include <cerrno>
#include <cstdarg>
#include <fcntl.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif

// VR settings (cvars; vr.h).
int32_t vr_monke=0, vr_steamvr_keyboard=1, vr_wristmap=0, vr_hudmode=0, vr_models=1, vr_laser=0, vr_fullbody=1, vr_lefttrigger=0, vr_stickclick=0, vr_stickdown=0, vr_ptt_button=0, vr_twohand=1, vr_ads=1, vr_physicalcrouch=1, vr_menupointer=1, vr_usedot=1, vr_ptt_radio=1, vr_voxeldistance=24, vr_audiomix=0, vr_fatsprites=1, vr_fatwidth=100;
int32_t vr_foveation=1, vr_foveation_level=1, vr_foveation_method=0;   // foveation off by default
int32_t vr_lefthanded=0;
int32_t vr_akimbo=1;  // 1 Both hands (a weapon with a gun in each hand: each gun in its own hand, docs/vr/AKIMBO.md), 0 the weapon hand
int32_t vr_melee=1;   // 1 Swing (immersive melee and throws), 0 Button (the trigger, as before)
int32_t vr_fanning=1; // revolver fanning (docs/vr/FANNING.md): 1 the game's own fan by hand, 2 one shot per sweep, 0 buttons only

// Engine-private depth-clear latch for Polymost room passes.
extern int32_t yax_polymostclearzbuffer;

static bool xrMonkeReset;   // set by a teleport: monke movement drops its hand anchors

namespace
{
constexpr float Pi = 3.14159265358979323846f;
// RazeXR's 24 world units/metre; Build horizontal and Z scales are 16 and 256.
// Build units per metre of Duke's world (his body, speeds, distances), and per metre of this
// player's tracked space: the world scale puts every player's eyes at Duke's, so a
// tall and a short player see the same world from his height.
constexpr float DukeUnitsPerMetre = 384.f, DukeZUnitsPerMetre = 6144.f;
static float UnitsPerMetre = DukeUnitsPerMetre, ZUnitsPerMetre = DukeZUnitsPerMetre;
struct Camera
{
    vec3_t pos;
    fix16_t angle, horizon;
    int16_t sector;
    float roll;
};
Camera camera()
{
    return {CAMERA(pos), CAMERA(q16ang), CAMERA(q16horiz), CAMERA(sect), gtang};
}
void install(Camera const &c)
{
    CAMERA(pos) = c.pos;
    CAMERA(q16ang) = c.angle;
    CAMERA(q16horiz) = c.horizon;
    CAMERA(sect) = c.sector;
    gtang = c.roll;
}
XrQuaternionf multiply(XrQuaternionf a, XrQuaternionf b)
{
    return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,
            a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,
            a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,
            a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};
}
XrVector3f rotate(XrQuaternionf q, XrVector3f v)
{
    auto r = multiply(multiply(q, {v.x,v.y,v.z,0}), {-q.x,-q.y,-q.z,q.w});
    return {r.x,r.y,r.z};
}
float dot(XrVector3f a, XrVector3f b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
XrVector3f cross(XrVector3f a, XrVector3f b)
{
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
// Polymost visibility works in a yaw-relative projection and can only see the
// half-space in front of its yaw. A steeply pitched eye whose frustum crosses
// that plane is drawn as two passes of the same physical camera: the front
// pass, and a back pass expressed with yaw+pi, pitch pi-p and roll+pi.
struct EyePass
{
    Camera camera;
    std::vector<tspritetype> sprites;
    std::vector<int16_t> walls;
};
struct Eye
{
    Camera camera; // Front pass, also the eye's model/crosshair camera.
    float left, right, down, up, cover;
    bool split=false;
    float upSin=0.f, upCos=1.f;
    std::array<EyePass,2> passes;
    std::array<uint8_t, sizeof(gotsector)> sectors;
    unsigned passCount() const { return split ? 2 : 1; }
};
// View directions this close to the split plane (in Polymost's focal-length
// units) are left to the other pass; much tighter than the native SCISDIST.
constexpr float SplitViewportClip=1.f/256.f;
// Wall near plane for split passes, in Build units (native SCISDIST is 1).
// Measured: 1 leaves a 1-2px seam, 1/4 and below 1/32 show precision holes.
constexpr float SplitNearClip=1.f/16.f;
static std::array<uint8_t, MAXTSPRITES> membership;
static bool animating, generationSaturated;
static uint64_t worldFrames, worldMultiviewFrames, worldOracleFrames;
static uint64_t worldMaskMultiviewFrames, worldMaskOracleFrames, worldFullMultiviewFrames;
static uint64_t worldModelOracleFrames, worldModelMultiviewFrames;
static eduke_xr::Runtime *previousRuntime;
static uint64_t worldGeneration;
static eduke_xr::Runtime *pendingRuntime, *inputRuntime;
static eduke_xr::Runtime::Frame pendingFrame;
static uint64_t pendingGeneration, inputGeneration;
static bool aaWeaponFamily(XRWeaponFamily family)
{
    return family==XRWeaponFamily::AAPistol || family==XRWeaponFamily::AARpg;
}
// HUD-tile model map (EDUKE32_XR_HUD_MODEL_MAP: "hudTile modelTile" lines).
// The weapon tiles a frame draws pick the held model for the next frame; the
// choice sticks through animation tiles until the selected weapon changes.
static std::vector<int32_t> hudModelMap; // indexed by HUD tile, -1 = none
// Alien Armageddon (its compatibility CON defines the playable-character gamevar).
static bool aaGame()
{
    return hash_find(&h_gamevars,"pchar")>=0;
}

static FILE *openPackFile(char const *name);

// Games built on EDuke32 that are not Duke (Ion Fury, Demon Throne, AMC Squad): no Duke flag; or a total conversion
// that runs on Duke's own GRP with its own art and weapons (g_dukeConversion: Serious Sam TC).
static bool totalConversion() { return !(g_gameType & GAMEFLAG_DUKE) || g_dukeConversion; }
// Another game built on EDuke32 proper (Ion Fury, A.W.O.L., Demon Throne, AMC Squad), never a Duke add-on such as
// Alien Armageddon (which may run without the Duke flag): its slot 0 is its own weapon and its 2D weapon sprites
// draw its characters' arms.
static bool otherGame() { return totalConversion() && !aaGame(); }
struct VRGameProfile;
static VRGameProfile const &gameProfile();
static bool autoAdsActive;   // an eye is at the held weapon's sights (updateAutoAds)
static bool adsButtonDown;   // the aim-down-sights button is held (vr_ads 0's way to aim)
// The weapon and gadget wheels follow a VR game profile when the game has one (a total conversion,
// or a Duke mod such as Alien Armageddon with more weapons than slots), else Duke's own weapons.
static bool profileWheel();

// VR game profile (vrgame.txt on the search path, from package/vr/games/<game>/): a total
// conversion's weapons and usable items for the weapon and gadget wheels, as its own scripts
// define them. Lines (# comments):
//   weapon N ICON [key K] [noammo] [when VAR VALUE]
//                                    weapon slot N (curr_weapon), drawn with tile ICON (a number
//                                    or a CON define such as I_LOVERBOY); selected with weapon
//                                    key K (default N+1); noammo: always selectable (melee);
//                                    when: only while gamevar VAR is VALUE (a game with several
//                                    characters, each its own arsenal)
//                                    [is VAR VALUE] [owned VAR MASK] [ammo VAR MAX]
//                                    for mods with more weapons than slots (several share one):
//                                    [isbits VAR MASK] like is, while VAR & MASK == MASK
//                                    [isclear VAR MASK] like is, while VAR & MASK == 0
//                                    is: this one is in hand while gamevar VAR is VALUE (the key is
//                                    pressed until it is); owned: carried while VAR & MASK; ammo:
//                                    its rounds are in VAR (full ring at MAX). Up to 24 entries.
//                                    ICON may also be array:NAME or array:NAME[INDEX]: the tile is read
//                                    at draw time from the CON gamearray NAME (element INDEX, default
//                                    the weapon slot N), for a game that sets its icons per loadout
//                                    (AMC Squad: array:WEAPON_TILE). If the array, the element or the
//                                    tile is invalid (0 or out of range) the static tile from
//                                    [fallback ICON] is used, else the slot shows its key number.
//                                    Up to 256 weapon lines are read (all characters), 24 per wheel.
//   gadget ITEM ICON FUNCTION FULL   inventory slot ITEM (GET_*), its icon, the game function that
//                                    uses it (e.g. MedKit) and the amount shown as a full ring.
//                                    ITEM may also be var:NAME, a gamevar holding the carried amount
//                                    (per player) for a game that keeps its items in CON variables:
//                                    carried while it is above 0, the ring is NAME / FULL.
//   bind CONTROL GAMEFUNC            a controller control presses the stock game function GAMEFUNC
//                                    (its stock name, e.g. Look_Up, whatever the game renamed it to)
//                                    while held, instead of its default function (nothing else is
//                                    pressed for it). CONTROL: right_grip (also replaces run / always
//                                    run: Run is never pressed), left_trigger, right_stickclick,
//                                    left_grip, right_primary (A), right_secondary (B), left_primary (X),
//                                    left_secondary (Y). The menu cursor and push-to-talk keep priority.
//   crosshair TILE [TILE...] [scale N]  (scale: replayed N times bigger, 0.25..8)
//                                    the game draws its own reticle with rotatesprite (A.W.O.L.: two marks
//                                    of tile 5627 that spread apart, in EVENT_DISPLAYWEAPON). TILE is a
//                                    number or a CON define. In the headset every rotatesprite of these
//                                    tiles drawn while the frame's 2D HUD is built (EVENT_DISPLAYWEAPON,
//                                    EVENT_DISPLAYREST, ...) is held back and drawn instead in the VR
//                                    crosshair segment, on the surface the aiming hand points at, keeping
//                                    its offset from the logical screen centre (so marks that spread
//                                    still spread around the aim point). The segment is anchored at that
//                                    centre, not at the centre of what was drawn. Without the line the
//                                    game's own reticle draws exactly as before.
//   wristhud rest Y                  the game draws its HUD in EVENT_DISPLAYREST: what it draws below
//                                    Y (a screen fraction) goes onto the wrists, the rest stays in front
//                                    [unless VAR [is V | not V | below V | above V]]...: while the
//                                    gamevar VAR is non-zero (or is V, is not V, is below V, is above V)
//                                    nothing is captured, so a full-screen terminal or menu the game
//                                    puts up in that event stays whole in front
//   cursor XVAR YVAR [pixels] when VAR [is V | not V | below V | above V | between A B] [when VAR ...]
//                                    the game draws its own full-screen UIs with its own cursor, kept in
//                                    the two gamevars XVAR, YVAR (16.16 fixed, 320x200 screen space;
//                                    `pixels`: whole 320x200 pixels). While any `when` holds (as for
//                                    `unless`) and no native menu is up, the menu laser (the pointing
//                                    hand's beam) shows on the UI panel and, while the beam moves over
//                                    it, sets XVAR/YVAR to the point under it; the right stick moves the
//                                    cursor too. Turning and look input are zeroed meanwhile (the game's
//                                    script adds them to the cursor), and the trigger is Fire (the click)
//                                    and never a hand shot.
//   list UP DOWN SELECT when VAR [is V | ...] [when VAR ...]
//                                    the game draws a full-screen LIST it walks with keys (Serious Sam TC's NETRICSA:
//                                    one entry highlighted, moved by Move_Forward / Move_Backward, chosen with Open).
//                                    While any `when` holds (and no native menu is up) the menu laser shows on the UI
//                                    panel; moving the beam up or down over it by a step (6% of the panel's height)
//                                    presses UP or DOWN once (stock function names), as does a left-stick flick, and the
//                                    trigger presses SELECT instead of firing. Turning and look input are zeroed meanwhile
//                                    (the game reads look changes as list moves). The first line whose gates hold is used.
//   list var VAR MIN MAX SELECT when ...
//                                    the same for a choice the game keeps in gamevar VAR (Serious Sam TC's avatar choice:
//                                    its keys 1-6 only set NETTIEAVATARTYPE): a step down adds one, up takes one (MIN..MAX).
//   weaponcard opaque                the 2D weapon card in the hand (a weapon without a model) is cropped to the opaque
//                                    pixels of the game's HUD sprites (ART), centred over the hand, instead of the
//                                    sprites' whole rectangles (Serious Sam TC draws its guns in a corner of 1024-px tiles).
//   casing TILE [TILE...]           projectiles the game's scripts shoot from the player as spent shell casings
//                                    (Ion Fury: A_SHELL1): a fresh one of the local player leaves the held
//                                    model's ejection port (tag_casing), as Duke's casings do.
//   screen when VAR [is V | ...] [when VAR ...]
//                                    other full-screen screens the game draws over play without a
//                                    cursor (a title, a cutscene card): while any `when` holds they float
//                                    in front like the menus instead of following the head. Screens named
//                                    by `wristhud ... unless` and `cursor ... when` float as well.
//   melee SLOT KIND [option...]      immersive melee (VR Setup > Melee: Swing, vr_melee 1) for weapon slot SLOT
//                                    (curr_weapon; `any`: every slot, with `userdata MASK`: every weapon whose
//                                    Shoots is a custom projectile with those PROJ_USERDATA bits, AMC's melee flag). KIND: swing (swing the hand to attack), kick (a foot weapon:
//                                    the trigger as before), saw (a chainsaw: the trigger as before), charge (the
//                                    trigger is held as Fire to charge and its release throws from the hand: the
//                                    projectile the game then shoots leaves along the hand's release velocity),
//                                    bow (with `hand off`: the off hand holds the bow in either melee mode; in Swing
//                                    mode the main hand takes the string, pulls it back, which holds Fire, and lets go).
//                                    Options: when VAR V / not VAR V / above VAR V / below VAR V (gamevar
//                                    conditions, all must hold; the first line that holds is used);
//                                    input FUNC (what a swing presses, default Fire; stock function name);
//                                    trigger FUNC (the trigger holds FUNC while this weapon is held, e.g. Alt_Fire);
//                                    hand off (the off hand swings and holds the weapon); hit N / cycle N (game
//                                    tics to the hit and per swing when the script, not the weapon's FireDelay /
//                                    TotalTime, times it); length M (metres of the striking weapon without a model);
//                                    block FUNC [hand other] (a raised guard holds FUNC; `hand other`: the other
//                                    hand is the shield); parry FUNC (a quick raise into the guard presses FUNC once);
//                                    throwkey FUNC (the trigger: hold, swing, release presses FUNC, a thrown item the
//                                    game shoots some tics later, and the shot leaves along the hand's release).
//                                    Without melee lines: slot 0 (KNEE) is a kick.
//   gadget ... throw                 the gadget is a grenade: picking it arms a throw; the weapon hand's trigger then
//                                    (hold, swing, release) presses its FUNCTION and the projectile leaves the hand.
//   akimbo SLOT RULE... [option...]  weapon slot SLOT (curr_weapon) is a gun in each hand (VR Setup > Akimbo guns, vr_akimbo
//                                    1, docs/vr/AKIMBO.md): the off hand holds the second gun and each gun's shots leave
//                                    from its own hand. RULE says which shots are the LEFT gun's (several may be given):
//                                    burst (the odd shots of a native ShotsPerBurst burst), script (the weapon's own
//                                    projectile shot by the game's script, CON shoot), var VAR V (while gamevar VAR is V). Options: when/not/above/below VAR V,
//                                    bits VAR MASK (VAR & MASK == MASK), clear VAR MASK (VAR & MASK == 0), array NAME INDEX
//                                    MASK (gamearray element & MASK == MASK): all must hold, the first line that holds is
//                                    used; pair TILE... (last on the line: HUD tiles that show both guns in one image: cut
//                                    between the guns in sprite mode); sync (the rule is sent to the game even while the
//                                    conditions fail here: in multiplayer the state may live only on the server, which
//                                    then still fires each gun from its hand; the off hand shows the gun only while they
//                                    hold here); trigger FUNC (the left trigger presses FUNC, for a
//                                    game whose left gun has its own key; default Fire: either trigger fires the pair).
//                                    Duke's Devastator is ONE weapon with two pods held in both hands: never akimbo.
//   fan SLOT [option...]             weapon slot SLOT is a revolver fanned by the off hand (VR Setup > Revolver fanning,
//                                    vr_fanning 1, docs/vr/FANNING.md): the off hand brought above the gun's hammer and swept
//                                    DOWN across it presses FUNC once in the game (G_VRMeleePressInput: when the weapon is
//                                    ready, so repeated sweeps fan at the game's own rate). The hammer is the held model's
//                                    tag_hammer, else the rear-top of its frame, else a box above and behind the grip.
//                                    Options: input FUNC (default Fire); speed M (downward hand speed relative to the gun, m/s,
//                                    default 0.7); when/not/above/below VAR V (gamevar conditions, all must hold).
//                                    The game's own fan (vr_fanning 1; without these, or with vr_fanning 2, a sweep presses
//                                    `input` once): hold FUNC (held while the off hand is above the hammer, let go on the
//                                    sweep); state VAR lock N (the fan's state gamevar; above N targets lock along the gun);
//                                    targets ARRAY (its lock list, -1 = empty slot).
// Read on first use, after the game's scripts are compiled (their defines name the tiles).
struct VRGameProfile
{
    struct Weapon { int weapon, tile, key; bool noAmmo, isBits, isClear; int var, value, isVar, isValue, ownVar, ownMask, ammoVar, ammoMax;
                    int tileArray, tileIndex, fallbackTile; char label[16]{}; };   // icon from gamearray tileArray[tileIndex] (-1: static tile)
    struct RestGate { int var, value; int mode; int value2=0; };   // mode 0: var != 0, 1: ==, 2: !=, 3: < value, 4: > value, 5: value..value2

    struct Gadget { int item, tile, function, full; int var=-1; bool action=false; char label[20]{}; int select=-1; bool throwArm=false; };
    enum MeleeKind { MeleeSwing, MeleeKick, MeleeSaw, MeleeCharge, MeleeBow };
    static constexpr int MeleeOffHandSlot=-2;   // melee offhand ...: the off hand's own melee, whatever weapon is held
    struct Melee
    {
        int weapon=-1, kind=MeleeSwing;
        struct Cond { int var, value; int mode; };   // 0 is, 1 not, 2 above, 3 below
        std::vector<Cond> conds;
        int input=gamefunc_Fire, trigger=-1, block=-1, parry=-1, throwKey=-1;
        bool offHand=false, blockOther=false;
        int hitTics=0, cycleTics=0;
        float length=0.f;
        int userdata=0;   // userdata MASK: the weapon's Shoots is a custom projectile with these PROJ_USERDATA bits
        int throwActor=-1, throwHold=-1;   // throwactor TILE [hold FUNC]: the trigger throws the weapon as that actor
        // fist: no held object, the character's own VR hand is the weapon (closed into a fist while the slot is out; the
        // hit volume is the fist, `length` long, out to the game's reach). hide TILES: the game's 2D art of it (not drawn).
        bool fist=false;
        std::vector<int> hideTiles;
    };
    // shield block FUNC [hand off|weapon] [weapons N,N...] [when|not|above|below VAR V] [hide TILES] [actor TILE]
    // [sounds S,S...]: a shield worn on that hand (the pack's shield model, rig line `shieldmodel TILE`) while the
    // conditions hold; raised into the guard zone (meleeGuardZone, its face towards the front) it holds FUNC (Swing
    // mode). hide: the game's 2D shield (dropped while the model is drawn); actor: the game's blocking actor, turned
    // towards where the shield faces; sounds: the game's blocked-hit sounds (a haptic on the shield hand).
    struct Shield
    {
        bool present=false;
        int block=-1;
        bool weaponHand=false;
        std::vector<int> weapons;
        std::vector<Melee::Cond> conds;
        std::vector<int> hideTiles, sounds;
        int actor=-1;
        int stateVar=-1;   // state VAR: the game's shield gamevar; a block sound counts only while it is above 0
    } shield;
    std::vector<int> kickTiles;        // kicktiles TILES: the game's own 2D kick art, dropped while the 3D boot is drawn
    struct Akimbo
    {
        int weapon=-1; uint8_t rules=0; int var=-1, value=0;
        int trigger=gamefunc_Fire;   // trigger FUNC: what the left trigger presses (a game whose left gun has its own key)
        bool sync=false;             // sync: the rule is sent even when the conditions fail here (state kept only on a server)
        bool triggerSet=false;       // trigger FUNC was given
        struct Cond { int var, value, mode, index; };   // mode 0 is, 1 not, 2 above, 3 below, 4 bits, 5 clear, 6 array bits (var = array)
        std::vector<Cond> conds;
        std::vector<int> pairTiles;
    };
    std::vector<Akimbo> akimbo;
    struct Fan
    {
        int weapon=-1, input=gamefunc_Fire;
        float speed=.7f;   // downward speed of the off hand relative to the gun, m/s
        std::vector<Melee::Cond> conds;
        // The game's own fan (vr_fanning 1): `hold FUNC` held while the off hand is above the hammer, let go on the sweep;
        // `state VAR lock N`: the game's fan state gamevar and its value above which targets lock; `targets ARRAY`: its
        // lock list (entries other than -1 are locks; the client only uses it for the haptic and to let go when empty).
        int hold=-1, stateVar=-1, lock=0, targets=-1;
    };
    std::vector<Fan> fans;
    std::vector<Melee> melee;   // select: inven_icon set before the press   // var >= 0: the carried amount is that gamevar; action: always there, presses `function`
    enum { BindRightGrip, BindLeftTrigger, BindRightStickClick, BindLeftGrip, BindRightPrimary, BindRightSecondary,
           BindLeftPrimary, BindLeftSecondary, BindRightStickUp, BindCount };
    float scopeMagnification=2.7f;                   // scope MAGNIFICATION: picture-in-picture scopes of this game
    int adsFunction=-1;                              // ads GAMEFUNC [VAR]: the game's aim-down-sights function
    char adsState[32]={};                            // ... and the gamevar that says the mode is on (a game whose function toggles)
    int binds[BindCount]={-1,-1,-1,-1,-1,-1,-1,-1,-1};   // bind CONTROL GAMEFUNC: -1 keeps the control's default function
    std::vector<Weapon> weapons;
    std::vector<Gadget> gadgets;
    std::vector<RestGate> restGates;   // wristhud rest ... unless: any one true skips the capture
    int cursorX=-1, cursorY=-1;        // cursor XVAR YVAR when ...: the game's own UI cursor gamevars
    std::vector<RestGate> cursorGates; // any one true: the cursor UI is up
    bool cursorPixels=false;           // cursor ... pixels: XVAR/YVAR are whole 320x200 pixels, not 16.16
    // list UP DOWN SELECT when ... / list var VAR MIN MAX SELECT when ...: a key-driven full-screen list
    struct List { int up=-1, down=-1, select=-1, var=-1, min=0, max=0; std::vector<RestGate> gates; };
    std::vector<List> lists;
    std::vector<RestGate> screenGates; // screen when ...: any one true: a full-screen screen is up
    bool cardOpaque=false;     // weaponcard opaque: the 2D weapon card is cropped to the sprites' opaque pixels
    float restWristBand=0.f;   // wristhud rest Y: EVENT_DISPLAYREST sprites below Y (screen fraction) go to the wrists
    std::vector<int> crosshairTiles;   // crosshair TILE...: reticle ART the game draws itself, replayed at the aim point
    std::vector<int> casingTiles;      // casing TILE...: shell casings the game's scripts shoot from the player
    float crosshairScale=1.f;          // crosshair ... scale N: replayed bigger by N about the screen centre
    bool present=false;
};

static bool gateHolds(VRGameProfile::RestGate const &gate, int spriteNum, int playerNum)
{
    int const value=Gv_GetVar(gate.var,spriteNum,playerNum);
    switch (gate.mode)
    {
        case 1: return value==gate.value;
        case 2: return value!=gate.value;
        case 3: return value<gate.value;
        case 4: return value>gate.value;
        case 5: return value>=gate.value && value<=gate.value2;
        case 6: return (value&gate.value)==gate.value;
        default: return value!=0;
    }
}

static int profileValue(char const *token)
{
    if (!token) return -1;
    char *end=nullptr;
    long const number=std::strtol(token,&end,0);
    if (end && end!=token && !*end) return int(number);
    int const label=hash_find(&h_labels,token);
    return label>=0 && (labeltype[label] & LABEL_DEFINE) ? labelcode[label] : -1;
}

// A list token "A,B,C-D" (numbers or defines; C-D a range of numbers) appended to out.
static bool profileList(char const *token, std::vector<int> &out, int limit=MAXTILES)
{
    if (!token) return false;
    std::string const all=token;
    size_t at=0;
    bool good=true;
    while (at<=all.size())
    {
        size_t const comma=all.find(',',at);
        std::string const item=all.substr(at,comma==std::string::npos ? std::string::npos : comma-at);
        size_t const dash=item.find('-',1);
        if (dash!=std::string::npos && dash>0)
        {
            int const a=profileValue(item.substr(0,dash).c_str()), b=profileValue(item.substr(dash+1).c_str());
            if (a<0 || b<a || b>=limit || b-a>256) good=false;
            else for (int v=a;v<=b;++v) out.push_back(v);
        }
        else
        {
            int const v=profileValue(item.c_str());
            if ((unsigned)v>=unsigned(limit)) good=false; else out.push_back(v);
        }
        if (comma==std::string::npos) break;
        at=comma+1;
    }
    return good;
}

// A game function by its stock name (Look_Up ...), also after the game renamed it with definegamefuncname
// or removed it: the name table the engine was built with, not the live (renamed) one.
static int stockGameFunction(char const *name)
{
    if (!name) return -1;
    size_t const prefix=std::strlen("gamefunc_");
    for (int i=0;i<NUMGAMEFUNCTIONS;++i)
        if (!Bstrcasecmp(gamefunc_symbol_names[i]+prefix,name)) return i;
    // The inventory functions are Item_1..Item_5 in that table: also take their stock key names (and Quick_Kick).
    static struct { char const *name; int function; } const items[]={{"Holo_Duke",gamefunc_Holo_Duke},{"Jetpack",gamefunc_Jetpack},
        {"NightVision",gamefunc_NightVision},{"MedKit",gamefunc_MedKit},{"Steroids",gamefunc_Steroids},
        {"Quick_Kick",gamefunc_Quick_Kick}};   // its symbol in that table is gamefunc_Melee
    for (auto const &item:items)
        if (!Bstrcasecmp(item.name,name)) return item.function;
    return -1;
}

static VRGameProfile const &gameProfile()
{
    static VRGameProfile profile;
    static bool loaded;
    if (loaded) return profile;
    loaded=true;
    FILE *file=openPackFile("vrgame.txt");
    if (!file) return profile;
    profile.present=true;
    char line[512];
    while (std::fgets(line,sizeof(line),file))
    {
        if (char *comment=std::strchr(line,'#')) *comment=0;
        char *save=nullptr;
        char const *word=strtok_r(line," \t\r\n",&save);
        if (!word) continue;
        auto next=[&]() { return strtok_r(nullptr," \t\r\n",&save); };
        // KEYWORD VAR [is V | not V | below V | above V] [KEYWORD ...] to the end of the line, into gates
        // (at most 16). Returns whether the word `pixels` was among them (cursor ... pixels).
        auto parseGates=[&](char const *keyword, char const *what, std::vector<VRGameProfile::RestGate> &gates) {
            bool pixels=false;
            char const *token=next();
            while (token)
            {
                if (!Bstrcasecmp(token,"pixels")) pixels=true;
                if (Bstrcasecmp(token,keyword)) { token=next(); continue; }
                char const *var=next();
                int const id=var ? hash_find(&h_gamevars,var) : -1;
                token=next();
                VRGameProfile::RestGate gate{id,0,0};
                static char const *const modes[]={"is","not","below","above","between"};
                for (int m=0;token && m<5;++m)
                    if (!Bstrcasecmp(token,modes[m]))
                    {
                        gate.mode=m+1;
                        gate.value=profileValue(next());
                        if (m==4) gate.value2=profileValue(next());   // between A B (inclusive)
                        token=next();
                        break;
                    }
                if (id>=0 && gates.size()<16) gates.push_back(gate);
                else LOG_F(WARNING,"vrgame.txt: %s %s ignored (unknown gamevar).",what,var ? var : "");
            }
            return pixels;
        };
        if (!Bstrcasecmp(word,"weapon"))
        {
            VRGameProfile::Weapon weapon{profileValue(next()),-1,-1,false,false,false,-1,0,-1,0,-1,0,-1,0,-1,-1,-1};
            bool good=true;
            {
                char const *icon=next();
                if (icon && !Bstrncasecmp(icon,"array:",6))
                {
                    char name[64];
                    char const *source=icon+6;
                    size_t length=std::strcspn(source,"[");
                    if (length>0 && length<sizeof(name))
                    {
                        std::memcpy(name,source,length); name[length]=0;
                        weapon.tileArray=hash_find(&h_arrays,name);
                        if (source[length]=='[') weapon.tileIndex=std::atoi(source+length+1);
                    }
                    if (weapon.tileArray<0) { LOG_F(WARNING,"vrgame.txt: weapon %d: unknown gamearray in %s.",weapon.weapon,icon); good=false; }
                }
                else weapon.tile=profileValue(icon);
            }
            while (char const *option=next())
            {
                if (!Bstrcasecmp(option,"noammo")) weapon.noAmmo=true;
                else if (!Bstrcasecmp(option,"label"))
                {
                    if (auto const label=next()) Bsnprintf(weapon.label,sizeof(weapon.label),"%s",label);
                }
                else if (!Bstrcasecmp(option,"fallback")) weapon.fallbackTile=profileValue(next());
                else if (!Bstrcasecmp(option,"key")) weapon.key=profileValue(next());
                else if (!Bstrcasecmp(option,"is") || !Bstrcasecmp(option,"isbits") || !Bstrcasecmp(option,"isclear") || !Bstrcasecmp(option,"owned") || !Bstrcasecmp(option,"ammo"))
                {
                    char const *var=next();
                    int const id=var ? hash_find(&h_gamevars,var) : -1;
                    int const value=profileValue(next());
                    if (id<0) good=false;
                    else if (!Bstrcasecmp(option,"is")) { weapon.isVar=id; weapon.isValue=value; }
                    else if (!Bstrcasecmp(option,"isbits")) { weapon.isVar=id; weapon.isValue=value; weapon.isBits=true; }
                    else if (!Bstrcasecmp(option,"isclear")) { weapon.isVar=id; weapon.isValue=value; weapon.isClear=true; }
                    else if (!Bstrcasecmp(option,"owned")) { weapon.ownVar=id; weapon.ownMask=value; }
                    else { weapon.ammoVar=id; weapon.ammoMax=value; }
                }
                else if (!Bstrcasecmp(option,"when"))
                {
                    char const *var=next();
                    weapon.var=var ? hash_find(&h_gamevars,var) : -1;
                    weapon.value=profileValue(next());
                    good=good && weapon.var>=0;
                }
            }
            if (!good) { LOG_F(WARNING,"vrgame.txt: weapon %d: unknown gamevar.",weapon.weapon); continue; }
            if (FURY && weapon.weapon==9 && hash_find(&h_gamevars,"akira")<0) continue;
            if (weapon.key<0) weapon.key=weapon.weapon+1;
            if ((unsigned)weapon.weapon<MAX_WEAPONS && (unsigned)weapon.key-1<10u && profile.weapons.size()<256)
                profile.weapons.push_back(weapon);
            else LOG_F(WARNING,"vrgame.txt: weapon line ignored (slot %d, key %d).",weapon.weapon,weapon.key);
        }
        else if (!Bstrcasecmp(word,"wristhud"))
        {
            // wristhud rest Y: a HUD drawn in EVENT_DISPLAYREST, along the screen's bottom from Y
            // (0..1, top down): those sprites become the wrist watches, the rest stays in front.
            char const *event=next(), *band=next();
            if (event && !Bstrcasecmp(event,"rest") && band) profile.restWristBand=float(std::atof(band));
            // [unless VAR [is V | not V]]...: gamevars that say the game is showing a full-screen screen.
            parseGates("unless","wristhud unless",profile.restGates);
        }
        else if (!Bstrcasecmp(word,"crosshair"))
        {
            while (char const *token=next())
            {
                if (!Bstrcasecmp(token,"scale"))
                {
                    // A reticle drawn too small to aim with in a headset: bigger by N (offsets from the centre too).
                    char const *value=next();
                    float const scale=value ? float(std::atof(value)) : 0.f;
                    if (scale>=.25f && scale<=8.f) profile.crosshairScale=scale;
                    else LOG_F(WARNING,"vrgame.txt: crosshair scale %s ignored (0.25 to 8).",value ? value : "");
                    continue;
                }
                int const tile=profileValue(token);
                if ((unsigned)tile<MAXTILES && profile.crosshairTiles.size()<16) profile.crosshairTiles.push_back(tile);
                else LOG_F(WARNING,"vrgame.txt: crosshair %s ignored (unknown tile).",token);
            }
        }
        else if (!Bstrcasecmp(word,"casing"))
        {
            // casing TILE...: the projectile(s) the game's scripts shoot from the player as ejected shell casings
            // (Ion Fury: A_SHELL1). Drawn from the held model's ejection port (tag_casing) like Duke's.
            while (char const *token=next())
            {
                int const tile=profileValue(token);
                if ((unsigned)tile<MAXTILES && profile.casingTiles.size()<8) profile.casingTiles.push_back(tile);
                else LOG_F(WARNING,"vrgame.txt: casing %s ignored (unknown tile).",token);
            }
        }
        else if (!Bstrcasecmp(word,"screen"))
        {
            // screen when VAR [is V | not V | below V | above V] [when ...]: full-screen screens without a cursor.
            if (parseGates("when","screen when",profile.screenGates) || profile.screenGates.empty())
                LOG_F(WARNING,"vrgame.txt: screen line without a usable condition.");
        }
        else if (!Bstrcasecmp(word,"cursor"))
        {
            // cursor XVAR YVAR when VAR [is V | not V] [when VAR ...]
            char const *xName=next(), *yName=next();
            int const xId=xName ? hash_find(&h_gamevars,xName) : -1, yId=yName ? hash_find(&h_gamevars,yName) : -1;
            std::vector<VRGameProfile::RestGate> gates;
            bool const pixels=parseGates("when","cursor when",gates);
            if (xId>=0 && yId>=0 && !gates.empty())
            {
                profile.cursorX=xId; profile.cursorY=yId; profile.cursorPixels=pixels;
                profile.cursorGates.insert(profile.cursorGates.end(),gates.begin(),gates.end());
            }
            else LOG_F(WARNING,"vrgame.txt: cursor line ignored (unknown gamevar or no condition).");
        }
        else if (!Bstrcasecmp(word,"weaponcard"))
        {
            // weaponcard opaque: the 2D weapon card (a weapon without a model) holds only the opaque pixels of the
            // game's HUD sprites, centred over the hand (a game that draws its weapon in a corner of a big
            // transparent canvas); without it the card is the sprites' whole rectangles.
            char const *mode=next();
            if (mode && !Bstrcasecmp(mode,"opaque")) profile.cardOpaque=true;
            else LOG_F(WARNING,"vrgame.txt: weaponcard %s ignored.",mode ? mode : "");
        }
        else if (!Bstrcasecmp(word,"list"))
        {
            // list UP DOWN SELECT when VAR [is V | not V ...] [when VAR ...]
            // list var VAR MIN MAX SELECT when ...
            VRGameProfile::List list;
            char const *first=next();
            bool good=first!=nullptr;
            if (first && !Bstrcasecmp(first,"var"))
            {
                char const *name=next();
                list.var=name ? hash_find(&h_gamevars,name) : -1;
                list.min=profileValue(next()); list.max=profileValue(next());
                good=list.var>=0 && list.max>=list.min;
            }
            else { list.up=stockGameFunction(first); list.down=stockGameFunction(next()); good=list.up>=0 && list.down>=0; }
            list.select=stockGameFunction(next());
            parseGates("when","list when",list.gates);
            if (good && list.select>=0 && !list.gates.empty() && profile.lists.size()<8) profile.lists.push_back(list);
            else LOG_F(WARNING,"vrgame.txt: list line ignored (unknown game function or gamevar, or no condition).");
        }
        else if (!Bstrcasecmp(word,"gadget"))
        {
            char const *itemName=next();
            int item=-1, gadgetVar=-1;
            if (itemName && !Bstrncasecmp(itemName,"var:",4)) gadgetVar=hash_find(&h_gamevars,itemName+4);
            else item=profileValue(itemName);
            int const tile=profileValue(next());
            char const *function=next();
            int const full=profileValue(next());
            // A game may rename its functions (definegamefuncname): the built-in names still work.
            static struct { char const *name; int function; } const builtIn[]={
                {"MedKit",gamefunc_MedKit},{"Steroids",gamefunc_Steroids},{"Holo_Duke",gamefunc_Holo_Duke},
                {"Jetpack",gamefunc_Jetpack},{"NightVision",gamefunc_NightVision},{"Inventory",gamefunc_Inventory}};
            int functionNum=function ? CONFIG_FunctionNameToNum(function) : -1;
            for (auto const &entry:builtIn)
                if (functionNum<0 && function && !Bstrcasecmp(function,entry.name)) functionNum=entry.function;
            if (functionNum<0) functionNum=stockGameFunction(function);
            VRGameProfile::Gadget gadget{item,tile,functionNum,full>0 ? full : 100,gadgetVar};
            // [select N]: the game uses its selected inventory item (inven_icon) on this function: select N first.
            for (char const *w=next();w;w=next())
            {
                if (!Bstrcasecmp(w,"select")) gadget.select=profileValue(next());
                else if (!Bstrcasecmp(w,"throw")) gadget.throwArm=true;
            }
            if (((unsigned)gadget.item<GET_MAX || gadget.var>=0) && gadget.function>=0 && profile.gadgets.size()<12)
                profile.gadgets.push_back(gadget);
            else LOG_F(WARNING,"vrgame.txt: gadget line ignored (item %s).",itemName ? itemName : "");
        }
        else if (!Bstrcasecmp(word,"action"))
        {
            // action FUNCTION ICON LABEL...: a gadget-wheel slice that is always there and presses the game
            // function (by its stock name) when picked; ICON a tile or define, or none (the label is drawn).
            char const *function=next(), *icon=next();
            int const functionNum=stockGameFunction(function);
            VRGameProfile::Gadget gadget{-1,icon && Bstrcasecmp(icon,"none") ? profileValue(icon) : -1,functionNum,1,-1,true};
            std::string label;
            for (char const *w=next();w;w=next()) { if (!label.empty()) label+=' '; label+=w; }
            Bstrncpyz(gadget.label,label.c_str(),sizeof(gadget.label));
            if (functionNum>=0 && profile.gadgets.size()<12) profile.gadgets.push_back(gadget);
            else LOG_F(WARNING,"vrgame.txt: action %s ignored (unknown game function).",function ? function : "");
        }
        else if (!Bstrcasecmp(word,"melee"))
        {
            VRGameProfile::Melee entry;
            char const *slot=next();
            entry.weapon=slot && !Bstrcasecmp(slot,"any") ? MAX_WEAPONS : slot && !Bstrcasecmp(slot,"offhand") ? VRGameProfile::MeleeOffHandSlot : profileValue(slot);
            char const *kind=next();
            static char const *const kinds[]={"swing","kick","saw","charge","bow"};
            entry.kind=-1;
            for (int k=0;kind && k<5;++k) if (!Bstrcasecmp(kind,kinds[k])) entry.kind=k;
            bool good=((unsigned)entry.weapon<=MAX_WEAPONS || entry.weapon==VRGameProfile::MeleeOffHandSlot) && entry.kind>=0;
            while (char const *option=next())
            {
                auto function=[&](int &out) { char const *name=next(); out=stockGameFunction(name);
                                              if (out<0) { LOG_F(WARNING,"vrgame.txt: melee: unknown game function %s.",name ? name : ""); good=false; } };
                if (!Bstrcasecmp(option,"when") || !Bstrcasecmp(option,"not") || !Bstrcasecmp(option,"above") || !Bstrcasecmp(option,"below"))
                {
                    char const *var=next();
                    int const id=var ? hash_find(&h_gamevars,var) : -1;
                    int const value=profileValue(next());
                    int const mode=!Bstrcasecmp(option,"when") ? 0 : !Bstrcasecmp(option,"not") ? 1 : !Bstrcasecmp(option,"above") ? 2 : 3;
                    if (id<0) { LOG_F(WARNING,"vrgame.txt: melee: unknown gamevar %s.",var ? var : ""); good=false; }
                    else entry.conds.push_back({id,value,mode});
                }
                else if (!Bstrcasecmp(option,"input")) function(entry.input);
                else if (!Bstrcasecmp(option,"trigger")) function(entry.trigger);
                else if (!Bstrcasecmp(option,"block")) function(entry.block);
                else if (!Bstrcasecmp(option,"parry")) function(entry.parry);
                else if (!Bstrcasecmp(option,"throwkey")) function(entry.throwKey);
                else if (!Bstrcasecmp(option,"throwactor"))
                {
                    entry.throwActor=profileValue(next());
                    if ((unsigned)entry.throwActor>=MAXTILES) good=false;
                }
                else if (!Bstrcasecmp(option,"hold")) function(entry.throwHold);
                else if (!Bstrcasecmp(option,"hand"))
                {
                    char const *which=next();
                    if (which && !Bstrcasecmp(which,"off")) entry.offHand=true;
                    else if (which && !Bstrcasecmp(which,"other")) entry.blockOther=true;
                    else good=false;
                }
                else if (!Bstrcasecmp(option,"hit")) entry.hitTics=profileValue(next());
                else if (!Bstrcasecmp(option,"userdata")) entry.userdata=profileValue(next());
                else if (!Bstrcasecmp(option,"cycle")) entry.cycleTics=profileValue(next());
                else if (!Bstrcasecmp(option,"length")) { char const *v=next(); entry.length=v ? float(std::atof(v)) : 0.f; }
                else if (!Bstrcasecmp(option,"fist")) entry.fist=true;
                else if (!Bstrcasecmp(option,"hide")) { if (!profileList(next(),entry.hideTiles)) { LOG_F(WARNING,"vrgame.txt: melee: bad hide list."); good=false; } }
                else { LOG_F(WARNING,"vrgame.txt: melee: unknown option %s.",option); good=false; }
            }
            if (good && profile.melee.size()<64) profile.melee.push_back(entry);
            else LOG_F(WARNING,"vrgame.txt: melee line ignored.");
        }
        else if (!Bstrcasecmp(word,"shield"))
        {
            auto &shield=profile.shield;
            shield=VRGameProfile::Shield{};
            bool good=true;
            while (char const *option=next())
            {
                if (!Bstrcasecmp(option,"block")) { char const *name=next(); shield.block=stockGameFunction(name); good=good && shield.block>=0; }
                else if (!Bstrcasecmp(option,"hand"))
                {
                    char const *which=next();
                    if (which && !Bstrcasecmp(which,"weapon")) shield.weaponHand=true;
                    else if (!which || Bstrcasecmp(which,"off")) good=false;
                }
                else if (!Bstrcasecmp(option,"weapons")) good=profileList(next(),shield.weapons,MAX_WEAPONS) && good;
                else if (!Bstrcasecmp(option,"hide")) good=profileList(next(),shield.hideTiles) && good;
                else if (!Bstrcasecmp(option,"sounds")) good=profileList(next(),shield.sounds,1<<16) && good;
                else if (!Bstrcasecmp(option,"actor")) { shield.actor=profileValue(next()); good=good && (unsigned)shield.actor<MAXTILES; }
                else if (!Bstrcasecmp(option,"state")) { char const *var=next(); shield.stateVar=var ? hash_find(&h_gamevars,var) : -1; good=good && shield.stateVar>=0; }
                else if (!Bstrcasecmp(option,"when") || !Bstrcasecmp(option,"not") || !Bstrcasecmp(option,"above") || !Bstrcasecmp(option,"below"))
                {
                    char const *var=next();
                    int const id=var ? hash_find(&h_gamevars,var) : -1;
                    int const value=profileValue(next());
                    int const mode=!Bstrcasecmp(option,"when") ? 0 : !Bstrcasecmp(option,"not") ? 1 : !Bstrcasecmp(option,"above") ? 2 : 3;
                    if (id<0) good=false; else shield.conds.push_back({id,value,mode});
                }
                else { LOG_F(WARNING,"vrgame.txt: shield: unknown option %s.",option); good=false; }
            }
            shield.present=good && shield.block>=0;
            if (!shield.present) LOG_F(WARNING,"vrgame.txt: shield line ignored.");
        }
        else if (!Bstrcasecmp(word,"kicktiles"))
        {
            if (!profileList(next(),profile.kickTiles)) LOG_F(WARNING,"vrgame.txt: kicktiles: bad tile list.");
        }
        else if (!Bstrcasecmp(word,"akimbo"))
        {
            VRGameProfile::Akimbo entry;
            entry.weapon=profileValue(next());
            bool good=(unsigned)entry.weapon<MAX_WEAPONS;
            auto gamevar=[&](int &out) { char const *var=next(); out=var ? hash_find(&h_gamevars,var) : -1;
                                        if (out<0) { LOG_F(WARNING,"vrgame.txt: akimbo: unknown gamevar %s.",var ? var : ""); good=false; } };
            while (char const *option=next())
            {
                if (!Bstrcasecmp(option,"burst")) entry.rules|=VRAkimboBurst;
                else if (!Bstrcasecmp(option,"script")) entry.rules|=VRAkimboScript;
                else if (!Bstrcasecmp(option,"var")) { entry.rules|=VRAkimboVar; gamevar(entry.var); entry.value=profileValue(next()); }
                else if (!Bstrcasecmp(option,"sync")) entry.sync=true;
                else if (!Bstrcasecmp(option,"trigger"))
                {
                    char const *name=next();
                    entry.trigger=stockGameFunction(name);
                    entry.triggerSet=true;
                    if (entry.trigger<0) { LOG_F(WARNING,"vrgame.txt: akimbo: unknown game function %s.",name ? name : ""); good=false; }
                }
                else if (!Bstrcasecmp(option,"pair"))
                {
                    // pair TILE... (last on the line): HUD tiles showing both guns in one image (each also A,B or A-B)
                    while (char const *tile=next())
                        if (!profileList(tile,entry.pairTiles)) { LOG_F(WARNING,"vrgame.txt: akimbo pair: unknown tile %s.",tile); good=false; }
                }
                else
                {
                    static char const *const modes[]={"when","not","above","below","bits","clear","array"};
                    int mode=-1;
                    for (int m=0;m<7;++m) if (!Bstrcasecmp(option,modes[m])) mode=m;
                    if (mode<0) { LOG_F(WARNING,"vrgame.txt: akimbo: unknown option %s.",option); good=false; continue; }
                    VRGameProfile::Akimbo::Cond c{-1,0,mode,0};
                    if (mode==6)
                    {
                        char const *name=next();
                        c.var=name ? hash_find(&h_arrays,name) : -1;
                        if (c.var<0) { LOG_F(WARNING,"vrgame.txt: akimbo: unknown gamearray %s.",name ? name : ""); good=false; }
                        c.index=profileValue(next());
                    }
                    else gamevar(c.var);
                    c.value=profileValue(next());
                    entry.conds.push_back(c);
                }
            }
            if (good && entry.rules && profile.akimbo.size()<64) profile.akimbo.push_back(entry);
            else LOG_F(WARNING,"vrgame.txt: akimbo line ignored.");
        }
        else if (!Bstrcasecmp(word,"fan"))
        {
            // fan SLOT [input FUNC] [speed M] [when|not|above|below VAR V]...
            VRGameProfile::Fan entry;
            entry.weapon=profileValue(next());
            bool good=(unsigned)entry.weapon<MAX_WEAPONS;
            while (char const *option=next())
            {
                if (!Bstrcasecmp(option,"input"))
                {
                    char const *name=next();
                    entry.input=stockGameFunction(name);
                    if (entry.input<0) { LOG_F(WARNING,"vrgame.txt: fan: unknown game function %s.",name ? name : ""); good=false; }
                }
                else if (!Bstrcasecmp(option,"speed")) { char const *v=next(); entry.speed=v ? float(std::atof(v)) : 0.f; good=good && entry.speed>0.f; }
                else if (!Bstrcasecmp(option,"hold"))
                {
                    char const *name=next();
                    entry.hold=stockGameFunction(name);
                    if (entry.hold<0) { LOG_F(WARNING,"vrgame.txt: fan: unknown game function %s.",name ? name : ""); good=false; }
                }
                else if (!Bstrcasecmp(option,"state"))
                {
                    char const *var=next();
                    entry.stateVar=var ? hash_find(&h_gamevars,var) : -1;
                    if (entry.stateVar<0) { LOG_F(WARNING,"vrgame.txt: fan: unknown gamevar %s.",var ? var : ""); good=false; }
                }
                else if (!Bstrcasecmp(option,"lock")) entry.lock=profileValue(next());
                else if (!Bstrcasecmp(option,"targets"))
                {
                    char const *name=next();
                    entry.targets=name ? hash_find(&h_arrays,name) : -1;
                    if (entry.targets<0) { LOG_F(WARNING,"vrgame.txt: fan: unknown gamearray %s.",name ? name : ""); good=false; }
                }
                else if (!Bstrcasecmp(option,"when") || !Bstrcasecmp(option,"not") || !Bstrcasecmp(option,"above") || !Bstrcasecmp(option,"below"))
                {
                    char const *var=next();
                    int const id=var ? hash_find(&h_gamevars,var) : -1;
                    int const value=profileValue(next());
                    int const mode=!Bstrcasecmp(option,"when") ? 0 : !Bstrcasecmp(option,"not") ? 1 : !Bstrcasecmp(option,"above") ? 2 : 3;
                    if (id<0) { LOG_F(WARNING,"vrgame.txt: fan: unknown gamevar %s.",var ? var : ""); good=false; }
                    else entry.conds.push_back({id,value,mode});
                }
                else { LOG_F(WARNING,"vrgame.txt: fan: unknown option %s.",option); good=false; }
            }
            if (good && profile.fans.size()<16) profile.fans.push_back(entry);
            else LOG_F(WARNING,"vrgame.txt: fan line ignored.");
        }
        else if (!Bstrcasecmp(word,"ads"))
        {
            // ads FUNCTION: the game function (stock name) that aims down the sights while held. With vr_ads 1
            // it is held automatically while an eye is at the held weapon's sights.
            profile.adsFunction=stockGameFunction(next());
            if (char const *state=next()) Bstrncpyz(profile.adsState,state,sizeof(profile.adsState));
            if (profile.adsFunction<0) LOG_F(WARNING,"vrgame.txt: ads ignored (unknown game function).");
        }
        else if (!Bstrcasecmp(word,"scope"))
        {
            // scope MAGNIFICATION: how much the scopes of this game's weapons magnify (models with tag_scope).
            char const *value=next();
            float const m=value ? float(std::atof(value)) : 0.f;
            if (m>=1.f && m<=24.f) profile.scopeMagnification=m;
            else LOG_F(WARNING,"vrgame.txt: scope ignored (magnification 1-24).");
        }
        else if (!Bstrcasecmp(word,"bind"))
        {
            static char const *const controls[VRGameProfile::BindCount]={
                "right_grip","left_trigger","right_stickclick","left_grip","right_primary","right_secondary","left_primary","left_secondary",
                "right_stickup"};
            char const *control=next(), *function=next();
            int index=-1;
            for (int i=0;i<VRGameProfile::BindCount && control;++i)
                if (!Bstrcasecmp(control,controls[i])) index=i;
            int const functionNum=stockGameFunction(function);
            if (index>=0 && functionNum>=0) profile.binds[index]=functionNum;
            else LOG_F(WARNING,"vrgame.txt: bind %s %s ignored (unknown control or game function).",control ? control : "",function ? function : "");
        }
    }
    std::fclose(file);
    LOG_F(INFO,"VR game profile: %d weapons, %d gadgets, %d melee, %d akimbo.",int(profile.weapons.size()),int(profile.gadgets.size()),
          int(profile.melee.size()),int(profile.akimbo.size()));
    if (!profile.crosshairTiles.empty())
    {
        LOG_F(INFO,"VR game profile: %d crosshair tile(s) drawn at the aim point.",int(profile.crosshairTiles.size()));
        polymost_xrRotateSpriteFilter=G_XRProfileCrosshairFilter;
    }
    if (profile.shield.present)
        LOG_F(INFO,"VR game profile: shield (block function %d, %d weapon(s), actor %d, %d sound(s)); %d kick tile(s).",profile.shield.block,
              int(profile.shield.weapons.size()),profile.shield.actor,int(profile.shield.sounds.size()),int(profile.kickTiles.size()));
    return profile;
}

static bool profileWheel() { return totalConversion() || !gameProfile().weapons.empty(); }

// A model pack file, read like any mod's file: through the game filesystem (the loaded pack folder
// or zip), or an absolute path as given (developer overrides). The caller fcloses it.
static FILE *openPackFile(char const *name)
{
    if (!name || !*name) return nullptr;
    if (name[0]=='/')
        if (FILE *file=std::fopen(name,"r")) return file;
    buildvfs_kfd const fd=kopen4load(name,0);
    if (fd==buildvfs_kfd_invalid) return nullptr;
    FILE *file=std::tmpfile();
    int32_t const length=kfilelength(fd);
    if (file && length>0)
    {
        std::vector<char> data(length);
        if (kread(fd,data.data(),length)==length) std::fwrite(data.data(),1,length,file);
        std::rewind(file);
    }
    kclose(fd);
    return file;
}

static int32_t hudPredictedModel=-1, hudPredictedWeapon=-1, hudObservedModel=-1;
static bool hudSegmentObserved;
// HUD-frame-driven animation: a map line may name the model frame its HUD tile shows ("5153 30101 fire_02"),
// so a held model follows the weapon's own HUD sprite frames (slide, pump, reload...) whatever counter the
// game's scripts keep. -1 = the counter-keyed frames.
static std::vector<std::string> hudFrameNames;
static std::vector<int16_t> hudModelFrame;   // indexed by HUD tile: index into hudFrameNames or -1
// Some AMC loadouts share a draw state but have different models and poses.
static std::vector<int32_t> pickupModelMap;
static constexpr int PickupCounterFrame=-2;
static int hudObservedFrame=-1, hudPredictedFrame=-1;
// The local player's last shot (any projectile but the foot): a held model whose game draws the shot on its idle
// HUD tile shows its shot frame from it.
static struct { double at=-1.; int weapon=-1; uint32_t count=0; } handFlashes[2];
static bool shotFlashFresh(bool offHand)
{
    auto const &shotFlash=handFlashes[offHand];
    auto const p=g_player[myconnectindex].ps;
    double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
    return p && shotFlash.weapon==p->curr_weapon && shotFlash.at>=0. && now-shotFlash.at<2./30.+.01;
}
// The mirror bit (RS_YFLIP) of the segment's first mapped tile: a gun drawn mirrored after it is a second gun
// (Ion Fury's second Penetrator), which has no model of its own: it stays the game's 2D art. -1: none yet.
static int hudPrimaryFlip=-1;
static bool loadHudModelMap()
{
    static bool loaded;
    if (!loaded)
    {
        loaded=true;
        if (g_vrPackSuppressed) return false;   // another game without its overlay in the pack
        auto path=sdlayer_xr_option("EDUKE32_XR_HUD_MODEL_MAP");
        if (!path && aaGame()) path="vrpack/hud-model-map-aa.txt";
        // Any other game: the map its model overlay brings (a pack's add-on / game overlay).
        if (!path && testkopen("vrpack/hud-model-map.txt",0)) path="vrpack/hud-model-map.txt";
        if (path)
            if (FILE *file=openPackFile(path))
            {
                hudModelMap.assign(MAXTILES,-1);
                hudModelFrame.assign(MAXTILES,-1);
                char line[128];
                while (std::fgets(line,sizeof(line),file))
                {
                    int hud, model; char frame[32]="";
                    if (std::sscanf(line,"pickup %d %d",&hud,&model)==2)
                    {
                        model=XRTileFromFile(model);
                        if (unsigned(hud)>=MAXTILES || unsigned(model)>=MAXTILES) continue;
                        if (pickupModelMap.empty())
                            pickupModelMap.assign(MAXTILES,-1);
                        pickupModelMap[hud]=model;
                        continue;
                    }
                    if (std::sscanf(line,"%d %d %31s",&hud,&model,frame)<2) continue;
                    model=XRTileFromFile(model);
                    if ((unsigned)hud>=MAXTILES || (unsigned)model>=MAXTILES || hudModelMap[hud]>=0) continue;
                    hudModelMap[hud]=model;
                    if (frame[0] && frame[0]!='#')
                    {
                        auto found=std::find(hudFrameNames.begin(),hudFrameNames.end(),frame);
                        hudModelFrame[hud]=int16_t(found-hudFrameNames.begin());
                        if (found==hudFrameNames.end()) hudFrameNames.emplace_back(frame);
                    }
                }
                std::fclose(file);
            }
    }
    return !hudModelMap.empty();
}
// Runtime switches (console/settings.cfg): vr_models turns every VR model off (held weapons,
// hands, body, third-person players, 3D weapon wheel) and falls back to native 2D art, like
// RazeXR; vr_laser draws an aiming beam from the muzzle to the aim point.
constexpr int32_t VRLaserTile=XRTile(30060);
constexpr int32_t VRScopeTile=XRTile(30069);   // picture-in-picture scope: the lens picture (made at run time)
constexpr int32_t VRMoneyTile=XRTile(30068);   // tipping: wad of bills cut from the GRP's MONEY art
} // namespace


bool G_XRModelsEnabled()
{
    auto const option=sdlayer_xr_option("EDUKE32_XR_MODELS");
    return vr_models && usemodels && option && !Bstrcmp(option,"1");
}

#ifdef AMC_BUILD
void G_XRCheckReservedTiles(char const *stage, bool beforeVRPack)
{
    int conflicts=0;
    for (int tile=XRReservedFirst;tile<=XRTileLast;++tile)
    {
        if ((unsigned)tile>=MAXTILES) { LOG_F(ERROR,"VR tile %d (logical %d) is outside MAXTILES (%d).",tile,tile<XRTileFirst ? tile : tile-int(XR_TILE_OFFSET),int(MAXTILES)); ++conflicts; continue; }
        char const *what=nullptr;
        if (tilesiz[tile].x|tilesiz[tile].y) what="art";
        else if (waloff[tile]) what="loaded art";
        else if (bitmap_test(faketile,tile)) what="a dummy/imported tile";
        else if (hicreplc[tile]) what="a hightile replacement";
        else if (beforeVRPack && mdinited && tile2model[tile].modelid>=0) what="a model";
        else if (beforeVRPack && tiletovox[tile]>=0) what="a voxel";
        if (!what) continue;
        ++conflicts;
        if (conflicts<=32)
            LOG_F(ERROR,"VR reserved tile %d (logical %d) already has %s (%s): VR models and art on it will clash with the game's.",
                  tile,tile<XRTileFirst ? tile : tile-int(XR_TILE_OFFSET),what,stage);
    }
    if (conflicts>32) LOG_F(ERROR,"VR reserved tiles: %d conflicts in total (%s).",conflicts,stage);
    else if (!conflicts) LOG_F(INFO,"VR reserved tiles %d..%d are free (%s).",int(XRReservedFirst),int(XRTileLast),stage);
}
#endif

static void G_XRFlatFrame();
void G_XRRegisterCvars()
{
    sdlayer_xr_flatFrameHook=G_XRFlatFrame;
    static osdcvardata_t cvars[] = {
        { "vr_models", "VR 3D models (held weapons, hands, body, other players, weapon wheel); 0 = native 2D sprites", (void *)&vr_models, CVAR_BOOL, 0, 1 },
        { "vr_laser", "VR laser pointer from the weapon to the aim point", (void *)&vr_laser, CVAR_BOOL, 0, 1 },
        { "vr_fullbody", "VR true full body (IK arms/legs; hands attached); 0 = floating hands and foot", (void *)&vr_fullbody, CVAR_BOOL, 0, 1 },
        { "vr_ptt_button", "VR push-to-talk button (voice_mode 1): 0 = left Y / Index left B, 1 = left X / Index left A, 2 = right B", (void *)&vr_ptt_button, CVAR_INT, 0, 2 },
        { "vr_voxeldistance", "VR: voxel objects farther than this many metres draw as flat sprites (0: all; distant detailed voxels cost a lot of GPU on standalone headsets)", (void *)&vr_voxeldistance, CVAR_INT, 0, 200 },
        { "vr_ptt_radio", "VR push-to-talk (voice_mode 1) also by holding a hand up to your head, like a radio", (void *)&vr_ptt_radio, CVAR_BOOL, 0, 1 },
        { "vr_audiomix", "VR audio mix applied (internal: 1 once VR lowered untouched default effect and music volumes under voice chat)", (void *)&vr_audiomix, CVAR_INT, 0, 1 },
        { "vr_menupointer", "VR: point at menu items with a laser from the controller; its trigger selects", (void *)&vr_menupointer, CVAR_BOOL, 0, 1 },
        { "vr_usedot", "VR: a dot where the off hand points (green: Use would work there)", (void *)&vr_usedot, CVAR_BOOL, 0, 1 },
        { "vr_physicalcrouch", "VR: ducking for real (head ~40 cm below your standing height) crouches", (void *)&vr_physicalcrouch, CVAR_BOOL, 0, 1 },
        { "vr_hudmode", "VR HUD placement: 0 = status bar on the wrists (watches), 1 = the whole HUD on the panel in front of you", (void *)&vr_hudmode, CVAR_INT, 0, 1 },
        { "vr_monke", "VR monke movement: move by pushing off floors, walls and ceilings with your hands and fling yourself (the stick moves at 20%); in multiplayer only where the server allows it (mp_monke)", (void *)&vr_monke, CVAR_BOOL, 0, 1 },
        { "vr_steamvr_keyboard", "VR with SteamVR: SteamVR's keyboard opens by itself for text fields (names, server, chat, console)", (void *)&vr_steamvr_keyboard, CVAR_BOOL, 0, 1 },
        { "vr_wristmap", "VR minimap on the left forearm (a quick tap of the gadget wheel button toggles it)", (void *)&vr_wristmap, CVAR_BOOL, 0, 1 },
        { "vr_fatwidth", "VR solid pickups: thickness in percent of the picture's own proportion (25-300)", (void *)&vr_fatwidth, CVAR_INT, 25, 300 },
        { "vr_fatsprites", "VR weapons without a model: 1 = held as a solid object made from the weapon's pickup picture, 0 = the game's 2D weapon sprite", (void *)&vr_fatsprites, CVAR_BOOL, 0, 1 },
        { "vr_ads", "VR aim down sights: 1 = automatic (a game with an aim-down-sights mode enters it when an eye comes to the weapon's sights), 0 = only with its button", (void *)&vr_ads, CVAR_BOOL, 0, 1 },
        { "vr_twohand", "VR two-handed aiming: squeeze the off hand's grip at a weapon's foregrip/support to steady and aim it with both hands", (void *)&vr_twohand, CVAR_BOOL, 0, 1 },
        { "vr_melee", "VR melee: 1 = swing (swing melee weapons, throw grenades and knives by hand, raise a weapon or shield to block), 0 = button (the trigger attacks, as before)", (void *)&vr_melee, CVAR_BOOL, 0, 1 },
        { "vr_lefthanded", "Left-handed weapons (swap trigger and grip roles)", (void *)&vr_lefthanded, CVAR_BOOL, 0, 1 },
        { "vr_akimbo", "VR akimbo guns: 1 = both hands (a weapon with a gun in each hand holds the second gun in the off hand; each gun aims and shoots from its own hand), 0 = the weapon hand only", (void *)&vr_akimbo, CVAR_BOOL, 0, 1 },
        { "vr_fanning", "VR revolver fanning (Ion Fury's Loverboy): 1 = the game's own fan (off hand above the hammer raises it and locks targets along the gun, a sweep down across the hammer fires the volley), 2 = each sweep fires one shot, 0 = buttons only", (void *)&vr_fanning, CVAR_INT, 0, 2 },
        { "vr_stickclick", "VR right stick click: 0 = game default, 1 = alt fire, 2 = quick kick", (void *)&vr_stickclick, CVAR_INT, 0, 2 },
        { "vr_stickdown", "VR right stick down: 0 = game default, 1 = alt fire, 2 = quick kick, 3 = off", (void *)&vr_stickdown, CVAR_INT, 0, 3 },
        { "vr_lefttrigger", "VR left trigger: 0 = game default, 1 = alt fire, 2 = quick kick", (void *)&vr_lefttrigger, CVAR_INT, 0, 2 },
        { "vr_foveation", "VR foveated rendering: 0 = auto (eye-tracked on a Steam Frame, else off), 1 = off (default), 2 = fixed, 3 = eye-tracked (fixed without an eye tracker)", (void *)&vr_foveation, CVAR_INT, 0, 3 },
        { "vr_foveation_method", "VR foveation method: 0 = inset views (each eye wide at low resolution plus a full-detail inset, 4-view multiview), 1 = masked (2x2-pixel quads culled in the periphery and filled in)", (void *)&vr_foveation_method, CVAR_INT, 0, 1 },
        { "vr_foveation_level", "VR foveation strength: 0 = low, 1 = medium, 2 = high (less detail outside the centre/gaze, faster)", (void *)&vr_foveation_level, CVAR_INT, 0, 2 },
    };
    for (auto &cv : cvars) OSD_RegisterCvar(&cv, osdcmd_cvar_set);
}

// ---- Model sets for the VR settings menu: the packs installed in "vrpacks/" folders on the search
// path (each an ordinary mod folder or zip; see G_LoadVRPack). Choosing one saves it in the game
// config; it loads on the next start, and the launcher can restart the game at once.
namespace
{
struct ModelSet { std::string name, title; };
// pack.txt "supersedes=a,b": packs this one replaces.
std::vector<std::string> packSupersedes(char const *packTxt)
{
    std::vector<std::string> names;
    if (FILE *file=openPackFile(packTxt))
    {
        char line[256];
        while (std::fgets(line,sizeof(line),file))
            if (!std::strncmp(line,"supersedes=",11))
            {
                line[std::strcspn(line,"\r\n")]=0;
                for (char *name=std::strtok(line+11,","); name; name=std::strtok(nullptr,","))
                    if (*name) names.push_back(name);
            }
        std::fclose(file);
    }
    return names;
}
std::string packTitle(char const *packTxt, std::string fallback)
{
    if (FILE *file=openPackFile(packTxt))
    {
        char line[256];
        while (std::fgets(line,sizeof(line),file))
            if (!std::strncmp(line,"title=",6))
            {
                line[std::strcspn(line,"\r\n")]=0;
                fallback=line+6;
                break;
            }
        std::fclose(file);
    }
    return fallback;
}
std::vector<ModelSet> const &modelSets()
{
    static std::vector<ModelSet> sets=[]() {
        std::vector<ModelSet> list;
        auto add=[&](std::string name, std::string title) {
            // The Ion Fury set (built from the player's fury.grp, build_fury_pack.py) has only Ion Fury's weapons, and
            // Duke's sets none of them: Ion Fury lists only its own, the Duke games every other.
            bool const furySet=!Bstrcasecmp(name.c_str(),"voxel-fury");
            if (furySet!=bool(FURY)) return;
            for (auto const &set:list) if (!Bstrcasecmp(set.name.c_str(),name.c_str())) return;
            list.push_back({name,title});
        };
        fnlist_t fnlist=FNLIST_INITIALIZER;
        fnlist_getnames(&fnlist,"vrpacks","*.zip",0,0);
        for (auto *r=fnlist.finddirs;r;r=r->next)
            if (r->name[0]!='.')
                add(r->name,packTitle((std::string("vrpacks/")+r->name+"/vrpack/pack.txt").c_str(),r->name));
        for (auto *r=fnlist.findfiles;r;r=r->next)
        {
            std::string stem=r->name;
            stem.erase(stem.size()-4);
            add(stem,stem);
        }
        fnlist_clearnames(&fnlist);
        // The loaded pack is always listed (it may have come in as -g/-j like any mod).
        if (g_vrLoadedPack[0]) add(g_vrLoadedPack,packTitle("vrpack/pack.txt",g_vrLoadedPack));
        // A pack another one replaces (pack.txt "supersedes=", e.g. the built Voxel Duke over an older
        // hand-made voxel pack) is left out when that one is installed.
        std::vector<std::string> superseded;
        for (auto const &set:list)
            for (auto &name:packSupersedes((std::string("vrpacks/")+set.name+"/vrpack/pack.txt").c_str()))
                superseded.push_back(name);
        if (g_vrLoadedPack[0])
            for (auto &name:packSupersedes("vrpack/pack.txt")) superseded.push_back(name);
        list.erase(std::remove_if(list.begin(),list.end(),[&](ModelSet const &m) {
            for (auto const &name:superseded) if (!Bstrcasecmp(name.c_str(),m.name.c_str())) return true;
            return false;
        }),list.end());
        // The defaults first: Voxel Duke (when built), the low-res original, the full-resolution original.
        auto const rank=[](ModelSet const &m) { return m.name=="voxel-original" ? 0 : m.name=="voxel" ? 1 : m.name=="original-lowres" ? 2 : m.name=="original" ? 3 : 4; };
        std::stable_sort(list.begin(),list.end(),[&](ModelSet const &l, ModelSet const &r) { return rank(l)<rank(r); });
        if (list.empty()) list.push_back({"","3D models"});
        return list;
    }();
    return sets;
}
int pendingModelSet=-1;
}

int G_XRModelSetCount() { return int(modelSets().size()); }
char const *G_XRModelSetTitle(int index)
{
    return unsigned(index)<modelSets().size() ? modelSets()[index].title.c_str() : "";
}
int G_XRLoadedModelSet()
{
    for (size_t i=0;i<modelSets().size();++i)
        if (!Bstrcasecmp(modelSets()[i].name.c_str(),g_vrLoadedPack)) return int(i);
    return 0;
}
int G_XRChosenModelSet() { return pendingModelSet>=0 ? pendingModelSet : G_XRLoadedModelSet(); }

bool G_XRChooseModelSet(int index)
{
    if (unsigned(index)>=modelSets().size()) return false;
    vr_models=1;
    pendingModelSet=index==G_XRLoadedModelSet() ? -1 : index;
    auto const &name=modelSets()[index].name;
    if (!name.empty())
    {
        Bstrncpyz(g_vrModelPack,name.c_str(),sizeof(g_vrModelPack));
        CONFIG_WriteSetup(0);
    }
    LOG_F(INFO,"VR model set chosen: %s (%s).",name.c_str(),pendingModelSet>=0 ? "restart to load" : "loaded");
    return pendingModelSet>=0;
}

// The launcher restarts the game with the new set (EDUKE32_XR_RESTART_REQUEST); without one (started by the Mods
// menu, or directly) the game restarts itself with -vrpack (modswitch.cpp).
static char const *modelSetRestartRequest()
{
    char const *request=std::getenv("EDUKE32_XR_RESTART_REQUEST");
    return request && *request ? request : nullptr;
}

bool G_XRCanRestartForModelSet()
{
    return pendingModelSet>=0 && (modelSetRestartRequest() || G_ModSwitchCanRestartSelf());
}

bool G_XRRequestModelSetRestart()
{
    if (!G_XRCanRestartForModelSet()) return false;
    if (!modelSetRestartRequest())
        return G_ModSwitchRestartSelfWithPack(modelSets()[pendingModelSet].name.c_str());
    FILE *out=std::fopen(modelSetRestartRequest(),"w");
    if (!out) return false;
    std::fprintf(out,"%s\n",modelSets()[pendingModelSet].name.c_str());
    std::fclose(out);
    return true;
}

// Models the VR pack adds to native world sprites (third-person Duke, the 3D pistol pickup) hide
// with vr_models 0; only flags this code set are cleared again.
void G_XRWorldModelToggle(int spriteNum, int picnum)
{
    static std::vector<bool> flagged(MAXSPRITES);
    if ((unsigned)spriteNum>=MAXSPRITES || (picnum!=APLAYER && picnum!=FIRSTGUNSPRITE)) return;
    auto &flags=spriteext[spriteNum].flags;
    if (!vr_models)
    {
        if (!(flags & SPREXT_NOTMD)) { flags|=SPREXT_NOTMD; flagged[spriteNum]=true; }
    }
    else if (flagged[spriteNum]) { flags&=~SPREXT_NOTMD; flagged[spriteNum]=false; }
}

namespace
{
static VRGameProfile::Akimbo const *akimboActive(bool forShots=false);
static bool characterHandsMissing();
static int32_t fatModelTile();
static int currentPickupTile();
static int32_t hudMappedModelTile()
{
    if (!G_XRModelsEnabled()) return -1;
    // A game whose characters draw their own arms in their weapon sprites (AMC Squad): a character without its own
    // VR hands keeps those sprites.
    if (characterHandsMissing()) return -1;
    auto const p=g_player[myconnectindex].ps;
    if (!p) return -1;
    if (loadHudModelMap() && !pickupModelMap.empty())
    {
        int const pickup=currentPickupTile();
        if (unsigned(pickup)<pickupModelMap.size() && pickupModelMap[pickup]>=0
            && md_tilehasmodel(pickupModelMap[pickup],0)>=0)
            return pickupModelMap[pickup];
    }
    if (p->curr_weapon!=hudPredictedWeapon || hudPredictedModel<0 || md_tilehasmodel(hudPredictedModel,0)<0)
        return fatModelTile();   // no model of its own: its pickup picture as a solid object (vr_fatsprites)
    return hudPredictedModel;
}
// Native families first; a HUD-mapped model only for otherwise unsupported weapons.
static int weaponModelTile(XRWeaponFamily family);
static XRWeaponFamily effectiveWeaponFamily()
{
    auto const family=P_XRWeaponFamily();
    // A native family without its own model defers to the HUD-mapped model.
    bool const nativeModel=family!=XRWeaponFamily::Unsupported && md_tilehasmodel(weaponModelTile(family),0)>=0;
    return !nativeModel && hudMappedModelTile()>=0 ? XRWeaponFamily::HudMapped : family;
}

static int weaponModelTile(XRWeaponFamily family)
{
    if (family==XRWeaponFamily::HudMapped) return hudMappedModelTile();
    if (family==XRWeaponFamily::StockHeld)
        return XRHeldModelTileBase+g_player[myconnectindex].ps->curr_weapon;
    return family==XRWeaponFamily::AARpg ? RPGSPRITE
        : family==XRWeaponFamily::StockPistol || family==XRWeaponFamily::AAPistol ? FIRSTGUNSPRITE : -1;
}
// The mighty foot (KNEE_WEAPON and quick kicks) as a 3D boot on the VR tile reserved for weapon 0.
constexpr int XRBootModelTile=XRHeldModelTileBase+KNEE_WEAPON;
// Weapon slot 0 is Duke's mighty foot; another game's slot 0 is its own (Ion Fury's Electrifryer, AMC Squad's and
// Demon Throne's fists, A.W.O.L.'s knife): a HUD-mapped model like any other weapon.
// Another game's slot 0 is a foot too when its profile says `melee 0 kick` (Demon Throne's gunslinger).
static bool profileKickSlot();
static bool footWeapon(int weapon) { return weapon==KNEE_WEAPON && (!otherGame() || profileKickSlot()); }
// The boot drawn for kicks: the character's own (rig `charboot`, Demon Throne's knight), else the game's.
static int bootModelTile();
static bool bootModelAvailable() { return G_XRModelsEnabled() && md_tilehasmodel(bootModelTile(),0)>=0; }
// While the current weapon is shown in 3D (or is the mighty foot with the 3D boot) the native
// 2D weapon display stays hidden as a whole: Duke's 2D hands, the kick knee, weapon lower/raise
// animations, fist/tip/access-card hands. Only a weapon without any model falls back to its 2D
// sprite (RazeXR style).
static bool heldModelShown; // the held weapon model was drawn in this frame's world pass
static bool offModelShown;  // ... and an akimbo weapon's second gun model in the off hand
static bool nativeWeaponHidden()
{
    if (!G_XRModelsEnabled()) return false;
    auto const p=g_player[myconnectindex].ps;
    if (!p) return false;
    if (footWeapon(p->curr_weapon)) return bootModelAvailable();
    auto const family=effectiveWeaponFamily();
    if (family==XRWeaponFamily::Unsupported || md_tilehasmodel(weaponModelTile(family),0)<0) return false;
    // A model owns its slot even if this frame has no pose or is occluded.
    return true;
}
static XRWeaponFamily mountedWeaponFamily()
{
    auto const family=effectiveWeaponFamily();
    // Without any held model for this family there is nothing to calibrate
    // from; aim from the controller instead of suppressing fire. A present
    // model with a missing tag still fails closed below in weaponMuzzle.
    if (family==XRWeaponFamily::Unsupported || md_tilehasmodel(weaponModelTile(family),0)<0)
        return XRWeaponFamily::Unsupported;
    auto value=sdlayer_xr_option("EDUKE32_XR_WEAPON_MOUNT");
    if (value && !Bstrcmp(value,"1")) return family;
    // Preserve the legacy opt-in: it must not move an RPG's gameplay muzzle.
    value=sdlayer_xr_option("EDUKE32_XR_PISTOL_MOUNT");
    return value && !Bstrcmp(value,"1") && family!=XRWeaponFamily::AARpg ? family : XRWeaponFamily::Unsupported;
}
static bool worldDrawArmed;
static eduke_xr::Runtime *presentationRuntime;
static uint64_t presentationGeneration;
struct WorldReceipt
{
    eduke_xr::Runtime *runtime=nullptr;
    uint64_t generation=0, serial=0;
    bool opaque=false, masks=false;
    bool models=true, handModels=false;
};
static WorldReceipt worldReceipt;
// Explicit diagnostics only: capture each naturally observed selected native weapon
// counter once, using the same-frame native model oracle. No animation clock.
static std::string modelAnimationCapture, weaponAnimationCapture;
static std::array<bool,16> gripCaptures{};
static int lastGripState=-1;
static unsigned gripDiagnostics;
static struct
{
    eduke_xr::Runtime *runtime=nullptr;
    uint64_t generation=0, serial=0;
    int player=-1;
    XRWeaponPresentation presentation{};
    uint8_t seen=0; // native body=1, optional magazine=2, optional hand=4
    bool mismatch=false;
    bool weaponSegment=false;
    bool hideNative=false; // whole native weapon segment hidden (see nativeWeaponHidden)
} handModelReceipt;

// Per performance window (EDUKE32_XR_PERF): world frames whose rooms / sprites replayed single-pass.
static unsigned perfWorldFrames, perfOpaqueSingle, perfMasksSingle;

static void accountWorldFrame(bool opaque, bool masks, bool fixture, bool models=true, bool handModels=false)
{
    ++perfWorldFrames; perfOpaqueSingle+=opaque; perfMasksSingle+=masks;
    ++worldFrames;
    if (opaque) ++worldMultiviewFrames; else ++worldOracleFrames;
    if (masks) ++worldMaskMultiviewFrames; else ++worldMaskOracleFrames;
    if (!models) ++worldModelOracleFrames;
    if (models && handModels) ++worldModelMultiviewFrames;
    if (opaque && masks && models) ++worldFullMultiviewFrames;
    if (!fixture && worldFrames==60)
        LOG_F(INFO,"OpenXR world oracle: 60 frames, opaque multiview=%u twoPass=%u; masks multiview=%u twoPass=%u full multiview=%u; hand models twoPass=%u multiview=%u; one animation transaction per frame.",
              unsigned(worldMultiviewFrames),unsigned(worldOracleFrames),unsigned(worldMaskMultiviewFrames),
              unsigned(worldMaskOracleFrames),unsigned(worldFullMultiviewFrames),unsigned(worldModelOracleFrames),unsigned(worldModelMultiviewFrames));
}

static bool overlayEnabled()
{
    auto enabled=sdlayer_xr_option("EDUKE32_XR_UI");
    return enabled && !Bstrcmp(enabled,"2");
}
static eduke_xr::Runtime *menuRuntime;
static uint64_t menuGeneration, menuOwner;
// Geometry from the same acquired world frame; no separate presentation owner.
struct WeaponVisual
{
    bool selected=false, valid=false, clamped=false;
    int player=-1, hand=-1, model=-1;
    XRWeaponFamily family=XRWeaponFamily::Unsupported;
    vec3_t root{}, correction{};
    XrVector3f fraction{};
    int16_t sector=-1;
    VRShotInput ray{}; // Render-only direction/bounds; never installed as input.
    XrPosef pose{}; // Resolved muzzle in the acquired frame's LOCAL space.
    XrVector3f basis[3]{};
};
static struct
{
    float matrix[2][16]; vec3_t eye[2]; bool valid=false;
    Camera body{};
    WeaponVisual weapon{};
    WeaponVisual offWeapon{};   // akimbo: the off hand's gun (docs/vr/AKIMBO.md)
    std::string diagnosticCrosshairPrefix;
} crosshairViews;
static eduke_xr::ActionInput rawInput;
static std::array<uint32_t,2> activeInputButtons{}, blockedInputButtons{};
static float aimYawOffset, aimPitchOffset;
static bool aimPoseWasValid, shotLookAllowed=true;
// Both sticks clicked together (recenterAndRescale): heights are measured afresh.
static bool duckReset, rescaleRequested;
static bool shotReferenceInvalidated;
static bool handShotsRequested()
{
    auto mode=sdlayer_xr_option("EDUKE32_XR_HAND_SHOTS");
    return mode && !Bstrcmp(mode,"1");
}

// Comfort options. Snap turn in degrees (0 = smooth native stick turning).
static float snapTurnDegrees()
{
    auto value=sdlayer_xr_option("EDUKE32_XR_SNAP_TURN");
    float const degrees=value ? float(std::atof(value)) : 0.f;
    return degrees>0.f && degrees<=180.f ? degrees : 0.f;
}
static bool stickPitchAllowed()
{
    auto value=sdlayer_xr_option("EDUKE32_XR_STICK_PITCH");
    return !value || Bstrcmp(value,"0");
}
static float pendingSnapTurn; // radians, consumed by the next native tick

// Immersive pipebombs: hold the trigger, swing, release to throw with the
// hand's measured velocity; the off-hand trigger detonates live remote bombs.
static int triggerBinding()
{
    int const bound=gameProfile().binds[VRGameProfile::BindLeftTrigger];
    if (vr_lefttrigger==1) return gamefunc_Alt_Fire;
    if (vr_lefttrigger==2) return gamefunc_Quick_Kick;
    return bound>=0 ? bound : gamefunc_Quick_Kick;
}
static int stickClickBinding()
{
    if (vr_stickclick==1) return gamefunc_Alt_Fire;
    if (vr_stickclick==2) return gamefunc_Quick_Kick;
    int const bound=gameProfile().binds[VRGameProfile::BindRightStickClick];
    if (bound>=0) return bound;
    return triggerBinding()==gamefunc_Alt_Fire ? gamefunc_Quick_Kick : gamefunc_Alt_Fire;
}
static bool physicalThrowEnabled()
{
    auto value=sdlayer_xr_option("EDUKE32_XR_PHYSICAL_THROW");
    return value && !Bstrcmp(value,"1");
}
static struct
{
    bool held=false, pending=false, detonateHeld=false, detonatePending=false;
    XrVector3f previous{};
    double previousAt=0;
    XrVector3f velocity{}; // LOCAL metres/second at release
    float speed=0.f;
    struct Sample { double time; XrVector3f velocity; } recent[16]{};
    unsigned next=0;
} xrThrow;

static bool meleeOffHand();
// Opt-in while tracked weapon presentation and the full authority matrix develop.
// A melee weapon held in the off hand (Demon Throne's knight, profile `melee ... hand off`) makes the
// off hand the weapon hand while it is out: the held model, the swing and the shot origin follow it.
static int aimHand()
{
    auto mode=sdlayer_xr_option("EDUKE32_XR_AIM");
    if (!mode) return -2;
    if (!Bstrcmp(mode,"head")) return -1;
    int const hand=vr_lefthanded || !Bstrcmp(mode,"left") ? 0 : !Bstrcmp(mode,"right") ? 1 : -2;
    return hand>=0 && meleeOffHand() ? 1-hand : hand;
}

// A native menu, the chat line or a pause is over the game: MODE_GAME stays set, but hand motion is not play. (In single
// player no game tic runs meanwhile, so a swing or throw made there would wait and happen when it closes.)
static bool uiOverGame()
{
    auto const p=g_player[myconnectindex].ps;
    return p && ((p->gm & (MODE_MENU|MODE_TYPE)) || ud.pause_on);
}

static bool inputValid()
{
    // Native polling may recreate the SDL context after this sample was taken.
    // This callback reads identity only; it never polls or initializes XR.
    return inputRuntime && inputRuntime->generation() == inputGeneration && rawInput.focused;
}

static bool validPose(XrPosef pose)
{
    auto const q=pose.orientation;
    float const length=q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w;
    return std::isfinite(length) && length>.9f && length<1.1f
        && std::isfinite(pose.position.x) && std::isfinite(pose.position.y) && std::isfinite(pose.position.z);
}

static bool aimPoseUsable()
{
    int const hand=aimHand();
    return hand!=-2 && inputValid() && rawInput.headValid && validPose(rawInput.headPose)
        && (hand<0 || (rawInput.hands[hand].aimValid && validPose(rawInput.hands[hand].aimPose)));
}

// ---- Akimbo (docs/vr/AKIMBO.md): a weapon with a gun in each hand holds the second gun in the off hand. ----
static VRGameProfile::Akimbo const *akimboEntry(bool forShots=false)
{
    auto const p=g_player[myconnectindex].ps;
    if (!p || (unsigned)p->curr_weapon>=MAX_WEAPONS || (unsigned)p->i>=MAXSPRITES) return nullptr;
    auto const &profile=gameProfile();
    for (auto const &entry:profile.akimbo)
    {
        if (entry.weapon!=p->curr_weapon) continue;
        bool holds=true;
        for (auto const &c:entry.conds)
        {
            if (c.mode==6)
            {
                auto const &array=aGameArrays[c.var];
                int const v=(unsigned)c.index<(unsigned)array.size ? int(Gv_GetArrayValue(c.var,c.index)) : 0;
                holds=holds && (v & c.value)==c.value;
                continue;
            }
            int const v=Gv_GetVar(c.var,p->i,myconnectindex);
            switch (c.mode)
            {
                case 0: holds=holds && v==c.value; break;
                case 1: holds=holds && v!=c.value; break;
                case 2: holds=holds && v>c.value; break;
                case 3: holds=holds && v<c.value; break;
                case 4: holds=holds && (v & c.value)==c.value; break;
                default: holds=holds && !(v & c.value); break;
            }
        }
        if (holds || (forShots && entry.sync)) return &entry;
    }
    return nullptr;
}
// The held weapon is akimbo and the off hand holds its second gun (vr_akimbo 1, a tracked weapon hand).
static VRGameProfile::Akimbo const *akimboActive(bool forShots)
{
    if (!vr_akimbo || aimHand()<0 || !handShotsRequested()) return nullptr;
    auto const p=g_player[myconnectindex].ps;
    if (!p || p->dead_flag || (unsigned)p->i>=MAXSPRITES || sprite[p->i].extra<=0) return nullptr;
    return akimboEntry(forShots);
}
static int akimboOffHand() { return aimHand()>=0 ? 1-aimHand() : -1; }
static bool akimboOffPoseValid()
{
    int const off=akimboOffHand();
    return off>=0 && inputValid() && rawInput.hands[off].aimValid && validPose(rawInput.hands[off].aimPose);
}

// Two-handed aim (updateTwoHand): the off hand grips the weapon.
static struct TwoHand { bool engaged=false, aims=false; int tile=-1; bool lastGrip=false; } twoHand;
static struct Bow
{
    bool held=false;        // the main hand has the string
    bool fire=false;        // pulled far enough: the game's Fire is held, and letting go looses
    bool hover=false;       // the main hand is by the string: an arrow is shown on it
    bool lastButtons=false;
    float draw=0.f, full=.6f;              // metres the string is pulled back, and the model's full draw
    float shift[3]={0.f,0.f,0.f};          // string hand: from the support pose to the nock (model metres)
    int notch=0;
    int32_t pressClock=0;                  // Fire stays pressed at least until then (a quick pluck still reaches the game)
    double looseAt=-1., seenAt=0.;
    XrQuaternionf looseAim{0,0,0,1};       // the arrow keeps the aim it was let go with until the game shoots it
    uint32_t looseShots=0;
} xrBow;

// ---- Immersive melee (vr_melee 1, VR Setup > Melee: Swing; docs/vr/MELEE.md) ----
// The game's own melee code stays in charge. A swing of the weapon hand presses the game's own input
// (Fire, or what the profile names) once; the measured swing travels in the shot sample (latched for a
// moment, resent every update) and the game's melee shot then leaves from the hand into what the swing's
// hit volume (the whole held model, at least the game's reach long) passed through, its damage scaled by
// the swing's speed (vrshoot.cpp G_VRMeleeAim / G_VRMeleeDamage, on the server in multiplayer).
// Weight comes from the game's own swing timing: the tics to the hit frame (FireDelay or profile `hit`)
// set how far the weapon lags the hand (a spring), the speed a full-damage swing needs, and the latch.
namespace
{
struct MeleeWeapon
{
    VRGameProfile::Melee const *entry=nullptr;
    int kind=-1;              // VRGameProfile::MeleeKind, -1: not a melee weapon
    float front=.6f, back=.1f, radius=.08f;   // hit volume from the grip, metres (the held model's bounds)
    bool model=false;
    int hitTics=7, cycleTics=14;
    float heaviness=0.f;      // 0 light (knife) .. 1 heavy (hammer)
    float omega=30.f;         // spring natural frequency, rad/s
    float fullSpeed=4.f;      // tip speed of a full-damage swing, m/s
};
struct MeleeState
{
    int weapon=-1, kind=-1;
    MeleeWeapon geometry;
    bool offHand=false;
    // tip simulation (LOCAL space, metres)
    bool simValid=false;
    XrVector3f simTip{}, simVel{}, grip{}, axis{0,0,-1}, simAxis{0,0,-1};
    double lastTime=0.;
    struct Sample { double time; float speed; } recent[8]{};
    unsigned next=0;
    float speed=0.f;          // smoothed tip speed, m/s
    // swing
    bool armed=true, swinging=false;
    XrVector3f stroke{}, lastTip{};
    double swingStart=0., swingEnd=-10., latchUntil=0., pulseUntil=0., lastPulse=-10.;
    int32_t latchClock=0, throwClock=0, pulseClock=0, throwPulseClock=0;   // game time (lockclock) the latch lasts at least until
    int pulseFunction=-1, pulseFrame=0, pulseQuick=0;
    bool pulseReacted=false;
    // a raise into the guard zone is no swing: a rising start waits a moment to see where the hand goes
    bool pending=false; double pendingSince=0.; XrVector3f pendingFrom{0,0,-1}; float pendingPeak=0.f;
    uint8_t swingSequence=0, throwSequence=0;
    int input=-1;   // the game function the swing presses
    int hand=1;
    VRGameProfile::Melee const *offEntry=nullptr;
    // throwactor: the weapon itself is thrown (the actor the game spawns), its input pressed and FUNC held
    int throwActor=-1, holdFunction=-1; int32_t holdClock=0;
    float peak=0.f;
    XrVector3f fromAxis{0,0,-1}, peakAxis{0,0,-1};
    uint8_t sequence=0;
    // bonk: the weapon stops at what it hit, then springs back
    bool bonkPending=false; vec3_t bonkAt{}; double bonkUntil=0.; XrVector3f bonkAxis{0,0,-1};
    // throws (charge release, throwkey, armed gadget)
    bool throwHeld=false, throwLatched=false; double throwUntil=0.;
    XrVector3f throwVelocity{}; float throwSpeed=0.f; XrVector3f throwGrip{};
    struct VSample { double time; XrVector3f velocity; } vrecent[16]{};
    unsigned vnext=0;
    int armedGadgetFunction=-1; double armedUntil=0.;
    int throwPulseFunction=-1; double throwPulseUntil=0.;
    // guard
    bool guard=false; double guardSince=0.; float guardEntrySpeed=0.f; double parryPulseUntil=0.;
    int blockFunction=-1, parryFunction=-1;
} xrMelee, xrMeleeOff;
uint8_t meleeSequence;

double meleeNow() { return double(timerGetNanoTicks())/double(timerGetNanoTickRate()); }
XrVector3f vadd(XrVector3f a, XrVector3f b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
XrVector3f vsub(XrVector3f a, XrVector3f b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
XrVector3f vscale(XrVector3f a, float k) { return {a.x*k,a.y*k,a.z*k}; }
XrVector3f vcross(XrVector3f a, XrVector3f b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
float vlength(XrVector3f a) { return std::sqrt(dot(a,a)); }
XrVector3f vnormal(XrVector3f a, XrVector3f fallback) { float const l=vlength(a); return l>1e-6f ? vscale(a,1.f/l) : fallback; }
// Shortest rotation taking unit a to unit b.
XrQuaternionf quatBetween(XrVector3f a, XrVector3f b)
{
    float const d=dot(a,b);
    if (d<-.9999f) return {0,1,0,0};
    auto const c=vcross(a,b);
    float const w=1.f+d, l=std::sqrt(c.x*c.x+c.y*c.y+c.z*c.z+w*w);
    return {c.x/l,c.y/l,c.z/l,w/l};
}
}

// The melee entry for the local player's current weapon, or nullptr. Duke without melee lines: slot 0 kicks.
static VRGameProfile::Melee const *meleeEntry(int &kind)
{
    kind=-1;
    auto const p=g_player[myconnectindex].ps;
    if (!p || (unsigned)p->curr_weapon>=MAX_WEAPONS || (unsigned)p->i>=MAXSPRITES) return nullptr;
    auto const &profile=gameProfile();
    for (auto const &entry:profile.melee)
    {
        if (entry.weapon!=p->curr_weapon && entry.weapon!=MAX_WEAPONS) continue;
        bool holds=true;
        if (entry.userdata)
        {
            int const tile=PWEAPON(myconnectindex,p->curr_weapon,Shoots);
            holds=(unsigned)tile<MAXTILES && A_CheckSpriteTileFlags(tile,SFLAG_PROJECTILE) && g_tile[tile].proj
                && (g_tile[tile].proj->userdata & entry.userdata);
        }
        for (auto const &c:entry.conds)
        {
            int const v=Gv_GetVar(c.var,p->i,myconnectindex);
            holds=holds && (c.mode==0 ? v==c.value : c.mode==1 ? v!=c.value : c.mode==2 ? v>c.value : v<c.value);
        }
        if (holds) { kind=entry.kind; return &entry; }
    }
    if (profile.melee.empty() && p->curr_weapon==KNEE_WEAPON) kind=VRGameProfile::MeleeKick;
    return nullptr;
}

// Swing mode is on and the held weapon is swung (not a kick or saw).
static bool meleeSwingWeapon()
{
    return vr_melee && xrMelee.kind==VRGameProfile::MeleeSwing;
}
static bool meleeOffHand() { return xrMelee.offHand && (vr_melee || xrMelee.kind==VRGameProfile::MeleeBow); }
// Archery (`melee ... bow`): the main hand works the string (updateBow).
static bool archery() { return vr_melee && xrMelee.kind==VRGameProfile::MeleeBow && xrMelee.offHand; }
static int testPressFunction=-1;   // xr_press test hook
static double testPressUntil;
static void armMeleeThrow(int function)
{
    xrMelee.armedGadgetFunction=function; xrMelee.armedUntil=meleeNow()+8.; xrMelee.throwHeld=false;
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE")) LOG_F(INFO,"VR melee throw: armed function %d.",function);
}
// Slot 0 is a hand weapon (fists, a blade, a saw) per the profile, not the mighty foot: no 3D boot for it.
static bool meleeHandSlot() { return xrMelee.kind==VRGameProfile::MeleeSwing || xrMelee.kind==VRGameProfile::MeleeSaw || xrMelee.kind==VRGameProfile::MeleeCharge; }
static bool profileKickSlot() { return xrMelee.kind==VRGameProfile::MeleeKick; }
// The held melee weapon is the bare hand (`melee ... fist`): no held model, the VR hand closes into a fist.
static bool fistMode() { return xrMelee.kind==VRGameProfile::MeleeSwing && xrMelee.geometry.entry && xrMelee.geometry.entry->fist; }

// The held weapon's geometry and weight (see the comment above).
static MeleeWeapon meleeWeapon(VRGameProfile::Melee const *entry, int kind)
{
    MeleeWeapon w; w.entry=entry; w.kind=kind;
    auto const p=g_player[myconnectindex].ps;
    int const weapon=p->curr_weapon;
    w.hitTics=entry && entry->hitTics>0 ? entry->hitTics : PWEAPON(myconnectindex,weapon,FireDelay);
    w.cycleTics=entry && entry->cycleTics>0 ? entry->cycleTics : PWEAPON(myconnectindex,weapon,TotalTime);
    if (w.hitTics<=0 || w.hitTics>60) w.hitTics=7;
    if (w.cycleTics<w.hitTics || w.cycleTics>120) w.cycleTics=std::max(w.hitTics*2,14);
    // The held model: front of the grip to its far end, back to its butt, radius across.
    if (entry && entry->length>0.f) w.front=entry->length;
    auto const family=mountedWeaponFamily();
    // A bare fist has no held model (a HUD-mapped one still predicted from the weapon before must not count).
    int const model=!(entry && entry->fist) && family!=XRWeaponFamily::Unsupported && G_XRModelsEnabled()
        ? md_tilehasmodel(weaponModelTile(family),0) : -1;
    vec3f_t palm{}, mins{}, maxs{};
    if (model>=0 && md3_getframebounds(model,0,&mins,&maxs)
        && (md3_gettagposition(model,"tag_palm_right",&palm) || md3_gettagposition(model,"tag_grip",&palm)))
    {
        // Tags are 64 units per metre; frame bounds come in raw vertex units (another 64).
        float const scale=(maxs.x-mins.x)>256.f ? 1.f/4096.f : 1.f/64.f;
        float const px=palm.x/64.f, py=palm.y/64.f, pz=palm.z/64.f;
        w.front=std::max(.05f,maxs.x*scale-px);
        w.back=std::max(0.f,px-mins.x*scale);
        w.radius=std::max({.04f,std::fabs(maxs.y*scale-py),std::fabs(mins.y*scale-py),std::fabs(maxs.z*scale-pz),std::fabs(mins.z*scale-pz)});
        w.radius=std::min(w.radius,.3f);
        w.model=true;
    }
    // Weight from the game's own timing: 5 tics to strike or less is a flick, 20 or more a heavy wind-up.
    // The weapon's "time to strike": to its (last) hit frame, or half its swing cycle when that is longer.
    w.heaviness=std::max(0.f,std::min(1.f,(std::max<float>(w.hitTics,w.cycleTics*.5f)-5.f)/15.f));
    w.omega=30.f+(9.f-30.f)*w.heaviness;
    w.fullSpeed=(2.6f+4.5f*std::min(w.front,1.2f))*(1.f-.25f*w.heaviness);
    return w;
}

// Damage scale of a swing at tip speed v (synced as a byte, used by the server): positive for every accepted
// swing, 1.0 at full, up to 1.25 for a swing half again as fast.
static uint8_t meleeScale(MeleeWeapon const &w, float v)
{
    float const f=w.fullSpeed;
    float scale=v<=f ? .35f+.65f*std::max(0.f,v/f) : 1.f+.25f*std::min(1.f,(v-f)/(.5f*f));
    return uint8_t(std::lround(std::min(scale*VRMeleeScaleOne,float(VRMeleeScaleMax))));
}

static bool meleeLatched(MeleeState const &st, double now)
{
    return st.kind==VRGameProfile::MeleeSwing && st.simValid && (now<st.latchUntil || int32_t(lockclock)-st.latchClock<0);
}
// The swing the shot sample carries: the weapon hand's or the off hand's, whichever started last.
static MeleeState *meleeActive(double now)
{
    bool const main=vr_melee && meleeLatched(xrMelee,now), off=vr_melee && meleeLatched(xrMeleeOff,now);
    if (main && off) return xrMeleeOff.swingStart>xrMelee.swingStart ? &xrMeleeOff : &xrMelee;
    return main ? &xrMelee : off ? &xrMeleeOff : nullptr;
}

// The bonk: the local game's melee shot hit something (vrshoot.cpp G_VRMeleeHit).
static void meleeHitHook(int player, int spriteNum, int wall, vec3_t const &position)
{
    static_cast<void>(spriteNum); static_cast<void>(wall);
    if (player!=myconnectindex) return;
    auto const active=meleeActive(meleeNow());
    auto &st=active ? *active : xrMelee;
    st.bonkPending=true; st.bonkAt=position;
}

// The hand raised in front of the face (a weapon or shield held up as a guard): 0.12-0.6 m ahead of the head,
// within 0.4 m sideways, from 0.2 m below to 0.3 m above the eyes. A weapon held ready at chest height is no guard.
static bool meleeGuardZone(int hand)
{
    auto const &g=rawInput.hands[hand];
    if (!g.gripValid || !validPose(g.gripPose) || !rawInput.headValid || !validPose(rawInput.headPose)) return false;
    auto const head=rawInput.headPose;
    auto const look=rotate(head.orientation,{0,0,-1});
    auto const forward=vnormal(XrVector3f{look.x,0.f,look.z},{0,0,-1});
    auto const rel=vsub(g.gripPose.position,head.position);
    float const ahead=dot(rel,forward), up=rel.y;
    float const side=vlength(vsub(XrVector3f{rel.x,0.f,rel.z},vscale(forward,ahead)));
    return ahead>.12f && ahead<.6f && side<.4f && up>-.2f && up<.3f;
}
// The hand is moving mostly upward (a raise).
static bool meleeRaising(int hand)
{
    auto const &g=rawInput.hands[hand];
    if (!g.gripVelocityValid) return false;
    float const speed=vlength(g.gripVelocity);
    return speed>.5f && g.gripVelocity.y>.6f*speed;
}

// ---- The worn shield (profile `shield`; docs/vr/MELEE.md "Demon Throne's shield") ----
// Shown on its hand (the off hand) while the game's shield is available (the profile's weapons and conditions);
// raised into the guard zone with its face to the front it holds the game's block input (Swing mode). The game's own
// blocking actor is turned towards where the shield faces; the game's blocked-hit sounds give a haptic on that hand.
namespace
{
struct ShieldState
{
    bool guard=false; double since=0.;
    bool hapticPending=false; int hapticSound=-1; double lastBlock=-10.;
    bool angleValid=false; int16_t buildAngle=0; uint32_t angleFrame=0;   // the shield's face, Build angle (draw pass)
    uint32_t shownFrame=~0u;
    int blocks=0;
} xrShield;
}
static bool shieldHolds()
{
    auto const &sh=gameProfile().shield;
    auto const p=g_player[myconnectindex].ps;
    if (!sh.present || !p || (unsigned)p->i>=MAXSPRITES || (unsigned)p->curr_weapon>=MAX_WEAPONS) return false;
    if (!sh.weapons.empty() && std::find(sh.weapons.begin(),sh.weapons.end(),int(p->curr_weapon))==sh.weapons.end()) return false;
    for (auto const &c:sh.conds)
    {
        int const v=Gv_GetVar(c.var,p->i,myconnectindex);
        if (!(c.mode==0 ? v==c.value : c.mode==1 ? v!=c.value : c.mode==2 ? v>c.value : v<c.value)) return false;
    }
    return true;
}
static int shieldHand()
{
    int const aim=aimHand();
    bool const weapon=gameProfile().shield.weaponHand;
    return aim<0 ? (weapon ? 1 : 0) : weapon ? aim : 1-aim;
}
// Out of the back of the hand (tracking space): the shield's face. OpenXR grip +X leaves the left hand's palm and
// enters the right hand's, so the back of the left hand is -X and of the right +X.
static XrVector3f shieldFace(int hand)
{
    return rotate(rawInput.hands[hand].gripPose.orientation,{hand==0 ? -1.f : 1.f,0.f,0.f});
}
// The face looks to the front: its direction against the head's horizontal forward (cos of up to about 70 degrees).
static bool shieldFacesFront(int hand, float &facing)
{
    auto const look=rotate(rawInput.headPose.orientation,{0,0,-1});
    float const h=std::hypot(look.x,look.z);
    facing=h>1e-3f ? dot(shieldFace(hand),XrVector3f{look.x/h,0.f,look.z/h}) : 0.f;
    return facing>=.35f;
}
static void shieldSoundHook(int sound, int spriteNum)
{
    static_cast<void>(spriteNum);
    auto const &sh=gameProfile().shield;
    if (!sh.present || std::find(sh.sounds.begin(),sh.sounds.end(),sound)==sh.sounds.end()) return;
    if (xrShield.shownFrame==~0u || g_frameCounter-xrShield.shownFrame>4 || !shieldHolds()) return;
    // Other actors' shields play the same sounds: only while the player's own shield is up.
    auto const p=g_player[myconnectindex].ps;
    if (sh.stateVar>=0 && Gv_GetVar(sh.stateVar,p->i,myconnectindex)<=0) return;
    xrShield.hapticPending=true; xrShield.hapticSound=sound; ++xrShield.blocks;
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE"))
        LOG_F(INFO,"VR shield block: sound=%d guard=%d blocks=%d.",sound,int(xrShield.guard),xrShield.blocks);
}
// After each game tic's actors ran: the game's blocking actor (placed by its script ahead of the player along the body's
// angle) is turned, at the same distance and height, to where the shield's face looks (single player only: it is game state).
static void shieldWorldMoved()
{
    auto const &sh=gameProfile().shield;
    auto const p=g_player[myconnectindex].ps;
    if (!vr_melee || sh.actor<0 || !xrShield.guard || !xrShield.angleValid || g_frameCounter-xrShield.angleFrame>4
        || ud.multimode>1 || ud.recstat || !p || (unsigned)p->i>=MAXSPRITES)
        return;
    for (bssize_t SPRITES_OF(STAT_ACTOR,i))
    {
        if (sprite[i].picnum!=sh.actor) continue;
        double const dx=sprite[i].x-p->pos.x, dy=sprite[i].y-p->pos.y;
        double const distance=std::hypot(dx,dy);
        if (distance>2048.) continue;
        int const angle=xrShield.buildAngle&2047;
        vec3_t const position={p->pos.x+int32_t(std::lround(distance*std::cos(angle*Pi/1024.))),
                               p->pos.y+int32_t(std::lround(distance*std::sin(angle*Pi/1024.))),sprite[i].z};
        setsprite(i,&position);
        sprite[i].ang=angle;
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE"))
        {
            static int32_t lastLog=-1000;
            if (int32_t(lockclock)-lastLog>=TICRATE)
            {
                lastLog=int32_t(lockclock);
                LOG_F(INFO,"VR shield actor: sprite=%d distance=%.0f angle=%d body=%d.",int(i),distance,angle,fix16_to_int(p->q16ang)&2047);
            }
        }
    }
}

// One hand's swing (the weapon hand's, or the off hand's own melee): the weapon's inertia, the tip speed, swing
// start and end, and the press of the game's input. raiseGuard: this hand also guards, so a raise that ends in
// the guard zone is a guard and not a swing (a rising start waits while the hand keeps rising, up to 0.35 s, to
// see where it goes).
// False: no pose for the hand.
static double meleeStallAt;   // EDUKE32_XR_TEST_SWING_STALL
static bool meleeSwingStep(MeleeState &st, int hand, int input, double now, uint64_t &press, bool raiseGuard)
{
    auto const p=g_player[myconnectindex].ps;
    auto const &w=st.geometry;
    auto const &in=rawInput.hands[hand];
    st.hand=hand;
    if (!in.gripValid || !validPose(in.gripPose) || !in.aimValid || !validPose(in.aimPose))
    {
        static double lastWhy;
        if (now-lastWhy>2. && sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE"))
        { lastWhy=now; LOG_F(INFO,"VR melee idle: hand=%d grip=%d aim=%d.",hand,int(in.gripValid),int(in.aimValid)); }
        st.simValid=false; st.pending=false; return false;
    }
    XrVector3f const grip=in.gripPose.position;
    XrVector3f const axis=vnormal(rotate(in.aimPose.orientation,{0,0,-1}),{0,0,-1});
    XrVector3f const tipTarget=vadd(grip,vscale(axis,w.front));
    float const dt=st.simValid ? float(std::min(.1,std::max(1e-4,now-st.lastTime))) : 0.f;
    // Keep the grip tracked. Adapt Ancient Dungeon's distance-dependent
    // rotation follow to the model axis, including translation of the wrist.
    bool const reset=!st.simValid || now-st.lastTime>.1 || vlength(vsub(grip,st.grip))>.30f;
    float speed=0.f;
    if (reset)
    {
        st.simAxis=axis; st.armed=false; st.pending=st.swinging=false;
        for (auto &sample:st.recent) sample={};
    }
    else
    {
        auto const travel=vsub(grip,st.grip);
        float const gripSpeed=in.gripVelocityValid ? vlength(in.gripVelocity) : 0.f;
        float const tipSpeed=vlength(vsub(tipTarget,vadd(st.grip,vscale(st.axis,w.front))))/dt;
        speed=std::min(15.f,std::max(std::max(gripSpeed,vlength(travel)/dt),tipSpeed));
        float const gap=vlength(vsub(tipTarget,st.simTip));
        float const response=std::max(.018f,std::min(.065f,.016f+.003f*w.hitTics));
        float const follow=std::max(.28f,1.f-6.f*gap);
        float const blend=1.f-std::exp(-dt*(.55f+follow)/response);
        auto const dragged=vnormal(vsub(st.simTip,grip),axis);
        auto const target=now<st.bonkUntil ? st.bonkAxis : axis;
        auto lag=vnormal(vadd(vscale(dragged,1.f-blend),vscale(target,blend)),axis);
        // Bound lag to 25 degrees without snapping to the other side.
        auto const lateral=vsub(lag,vscale(axis,dot(lag,axis)));
        st.simAxis=dot(lag,axis)<.9063f ? vnormal(vadd(axis,vscale(lateral,.4663f/std::max(.0001f,vlength(lateral)))),axis) : lag;
    }
    st.simTip=vadd(grip,vscale(st.simAxis,w.front));
    st.grip=grip; st.axis=axis; st.lastTime=now; st.simValid=true;
    // Speed: mean of the last frames within 60 ms (AD VR averages 5 frames).
    st.recent[st.next++%8]={now,speed};
    {
        float sum=0.f; int count=0;
        for (auto const &sample:st.recent) if (now-sample.time<=.06) { sum+=sample.speed; ++count; }
        st.speed=count ? sum/count : 0.f;
    }
    // Track changes of direction independently of smoothed speed. A
    // backhand can reverse in less than the 60 ms averaging window.
    auto const step=reset ? XrVector3f{} : vsub(tipTarget,st.lastTip);
    st.lastTip=tipTarget;
    // ---- swings ----
    float const start=std::min(.85f,.4f*w.fullSpeed), end=.65f*start;
    float const cooldown=std::max(.2f,std::min(1.f,.6f*w.cycleTics/30.f));
    auto startSwing=[&](XrVector3f from, float peak) {
        st.stroke=step; st.swinging=true; st.armed=false; st.swingStart=now; st.lastPulse=now;
        st.peak=std::max(peak,st.speed); st.fromAxis=from; st.peakAxis=st.simAxis;
        // Fire, Quick_Kick, Alt_Fire and Open are pressed by the game itself from the synced swing, for its own
        // tics (G_VRMeleePressInput); other functions by this input.
        st.input=input;
        st.pulseFunction=G_VRMeleeGamePress(input) ? -1 : input; st.pulseUntil=now+.1;
        st.pulseClock=int32_t(lockclock)+2*TICSPERFRAME;   // seen by at least two game tics
        st.pulseFrame=p->kickback_pic; st.pulseQuick=p->quick_kick; st.pulseReacted=false;
        // Long enough for the game's hit frame, however it is timed.
        st.latchUntil=now+std::max(.6,(w.hitTics+8)/30.);
        st.latchClock=int32_t(lockclock)+(w.hitTics+10)*TICSPERFRAME;   // a slow machine runs the game slower
        st.swingSequence=++meleeSequence;
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE"))
            LOG_F(INFO,"VR melee swing: start hand=%d speed=%.2f m/s full=%.2f sequence=%d.",hand,st.speed,w.fullSpeed,st.swingSequence);
        // EDUKE32_XR_TEST_SWING_STALL=SECONDS: the client stalls right after a swing starts (a hitch under load),
        // so its packets stop while the swing is pressed (a press must still be one strike on the server).
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_SWING_STALL")) meleeStallAt=now+.07;   // after the press went out
    };
    if (meleeStallAt>0. && now>=meleeStallAt)
    {
        meleeStallAt=0.;
        double const seconds=std::max(0.,std::min(2.,std::atof(sdlayer_getenv_cached("EDUKE32_XR_TEST_SWING_STALL"))));
        LOG_F(INFO,"VR melee test stall: %.2f s.",seconds);
        std::this_thread::sleep_for(std::chrono::milliseconds(int(seconds*1000.)));
    }
    if (st.swinging && !reset)
    {
        bool const reverse=vlength(st.stroke)>.09f && vlength(step)>.003f
            && dot(st.stroke,step)<-.4f*vlength(st.stroke)*vlength(step);
        if (reverse && now-st.swingStart>.095)
        {
            st.swinging=false; st.armed=true; st.swingEnd=now;
        }
        else st.stroke=vadd(st.stroke,step);
    }
    if (st.pending)
    {
        st.pendingPeak=std::max(st.pendingPeak,st.speed);
        if (meleeGuardZone(hand))
        {
            // A raise into the guard: no swing; swings re-arm once the hand has slowed down.
            st.pending=false; st.armed=false; st.lastPulse=now;
            if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE")) LOG_F(INFO,"VR melee swing: raise into the guard, no swing (hand=%d).",hand);
        }
        else if (!meleeRaising(hand) || now-st.pendingSince>=.35 || st.speed<end)
        {
            st.pending=false;
            if (st.pendingPeak>=start) startSwing(st.pendingFrom,st.pendingPeak);
        }
    }
    else if (!st.swinging)
    {
        if (st.speed<end || speed<end) st.armed=true;
        if (st.armed && !st.throwHeld && st.speed>=start && now-st.lastPulse>=cooldown)
        {
            if (raiseGuard && meleeRaising(hand) && !meleeGuardZone(hand))
            { st.pending=true; st.pendingSince=now; st.pendingFrom=st.simAxis; st.pendingPeak=st.speed; st.armed=false; }
            else startSwing(st.simAxis,st.speed);
        }
    }
    else
    {
        // The sweep runs from the axis at the start to the latest one (the whole arc so far), not only to the
        // fastest moment: the game's hit frame comes later than the peak.
        if (st.speed>st.peak) st.peak=st.speed;
        st.peakAxis=st.simAxis;
        if (st.speed<end || now-st.swingStart>.6)
        {
            st.swinging=false; st.swingEnd=now; st.armed=st.speed<end;
            if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE"))
                LOG_F(INFO,"VR melee swing: end hand=%d peak=%.2f m/s scale=%.3f.",hand,st.peak,meleeScale(w,st.peak)/double(VRMeleeScaleOne));
        }
    }
    if (st.pulseFunction>=0)
    {
        // Pressed for two game tics at least, and on until the game reacts (its weapon frame or kick counter
        // moves: a slow frame or a weapon still coming up must not lose the swing), at most 6 game tics.
        if (p->kickback_pic!=st.pulseFrame || p->quick_kick!=st.pulseQuick) st.pulseReacted=true;
        bool const minimum=now<st.pulseUntil || int32_t(lockclock)-st.pulseClock<0;
        bool const waiting=!st.pulseReacted && now<st.swingStart+1. && int32_t(lockclock)-st.pulseClock<4*TICSPERFRAME;
        if (minimum || waiting) press|=uint64_t(1)<<st.pulseFunction;
        else st.pulseFunction=-1;
    }
    return true;
}

// The off hand's own melee (`melee offhand ...`: AMC Squad's loadout knife on Quick_Kick), whatever weapon is held.
static VRGameProfile::Melee const *meleeOffEntry()
{
    auto const p=g_player[myconnectindex].ps;
    if (!p || (unsigned)p->i>=MAXSPRITES) return nullptr;
    if (akimboActive()) return nullptr;   // the off hand holds the second gun
    for (auto const &entry:gameProfile().melee)
    {
        if (entry.weapon!=VRGameProfile::MeleeOffHandSlot || entry.kind!=VRGameProfile::MeleeSwing) continue;
        bool holds=true;
        for (auto const &c:entry.conds)
        {
            int const v=Gv_GetVar(c.var,p->i,myconnectindex);
            holds=holds && (c.mode==0 ? v==c.value : c.mode==1 ? v!=c.value : c.mode==2 ? v>c.value : v<c.value);
        }
        if (holds) return &entry;
    }
    return nullptr;
}

// Once per display frame (publishInput): follow the weapon hand, detect swings, guards and throws, and
// press the game's inputs. Returns the buttons to add; `strip` the ones to take away.
static uint64_t updateMelee(uint32_t const down[2], bool cursorOn, uint64_t &strip)
{
    using namespace eduke_xr;
    strip=0;
    uint64_t press=0;
    double const now=meleeNow();
    g_vrMeleeHitHook=meleeHitHook;
    g_vrSoundHook=shieldSoundHook;
    g_vrWorldMovedHook=shieldWorldMoved;
    int kind=-1;
    auto const entry=meleeEntry(kind);
    auto const p=g_player[myconnectindex].ps;
    bool const playing=p && (p->gm & MODE_GAME) && !ud.recstat && (unsigned)p->i<MAXSPRITES && sprite[p->i].extra>0 && inputValid();
    if (!playing) kind=-1;
    if (p && (p->curr_weapon!=xrMelee.weapon || kind!=xrMelee.kind || entry!=xrMelee.geometry.entry))
    {
        xrMelee.weapon=p->curr_weapon; xrMelee.kind=kind; xrMelee.simValid=false; xrMelee.swinging=false; xrMelee.latchUntil=0.; xrMelee.latchClock=int32_t(lockclock);
        xrMelee.offHand=entry && entry->offHand;
        if (xrMelee.armedGadgetFunction<0) xrMelee.throwHeld=false;
        xrMelee.geometry=meleeWeapon(entry,kind);
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE") && kind>=0)
            LOG_F(INFO,"VR melee weapon: slot=%d kind=%d model=%d front=%.2f back=%.2f radius=%.2f hit=%d cycle=%d heaviness=%.2f omega=%.1f full=%.2f m/s offhand=%d.",
                  p->curr_weapon,kind,int(xrMelee.geometry.model),xrMelee.geometry.front,xrMelee.geometry.back,xrMelee.geometry.radius,
                  xrMelee.geometry.hitTics,xrMelee.geometry.cycleTics,xrMelee.geometry.heaviness,xrMelee.geometry.omega,
                  xrMelee.geometry.fullSpeed,int(xrMelee.offHand));
    }
    else if (kind>=0 && !xrMelee.geometry.model)
    {
        // A held model shown only once the game draws the weapon (a HUD-mapped one): measure it when it appears.
        static double lastLook;
        if (now-lastLook>.5)
        {
            lastLook=now;
            auto const w=meleeWeapon(entry,kind);
            if (w.model)
            {
                xrMelee.geometry=w;
                if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE"))
                    LOG_F(INFO,"VR melee weapon model: slot=%d front=%.2f back=%.2f radius=%.2f full=%.2f m/s.",p->curr_weapon,w.front,w.back,w.radius,w.fullSpeed);
            }
        }
    }
    if (!vr_melee || cursorOn || !playing || uiOverGame())
    {
        static double lastWhy;
        if (vr_melee && kind>=0 && now-lastWhy>2. && sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE"))
        { lastWhy=now; LOG_F(INFO,"VR melee idle: cursor=%d playing=%d.",int(cursorOn),int(playing)); }
        for (auto st:{&xrMelee,&xrMeleeOff})
        { st->simValid=st->guard=st->throwHeld=st->swinging=st->pending=st->armed=false; st->pulseFunction=-1; }
        if (xrShield.guard && sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE")) LOG_F(INFO,"VR shield guard: down (melee idle).");
        xrShield.guard=false;
        return 0;
    }
    auto const &w=xrMelee.geometry;
    int const hand=aimHand();
    // ---- the worn shield: raised into the guard zone, its face to the front, it holds the game's block ----
    {
        bool up=false;
        float facing=0.f;
        int const shield=shieldHand();
        if (shieldHolds() && unsigned(shield)<2 && rawInput.hands[shield].gripValid && validPose(rawInput.hands[shield].gripPose))
        {
            // Not while the weapon hand's attack is pressed and its hit frames run (the game drops its shield to attack,
            // and Demon Throne throws the hammer when its fire comes with the block held).
            bool const attacking=xrMelee.swinging || meleeLatched(xrMelee,now) || xrMelee.throwHeld || xrMelee.holdFunction>=0
                || xrMelee.throwPulseFunction>=0;
            bool const facesFront=shieldFacesFront(shield,facing);
            up=meleeGuardZone(shield) && facesFront && !attacking;
        }
        if (up!=xrShield.guard && sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE"))
        {
            if (up) LOG_F(INFO,"VR shield guard: up hand=%d facing=%.2f.",shield,facing);
            else LOG_F(INFO,"VR shield guard: down after %.2f s (facing=%.2f).",now-xrShield.since,facing);
        }
        if (up && !xrShield.guard) xrShield.since=now;
        xrShield.guard=up;
        if (up) press|=uint64_t(1)<<gameProfile().shield.block;
    }
    // ---- hand velocity history (throws) ----
    if (hand>=0 && rawInput.hands[hand].gripVelocityValid)
        xrMelee.vrecent[xrMelee.vnext++%16]={now,rawInput.hands[hand].gripVelocity};
    auto releaseVelocity=[&](XrVector3f &velocity) {
        // AD VR (ThrowingKnifeBase.OnThrow) and the pipebomb: the fastest hand sample of the last 120 ms.
        float best=0.f;
        for (auto const &sample:xrMelee.vrecent)
            if (now-sample.time<=.12) { float const s=vlength(sample.velocity); if (s>best) { best=s; velocity=sample.velocity; } }
        return best;
    };
    auto latchThrow=[&](XrVector3f velocity, float speed, int actor) {
        xrMelee.throwLatched=true; xrMelee.throwUntil=now+1.2; xrMelee.throwClock=int32_t(lockclock)+40*TICSPERFRAME; xrMelee.throwVelocity=velocity; xrMelee.throwSpeed=speed;
        xrMelee.throwGrip=rawInput.hands[hand].gripPose.position; xrMelee.throwSequence=++meleeSequence; xrMelee.throwActor=actor;
        // The throwing motion is no swing: end any swing latch and re-arm only once the hand has slowed down.
        xrMelee.swinging=false; xrMelee.armed=false; xrMelee.pending=false; xrMelee.pulseFunction=-1;
        xrMelee.latchUntil=0.; xrMelee.latchClock=int32_t(lockclock);
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE"))
            LOG_F(INFO,"VR melee throw: speed=%.2f m/s velocity=%.2f,%.2f,%.2f actor=%d sequence=%d.",speed,velocity.x,velocity.y,velocity.z,actor,xrMelee.throwSequence);
    };
    if (xrMelee.throwLatched && now>xrMelee.throwUntil && int32_t(lockclock)-xrMelee.throwClock>=0) xrMelee.throwLatched=false;
    // The weapon hand's trigger (the left one while an off-hand weapon is out: Demon Throne's knight).
    bool const trigger=hand>=0 && (rawInput.hands[hand].buttons & rawInput.hands[hand].activeButtons & ButtonSelect) && (down[hand]&ButtonSelect);
    // ---- an armed gadget throw (a grenade picked on the gadget wheel) ----
    if (xrMelee.armedGadgetFunction>=0)
    {
        strip|=uint64_t(1)<<gamefunc_Fire;
        if (trigger) xrMelee.throwHeld=true;
        else if (xrMelee.throwHeld)
        {
            xrMelee.throwHeld=false;
            XrVector3f velocity{};
            float const speed=releaseVelocity(velocity);
            if (speed>=1.f)
            {
                latchThrow(velocity,speed,-1);
                xrMelee.throwPulseFunction=xrMelee.armedGadgetFunction; xrMelee.throwPulseUntil=now+.12; xrMelee.throwPulseClock=int32_t(lockclock)+2*TICSPERFRAME;
            }
            xrMelee.armedGadgetFunction=-1;
        }
        else if (now>xrMelee.armedUntil) xrMelee.armedGadgetFunction=-1;
    }
    if (xrMelee.throwPulseFunction>=0)
    {
        if (now<xrMelee.throwPulseUntil || int32_t(lockclock)-xrMelee.throwPulseClock<0) press|=uint64_t(1)<<xrMelee.throwPulseFunction;
        else xrMelee.throwPulseFunction=-1;
    }
    if (xrMelee.holdFunction>=0)
    {
        if (int32_t(lockclock)-xrMelee.holdClock<0) press|=uint64_t(1)<<xrMelee.holdFunction;
        else xrMelee.holdFunction=-1;
    }
    // ---- the off hand's own melee (AMC Squad's loadout knife), beside whatever the weapon hand holds ----
    {
        int const off=hand>=0 ? 1-hand : -1;
        auto const offEntry=off>=0 && !xrMelee.offHand && !twoHand.engaged
            && !(rawInput.hands[off].buttons & rawInput.hands[off].activeButtons & ButtonGrip) ? meleeOffEntry() : nullptr;
        if (offEntry!=xrMeleeOff.offEntry)
        {
            xrMeleeOff.offEntry=offEntry; xrMeleeOff.simValid=false; xrMeleeOff.swinging=false; xrMeleeOff.pending=false;
            xrMeleeOff.latchUntil=0.; xrMeleeOff.latchClock=int32_t(lockclock); xrMeleeOff.pulseFunction=-1;
            xrMeleeOff.kind=offEntry ? VRGameProfile::MeleeSwing : -1;
            MeleeWeapon g; g.entry=offEntry; g.kind=xrMeleeOff.kind;
            if (offEntry)
            {
                g.hitTics=offEntry->hitTics>0 ? offEntry->hitTics : 7; g.cycleTics=offEntry->cycleTics>0 ? offEntry->cycleTics : 14;
                if (offEntry->length>0.f) g.front=offEntry->length;
                g.heaviness=std::max(0.f,std::min(1.f,(std::max<float>(g.hitTics,g.cycleTics*.5f)-5.f)/15.f));
                g.omega=30.f+(9.f-30.f)*g.heaviness;
                g.fullSpeed=(2.6f+4.5f*std::min(g.front,1.2f))*(1.f-.25f*g.heaviness);
                if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE"))
                    LOG_F(INFO,"VR melee off hand: hand=%d front=%.2f hit=%d cycle=%d heaviness=%.2f omega=%.1f full=%.2f m/s.",off,g.front,g.hitTics,g.cycleTics,
                          g.heaviness,g.omega,g.fullSpeed);
            }
            xrMeleeOff.geometry=g;
        }
        if (offEntry) meleeSwingStep(xrMeleeOff,off,offEntry->input,now,press,false);
        else xrMeleeOff.simValid=false;
    }
    if (kind<0 || hand<0 || xrMelee.armedGadgetFunction>=0)
    {
        static double lastWhy;
        if (kind>=0 && now-lastWhy>2. && sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE"))
        { lastWhy=now; LOG_F(INFO,"VR melee idle: hand=%d armed=%d.",hand,xrMelee.armedGadgetFunction); }
        xrMelee.simValid=false; return press;
    }
    if (kind==VRGameProfile::MeleeBow)
    {
        // Only the string shoots: Fire is held while it is drawn, and the game looses when it is let go.
        strip|=uint64_t(1)<<gamefunc_Fire;
        if (xrBow.fire || int32_t(lockclock)-xrBow.pressClock<0) press|=uint64_t(1)<<gamefunc_Fire;
        return press;
    }
    if (kind==VRGameProfile::MeleeCharge)
    {
        // Hold to charge (the trigger stays Fire), release to throw from the hand.
        if (trigger) xrMelee.throwHeld=true;
        else if (xrMelee.throwHeld)
        {
            xrMelee.throwHeld=false;
            XrVector3f velocity{};
            float const speed=releaseVelocity(velocity);
            if (speed>=1.f) latchThrow(velocity,speed,-1);
            else
            {
                // A release without a throw still lets the game throw (its own direction): no latch.
                if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE")) LOG_F(INFO,"VR melee throw: release too slow (%.2f m/s).",speed);
            }
        }
        return press;
    }
    if (kind!=VRGameProfile::MeleeSwing) { xrMelee.simValid=false; return press; }
    // ---- a swung weapon: the trigger no longer attacks ----
    strip|=uint64_t(1)<<gamefunc_Fire;
    if (entry && entry->trigger>=0 && trigger) press|=uint64_t(1)<<entry->trigger;
    if (entry && (entry->throwKey>=0 || entry->throwActor>=0))
    {
        // An off-hand weapon's trigger throws; whatever that hand's trigger is bound to waits. The weapon hand's
        // own trigger is Fire (stripped above), so with Left-handed weapons the other trigger keeps its binding.
        if (hand!=(vr_lefthanded ? 0 : 1)) strip|=uint64_t(1)<<triggerBinding();
        // The trigger throws: hold it, swing, let go. throwkey: presses that key (a separate thrown item);
        // throwactor: the weapon itself, as the game's own throw (its input, and `hold` held through the wind-up).
        if (trigger) xrMelee.throwHeld=true;
        else if (xrMelee.throwHeld)
        {
            xrMelee.throwHeld=false;
            XrVector3f velocity{};
            float const speed=releaseVelocity(velocity);
            if (speed>=1.f)
            {
                latchThrow(velocity,speed,entry->throwActor);
                xrMelee.throwPulseFunction=entry->throwKey>=0 ? entry->throwKey : entry->input;
                xrMelee.throwPulseUntil=now+.12; xrMelee.throwPulseClock=int32_t(lockclock)+2*TICSPERFRAME;
                if (entry->throwActor>=0 && entry->throwHold>=0)
                { xrMelee.holdFunction=entry->throwHold; xrMelee.holdClock=int32_t(lockclock)+(w.hitTics+4)*TICSPERFRAME; }
            }
        }
    }
    bool const guardsWithHand=entry && (entry->block>=0 || entry->parry>=0) && !entry->blockOther;
    if (!meleeSwingStep(xrMelee,hand,entry ? entry->input : gamefunc_Fire,now,press,guardsWithHand)) return press;
    // ---- guard (block) and parry ----
    int const blockFunction=entry ? entry->block : -1;
    if (blockFunction>=0 || (entry && entry->parry>=0))
    {
        int const guardHand=entry->blockOther ? 1-hand : hand;
        auto const &g=rawInput.hands[guardHand];
        float const guardSpeed=g.gripVelocityValid ? vlength(g.gripVelocity) : 0.f;
        // With the weapon hand: not during a swing or its follow-through (0.3 s), unless the hand is rising.
        bool const swingHand=guardHand==hand;
        bool const guard=meleeGuardZone(guardHand)
            && (!swingHand || meleeRaising(guardHand) || xrMelee.guard
                || (!xrMelee.swinging && now-xrMelee.swingEnd>.3 && xrMelee.speed<w.fullSpeed*.4f));
        if (guard && !xrMelee.guard)
        {
            xrMelee.guardSince=now; xrMelee.guardEntrySpeed=guardSpeed;
            float best=0.f;
            if (guardHand==hand) for (auto const &sample:xrMelee.vrecent) if (now-sample.time<=.15) best=std::max(best,vlength(sample.velocity));
            best=std::max(best,guardSpeed);
            if (entry->parry>=0 && best>=1.5f) xrMelee.parryPulseUntil=now+.1;
            if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE"))
                LOG_F(INFO,"VR melee guard: up hand=%d entry=%.2f m/s parry=%d.",guardHand,best,int(entry->parry>=0 && best>=1.5f));
        }
        else if (!guard && xrMelee.guard && sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE"))
            LOG_F(INFO,"VR melee guard: down after %.2f s.",now-xrMelee.guardSince);
        xrMelee.guard=guard;
        if (guard && blockFunction>=0) press|=uint64_t(1)<<blockFunction;
        if (entry->parry>=0 && now<xrMelee.parryPulseUntil) press|=uint64_t(1)<<entry->parry;
    }
    else xrMelee.guard=false;
    return press;
}

// Weapon and gadget wheels (after Q3VR's controller mode). Hold a wheel's button to open it in
// front of that hand (weapon wheel: right hand, right stick click / Index right trackpad touch,
// else hold the turn stick up; gadget wheel: left hand, left stick click / Index left trackpad
// touch), frozen to the hand's direction at that moment. Turning the wrist ~22 degrees moves a
// pointer bead (with a beam from the hand) across the ring; the slot under it lights up; release
// to pick. Weapons switch through the native weapon keys (networked input; pressing again for the
// Expander/Flamethrower toggles), gadgets through the native inventory keys.
struct Wheel
{
    bool gadgets=false;
    bool open=false, hapticPending=false;
    double openedAt=0;
    mutable float displayFraction=0;
    int hand=1;
    XrVector3f centre{}, forward{}, right{}, up{};
    XrVector3f faceRight{}, faceUp{}, faceBack{}; // display frame: upright, facing the head at opening
    float pointerX=0.f, pointerY=0.f;              // pointer on the ring, radius 1 = slot circle
    int hovered=-1;
    int slots[24]{};
    unsigned count=0;
    int target=-1, lastCurrent=-1;
    double deadline=0, pressUntil=0, waitUntil=0;
    // Weapon wheel, co-op: teammates listed right of the ring (pointer past the ring to the right);
    // letting go on one teleports you next to them.
    int players[MAXPLAYERS]{};
    unsigned playerCount=0;
    int hoveredPlayer=-1;
};
static Wheel wheel, gadgetWheel{true};

// ---- Revolver fanning (vr_fanning 1, VR Setup > Revolver fanning; docs/vr/FANNING.md) ----
// While a weapon with a `fan` line is held, the off hand brought above the gun's hammer and swept DOWN across it
// presses the game's input (Fire) once: the sweep's sequence travels in the shot sample (VRMeleeFan) and the game makes
// the press itself when the weapon is ready (G_VRMeleePressInput), so repeated sweeps fan at the game's own rate and
// co-op servers see exactly one press per sweep. Everything here is in the gun's frame: metres from the weapon hand's
// grip along its aim (x right, y up, z back).
namespace
{
struct FanState
{
    VRGameProfile::Fan const *entry=nullptr;
    int weapon=-1, hand=-1;
    XrVector3f lo{}, hi{};   // the hammer box
    int source=-1;           // 0 fallback box, 1 the held model's rear-top, 2 its tag_hammer
    int model=-1;
    double lastLook=0.;
    bool prevValid=false; XrVector3f prev{}; double prevTime=0.;
    bool armed=false; double armedAt=-10.;
    double lastFan=-10., lastWhy=-10.;
    struct VSample { double time; XrVector3f v; } recent[16]{};
    unsigned next=0;
    uint8_t sequence=0; int input=-1; double latchUntil=0.; int32_t latchClock=0;
    int pulseFunction=-1; double pulseUntil=0.; int32_t pulseClock=0;
    int count=0;
    // the game's own fan: hold its function from a dwell above the hammer to the sweep
    bool holding=false; double aboveSince=-1., awaySince=-1., lostAt=-1., holdSince=0.; int32_t holdClock=0, releasedClock=0;
    bool fanSeenUp=false;   // the game's fan state rose during this hold (a drop back to 0 means the game put it down)
} xrFan;
constexpr float FanHandRadius=.03f;     // the off hand's palm edge around its grip point
constexpr float FanAboveHeight=.30f;    // how far above the hammer a sweep may start
constexpr float FanAboveSide=.06f;      // ... and how far beside it
constexpr double FanArmTime=.8;         // the hand was above the hammer at most this long before the sweep
constexpr double FanCooldown=.08;       // a jittery pass is one sweep
constexpr double FanDwell=.12;          // the off hand rests above the hammer this long before the fan comes up
constexpr double FanAwayRelease=.08;    // filter brief tracking jitter before releasing Alt Fire
}
// The fan mode in use: 1 the game's own fan (the profile names it), 2 one press of `input` per sweep, 0 off.
static int fanMode(VRGameProfile::Fan const &entry)
{
    if (!vr_fanning) return 0;
    return vr_fanning==1 && entry.hold>=0 && entry.stateVar>=0 ? 1 : 2;
}
// The local game's lock list holds a target (the haptic and letting go when empty; -1 = unknown).
static int fanLocks(VRGameProfile::Fan const &entry)
{
    // A co-op client runs no script for its own player: the server's copy (PACKET_VR_FANSTATE); none received: unknown.
    if (entry.targets<0) return -1;
    if (g_netClient) { int state, locks; return G_VRPlayerVarsSynced(state,locks) ? locks : -1; }
    auto const &array=aGameArrays[entry.targets];
    int count=0;
    for (int i=1;i<int(array.size) && i<7;++i) if (Gv_GetArrayValue(entry.targets,i)!=-1) ++count;
    return count;
}

static bool fanConditions(VRGameProfile::Fan const &entry, int spriteNum)
{
    for (auto const &c:entry.conds)
    {
        int const v=Gv_GetVar(c.var,spriteNum,myconnectindex);
        if (!(c.mode==0 ? v==c.value : c.mode==1 ? v!=c.value : c.mode==2 ? v>c.value : v<c.value)) return false;
    }
    return true;
}
static VRGameProfile::Fan const *fanEntry()
{
    auto const p=g_player[myconnectindex].ps;
    if (!p || (unsigned)p->curr_weapon>=MAX_WEAPONS || (unsigned)p->i>=MAXSPRITES) return nullptr;
    for (auto const &entry:gameProfile().fans)
        if (entry.weapon==p->curr_weapon && fanConditions(entry,p->i)) return &entry;
    return nullptr;
}

// The hammer box: the held model's tag_hammer (a box 7 x 6 x 7 cm about it), else the rear-top of its frame (the rear
// 30 % of its length, at most 8 cm, and the top 35 % of its height, at most 6 cm), else a box above and behind the grip.
static void fanRegion(FanState &f, int hand)
{
    f.source=0; f.model=-1;
    f.lo={-.045f,.03f,-.03f}; f.hi={.045f,.10f,.07f};
    auto const family=effectiveWeaponFamily();
    int const tile=family!=XRWeaponFamily::Unsupported && G_XRModelsEnabled() ? weaponModelTile(family) : -1;
    int const model=tile>=0 ? md_tilehasmodel(tile,0) : -1;
    vec3f_t palm{}, mins{}, maxs{}, hammer{};
    if (model<0 || !(md3_gettagposition(model,hand ? "tag_palm_right" : "tag_palm_left",&palm) || md3_gettagposition(model,"tag_grip",&palm)))
        return;
    f.model=model;
    // Model axes: x forward, y right, z up; tags 64 units per metre.
    auto const toLocal=[&](float x, float y, float z) { return XrVector3f{y-palm.y/64.f,z-palm.z/64.f,-(x-palm.x/64.f)}; };
    if (md3_gettagposition(model,"tag_hammer",&hammer))
    {
        auto const c=toLocal(hammer.x/64.f,hammer.y/64.f,hammer.z/64.f);
        f.lo={c.x-.035f,c.y-.03f,c.z-.035f}; f.hi={c.x+.035f,c.y+.03f,c.z+.035f};
        f.source=2;
        return;
    }
    if (!md3_getframebounds(model,0,&mins,&maxs)) return;
    float const scale=(maxs.x-mins.x)>256.f ? 1.f/4096.f : 1.f/64.f;   // raw vertex units (as meleeWeapon)
    float const x0=mins.x*scale, length=(maxs.x-mins.x)*scale, z1=maxs.z*scale, height=(maxs.z-mins.z)*scale;
    if (length<.05f || height<.02f) return;
    float const x1=x0+std::min(.3f*length,.08f), z0=z1-std::min(.35f*height,.06f);
    auto const a=toLocal(x0,mins.y*scale,z0), b=toLocal(x1,maxs.y*scale,z1);
    f.lo={std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};
    f.hi={std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};
    f.source=1;
}

// Segment a..b against the box lo..hi (slabs).
static bool fanSegmentHits(XrVector3f a, XrVector3f b, XrVector3f lo, XrVector3f hi)
{
    float t0=0.f, t1=1.f;
    float const A[3]={a.x,a.y,a.z}, B[3]={b.x,b.y,b.z}, L[3]={lo.x,lo.y,lo.z}, H[3]={hi.x,hi.y,hi.z};
    for (int i=0;i<3;++i)
    {
        float const d=B[i]-A[i];
        if (std::fabs(d)<1e-7f) { if (A[i]<L[i] || A[i]>H[i]) return false; continue; }
        float u0=(L[i]-A[i])/d, u1=(H[i]-A[i])/d;
        if (u0>u1) std::swap(u0,u1);
        t0=std::max(t0,u0); t1=std::min(t1,u1);
        if (t0>t1) return false;
    }
    return true;
}

static bool fanLatched(double now)
{
    return xrFan.sequence && (now<xrFan.latchUntil || int32_t(lockclock)-xrFan.latchClock<0);
}

// Once per display frame, after updateMelee. Returns buttons to add (only for an input the game cannot press itself).
static uint64_t updateFanning(bool cursorOn)
{
    double const now=meleeNow();
    uint64_t press=0;
    if (xrFan.pulseFunction>=0)
    {
        if (now<xrFan.pulseUntil || int32_t(lockclock)-xrFan.pulseClock<0) press|=uint64_t(1)<<xrFan.pulseFunction;
        else xrFan.pulseFunction=-1;
    }
    auto const p=g_player[myconnectindex].ps;
    int const hand=aimHand(), off=hand>=0 ? 1-hand : -1;
    bool const playing=p && (p->gm & MODE_GAME) && !ud.recstat && (unsigned)p->i<MAXSPRITES && sprite[p->i].extra>0 && !p->dead_flag && inputValid() && !uiOverGame();
    auto const found=vr_fanning && playing && !cursorOn && off>=0 ? fanEntry() : nullptr;
    auto const entry=found && fanMode(*found) ? found : nullptr;
    bool const test=sdlayer_getenv_cached("EDUKE32_XR_TEST_FAN")!=nullptr;
    auto idle=[&](char const *why) {
        if (test && entry && now-xrFan.lastWhy>2.) { xrFan.lastWhy=now; LOG_F(INFO,"VR fan idle: %s.",why); }
        if (xrFan.holding && test) LOG_F(INFO,"VR fan hold: let go (%s).",why);
        xrFan.prevValid=false; xrFan.armed=false; xrFan.holding=false; xrFan.aboveSince=xrFan.awaySince=-1.;
        return press;
    };
    if (!entry) { xrFan.entry=nullptr; xrFan.weapon=-1; return idle("no fan weapon"); }
    if (entry!=xrFan.entry || p->curr_weapon!=xrFan.weapon || hand!=xrFan.hand)
    {
        xrFan.entry=entry; xrFan.weapon=p->curr_weapon; xrFan.hand=hand; xrFan.prevValid=false; xrFan.armed=false;
        xrFan.holding=false; xrFan.aboveSince=xrFan.awaySince=-1.;
        fanRegion(xrFan,hand); xrFan.lastLook=now;
        if (test)
            LOG_F(INFO,"VR fan weapon: slot=%d source=%s model=%d box=%.3f,%.3f,%.3f..%.3f,%.3f,%.3f speed=%.2f m/s input=%d.",p->curr_weapon,
                  xrFan.source==2 ? "tag_hammer" : xrFan.source==1 ? "model rear-top" : "fallback box",xrFan.model,xrFan.lo.x,xrFan.lo.y,xrFan.lo.z,
                  xrFan.hi.x,xrFan.hi.y,xrFan.hi.z,entry->speed,entry->input);
    }
    else if (now-xrFan.lastLook>.5)
    {
        // A held model that shows only once the game draws the weapon (a HUD-mapped one): measure it when it appears.
        xrFan.lastLook=now;
        int const before=xrFan.model;
        fanRegion(xrFan,hand);
        if (test && xrFan.model!=before)
            LOG_F(INFO,"VR fan model: source=%s model=%d box=%.3f,%.3f,%.3f..%.3f,%.3f,%.3f.",
                  xrFan.source==2 ? "tag_hammer" : xrFan.source==1 ? "model rear-top" : "fallback box",xrFan.model,xrFan.lo.x,xrFan.lo.y,xrFan.lo.z,
                  xrFan.hi.x,xrFan.hi.y,xrFan.hi.z);
    }
    auto const &g=rawInput.hands[hand], &o=rawInput.hands[off];
    if (!g.gripValid || !validPose(g.gripPose) || !g.aimValid || !validPose(g.aimPose) || !o.gripValid || !validPose(o.gripPose))
    {
        // A hand lost for a moment (one controller hides the other) does not let go: that would fire the volley.
        if (xrFan.lostAt<0.) xrFan.lostAt=now;
        if (xrFan.holding && now-xrFan.lostAt<.25) return press;
        return idle("no hand pose");
    }
    xrFan.lostAt=-1.;
    if (twoHand.engaged) return idle("off hand gripping");
    if (wheel.open || gadgetWheel.open) return idle("wheel open");
    if (akimboActive()) return idle("off hand holds a gun");
    // The off hand in the gun's frame, and its velocity relative to the gun hand.
    XrQuaternionf const q=g.aimPose.orientation, inv{-q.x,-q.y,-q.z,q.w};
    XrVector3f const P=rotate(inv,vsub(o.gripPose.position,g.gripPose.position));
    if (o.gripVelocityValid)
    {
        XrVector3f v=o.gripVelocity;
        if (g.gripVelocityValid) v=vsub(v,g.gripVelocity);
        xrFan.recent[xrFan.next++%16]={now,rotate(inv,v)};
    }
    float const r=FanHandRadius;
    XrVector3f const lo={xrFan.lo.x-r,xrFan.lo.y-r,xrFan.lo.z-r}, hi={xrFan.hi.x+r,xrFan.hi.y+r,xrFan.hi.z+r};
    bool const above=P.y>hi.y && P.y<=hi.y+FanAboveHeight && P.x>=lo.x-FanAboveSide && P.x<=hi.x+FanAboveSide
        && P.z>=lo.z-FanAboveSide && P.z<=hi.z+FanAboveSide;
    if (test)
    {
        static double lastPos;
        if (now-lastPos>.5) { lastPos=now; LOG_F(INFO,"VR fan hand: at=%.3f,%.3f,%.3f above=%d armed=%d.",P.x,P.y,P.z,int(above),int(xrFan.armed)); }
    }
    if (xrFan.prevValid)
    {
        XrVector3f const d=vsub(P,xrFan.prev);
        float const dist=vlength(d), down=-d.y;
        double const dt=now-xrFan.prevTime;
        // Downward speed: the move since the last frame (a slow frame can span a whole sweep), and the runtime's
        // velocity over the last 120 ms (mostly downward), whichever is faster.
        float speed=dt>1e-4 && down>=.5f*dist ? float(down/dt) : 0.f;
        for (auto const &sample:xrFan.recent)
            if (now-sample.time<=.12)
            {
                float const s=vlength(sample.v);
                if (-sample.v.y>=.5f*s) speed=std::max(speed,-sample.v.y);
            }
        bool const hits=fanSegmentHits(xrFan.prev,P,lo,hi);
        bool const builtin=fanMode(*entry)==1;
        if (hits && down>0.f && xrFan.armed && now-xrFan.armedAt<=FanArmTime && speed>=entry->speed && now-xrFan.lastFan>=FanCooldown
            && (!builtin || xrFan.holding))
        {
            xrFan.armed=false; xrFan.lastFan=now; ++xrFan.count;
            if (builtin)
            {
                // The sweep lets go of the game's fan: it fires its volley at what it locked (nothing locked: nothing).
                int const locks=fanLocks(*entry);
                int const heldTics=(int32_t(lockclock)-xrFan.holdClock)/TICSPERFRAME;
                xrFan.holding=false; xrFan.releasedClock=int32_t(lockclock); xrFan.aboveSince=-1.;
                bool const volley=locks!=0 && heldTics>=4;   // locks -1 (co-op): assume a volley
                if (inputRuntime)
                {
                    if (volley) { inputRuntime->vibrate(unsigned(off),.8f,.05f); inputRuntime->vibrate(unsigned(hand),.5f,.04f); }
                    else inputRuntime->vibrate(unsigned(off),.25f,.03f);   // an empty fan: the game fires nothing
                }
                if (test)
                    LOG_F(INFO,"VR fan: sweep %d lets go (held %d tics, locks=%d%s) speed=%.2f m/s from=%.3f,%.3f,%.3f to=%.3f,%.3f,%.3f.",xrFan.count,
                          heldTics,locks,volley ? "" : ", empty",speed,xrFan.prev.x,xrFan.prev.y,xrFan.prev.z,P.x,P.y,P.z);
            }
            else
            {
                xrFan.input=entry->input;
                xrFan.sequence=++meleeSequence;
                if (!xrFan.sequence) xrFan.sequence=++meleeSequence;
                xrFan.latchUntil=now+.5; xrFan.latchClock=int32_t(lockclock)+(VRFanWaitTics+4)*TICSPERFRAME;
                if (!G_VRMeleeGamePress(entry->input))
                { xrFan.pulseFunction=entry->input; xrFan.pulseUntil=now+.1; xrFan.pulseClock=int32_t(lockclock)+2*TICSPERFRAME; }
                // Contact: the palm strikes the hammer (off hand), the gun kicks a little (weapon hand).
                if (inputRuntime) { inputRuntime->vibrate(unsigned(off),.8f,.05f); inputRuntime->vibrate(unsigned(hand),.5f,.04f); }
                if (test)
                    LOG_F(INFO,"VR fan: sweep %d speed=%.2f m/s from=%.3f,%.3f,%.3f to=%.3f,%.3f,%.3f sequence=%d source=%d.",xrFan.count,speed,
                          xrFan.prev.x,xrFan.prev.y,xrFan.prev.z,P.x,P.y,P.z,int(xrFan.sequence),xrFan.source);
            }
        }
        else if (hits && test && now-xrFan.lastWhy>.3)
        {
            xrFan.lastWhy=now;
            LOG_F(INFO,"VR fan: no fan (down=%.3f speed=%.2f armed=%d above %.2f s ago) at=%.3f,%.3f,%.3f.",down,speed,int(xrFan.armed),
                  std::min(99.,now-xrFan.armedAt),P.x,P.y,P.z);
        }
    }
    if (fanMode(*entry)==1)
    {
        // The game's own fan comes up when the off hand rests above the hammer (a short dwell, not a pass) and stays up,
        // until a sweep or deliberate withdrawal releases the game’s alternate fire.
        // The tall sweep start region must not keep Alt Fire held when lifting the hand away.
        float const margin=xrFan.holding ? .07f : .05f;
        bool const nearHammer=fanSegmentHits(P,P,{lo.x-margin,lo.y-margin,lo.z-margin},{hi.x+margin,hi.y+margin,hi.z+margin});
        if (nearHammer && P.y>=lo.y) { if (xrFan.aboveSince<0.) xrFan.aboveSince=now; } else xrFan.aboveSince=-1.;
        if (!xrFan.holding && xrFan.aboveSince>=0. && now-xrFan.aboveSince>=FanDwell && int32_t(lockclock)-xrFan.releasedClock>=3*TICSPERFRAME)
        {
            xrFan.holding=true; xrFan.holdSince=now; xrFan.holdClock=int32_t(lockclock); xrFan.awaySince=-1.; xrFan.fanSeenUp=false;
            if (inputRuntime) inputRuntime->vibrate(unsigned(off),.15f,.02f);   // the fan is up
            if (test) LOG_F(INFO,"VR fan hold: up at=%.3f,%.3f,%.3f.",P.x,P.y,P.z);
        }
        if (xrFan.holding)
        {
            // The game puts its fan down by itself (Ion Fury, skill 2 and up: nothing locked within LOVERBOY_ALT_TIME
            // tics) and keeps it down while alt fire stays held: let go, and a new dwell above the hammer raises it again.
            auto const p2=g_player[myconnectindex].ps;
            int state=(unsigned)entry->stateVar<(unsigned)g_gameVarCount ? Gv_GetVar(entry->stateVar,p2->i,myconnectindex) : 0;
            if (g_netClient) { int locks; if (!G_VRPlayerVarsSynced(state,locks)) state=1; }   // unknown: never let go
            if (state>0) xrFan.fanSeenUp=true;
            else if (!state && xrFan.fanSeenUp && int32_t(lockclock)-xrFan.holdClock>=8*TICSPERFRAME)
            {
                xrFan.holding=false; xrFan.releasedClock=int32_t(lockclock); xrFan.aboveSince=-1.;
                if (test) LOG_F(INFO,"VR fan hold: down (the game put its fan down).");
            }
        }
        if (xrFan.holding)
        {
            if (nearHammer) xrFan.awaySince=-1.;
            else if (xrFan.awaySince<0.) xrFan.awaySince=now;
            if (xrFan.awaySince>=0. && now-xrFan.awaySince>=FanAwayRelease)
            {
                xrFan.holding=false; xrFan.releasedClock=int32_t(lockclock);
                int const locks=fanLocks(*entry);
                if (inputRuntime && locks>0) inputRuntime->vibrate(unsigned(hand),.5f,.04f);
                if (test) LOG_F(INFO,"VR fan hold: down (hand away, locks=%d).",locks);
            }
        }
        if (xrFan.holding) press|=uint64_t(1)<<entry->hold;
    }
    if (above || (xrFan.holding && P.y>=lo.y)) { xrFan.armed=true; xrFan.armedAt=now; }
    else if (P.y<lo.y) xrFan.armed=false;   // passed below the hammer: the next sweep starts above it again
    xrFan.prev=P; xrFan.prevTime=now; xrFan.prevValid=true;
    return press;
}
// Player list geometry in ring radii: the column's left edge and centre, and the row spacing.
constexpr float WheelListLeft=1.3f, WheelListCentre=1.95f, WheelListRow=.3f;
static float wheelListRowY(Wheel const &w, unsigned row) { return (float(w.playerCount)-1.f)*.5f*WheelListRow-row*WheelListRow; }
static bool teleportAllowed()
{
    if (!(g_gametypeFlags[ud.coop] & GAMETYPE_COOP)) return false;
    if (g_netClient) return g_netTeleportAllowed;
    return (g_netServer || ud.multimode>1) && mp_teleport;
}
static void wheelFillPlayers(Wheel &w)
{
    w.playerCount=0; w.hoveredPlayer=-1;
    if (w.gadgets || !teleportAllowed()) return;
    int k;
    for (TRAVERSE_CONNECT(k))
    {
        auto const ps=g_player[k].ps;
        if (w.playerCount>=ARRAY_SIZE(w.players)) break;
        if (k==myconnectindex || !ps || G_DedicatedHostPlayer(k) || G_PlayerOutOfGame(k)
            || (unsigned)ps->i>=MAXSPRITES || sprite[ps->i].extra<=0 || ps->dead_flag) continue;
        w.players[w.playerCount++]=k;
    }
}

// Weapon wheel player list: put the local player beside a teammate (behind them, else at a side,
// else on their spot), standing, facing the way they face. Positions are the client's own in
// multiplayer, so the server takes it from the next update.
static void teleportToPlayer(int playerNum)
{
    auto const p=g_player[myconnectindex].ps, t=g_player[playerNum].ps;
    if (!teleportAllowed() || !p || !t || (unsigned)p->i>=MAXSPRITES || (unsigned)t->i>=MAXSPRITES || sprite[p->i].extra<=0
        || sprite[t->i].extra<=0 || (unsigned)t->cursectnum>=(unsigned)numsectors || p->newowner>=0 || p->on_crane>=0)
        return;
    int const ang=fix16_to_int(t->q16ang)&2047;
    vec3_t spot=t->pos; int16_t sect=t->cursectnum;
    for (int turn:{1024,512,1536,0})
    {
        vec3_t q=t->pos; int16_t s=t->cursectnum;
        int const a=(ang+turn)&2047, reach=256;
        int const dx=mulscale14(sintable[(a+512)&2047],reach), dy=mulscale14(sintable[a],reach);
        auto &owner=sprite[t->i]; auto const cstat=owner.cstat;
        owner.cstat&=~CSTAT_SPRITE_BLOCK;   // start inside the teammate's own clip box
        clipmove(&q,&s,dx<<14,dy<<14,164,4<<8,4<<8,CLIPMASK0);
        owner.cstat=cstat;
        if (s>=0 && (int64_t(q.x-t->pos.x)*(q.x-t->pos.x)+int64_t(q.y-t->pos.y)*(q.y-t->pos.y))>=int64_t(160)*160)
        { spot=q; sect=s; break; }
    }
    int32_t ceilZ,floorZ;
    getzsofslope(sect,spot.x,spot.y,&ceilZ,&floorZ);
    spot.z=std::max(ceilZ+PMINHEIGHT,std::min(t->pos.z,floorZ-PHEIGHT));
    p->pos=p->opos=spot; p->bobpos={spot.x,spot.y};
    p->vel={0,0,0};
    p->cursectnum=sect;
    p->q16ang=p->oq16ang=fix16_from_int(ang);
    p->falling_counter=p->jumping_counter=0;
    sprite[p->i].xyz={spot.x,spot.y,spot.z+PHEIGHT};
    changespritesect(p->i,sect);
    actor[p->i].bpos=sprite[p->i].xyz;
    xrMonkeReset=true;   // hands pinned at the old place must not fling the body
    if (inputRuntime) inputRuntime->vibrate(1,.6f,.1f);
    LOG_F(INFO,"VR teleport: to player %d at %d,%d,%d sector=%d.",playerNum,spot.x,spot.y,spot.z,sect);
}

static bool weaponWheelEnabled()
{
    auto const option=sdlayer_xr_option("EDUKE32_XR_WEAPON_WHEEL");
    return option && !Bstrcmp(option,"1");
}

static bool profileWeaponApplies(VRGameProfile::Weapon const &entry)
{
    auto const p=g_player[myconnectindex].ps;
    return entry.var<0 || (p && (unsigned)p->i<MAXSPRITES && Gv_GetVar(entry.var,p->i,myconnectindex)==entry.value);
}

static VRGameProfile::Weapon const *profileWeapon(int weapon)
{
    for (auto const &entry:gameProfile().weapons)
        if (entry.weapon==weapon && profileWeaponApplies(entry)) return &entry;
    return nullptr;
}

// Wheel items: Duke's are weapon numbers; a profile's are ProfileItemBase + its entry index
// (several entries can share one weapon slot).
static constexpr int ProfileItemBase=1000;
static VRGameProfile::Weapon const *itemEntry(int item)
{
    auto const &list=gameProfile().weapons;
    return item>=ProfileItemBase && unsigned(item-ProfileItemBase)<list.size() ? &list[item-ProfileItemBase] : nullptr;
}
static int itemWeapon(int item) { auto const entry=itemEntry(item); return entry ? entry->weapon : item; }
static int entryVar(DukePlayer_t const *p, int var) { return Gv_GetVar(var,p->i,myconnectindex); }

static int wheelCurrentWeapon(DukePlayer_t const *p)
{
    int const weapon=p->curr_weapon;
    return !profileWheel() && weapon==HANDREMOTE_WEAPON ? HANDBOMB_WEAPON : weapon;
}

static bool itemIsCurrent(DukePlayer_t const *p, int item)
{
    auto const entry=itemEntry(item);
    if (!entry) return item==wheelCurrentWeapon(p);
    if (p->curr_weapon!=entry->weapon || entry->isVar<0) return p->curr_weapon==entry->weapon;
    int const value=entryVar(p,entry->isVar);
    return entry->isClear ? !(value & entry->isValue)
         : entry->isBits ? (value & entry->isValue)==entry->isValue : value==entry->isValue;
}

static bool wheelSelectable(DukePlayer_t const *p, int item)
{
    int const weapon=itemWeapon(item);
    if ((unsigned)weapon>=MAX_WEAPONS || !(p->gotweapon & (1<<weapon))) return false;
    if (profileWheel())
    {
        auto const entry=itemEntry(item) ? itemEntry(item) : profileWeapon(weapon);
        if (entry && entry->ownVar>=0 && !(entryVar(p,entry->ownVar) & entry->ownMask)) return false;
        if (entry && entry->ammoVar>=0) return entry->noAmmo || entryVar(p,entry->ammoVar)>0;
        // Without a profile entry the first slot is taken to be the game's melee weapon.
        return (entry ? entry->noAmmo : weapon==0) || p->ammo_amount[weapon]>0;
    }
    if (weapon==HANDBOMB_WEAPON) return p->ammo_amount[weapon]>0 || p->hbomb_on;
    return p->ammo_amount[weapon]>0;
}

static int wheelModelTile(DukePlayer_t const *p, int weapon)
{
    if (totalConversion()) return -1;   // no held models for another game's weapons
    if (weapon==HANDBOMB_WEAPON && p->ammo_amount[weapon]<=0 && p->hbomb_on) weapon=HANDREMOTE_WEAPON;
    return weapon==PISTOL_WEAPON ? 21 : XRHeldModelTileBase+weapon;
}

// The weapon's 2D icon on the wheel: Duke's pickup sprites, or the profile's for another game
// (-1: none known, the slot shows its number).
static int wheelIconTile(DukePlayer_t const *p, int item)
{
    int const weapon=itemWeapon(item);
    if (profileWheel())
    {
        auto const entry=itemEntry(item) ? itemEntry(item) : profileWeapon(weapon);
        if (!entry) return -1;
        int tile=entry->tile;
        if (entry->tileArray>=0)
        {
            // The game's own per-loadout icon, read now; a bad array/element falls back to the static tile.
            auto const &array=aGameArrays[entry->tileArray];
            int const index=entry->tileIndex>=0 ? entry->tileIndex : entry->weapon;
            tile=entry->fallbackTile;
            if (array.pValues && !(array.flags & GAMEARRAY_SYSTEM) && (unsigned)index<(unsigned)array.size)
            {
                int const value=Gv_GetArrayValue(entry->tileArray,index);
                if ((unsigned)value<MAXTILES && tilesiz[value].x>0) tile=value;
            }
        }
        return (unsigned)tile<MAXTILES && tilesiz[tile].x>0 ? tile : -1;
    }
    if (weapon==GROW_WEAPON) return GROWSPRITEICON;
    if (weapon==HANDBOMB_WEAPON && p->ammo_amount[weapon]<=0 && p->hbomb_on) return WeaponPickupSprites[HANDREMOTE_WEAPON];
    return WeaponPickupSprites[weapon];
}

// Usable inventory items (scuba gear and boots work by themselves): item, native key, pickup tile.
// Another game lists its own in its profile (none without one).
static constexpr unsigned DukeGadgetCount=5;
static unsigned gadgetCount()
{
    return (totalConversion() || !gameProfile().gadgets.empty()) ? unsigned(gameProfile().gadgets.size()) : DukeGadgetCount;
}
static int gadgetItem(int gadget)
{
    if ((totalConversion() || !gameProfile().gadgets.empty())) return gameProfile().gadgets[gadget].item;
    static int const items[DukeGadgetCount]={GET_FIRSTAID,GET_STEROIDS,GET_HOLODUKE,GET_JETPACK,GET_HEATS};
    return items[gadget];
}
static int gadgetKey(int gadget)
{
    if ((totalConversion() || !gameProfile().gadgets.empty())) return gameProfile().gadgets[gadget].function;
    static int const keys[DukeGadgetCount]={gamefunc_MedKit,gamefunc_Steroids,gamefunc_Holo_Duke,gamefunc_Jetpack,gamefunc_NightVision};
    return keys[gadget];
}
static int gadgetTile(int gadget)
{
    if ((totalConversion() || !gameProfile().gadgets.empty())) return gameProfile().gadgets[gadget].tile;
    switch (gadget)
    {
        case 0: return FIRSTAID;
        case 1: return STEROIDS;
        case 2: return HOLODUKE;
        case 3: return JETPACK;
        default: return HEATSENSOR;
    }
}
static int gadgetFull(int gadget)
{
    if ((totalConversion() || !gameProfile().gadgets.empty())) return gameProfile().gadgets[gadget].full;
    static int const full[DukeGadgetCount]={100,400,2400,1600,1200};
    return full[gadget];
}
// What is carried: the player's inventory slot, or the gamevar of a `gadget var:NAME` line.
static int gadgetAmount(DukePlayer_t const *p, int gadget)
{
    if ((totalConversion() || !gameProfile().gadgets.empty()) && gameProfile().gadgets[gadget].action) return 1;
    if ((totalConversion() || !gameProfile().gadgets.empty()) && gameProfile().gadgets[gadget].var>=0)
        return p && (unsigned)p->i<MAXSPRITES ? Gv_GetVar(gameProfile().gadgets[gadget].var,p->i,myconnectindex) : 0;
    return p->inv_amount[gadgetItem(gadget)];
}
static bool gadgetSelectable(DukePlayer_t const *p, int gadget) { return gadgetAmount(p,gadget)>0; }
// An `action` slice's label (nullptr for an item).
static char const *gadgetAction(int gadget)
{
    if (!(totalConversion() || !gameProfile().gadgets.empty()) || unsigned(gadget)>=gameProfile().gadgets.size()) return nullptr;
    auto const &entry=gameProfile().gadgets[gadget];
    return entry.action ? entry.label : nullptr;
}

static bool slotSelectable(Wheel const &w, DukePlayer_t const *p, int slot)
{
    return w.gadgets ? gadgetSelectable(p,w.slots[slot]) : wheelSelectable(p,w.slots[slot]);
}

// Keep gadget positions stable even when depleted. Only acquired weapons appear.
static void wheelFillSlots(Wheel &w)
{
    w.count=0;
    auto const p=g_player[myconnectindex].ps;
    if (w.gadgets)
    {
        for (unsigned gadget=0;gadget<gadgetCount() && w.count<ARRAY_SIZE(w.slots);++gadget)
            w.slots[w.count++]=int(gadget);
        return;
    }
    if (profileWheel())
    {
        // The profile's order, else every slot the player has.
        auto const &listed=gameProfile().weapons;
        if (!listed.empty())
        {
            for (unsigned i=0;i<listed.size() && w.count<ARRAY_SIZE(w.slots);++i)
            {
                auto const &entry=listed[i];
                if (!(p->gotweapon & (1<<entry.weapon)) || !profileWeaponApplies(entry)) continue;
                if (entry.ownVar>=0 && !(entryVar(p,entry.ownVar) & entry.ownMask)) continue;
                w.slots[w.count++]=ProfileItemBase+int(i);
            }
        }
        else
            for (int weapon=0;weapon<10 && w.count<ARRAY_SIZE(w.slots);++weapon)   // (only ten slots have a weapon key)
                if (p->gotweapon & (1<<weapon)) w.slots[w.count++]=weapon;
        return;
    }
    static int const order[]={PISTOL_WEAPON,SHOTGUN_WEAPON,CHAINGUN_WEAPON,RPG_WEAPON,HANDBOMB_WEAPON,SHRINKER_WEAPON,
                              GROW_WEAPON,DEVISTATOR_WEAPON,TRIPBOMB_WEAPON,FREEZE_WEAPON,FLAMETHROWER_WEAPON};
    for (int weapon:order)
    {
        if (weapon==GROW_WEAPON && !PLUTOPAK) continue;
        if (weapon==FLAMETHROWER_WEAPON && !WORLDTOUR) continue;
        if (!(p->gotweapon & (1<<weapon))) continue;
        w.slots[w.count++]=weapon;
    }
}

// The 3D ring needs every slot's model; otherwise the weapons are drawn as 2D pickup sprites on a
// panel at the ring (G_XRDrawWheelPanels). Gadgets always use the panel.
static bool wheelUses3D()
{
    if (!G_XRModelsEnabled() || profileWheel()) return false;
    auto const p=g_player[myconnectindex].ps;
    for (unsigned i=0;i<wheel.count;++i)
        if (md_tilehasmodel(wheelModelTile(p,wheel.slots[i]),0)<0) return false;
    return true;
}

static int wheelKey(int weapon)
{
    if (profileWheel())
    {
        auto const entry=itemEntry(weapon) ? itemEntry(weapon) : profileWeapon(weapon);
        return gamefunc_Weapon_1+(entry ? entry->key-1 : itemWeapon(weapon));
    }
    if (weapon==GROW_WEAPON) weapon=SHRINKER_WEAPON;
    if (weapon==FLAMETHROWER_WEAPON) weapon=FREEZE_WEAPON;
    return gamefunc_Weapon_1+weapon;
}

static bool wheelLog() { return sdlayer_getenv_cached("EDUKE32_XR_TEST_WHEEL")!=nullptr; }

// Per input sample: open/close, hover and commit; returns true while the wheel owns the turn stick.
static bool updateWheel(Wheel &w, uint64_t &buttons, uint32_t handDown)
{
    auto const p=g_player[myconnectindex].ps;
    double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
    char const *const name=w.gadgets ? "gadget" : "weapon";
    // The buttons are on fixed controllers (weapon wheel right, gadget wheel left): the ring opens at that hand and the
    // same hand points, whichever hand holds the weapon (Left-handed weapons, a game's off-hand melee).
    int const hand=w.gadgets ? 0 : 1;
    bool const usable=weaponWheelEnabled() && aimHand()>=0 && inputValid() && p && (p->gm & MODE_GAME) && !(p->gm & MODE_MENU)
        && (unsigned)p->i<MAXSPRITES && sprite[p->i].extra>0 && !p->dead_flag && p->newowner<0 && !ud.recstat
        && rawInput.hands[hand].aimValid && validPose(rawInput.hands[hand].aimPose);
    // Begin the pulse on the first sampled frame, even when a frame takes
    // longer than the 70 ms pulse. Throwable gadgets arm instead of pressing.
    auto applyGadget=[&](int item) {
        if (p && unsigned(item)<gameProfile().gadgets.size() && gameProfile().gadgets[item].select>=0)
            p->inven_icon=gameProfile().gadgets[item].select;
        buttons|=uint64_t(1)<<gadgetKey(item);
    };
    // Pending pick: press the slot's native key (weapons: release, wait for the change, repeat).
    if (w.target>=0)
    {
        if (w.gadgets)
        {
            bool const throwable=vr_melee && unsigned(w.target)<gameProfile().gadgets.size() && gameProfile().gadgets[w.target].throwArm;
            if (throwable)
            {
                // A grenade (gadget ... throw): picking it arms a throw; the trigger throws it (updateMelee).
                armMeleeThrow(gadgetKey(w.target));
                w.target=-1;
            }
            else if (now<w.pressUntil) applyGadget(w.target);
            else w.target=-1;
        }
        else
        {
            int const current=p ? wheelCurrentWeapon(p) : -1;
            if (!p || itemIsCurrent(p,w.target) || now>w.deadline || !wheelSelectable(p,w.target)) w.target=-1;
            else if (now<w.pressUntil) buttons|=uint64_t(1)<<wheelKey(w.target);
            else if (now>=w.waitUntil || current!=w.lastCurrent)
            {
                w.pressUntil=now+.07; w.waitUntil=w.pressUntil+.35; w.lastCurrent=current;
                buttons|=uint64_t(1)<<wheelKey(w.target);
            }
        }
    }
    bool held;
    if (w.gadgets)
        held=(rawInput.hands[0].activeButtons & eduke_xr::ButtonGadget) && (handDown & eduke_xr::ButtonGadget);
    else
    {
        auto const &stickHand=rawInput.hands[1];
        float const sx=stickHand.stickActive ? stickHand.stick.x : 0.f, sy=stickHand.stickActive ? stickHand.stick.y : 0.f;
        // The dedicated button when this controller binds one, else the stick-up gesture.
        bool const button=stickHand.activeButtons & eduke_xr::ButtonWheel;
        held=button ? bool(handDown & eduke_xr::ButtonWheel) : w.open ? sy>=.35f : (sy>.7f && std::fabs(sx)<.6f);
    }
    if (!usable) { w.open=false; w.hovered=-1; return false; }
    auto const &aim=rawInput.hands[hand].aimPose;
    auto const forward=rotate(aim.orientation,{0,0,-1});
    if (!w.open)
    {
        if (!held) return false;
        wheelFillSlots(w);
        wheelFillPlayers(w);
        w.open=true; w.openedAt=now; w.hovered=-1; w.hand=hand; w.pointerX=w.pointerY=0.f;
        // Yaw/pitch frame of the hand at opening (no roll), like Q3VR.
        XrVector3f r={-forward.z,0.f,forward.x};
        float const rl=std::sqrt(r.x*r.x+r.z*r.z);
        r=rl>1e-4f ? XrVector3f{r.x/rl,0.f,r.z/rl} : XrVector3f{1,0,0};
        w.forward=forward; w.right=r;
        w.up={r.y*forward.z-r.z*forward.y,r.z*forward.x-r.x*forward.z,r.x*forward.y-r.y*forward.x};
        w.centre=aim.position;
        // Display the ring upright and facing the head (pointing still uses the wrist frame above).
        XrVector3f const head=rawInput.headValid && validPose(rawInput.headPose) ? rawInput.headPose.position
            : XrVector3f{aim.position.x-forward.x,aim.position.y-forward.y,aim.position.z-forward.z};
        XrVector3f const ring={aim.position.x+forward.x*.36f,aim.position.y+forward.y*.36f,aim.position.z+forward.z*.36f};
        XrVector3f back={head.x-ring.x,0.f,head.z-ring.z};
        float const bl=std::sqrt(back.x*back.x+back.z*back.z);
        back=bl>1e-4f ? XrVector3f{back.x/bl,0.f,back.z/bl} : XrVector3f{-forward.x,0.f,-forward.z};
        w.faceBack=back; w.faceUp={0.f,1.f,0.f};
        w.faceRight={back.z,0.f,-back.x};   // up x back
        if (wheelLog())
        {
            char list[256]{}; int at=0;
            for (unsigned i=0;i<w.count && at<int(sizeof(list))-12;++i) at+=Bsnprintf(list+at,sizeof(list)-at,"%s%d",i?",":"",w.slots[i]);
            LOG_F(INFO,"OpenXR %s wheel: open slots=%u order=%s.",name,w.count,list);
        }
        return !w.gadgets;
    }
    if (!held)
    {
        w.open=false;
        if (w.hoveredPlayer>=0 && unsigned(w.hoveredPlayer)<w.playerCount)
        {
            int const k=w.players[w.hoveredPlayer];
            w.hoveredPlayer=-1; w.hovered=-1;
            teleportToPlayer(k);
            return !w.gadgets;
        }
        if (w.hovered>=0)
        {
            int const item=w.slots[w.hovered];
            if (w.gadgets)
            {
                if (gadgetSelectable(p,item))
                {
                    w.target=item;
                    w.pressUntil=now+.07;
                    if (!(vr_melee && unsigned(item)<gameProfile().gadgets.size() && gameProfile().gadgets[item].throwArm))
                        applyGadget(item);
                }
            }
            else if (!itemIsCurrent(p,item) || (item==SHRINKER_WEAPON && p->curr_weapon==GROW_WEAPON)
                     || (item==FREEZE_WEAPON && p->curr_weapon==FLAMETHROWER_WEAPON))
            {
                // A weapon sharing its slot with others may take several presses to come round.
                w.target=item; w.deadline=now+(itemEntry(item) ? 4.0 : 1.5); w.pressUntil=w.waitUntil=0; w.lastCurrent=-2;
            }
            if (wheelLog()) LOG_F(INFO,"OpenXR %s wheel: commit %s=%d current=%d.",name,w.gadgets ? "gadget" : "weapon",item,p->curr_weapon);
        }
        else if (w.gadgets && now-w.openedAt<.3)
        {
            // A quick tap of the gadget wheel button (no gadget chosen) shows or hides the wrist map.
            vr_wristmap=!vr_wristmap;
            w.hapticPending=true;
            LOG_F(INFO,"OpenXR wrist map: %s.",vr_wristmap ? "on" : "off");
        }
        else if (wheelLog()) LOG_F(INFO,"OpenXR %s wheel: close without selection.",name);
        w.hovered=-1;
        return !w.gadgets;
    }
    // Pointer from the wrist rotation since opening (22.5 degrees reach the slot circle);
    // slots clockwise from the top.
    float const s=std::sin(22.5f*Pi/180.f);
    if (wheelLog())
    {
        static double lastAim;
        if (now-lastAim>1.0) { lastAim=now; LOG_F(INFO,"OpenXR %s wheel: hand=%d forward=%.2f,%.2f,%.2f open=%.2f,%.2f,%.2f up=%.2f,%.2f,%.2f.",
            name,hand,forward.x,forward.y,forward.z,w.forward.x,w.forward.y,w.forward.z,w.up.x,w.up.y,w.up.z); }
    }
    float x=(forward.x*w.right.x+forward.y*w.right.y+forward.z*w.right.z)/s;
    float y=(forward.x*w.up.x+forward.y*w.up.y+forward.z*w.up.z)/s;
    float const length=std::hypot(x,y);
    bool const list=w.playerCount>0 && x>.9f;   // towards the player list: the pointer may leave the ring
    if (list)
    {
        float const top=wheelListRowY(w,0)+WheelListRow;
        x=std::min(x,WheelListCentre+.9f); y=std::max(-top,std::min(top,y));
    }
    else if (length>1.15f) { x*=1.15f/length; y*=1.15f/length; }
    w.pointerX=x; w.pointerY=y;
    int hovered=-1, hoveredPlayer=-1;
    if (list && x>=WheelListLeft && now-w.openedAt>.1)
        for (unsigned row=0;row<w.playerCount;++row)
            if (std::fabs(y-wheelListRowY(w,row))<=WheelListRow*.5f) hoveredPlayer=int(row);
    if (hoveredPlayer!=w.hoveredPlayer)
    {
        if (hoveredPlayer>=0) w.hapticPending=true;
        if (hoveredPlayer>=0 && wheelLog()) LOG_F(INFO,"OpenXR weapon wheel: hover player=%d.",w.players[hoveredPlayer]);
        w.hoveredPlayer=hoveredPlayer;
    }
    // A slot is hovered only while the pointer is on it: past the centre, not far beyond the ring,
    // and within 30 degrees of the slot (half the spacing when slots are closer). Before, the
    // nearest slot in any direction stayed hovered, so with one gadget (a medkit) every direction
    // picked it and moving off it was impossible; releasing off every slot now selects nothing.
    // (Far past the ring counts as off only on the gadget wheel: a hard flick still picks a weapon.)
    if (hoveredPlayer<0 && !(list && x>=WheelListLeft) && now-w.openedAt>.1 && length>.55f && (length<1.6f || !w.gadgets) && w.count)
    {
        float angle=std::atan2(x,y);
        if (angle<0) angle+=2*Pi;
        float const spacing=2*Pi/w.count;
        int const slot=int(std::lround(angle/spacing))%int(w.count);
        float off=std::fabs(angle-slot*spacing);
        if (off>Pi) off=2*Pi-off;
        if (off<=std::min(spacing*.5f,30.f*Pi/180.f) && slotSelectable(w,p,slot)) hovered=slot;
    }
    if (hovered!=w.hovered && hovered>=0)
    {
        w.hapticPending=true;
        if (wheelLog()) LOG_F(INFO,"OpenXR %s wheel: hover %s=%d.",name,w.gadgets ? "gadget" : "weapon",w.slots[hovered]);
    }
    w.hovered=hovered;
    return !w.gadgets;
}

static XrVector2f inputStick(eduke_xr::HandInput const &hand)
{
    if (!hand.stickActive || !std::isfinite(hand.stick.x) || !std::isfinite(hand.stick.y)) return {};
    float const length=std::hypot(hand.stick.x,hand.stick.y);
    if (length <= .2f) return {};
    float const scale=(std::min(length,1.f)-.2f)/(.8f*length);
    return {hand.stick.x*scale,hand.stick.y*scale};
}

// ---- Two-handed aiming. Squeezing the off hand's grip at the held weapon's support point (its
// tag_support: a foregrip, the devastator's second launcher, a pump, a carry handle) puts that hand
// on the weapon: it is drawn there in its support pose, and the weapon turns about the main hand so
// its support follows the off hand. The aim pose itself is turned, so the model, muzzle, laser,
// crosshair and the shot sent to the server all agree. Releasing the grip lets go; every weapon
// stays fully usable with one hand.

static bool twoHandWeapon(int hand, int &tile, vec3f_t &palm, vec3f_t &support)
{
    auto const p=g_player[myconnectindex].ps;
    int const weapon=p->curr_weapon;
    if (!vr_twohand || !G_XRModelsEnabled() || akimboActive() || weapon==KNEE_WEAPON || weapon==HANDBOMB_WEAPON || weapon==TRIPBOMB_WEAPON
        || weapon==HANDREMOTE_WEAPON || p->dead_flag || sprite[p->i].extra<=0 || (p->gm & MODE_MENU) || p->holster_weapon)
        return false;
    tile=weaponModelTile(effectiveWeaponFamily());
    int const model=tile>=0 ? md_tilehasmodel(tile,0) : -1;
    return model>=0 && md3_gettagposition(model,"tag_support",&support)
        && (md3_gettagposition(model,hand ? "tag_palm_right" : "tag_palm_left",&palm) || md3_gettagposition(model,"tag_grip",&palm));
}

static void updateTwoHand();
// Tipping ("shake it baby"): the wad shows in the off hand while the tip plays and a moment after;
// that hand closes into a fist around it.
static bool tipWadShown()
{
    auto const p=g_player[myconnectindex].ps;
    static double until;
    double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
    if (p && p->tipincs>0) until=now+.6;
    return now<=until;
}
static int aimHand();
static unsigned tipWadHand() { return aimHand()>=0 ? unsigned(1-aimHand()) : 0u; }
static bool physicallyDucking();

// Menu laser pointer (vr_menupointer): while a menu is up, the pointing hand's aim ray drives the
// native menu mouse (hover highlights, the trigger clicks, sliders drag); the other hand's trigger
// takes the pointer over. The runtime draws the beam and finds where it meets the panel.
static int menuPointerHand=1;
static bool menuPointerPressed;
// The game's own UI cursor (vrgame.txt "cursor", a total conversion or a Duke mod such as Alien
// Armageddon): up while one of its `when` gamevars holds, in game and
// with no native menu. Gamevars read from the local player's sprite.
// The game's own key-driven list screen (vrgame.txt "list": Serious Sam TC's NETRICSA) that is up, if any.
static VRGameProfile::List const *listUi()
{
    if (!vr_menupointer) return nullptr;
    auto const p=g_player[myconnectindex].ps;
    if (!p || (unsigned)p->i>=MAXSPRITES || !(p->gm & MODE_GAME) || (p->gm & MODE_MENU) || screenpeek!=myconnectindex)
        return nullptr;
    for (auto const &list:gameProfile().lists)
        for (auto const &gate:list.gates)
            if (gateHolds(gate,p->i,myconnectindex)) return &list;
    return nullptr;
}
static bool listUiUp() { return listUi()!=nullptr; }
static bool cursorUiUp()
{
    if (!vr_menupointer) return false;
    auto const p=g_player[myconnectindex].ps;
    if (!p || (unsigned)p->i>=MAXSPRITES || !(p->gm & MODE_GAME) || (p->gm & MODE_MENU) || screenpeek!=myconnectindex)
        return false;
    auto const &profile=gameProfile();
    for (auto const &gate:profile.cursorGates)
        if (gateHolds(gate,p->i,myconnectindex)) return true;
    return listUiUp();
}
// List screens: the pending UP (+1) / DOWN (-1) presses the laser and the left stick made, played one at a time as a
// short press and a release (the game moves its highlight once per press).
static int listPending;
static double listPulseAt=-1.;
static int listPulseDir;
static float listAnchor=-1.f;   // the beam's height the next step is measured from; none while no list is up
// A full-screen UI is up over the game (a menu, the console, the game's own cursor screen or a
// full-screen screen named by vrgame.txt `wristhud rest ... unless`): the runtime floats it in front
// like the flat menus instead of locking it to the head like the HUD.
static bool fullScreenUiUp()
{
    auto const p=g_player[myconnectindex].ps;
    if (!p || !(p->gm & MODE_GAME) || (p->gm & MODE_MENU) || OSD_GetRowsCur()>0 || cursorUiUp()) return true;
    if ((unsigned)p->i<MAXSPRITES)
    {
        for (auto const &gate:gameProfile().restGates)
            if (gateHolds(gate,p->i,myconnectindex)) return true;
        for (auto const &gate:gameProfile().screenGates)
            if (gateHolds(gate,p->i,myconnectindex)) return true;
    }
    return false;
}
static bool updateMenuPointer(uint32_t const down[2])
{
    using namespace eduke_xr;
    static uint32_t previous[2];
    auto *const runtime=inputRuntime;
    bool const menuOpen=vr_menupointer && runtime && (g_player[myconnectindex].ps->gm & MODE_MENU);
    bool const cursor=!menuOpen && runtime && cursorUiUp();
    bool const open=menuOpen || cursor;
    // The cursor mode follows the gate, not the pose: a tracking blip must not drop it (turn/look, Fire mapping).
    G_VRSetCursorActive(cursor);
    for (int hand=0;hand<2;++hand)
    {
        bool const pressed=(down[hand] & ~previous[hand]) & ButtonSelect;
        auto const &h=rawInput.hands[hand];
        if (open && pressed && hand!=menuPointerHand && h.aimValid && validPose(h.aimPose)) menuPointerHand=hand;
        previous[hand]=down[hand];
    }
    auto const &h=rawInput.hands[menuPointerHand];
    if (!open || !h.aimValid || !validPose(h.aimPose))
    {
        if (runtime) runtime->setMenuPointer(false,{});
        if (menuPointerPressed) { g_mouseClickState=MOUSE_RELEASED; menuPointerPressed=false; }
        g_mouseExternal=false;
        listAnchor=-1.f;
        return false;
    }
    runtime->setMenuPointer(true,h.aimPose);
    float u, v;
    bool const trigger=down[menuPointerHand] & ButtonSelect;
    if (cursor && listUiUp())
    {
        // A key-driven list: the beam's vertical moves over the panel step through it (UP / DOWN presses, made in
        // the button mapping), the trigger is SELECT.
        if (menuPointerPressed) { g_mouseClickState=MOUSE_RELEASED; menuPointerPressed=false; }
        g_mouseExternal=false;
        constexpr float step=.06f;
        if (runtime->menuPointerHit(u,v))
        {
            if (listAnchor<0.f) listAnchor=v;
            while (v<listAnchor-step && listPending<6) { ++listPending; listAnchor-=step; }
            while (v>listAnchor+step && listPending>-6) { --listPending; listAnchor+=step; }
        }
        else listAnchor=-1.f;
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MENU_POINTER"))
        {
            static double last;
            double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
            if (now-last>.5) { last=now; LOG_F(INFO,"VR list: active=1 v=%.3f pending=%d",listAnchor<0.f ? -1.f : v,listPending); }
        }
        return false;
    }
    listAnchor=-1.f;
    if (cursor)
    {
        // The game's cursor: the trigger is Fire (set with the other buttons), the position goes to its gamevars.
        if (menuPointerPressed) { g_mouseClickState=MOUSE_RELEASED; menuPointerPressed=false; }
        g_mouseExternal=false;
        bool const hit=runtime->menuPointerHit(u,v);
        auto const p=g_player[myconnectindex].ps;
        auto const &profile=gameProfile();
        int const unit=profile.cursorPixels ? 1 : 65536;
        vec2_t position={Gv_GetVar(profile.cursorX,p->i,myconnectindex)*(65536/unit),
                         Gv_GetVar(profile.cursorY,p->i,myconnectindex)*(65536/unit)};
        // The laser places the cursor while the beam moves over the panel (a still beam leaves the
        // cursor to the stick); the right stick moves it at up to 200 px/s.
        static float lastU=-1.f, lastV=-1.f;
        static uint64_t lastTicks;
        uint64_t const ticks=timerGetNanoTicks();
        float const dt=lastTicks ? std::min(.1f,float(double(ticks-lastTicks)/double(timerGetNanoTickRate()))) : 0.f;
        lastTicks=ticks;
        bool moved=false;
        if (hit && (lastU<0.f || std::fabs(u-lastU)+std::fabs(v-lastV)>.002f))
        {
            // UI pixel -> 320x200 rotatesprite space, as the engine maps a normal rotatesprite (and the
            // menu mouse): see mouseAbsTo320x200.
            vec2_t const pixel={int32_t(u*xres),int32_t(v*yres)};
            mouseAbsTo320x200(&position,&pixel);
            if (rotatesprite_letterbox && 4*ydim>3*xdim && !(p->gm & MODE_MENU))
            {
                position.x=(160<<16)+scale(position.x-(160<<16),4,3);
                position.y=(100<<16)+scale(position.y-(100<<16),4,3);
            }
            lastU=u; lastV=v; moved=true;
        }
        if (!hit) lastU=lastV=-1.f;
        auto const &stickHand=rawInput.hands[1];
        if (stickHand.stickActive && std::fabs(stickHand.stick.x)+std::fabs(stickHand.stick.y)>.25f)
        {
            // Squared response: fine steps near the centre, up to 200 px/s at full tilt.
            float const sx=stickHand.stick.x*std::fabs(stickHand.stick.x), sy=stickHand.stick.y*std::fabs(stickHand.stick.y);
            position.x+=int32_t(sx*200.f*dt*65536.f);
            position.y-=int32_t(sy*200.f*dt*65536.f);
            moved=true;
        }
        if (moved)
        {
            position.x=clamp(position.x,0,320<<16);
            position.y=clamp(position.y,0,200<<16);
            Gv_SetVar(profile.cursorX,position.x/(65536/unit),p->i,myconnectindex);
            Gv_SetVar(profile.cursorY,position.y/(65536/unit),p->i,myconnectindex);
        }
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MENU_POINTER"))
        {
            static double last;
            double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
            if (now-last>.5)
            {
                last=now;
                LOG_F(INFO,"VR cursor: active=1 hit=%d u=%.3f v=%.3f x=%d y=%d",int(hit),hit ? u : -1.f,hit ? v : -1.f,
                      position.x>>16,position.y>>16);
            }
        }
        return false;
    }
    if (runtime->menuPointerHit(u,v))
    {
        g_mouseExternal=true;
        g_mouseAbs={int32_t(u*xres),int32_t(v*yres)};
        if (trigger && !menuPointerPressed) { g_mouseClickState=MOUSE_PRESSED; menuPointerPressed=true; }
    }
    if (!trigger && menuPointerPressed) { g_mouseClickState=MOUSE_RELEASED; menuPointerPressed=false; }
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MENU_POINTER"))
    {
        static double last;
        double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
        if (now-last>.5)
        {
            last=now;
            bool const hit=runtime->menuPointerHit(u,v);
            LOG_F(INFO,"VR menu pointer: hand=%d hit=%d u=%.3f v=%.3f mouse=%d,%d click=%d menu=%d entry=%d.",menuPointerHand,int(hit),
                  hit ? u : -1.f,hit ? v : -1.f,g_mouseAbs.x,g_mouseAbs.y,int(g_mouseClickState),int(g_currentMenu),Menu_CurrentEntry());
        }
    }
    return true;   // the trigger belongs to the pointer, not to "select the highlighted item"
}

// Radio push-to-talk (vr_ptt_radio, in push-to-talk mode): a hand held up by the head, at the
// ear or the mouth as with a walkie-talkie, keys the microphone; a chirp and a light buzz as it
// opens and closes. Not a hand held out in front (aiming down the sights).
static bool radioGesture(bool talkMode)
{
    static bool held;
    static int heldHand=-1;
    int hand=-1;
    if (talkMode && vr_ptt_radio && rawInput.headValid && validPose(rawInput.headPose))
    {
        auto const &head=rawInput.headPose;
        XrQuaternionf const inverse={-head.orientation.x,-head.orientation.y,-head.orientation.z,head.orientation.w};
        for (int h=0;h<2 && hand<0;++h)
        {
            auto const &in=rawInput.hands[h];
            if (!in.gripValid || !validPose(in.gripPose)) continue;
            XrVector3f const rel={in.gripPose.position.x-head.position.x,in.gripPose.position.y-head.position.y,
                                  in.gripPose.position.z-head.position.z};
            XrVector3f const local=rotate(inverse,rel);   // x right, y up, -z ahead
            float const distance=std::sqrt(dot(rel,rel));
            if (distance<(held && h==heldHand ? .25f : .19f) && -local.z<.12f && local.y>-.22f) hand=h;
        }
    }
    bool const raised=hand>=0;
    if (raised!=held)
    {
        held=raised;
        int const buzz=raised ? hand : heldHand;
        if (raised) heldHand=hand;
        Voice_RadioBeep(raised);
        if (inputRuntime && buzz>=0) inputRuntime->vibrate(unsigned(buzz),.35f,.04f);
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_INPUT") || sdlayer_getenv_cached("EDUKE32_XR_TEST_RADIO"))
            LOG_F(INFO,"VR radio push-to-talk: %s (hand %d).",raised ? "on" : "off",buzz);
    }
    return held;
}

static void resetTrackingReference();
// Both sticks clicked: the view recentres on the head (as at the start) and the world scale is
// measured again from the current eye height, e.g. after starting seated and standing up.
static void recenterAndRescale()
{
    resetTrackingReference();   // recentres on the next sample
    aimYawOffset=aimPitchOffset=0;
    aimPoseWasValid=false;
    shotReferenceInvalidated=true;
    G_VRBlockShot(myconnectindex);
    wheel.open=gadgetWheel.open=false; wheel.hovered=gadgetWheel.hovered=-1;
    duckReset=rescaleRequested=true;
    if (inputRuntime) { inputRuntime->resetScreenAnchor(); inputRuntime->vibrate(0,.5f,.08f); inputRuntime->vibrate(1,.5f,.08f); }
    LOG_F(INFO,"OpenXR recenter: both sticks clicked (view recentred, scale measured again).");
}

// SteamVR's keyboard opens by itself while a text field takes typing (menu fields, chat, the
// console) and types into it; other runtimes have no keyboard to open.
static void steamvrKeyboardLog(char const *message) { LOG_F(INFO,"%s",message); }
static void steamvrKeyboardType(char c)
{
    if (OSD_HandleChar(c)) keyBufferInsert(c);
    // Chat with three or more in the game asks "Send message to..." after Enter: the keyboard's
    // Done sends it to everyone (A/Enter = all), as there is no keyboard left to answer with.
    auto const p=g_player[myconnectindex].ps;
    if (c==13 && p && (p->gm & MODE_TYPE) && !(p->gm & MODE_MENU) && ud.multimode>=3 && !keyBufferFull()) keyBufferInsert(13);
}
static void updateSteamVRKeyboard()
{
    static eduke_xr::Runtime *checked;
    static uint64_t checkedGeneration;
    static bool steamVR;
    if (inputRuntime && (inputRuntime!=checked || inputGeneration!=checkedGeneration))
    {
        checked=inputRuntime; checkedGeneration=inputGeneration;
        std::string name=inputRuntime->foveation().runtimeName;
        std::transform(name.begin(),name.end(),name.begin(),[](unsigned char c) { return char(std::tolower(c)); });
        steamVR=name.find("steamvr")!=std::string::npos || sdlayer_getenv_cached("EDUKE32_XR_TEST_STEAMVR_KEYBOARD");
        eduke_xr::steamvrKeyboardSetLog(steamvrKeyboardLog);
    }
    bool const want=vr_steamvr_keyboard && inputRuntime && g_textEntryCallback && g_textEntryCallback();
    eduke_xr::steamvrKeyboardUpdate(steamVR,want,"EDuke VR",64,steamvrKeyboardType);
}

// Duke's "dead" prompt names the Open function ("Press Open to restart", C_InitQuotes): in VR it names
// the button instead. The game's own text (or a mod's) is kept and put back outside VR.
static void updateDeadPrompt()
{
    static std::string original, shown;
    char *&quote=apStrings[QUOTE_DEAD];
    if (!quote) return;
    if (shown!=quote) { original=quote; shown.clear(); }   // new text from the game or a mod
    char const *const function=gamefunctions[gamefunc_Open];
    char const *const button=G_XRGameFuncButton(gamefunc_Open);
    std::string text=original;
    size_t at;
    if (button && *function && (at=text.find(function))!=std::string::npos) text.replace(at,std::strlen(function),button);
    if (text!=quote && text.size()<MAXQUOTELEN)
    {
        Bstrcpy(quote,text.c_str());
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_PROMPTS")) LOG_F(INFO,"VR prompt: dead quote \"%s\".",quote);
    }
    shown=quote;
}

static uint8_t akimboKeys;
static bool leftToggleHeld;
static struct RideInput
{
    bool shown=false, grab[2]{};
    float turn=0, zero[2]{};
    double last=0;
} ride;
static bool steerRide(uint32_t *down, float stick, bool blocked);

static void publishInput()
{
    akimboKeys=0;
    using namespace eduke_xr;
    updateSteamVRKeyboard();
    updateDeadPrompt();
    uint32_t down[2]{};
    for (unsigned hand=0;hand<2;++hand)
    {
        uint32_t const active=rawInput.hands[hand].activeButtons;
        uint32_t const held=rawInput.hands[hand].buttons & active;
        blockedInputButtons[hand] |= held & ~activeInputButtons[hand];
        blockedInputButtons[hand] &= held;
        activeInputButtons[hand]=active;
        down[hand]=held & ~blockedInputButtons[hand];
    }
    // Both sticks clicked together: recenter and rescale (stand up, click both). A stick click waits
    // up to 150 ms for the other stick before doing its own job (wheel, gadget wheel, menu, alt fire);
    // a quicker click is passed on when released.
    {
        static bool chord, was[2], pending[2];
        static double pressedAt[2];
        static uint32_t gated[2];
        uint32_t const chordBits=ButtonMenu|ButtonStickClick|ButtonWheel|ButtonGadget;
        double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
        bool click[2];
        for (unsigned hand=0;hand<2;++hand)
            click[hand]=(rawInput.hands[hand].activeButtons & ButtonThumbClick) && (rawInput.hands[hand].buttons & ButtonThumbClick);
        if (chord)
        {
            for (unsigned hand=0;hand<2;++hand)
            { blockedInputButtons[hand] |= rawInput.hands[hand].buttons & chordBits; down[hand] &= ~chordBits; }
            if (!click[0] && !click[1]) chord=false;
        }
        else
        {
            uint32_t pulse[2]{};
            for (unsigned hand=0;hand<2;++hand)
            {
                if (click[hand] && !was[hand]) { pending[hand]=true; pressedAt[hand]=now; gated[hand]=0; }
                if (!pending[hand]) continue;
                if (!click[hand]) { pending[hand]=false; pulse[hand]=gated[hand]; }
                else if (now-pressedAt[hand]>.15) pending[hand]=false;
                else { gated[hand] |= down[hand] & chordBits; down[hand] &= ~chordBits; }
            }
            if (pending[0] && pending[1])
            {
                chord=true; pending[0]=pending[1]=false;
                for (unsigned hand=0;hand<2;++hand)
                { blockedInputButtons[hand] |= rawInput.hands[hand].buttons & chordBits; down[hand] &= ~chordBits; }
                recenterAndRescale();
            }
            else for (unsigned hand=0;hand<2;++hand) down[hand] |= pulse[hand];
        }
        was[0]=click[0]; was[1]=click[1];
    }
    // An off hand holding the weapon does not also use doors or toggle running (until let go).
    if (twoHand.engaged && aimHand()>=0)
    {
        unsigned const off=unsigned(1-aimHand());
        blockedInputButtons[off] |= rawInput.hands[off].buttons & ButtonGrip;
        down[off] &= ~ButtonGrip;
    }
    // Nor does the hand on a bow's string, until it opens. (Not through blockedInputButtons: a blocked trigger there
    // holds the shot itself back.)
    {
        static uint32_t busy[2];
        for (unsigned hand=0;hand<2;++hand)
        {
            uint32_t const held=rawInput.hands[hand].buttons & (ButtonGrip|ButtonSelect);
            if (xrBow.held && aimHand()>=0 && hand==unsigned(1-aimHand())) busy[hand]=held;
            busy[hand]&=held;
            down[hand] &= ~busy[hand];
        }
    }
    if (aimHand()!=-2)
    {
        bool const valid=aimPoseUsable();
        // Pose recovery is not a new trigger press. Hold fire until release.
        if (!valid || !aimPoseWasValid)
        {
            unsigned const triggerHand=vr_lefthanded ? 0u : 1u;
            blockedInputButtons[triggerHand] |= rawInput.hands[triggerHand].buttons & (ButtonSelect|ButtonStickClick);
            down[triggerHand] &= ~(ButtonSelect|ButtonStickClick);
        }
        aimPoseWasValid=valid;
    }
    // The menu laser (and the game's cursor laser) first: the cursor turns the right trigger into the click.
    bool const menuPointing=updateMenuPointer(down);
    bool const follow=fullScreenUiUp();
    {
        static int shown=-1;
        if (follow!=shown && sdlayer_getenv_cached("EDUKE32_XR_TEST_PANEL"))
            LOG_F(INFO,"VR panel follow: %d (gm=%d osd=%d cursor=%d).",int(follow),g_player[myconnectindex].ps->gm,OSD_GetRowsCur(),int(cursorUiUp()));
        shown=follow;
        if (inputRuntime) inputRuntime->setPanelFollow(follow);
    }
    bool const cursorOn=G_VRCursorActive();
    {
        // The cursor closed with a trigger still held: that press is not Fire (or a pipebomb throw on release).
        static bool cursorWas=false;
        if (cursorWas && !cursorOn)
            for (unsigned hand=0;hand<2;++hand)
            {
                blockedInputButtons[hand] |= rawInput.hands[hand].buttons & ButtonSelect;
                down[hand] &= ~ButtonSelect;
            }
        cursorWas=cursorOn;
    }
    auto const move=inputStick(rawInput.hands[0]), turn=inputStick(rawInput.hands[1]);
    ControlInfo analog{};
    // Monke movement: the stick still moves you, at 20% (as Ancient Dungeon's).
    float const stickScale=G_XRMonkeActive() ? .2f : 1.f;
    analog.dx=std::lround(move.x*32767.f*stickScale); analog.dz=std::lround(-move.y*32767.f*stickScale);
    // These are native joystick units, retaining native Strafe/AimWeight/locks.
    analog.dyaw=std::lround(turn.x*16383.f); analog.dpitch=std::lround(-turn.y*16383.f);
    if (!stickPitchAllowed()) analog.dpitch=0;
    uint64_t wheelButtons=0;
    // A character picker, scripted terminal or pause screen can replace the
    // entire world. Never activate an invisible slice or interpret it as a map tap.
    bool wheelOwnsStick=false;
    if (follow)
    {
        for (Wheel *w:{&wheel,&gadgetWheel})
        {
            w->open=false;
            w->target=w->hovered=w->hoveredPlayer=-1;
        }
        blockedInputButtons[0]|=down[0]&ButtonGadget;
        blockedInputButtons[1]|=down[1]&ButtonWheel;
    }
    else
    {
        wheelOwnsStick=updateWheel(wheel,wheelButtons,down[1]);
        updateWheel(gadgetWheel,wheelButtons,down[0]);
    }
    if (wheelOwnsStick || cursorOn) analog.dyaw=analog.dpitch=0;
    if (steerRide(down,turn.x,wheelOwnsStick || cursorOn || follow))
    {
        analog.dyaw=std::lround(ride.turn*16383.f);
        analog.dpitch=0;
    }
    else if (float const snap=wheelOwnsStick || cursorOn ? 0.f : snapTurnDegrees())
    {
        // One discrete body rotation per stick flick; re-arm near centre.
        static bool armed=true;
        float const x=rawInput.hands[1].stickActive ? rawInput.hands[1].stick.x : 0.f;
        if (armed && std::fabs(x)>.6f)
        {
            pendingSnapTurn+=(x>0.f ? 1.f : -1.f)*snap*Pi/180.f;
            armed=false;
        }
        else if (std::fabs(x)<.3f) armed=true;
        analog.dyaw=0;
    }
    // Home is Aim Up (sync bit 3). Send the native action even in a
    // scripted cursor screen. A chord stays down for one game pulse.
    // Fingers never land together: one button alone waits 70 ms for the other (a shorter tap is played on release), and
    // after a chord both stay silent until both are up. Otherwise the chord also changed the weapon.
    static double homeUntil;
    {
        struct Single { bool held=false, passed=false; double at=0., tapUntil=0.; };
        static Single single[2];
        static bool chord;
        double const now=meleeNow();
        uint32_t const bits[2]={ButtonPrimary,ButtonSecondary};
        bool const both=(down[0]&bits[0]) && (down[0]&bits[1]), passed=single[0].passed || single[1].passed;
        if (both && !chord && !passed) { chord=true; homeUntil=now+.105; }
        for (int k=0;k<2;++k)
        {
            auto &one=single[k];
            bool const press=(down[0]&bits[k])!=0;
            if (press && !one.held) { one.at=now; one.passed=false; }
            if (press && !chord && now-one.at>=.07) one.passed=true;
            if (!press && one.held && !one.passed && !chord) one.tapUntil=now+.07;
            if (!press) one.passed=false;
            one.held=press;
            if (chord || (press && !one.passed)) down[0]&=~bits[k];
            if (!chord && now<one.tapUntil) down[0]|=bits[k];
        }
        if (!single[0].held && !single[1].held) chord=false;
    }
    uint64_t buttons=wheelButtons;
    auto const button=[&](bool pressed, unsigned gamefunc) { if (pressed) buttons |= uint64_t(1)<<gamefunc; };
    // Right trigger fires (remote pipebombs: the detonator in the same hand), left trigger is the
    // mighty foot and the right stick click alt fire (vr_lefttrigger 1 swaps them; mods such as
    // Alien Armageddon use alt fire), left grip is use/interact, right grip runs.
    // The game's own cursor: the pointing hand's trigger (either hand) is the click, i.e. Fire, and kicks nothing.
    // A profile's `bind CONTROL GAMEFUNC` (-1: none) replaces that control's function below.
    auto const &binds=gameProfile().binds;
    auto const *const list=cursorOn ? listUi() : nullptr;
    bool const listOn=list!=nullptr;
    if (listOn)
    {
        // A key-driven list (profile `list`): the trigger chooses, the beam / a left-stick flick step through it.
        button(down[menuPointerHand]&ButtonSelect,list->select);
        static bool flickArmed=true;
        float const sy=rawInput.hands[0].stickActive ? rawInput.hands[0].stick.y : 0.f;
        if (flickArmed && std::fabs(sy)>.7f) { listPending+=sy>0.f ? 1 : -1; flickArmed=false; }
        else if (std::fabs(sy)<.3f) flickArmed=true;
        double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
        // Each press is held 0.12 s and released 0.12 s (several game tics each, whatever the frame rate).
        if (listPulseAt>=0. && now-listPulseAt>=.24) listPulseAt=-1.;
        if (list->var>=0)
        {
            // A choice kept in a gamevar: each step moves it by one (down adds), clamped to MIN..MAX.
            auto const p=g_player[myconnectindex].ps;
            if (listPending && (unsigned)p->i<MAXSPRITES)
            {
                int const value=clamp(Gv_GetVar(list->var,p->i,myconnectindex)-listPending,list->min,list->max);
                Gv_SetVar(list->var,value,p->i,myconnectindex);
                if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MENU_POINTER")) LOG_F(INFO,"VR list: choice %d.",value);
            }
            listPending=0;
        }
        if (listPulseAt<0. && listPending)
        {
            listPulseDir=listPending>0 ? 1 : -1; listPending-=listPulseDir; listPulseAt=now;
            if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MENU_POINTER"))
                LOG_F(INFO,"VR list: press %s.",listPulseDir>0 ? "up" : "down");
        }
        if (listPulseAt>=0. && now-listPulseAt<.12) button(true,listPulseDir>0 ? list->up : list->down);
    }
    else { listPending=0; listPulseAt=-1.; }
    int const primary=vr_lefthanded ? 0 : 1, secondary=1-primary;
    if (!listOn) button(cursorOn ? (down[menuPointerHand]&ButtonSelect) : (down[primary]&ButtonSelect),gamefunc_Fire);
    // On a dual Penetrator the left hand owns the script's second firing cycle.
    // Require a release after the alt-fire press that first raised it.
    auto akimboWeapon=cursorOn || listOn ? nullptr : akimboActive();
    if (akimboWeapon && !akimboWeapon->triggerSet && vr_lefttrigger==1 && (g_netClient || !FURY))
        akimboWeapon=nullptr;
    bool const akimboTriggers=akimboWeapon!=nullptr;
    bool const leftDown=(down[secondary]&ButtonSelect)!=0;
    if (!leftDown) leftToggleHeld=false;
    if (FURY && !g_netClient && !akimboTriggers && leftDown && triggerBinding()==gamefunc_Alt_Fire)
        leftToggleHeld=true;
    if (akimboWeapon && !leftToggleHeld)
    {
        bool const split=!akimboWeapon->triggerSet && !g_netClient;
        if (split && !wheel.open && !gadgetWheel.open && akimboOffPoseValid())
        {
            akimboKeys=VRAkimboSplit;
            if (leftDown) akimboKeys|=VRAkimboLeft;
            if (down[primary]&ButtonSelect) akimboKeys|=VRAkimboRight;
        }
        if (!(FURY && split)) button(leftDown,akimboWeapon->trigger);
    }
    uint32_t const leftTrigger=akimboTriggers ? 0u : (down[secondary]&ButtonSelect);
    button(!cursorOn && leftTrigger,triggerBinding());
    // The aim-down-sights button (a control bound to the profile's ads function): brings the sights to the eye
    // even with a weapon the game has no aiming mode for (A.W.O.L.'s RPG-7 and its scope). Akimbo: the left trigger
    // is the left gun's, never the ads button.
    adsButtonDown=!cursorOn && gameProfile().adsFunction>=0 && triggerBinding()==gameProfile().adsFunction
        && leftTrigger;
    // Automatic aim-down-sights (vr_ads 1): held while an eye is at the held weapon's sights (updateAutoAds).
    if (vr_ads && gameProfile().adsFunction>=0 && !cursorOn)
    {
        auto const &ads=gameProfile();
        // A function that aims while held (A.W.O.L.'s own "Hold" option makes its toggle one).
        if (!ads.adsState[0] || ud.adsmode==1) button(autoAdsActive,ads.adsFunction);
        else
        {
            // A function that toggles (or that the player may also press): follow the game's own state. When
            // it differs from what the eye is doing, tap the function: 3 polls down, then a pause for the
            // game to answer, and again if it still differs.
            static int tap, wanted=-1;
            static bool entered;   // aiming came from the eye: only that is taken back, never the player's own toggle
            auto const p=g_player[myconnectindex].ps;
            bool const on=p && (unsigned)p->i<MAXSPRITES && Gv_GetVarByLabel(ads.adsState,0,p->i,myconnectindex)!=0;
            if (autoAdsActive && on) entered=true; else if (!autoAdsActive && !on) entered=false;
            if (tap<=0 && wanted!=int(autoAdsActive)) { wanted=int(autoAdsActive); if (on!=autoAdsActive) tap=18; }
            // The game dropped it (reload, switch): aim again. Or it ignored the way out (A.W.O.L. does while firing).
            else if (tap<=-40 && on!=autoAdsActive && (autoAdsActive || entered)) tap=18;
            if (tap>0) { button(tap>15,ads.adsFunction); if (tap==1) tap=-1; }
            if (tap!=0) --tap;
            if (tap<-1000) tap=-1000;
        }
    }
    button(!cursorOn && (down[1]&ButtonStickClick),stickClickBinding());
    button(down[secondary]&ButtonGrip,binds[VRGameProfile::BindLeftGrip]>=0 ? binds[VRGameProfile::BindLeftGrip] : gamefunc_Open);
    button(down[1]&ButtonPrimary,binds[VRGameProfile::BindRightPrimary]>=0 ? binds[VRGameProfile::BindRightPrimary] : gamefunc_Jump);
    // Quick kick also on a right-stick-down flick.
    bool const kickFlick=!cursorOn && !stickPitchAllowed() && !wheelOwnsStick && rawInput.hands[1].stickActive
        && rawInput.hands[1].stick.y<-.7f && std::fabs(rawInput.hands[1].stick.x)<.6f;
    if (vr_stickdown!=3 && (vr_stickdown || !FURY))
        button(kickFlick,vr_stickdown==1 ? gamefunc_Alt_Fire : gamefunc_Quick_Kick);
    {
        // A profile's `bind right_stickup F`: one press of F per upward flick of the right stick (a dash),
        // re-armed near the centre; only where the weapon wheel has its own button (else stick-up opens it).
        static bool armed=true;
        auto const &stick=rawInput.hands[1];
        float const sy=stick.stickActive ? stick.stick.y : 0.f, sx=stick.stickActive ? stick.stick.x : 0.f;
        static double pulseUntil;
        double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
        bool const free=binds[VRGameProfile::BindRightStickUp]>=0 && !cursorOn && !stickPitchAllowed() && !wheelOwnsStick
            && (stick.activeButtons & ButtonWheel);
        if (free && armed && sy>.7f && std::fabs(sx)<.6f) { armed=false; pulseUntil=now+.08; }
        else if (std::hypot(sx,sy)<.3f) armed=true;
        button(free && now<pulseUntil,binds[VRGameProfile::BindRightStickUp]);
    }
    // In push-to-talk mode the vr_ptt_button button talks instead of its usual function: left Y
    // (Index: left B, next weapon), left X (Index: left A, previous weapon) or right B (crouch).
    bool const talkMode=Voice_PushToTalkMode();
    unsigned const talkHand=vr_ptt_button==2 ? 1 : 0;
    uint32_t const talkBit=vr_ptt_button==1 ? ButtonPrimary : ButtonSecondary;
    auto const talkFree=[&](unsigned hand, uint32_t bit) { return !(talkMode && hand==talkHand && bit==talkBit); };
    button(talkFree(0,ButtonPrimary) && (down[0]&ButtonPrimary),binds[VRGameProfile::BindLeftPrimary]>=0 ? binds[VRGameProfile::BindLeftPrimary] : gamefunc_Previous_Weapon);
    button(talkFree(0,ButtonSecondary) && (down[0]&ButtonSecondary),binds[VRGameProfile::BindLeftSecondary]>=0 ? binds[VRGameProfile::BindLeftSecondary] : gamefunc_Next_Weapon);
    if (binds[VRGameProfile::BindRightGrip]>=0) button(down[primary]&ButtonGrip,binds[VRGameProfile::BindRightGrip]);   // bound: held, no run logic
    else {
        // Always run (EDUKE32_XR_ALWAYS_RUN, on in the preset): the right grip walks instead.
        // The native rule combines the Run key with the user's auto-run setting.
        auto const always=sdlayer_xr_option("EDUKE32_XR_ALWAYS_RUN");
        bool const grip=down[primary]&ButtonGrip;
        bool const wantRun=always && !Bstrcmp(always,"1") ? !grip : grip;
        button(ud.runkey_mode ? wantRun : (wantRun!=bool(ud.auto_run)),gamefunc_Run);
    }
    {
        bool const ducking=physicallyDucking();
        if (binds[VRGameProfile::BindRightSecondary]>=0)
        {
            button(talkFree(1,ButtonSecondary) && (down[1]&ButtonSecondary),binds[VRGameProfile::BindRightSecondary]);
            button(ducking,gamefunc_Crouch);   // physical ducking still crouches
        }
        else button((talkFree(1,ButtonSecondary) && (down[1]&ButtonSecondary)) || ducking,gamefunc_Crouch);
    }
    bool const radio=radioGesture(talkMode);
    Voice_SetPushToTalk(talkMode && ((down[talkHand]&talkBit) || radio));
    if (vr_melee && physicalThrowEnabled() && aimHand()>=0 && !uiOverGame())
    {
        int const hand=aimHand();
        auto const p=g_player[myconnectindex].ps;
        // A charged throw (profile `melee N charge`, Demon Throne's spear) holds Fire itself (updateMelee).
        bool const bomb=!cursorOn && (unsigned)p->curr_weapon<MAX_WEAPONS && PWEAPON(myconnectindex,p->curr_weapon,WorksLike)==HANDBOMB_WEAPON
            && p->ammo_amount[p->curr_weapon]>0 && !(vr_melee && xrMelee.kind==VRGameProfile::MeleeCharge);
        double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
        auto const &input=rawInput.hands[hand];
        bool const trigger=down[hand]&ButtonSelect;
        if (bomb && trigger && !xrThrow.held) xrThrow={};
        // Some runtimes provide a pose without a linear velocity. Derive a
        // short, bounded sample only between consecutive tracked positions.
        if (bomb && (trigger || xrThrow.held) && input.gripValid && validPose(input.gripPose))
        {
            double const dt=now-xrThrow.previousAt;
            auto const pos=input.gripPose.position;
            if (input.gripVelocityValid && vlength(input.gripVelocity)>.05f)
                xrThrow.recent[xrThrow.next++%16]={now,input.gripVelocity};
            else if (dt>=.003 && dt<=.075)
            {
                auto const v=vscale(vsub(pos,xrThrow.previous),float(1./dt));
                if (vlength(v)<12.f) xrThrow.recent[xrThrow.next++%16]={now,v};
            }
            xrThrow.previous=pos;
            xrThrow.previousAt=now;
        }
        else if (bomb && !input.gripValid) xrThrow={};
        bool const remote=!cursorOn && !profileWheel() && !otherGame() && p->hbomb_on
            && (p->curr_weapon==HANDREMOTE_WEAPON || p->curr_weapon==HANDBOMB_WEAPON)
            && triggerBinding()==gamefunc_Quick_Kick && !akimboTriggers;
        bool const detonate=remote && leftTrigger;
        if (detonate && !xrThrow.detonateHeld) xrThrow.detonatePending=true;
        xrThrow.detonateHeld=detonate;
        if (detonate) buttons&=~(uint64_t(1)<<gamefunc_Quick_Kick);
        if (bomb && trigger && input.gripValid) xrThrow.held=true;
        else if (bomb && xrThrow.held)
        {
            // Release: use the fastest hand sample of the last 120 ms.
            xrThrow.held=false;
            float best=0.f; XrVector3f velocity{};
            for (auto const &sample:xrThrow.recent)
                if (now-sample.time<=.12)
                {
                    float const speed=std::sqrt(dot(sample.velocity,sample.velocity));
                    if (speed>best) { best=speed; velocity=sample.velocity; }
                }
            if (best>=(FURY ? .45f : 1.f)) { xrThrow.pending=true; xrThrow.velocity=velocity; xrThrow.speed=best; }
        }
        else if (!bomb) xrThrow.held=xrThrow.pending=false;
        if (bomb)
        {
            // The pipebomb fires only through a measured throw.
            buttons&=~(uint64_t(1)<<gamefunc_Fire);
            if (xrThrow.pending) buttons|=uint64_t(1)<<gamefunc_Fire;
        }
    }
    else xrThrow={};
    {
        // Immersive melee: swings press the game's input, the trigger stops attacking with a swung weapon.
        uint64_t strip=0;
        uint64_t press=updateMelee(down,cursorOn,strip);
        // A swing that starts this frame with the shield up lets the shield go in the same input (the game drops its
        // shield to attack anyway, and Demon Throne throws the hammer when its Fire comes with alt fire held).
        if (xrShield.guard && (xrMelee.swinging || meleeLatched(xrMelee,meleeNow())) && gameProfile().shield.block>=0)
        {
            press&=~(uint64_t(1)<<gameProfile().shield.block);
            strip|=uint64_t(1)<<gameProfile().shield.block;
            xrShield.guard=false;
            if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE")) LOG_F(INFO,"VR shield guard: down (the weapon hand attacks).");
        }
        buttons=(buttons&~strip)|press|updateFanning(cursorOn);
        if (testPressFunction>=0 && meleeNow()<testPressUntil) buttons|=uint64_t(1)<<testPressFunction;
    }
    if (meleeNow()<homeUntil) buttons|=uint64_t(1)<<gamefunc_Aim_Up;
    UserInput menu{false,false,false,dir_None};
    menu.b_advance=(down[0]|down[1])&(menuPointing ? ButtonPrimary : (ButtonSelect|ButtonPrimary));
    menu.b_return=(down[0]|down[1])&ButtonSecondary;
    menu.b_escape=(down[0]|down[1])&ButtonMenu;
    // The right stick also moves through menus, except in a long list it pages (the Mods menu: G_XRMenuPageFlick).
    bool const stickPages=(g_player[myconnectindex].ps->gm & MODE_MENU) && g_currentMenu==MENU_MODS;
    auto const nav=std::hypot(move.x,move.y) > .6f || stickPages ? move : turn;
    if (std::max(std::fabs(nav.x),std::fabs(nav.y)) > .6f)
        menu.dir=std::fabs(nav.y) >= std::fabs(nav.x) ? (nav.y > 0 ? dir_Up : dir_Down) : (nav.x > 0 ? dir_Right : dir_Left);
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_BINDS"))
    {
        static uint64_t last;
        for (int f=0;f<NUMGAMEFUNCTIONS;++f)
            if ((buttons & ~last) & (uint64_t(1)<<f)) LOG_F(INFO,"VR press: function %d (%s).",f,gamefunctions[f]);
        last=buttons;
    }
    CONTROL_SetExternalInput(&analog,buttons,&menu,inputValid);

    // Aiming with the hand or looking around is activity: the native idle timer (crack_time) only counts
    // fire, movement and turning, so a player standing still and aiming by hand went "idle" after ~26 s:
    // Duke cracked his knuckles and Alien Armageddon played its idle animation and hid its crosshair.
    // Single player only (in multiplayer the player state belongs to the simulation everyone shares).
    if (inputValid() && !g_netServer && !g_netClient)
    {
        static XrPosef lastActive[3];
        static bool lastValid[3];
        XrPosef poses[3]={rawInput.headPose,rawInput.hands[0].aimPose,rawInput.hands[1].aimPose};
        bool const valid[3]={rawInput.headValid && validPose(rawInput.headPose),
                             rawInput.hands[0].aimValid && validPose(rawInput.hands[0].aimPose),
                             rawInput.hands[1].aimValid && validPose(rawInput.hands[1].aimPose)};
        bool moved=false;
        for (int i=0;i<3;++i)
        {
            if (!valid[i]) continue;
            if (!lastValid[i]) { lastActive[i]=poses[i]; lastValid[i]=true; continue; }
            auto const &a=lastActive[i].orientation, &b=poses[i].orientation;
            float const d=std::fabs(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w);   // cos(angle/2)
            auto const &p=lastActive[i].position, &q=poses[i].position;
            float const dist=std::sqrt((p.x-q.x)*(p.x-q.x)+(p.y-q.y)*(p.y-q.y)+(p.z-q.z)*(p.z-q.z));
            if (d<.99966f || dist>.03f) { lastActive[i]=poses[i]; moved=true; }   // > ~3 degrees or 3 cm
        }
        auto const p=g_player[myconnectindex].ps;
        if (moved && p && (p->gm & MODE_GAME) && !ud.recstat && p->crack_time>0)
            p->crack_time=max<int>(p->crack_time,PCRACKTIME);   // keep a longer timer a mod set
    }

    if (auto trace=sdlayer_getenv_cached("EDUKE32_XR_TEST_INPUT"))
        if (!Bstrcmp(trace,"1"))
        {
            static std::string previous;
            static uint32_t sample;
            char state[384];
            Bsnprintf(state,sizeof(state),"focus=%u active=%u,%u buttons=%u,%u funcs=%llu axes=%d,%d,%d,%d menu=%u,%u,%u,%d gm=%u screen=%d aim=%u,%u gen=%llu held=%u,%u",
                      rawInput.focused,rawInput.hands[0].activeButtons,rawInput.hands[1].activeButtons,down[0],down[1],
                      (unsigned long long)buttons,analog.dx,analog.dz,analog.dyaw,analog.dpitch,
                      menu.b_advance,menu.b_return,menu.b_escape,int(menu.dir),unsigned(g_player[myconnectindex].ps->gm),int(g_currentMenu),
                      rawInput.hands[0].aimValid,rawInput.hands[1].aimValid,(unsigned long long)inputGeneration,
                      rawInput.hands[0].buttons&rawInput.hands[0].activeButtons,rawInput.hands[1].buttons&rawInput.hands[1].activeButtons);
            if (previous != state || sample%60 == 0)
            {
                LOG_F(INFO,"OpenXR input: sample=%u %s",sample,state);
                previous=state;
            }
            ++sample;
        }
}

static XrVector3f origin;
static XrQuaternionf inverseYaw;
static bool recentered, trackingRebase, lastHeadValid;
static void resetTrackingReference()
{
    crosshairViews.weapon.valid=false;
    recentered=trackingRebase=lastHeadValid=false;
}
// Ducking for real (head ~40 cm below the standing height) crouches too. The standing height is
// the highest the head has been, so it follows the player up at once; a "duck" held for over 8 s
// is taken as sitting down (or a recenter while standing, then playing seated) and becomes the new
// standing height, so a seated player is not kept crouched.
static bool physicallyDucking()
{
    static bool ducking, valid;
    static float standing;
    static double duckStart;
    if (duckReset) { duckReset=false; valid=false; ducking=false; }
    if (!vr_physicalcrouch || !recentered || !rawInput.headValid || !validPose(rawInput.headPose))
    {
        valid=false;
        return ducking=false;
    }
    float const height=rawInput.headPose.position.y;
    double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
    if (!valid || height>standing+.045f) { standing=height; valid=true; }
    bool const low=standing-height>(ducking ? .3f : .4f);
    if (low && !ducking) duckStart=now;
    if (low && now-duckStart>8.0) { standing=height; return ducking=false; }
    return ducking=low;
}
static XrPosef lastHeadPose;

// World scale: this player's tracked metres become Duke's so their standing eye
// height is his (PHEIGHT); head movement, eye separation, hands and held weapons all follow, and
// every player sees the world at Duke's size. The standing height is the highest the eyes have
// been above the STAGE floor, easing down 2 cm/s within 30 cm of it (a stretch on tiptoe does not
// stick) and taken anew after 8 s more than 30 cm lower (sitting down). No floor: 1:1 metres.
static float worldScale=1.f;
static void updateWorldScale()
{
    static float standing;
    static bool valid;
    static double last;
    double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
    float const dt=float(std::max(0.,std::min(.1,now-last)));
    last=now;
    float target=worldScale;
    bool snap=false;
    if (rescaleRequested && rawInput.headValid && rawInput.floorValid && rawInput.eyeAboveFloor>.5f && rawInput.eyeAboveFloor<2.6f)
    { valid=false; snap=true; rescaleRequested=false; }
    if (rawInput.headValid && rawInput.floorValid && rawInput.eyeAboveFloor>.5f && rawInput.eyeAboveFloor<2.6f)
    {
        float const height=rawInput.eyeAboveFloor;
        if (!valid || height>standing+.045f) { standing=height; valid=true; }
        // Only a deliberate recenter or standing taller changes the world scale.
        // Looking down, crouching or setting down the headset must not enlarge it.
        target=std::max(.6f,std::min(1.6f,(float(PHEIGHT)/DukeZUnitsPerMetre)/standing));
    }
    float const before=worldScale;
    worldScale+=(target-worldScale)*std::min(1.f,dt*2.f);
    if (snap || std::fabs(worldScale-target)<1e-4f) worldScale=target;
    // Shrunk (the shrinker): the whole VR scale shrinks with Duke, so the world looks huge and
    // reach, steps and eye separation are a shrunk Duke's, not only a lower view. Follows the
    // native shrink/grow animation of the player sprite (yrepeat 36 -> 8).
    float sizeTarget=1.f;
    if (auto const p=g_player[myconnectindex].ps)
        if ((unsigned)p->i<MAXSPRITES && sprite[p->i].extra>0 && sprite[p->i].yrepeat<32 && sprite[p->i].yrepeat>0
            && !sdlayer_getenv_cached("EDUKE32_XR_TEST_NOSIZE"))
            sizeTarget=std::max(.15f,std::min(1.f,sprite[p->i].yrepeat/36.f));
    static float size=1.f;
    size+=(sizeTarget-size)*std::min(1.f,dt*4.f);
    if (std::fabs(size-sizeTarget)<1e-3f) size=sizeTarget;
    UnitsPerMetre=DukeUnitsPerMetre*worldScale*size; ZUnitsPerMetre=DukeZUnitsPerMetre*worldScale*size;
    {
        static float loggedSize=1.f;
        if (std::fabs(size-loggedSize)>.1f || (size==sizeTarget && size!=loggedSize))
        { loggedSize=size; LOG_F(INFO,"OpenXR player size: %.2f (VR scale follows a shrunk Duke).",size); }
    }
    static float logged;
    static bool loggedValid;
    if ((std::fabs(worldScale-logged)>.02f || valid!=loggedValid) && std::fabs(worldScale-before)<1e-3f)
    {
        logged=worldScale; loggedValid=valid;
        LOG_F(INFO,"OpenXR world scale: %.3f (standing eye height %.2f m, Duke's %.2f m).",worldScale,valid ? standing : 0.f,
              float(PHEIGHT)/DukeZUnitsPerMetre);
    }
}

static void setTrackingReference(XrPosef const &head)
{
    auto const forward=rotate(head.orientation,{0,0,-1});
    float yaw=std::atan2(-forward.x,-forward.z);
    XrVector3f displacement{};
    if (trackingRebase && lastHeadValid)
    {
        // LOCAL can acquire a different origin/yaw in a replacement session.
        // Retain virtual calibration, not stale action validity or a second body.
        auto const previous=rotate(inverseYaw,rotate(lastHeadPose.orientation,{0,0,-1}));
        yaw+=std::atan2(previous.x,-previous.z);
        displacement=rotate(inverseYaw,{lastHeadPose.position.x-origin.x,
                                       lastHeadPose.position.y-origin.y,lastHeadPose.position.z-origin.z});
    }
    inverseYaw={0,-std::sin(yaw*.5f),0,std::cos(yaw*.5f)};
    auto const localDisplacement=rotate({-inverseYaw.x,-inverseYaw.y,-inverseYaw.z,inverseYaw.w},displacement);
    origin={head.position.x-localDisplacement.x,head.position.y-localDisplacement.y,head.position.z-localDisplacement.z};
    recentered=true; trackingRebase=false; lastHeadValid=true; lastHeadPose=head;
}

static float wrapRadians(float angle) { return std::remainder(angle,2.f*Pi); }

// ---- Monke movement (vr_monke), after Ancient Dungeon VR's (itself Gorilla Tag's locomotion) ----
// Each game tick, on the local player only: a hand whose movement would enter a floor, ceiling or
// wall stays where it was and the body moves the other way (pushing down on the floor lifts you,
// pulling along it moves you); letting go flings you with the body's recent speed. Positions go to
// the server in the normal player update, as all client movement does; the client honours the
// server's switch (mp_monke), as Ancient Dungeon does, and servers that do not say count as off.
// Use the game's jump counter for vertical travel so CON changes to the ascent still run.
namespace
{
constexpr float MonkeMaxArm=2.2f;          // metres from the head (Gorilla Tag 1.5: its players are small; a standing
                                           // adult reaches the floor ~1.6 m below the head)
constexpr float MonkeHandRadius=.05f;      // metres: a hand this close to a surface takes hold
constexpr float MonkeReleaseRadius=.125f;  // metres: a holding hand lets go this far from it (without the
                                           // margin the hand, back on its last free spot after the body
                                           // moved, let go and took hold on alternate ticks)
constexpr float MonkeTeleport=.6f;         // metres per tick (Ancient Dungeon: 0.2 per 90 Hz frame)
constexpr float MonkeVelocityLimit=.4f;    // metres/second before a release flings
constexpr float MonkeJumpMultiplier=3.5f;
constexpr float MonkeSpring=1.10f;        // extra vertical travel, relative to this game's jump
constexpr float MonkeMaxLaunch=3000.f;    // speed for full effort, in Z units per tick
constexpr int MonkeHistory=4;              // ticks of body velocity averaged for a fling
struct MonkeHand { bool valid=false, touching=false; vec3_t last{}; int32_t lastOffsetZ=0; int16_t lastSector=-1; };
struct MonkeState
{
    MonkeHand hand[2];
    vec3_t velocity[MonkeHistory]{};
    int velocityIndex=0, guard=0;
    bool touching=false, active=false;
    int32_t contactZ=0, lastHeldZ=0, liftBalance=0;
    float ascent=0.f;
    fix16_t lastAngle=0;
} monke;

}

} // namespace (the monke entry points are public)

bool G_XRMonkeAllowed()
{
    if (g_netServer) return mp_monke;
    if (g_netClient) return g_netMonkeAllowed;
    return true;
}

bool G_XRMonkeActive() { return monke.active; }
bool G_XRMonkeRising() { return monke.ascent>0.f && !xrMonkeReset && vr_monke && G_XRMonkeAllowed(); }

namespace
{

static void monkeReset()
{
    monke=MonkeState{};
}

// Where a hand (its palm) is relative to the player's eye, in Build units: measured from the tracked
// head (the eye is where the head is: ducking for real crouches the game eye by Duke's own amount, so
// measuring from the standing head put a ducked player's hands below the floor); the arm is at most
// MonkeMaxArm long.
static bool monkeHandOffset(int hand, DukePlayer_t const *p, vec3_t &offset)
{
    auto const &in=rawInput.hands[hand];
    if (!in.gripValid || !validPose(in.gripPose) || !rawInput.headValid || !validPose(rawInput.headPose)) return false;
    auto rel=rotate(inverseYaw,{in.gripPose.position.x-origin.x,in.gripPose.position.y-origin.y,in.gripPose.position.z-origin.z});
    auto const head=rotate(inverseYaw,{rawInput.headPose.position.x-origin.x,rawInput.headPose.position.y-origin.y,
                                       rawInput.headPose.position.z-origin.z});
    XrVector3f const arm{rel.x-head.x,rel.y-head.y,rel.z-head.z};
    float const length=std::sqrt(arm.x*arm.x+arm.y*arm.y+arm.z*arm.z);
    float const scale=length>MonkeMaxArm ? MonkeMaxArm/length : 1.f;
    rel={arm.x*scale,arm.y*scale,arm.z*scale};
    float const yaw=fix16_to_float(p->q16ang)*Pi/1024.f, co=std::cos(yaw), si=std::sin(yaw);
    offset={int32_t(std::lround((-rel.z*co-rel.x*si)*UnitsPerMetre)),int32_t(std::lround((-rel.z*si+rel.x*co)*UnitsPerMetre)),
            -int32_t(std::lround(rel.y*ZUnitsPerMetre))};
    return true;
}

// Would a hand moving from `from` to `to` enter a wall, floor or ceiling? If so `contact` is where it
// holds on: on the floor or ceiling surface, or (a wall) its last free spot at the new height;
// otherwise `toSector` is the sector it is in.
static bool monkeSolid(vec3_t const &from, int16_t fromSector, vec3_t const &to, int16_t &toSector, float radius, vec3_t &contact)
{
    int32_t const r=int32_t(std::lround(MonkeHandRadius*ZUnitsPerMetre)), hold=int32_t(std::lround(radius*ZUnitsPerMetre));
    int16_t sector=fromSector;
    updatesector(to.x,to.y,&sector);
    if (sector<0 || (fromSector>=0 && !cansee(from.x,from.y,from.z,fromSector,to.x,to.y,to.z,sector)))
    {
        contact={from.x,from.y,to.z};
        if (fromSector>=0)
        {
            int32_t ceilZ,floorZ;
            getzsofslope(fromSector,from.x,from.y,&ceilZ,&floorZ);
            contact.z=std::max(ceilZ+r,std::min(contact.z,floorZ-r));
        }
        return true;
    }
    int32_t ceilZ,floorZ;
    getzsofslope(sector,to.x,to.y,&ceilZ,&floorZ);
    // Some maps use blocking sprites as bridges. Probe at the palm's XY
    // from its previous height so a fast push cannot pass through the deck.
    auto const p=g_player[myconnectindex].ps;
    if (p->spritebridge)
    {
        vec3_t probe{to.x,to.y,from.z};
        int32_t top,topHit,bottom,bottomHit;
        getzrange(&probe,sector,&top,&topHit,&bottom,&bottomHit,std::max(1,r/16),CLIPMASK0);
        if ((bottomHit&49152)==49152 && (bottomHit&(MAXSPRITES-1))==p->sbs)
            floorZ=std::min(floorZ,bottom);
    }
    if (to.z>floorZ-hold) { contact={to.x,to.y,floorZ-r}; return true; }
    if (to.z<ceilZ+hold) { contact={to.x,to.y,ceilZ+r}; return true; }
    toSector=sector;
    return false;
}

static bool monkeUsable(DukePlayer_t const *p)
{
    return vr_monke && G_XRMonkeAllowed() && inputValid() && recentered && (p->gm & MODE_GAME) && !(p->gm & (MODE_MENU|MODE_TYPE))
        && (unsigned)p->i<MAXSPRITES && sprite[p->i].extra>0 && !p->dead_flag && p->newowner<0 && !p->jetpack_on && p->on_crane<0
        && (unsigned)p->cursectnum<(unsigned)numsectors && sector[p->cursectnum].lotag!=ST_2_UNDERWATER;
}

} // namespace

// Leave velocity and the jump counter visible to CON. Scale only the distance
// integrated before collision checks and sprite/network position updates.
int32_t G_XRMonkeDeltaZ(int32_t dz)
{
    if (monke.ascent<=0.f) return dz;
    if (dz>=0 || xrMonkeReset || !monkeUsable(g_player[myconnectindex].ps))
    {
        monke.ascent=0.f;
        return dz;
    }
    int32_t const rise=int32_t(std::lround(-dz*monke.ascent));
    // Spread the lift already gained over the ascent to avoid a pause on release.
    // A negative balance restores the crouched launch height over several ticks.
    int32_t const paid=std::max(-rise,std::min(monke.liftBalance,rise/2));
    monke.liftBalance-=paid;
    return paid-rise;
}

void G_XRMonkeTick(int playerNum)
{
    if (playerNum!=myconnectindex) return;
    if (xrMonkeReset) { xrMonkeReset=false; monke=MonkeState{}; }
    auto const p=g_player[playerNum].ps;
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MONKE"))
        LOG_F(INFO, "VR jump: z=%d vz=%d counter=%d ground=%d gravity=%d floor=%d offset=%d ceil=%d bridge=%d.",
              p->pos.z,p->vel.z,int(p->jumping_counter),int(p->on_ground),int(p->gravity),
              p->truefz,int(p->floorzoffset),p->truecz,int(p->spritebridge));
    if (!monkeUsable(p))
    {
        if (monke.active && sdlayer_getenv_cached("EDUKE32_XR_TEST_MONKE")) LOG_F(INFO,"VR monke: off.");
        monkeReset();
        return;
    }
    if (!monke.active)
    {
        monke.active=true; monke.lastAngle=p->q16ang;
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MONKE")) LOG_F(INFO,"VR monke: on.");
    }
    // A turn moves the hands' world positions around the body: re-anchor, so turning never drags you.
    bool const turned=p->q16ang!=monke.lastAngle;
    monke.lastAngle=p->q16ang;
    if (monke.guard>0) --monke.guard;
    bool interrupted=turned;

    vec3_t move{0,0,0};
    int touches=0;
    int32_t const bias=std::max<int32_t>(1,int32_t(std::lround(.004f*ZUnitsPerMetre)));   // a resting hand stays on the floor
    float const teleport=MonkeTeleport*UnitsPerMetre;
    for (int h=0;h<2;++h)
    {
        auto &hand=monke.hand[h];
        vec3_t offset;
        bool const ok=monkeHandOffset(h,p,offset);
        if (!ok) { interrupted |= hand.touching; hand=MonkeHand{}; continue; }
        vec3_t const current{p->pos.x+offset.x,p->pos.y+offset.y,p->pos.z+offset.z};
        // The native crouch correction and a hand lifting off the floor can
        // add up to a false tracking jump. Check their vertical deltas separately.
        int32_t const handDz=offset.z-hand.lastOffsetZ;
        hand.lastOffsetZ=offset.z;
        if (!hand.valid || turned)
        {
            hand.valid=true; hand.touching=false; hand.last=current; hand.lastSector=p->cursectnum;
            continue;
        }
        float const dx=current.x-hand.last.x, dy=current.y-hand.last.y;
        float const dz=(monke.touching ? handDz : current.z-hand.last.z)/16.f;
        if (dx*dx+dy*dy+dz*dz>teleport*teleport ||
            (monke.touching && std::abs(p->pos.z-monke.lastHeldZ)>teleport*16.f))
        {
            hand.touching=false; hand.last=current; hand.lastSector=p->cursectnum; monke.guard=2;
            continue;
        }
        vec3_t const probe{current.x,current.y,current.z+bias};
        int16_t sector=-1;
        vec3_t contact;
        if (monkeSolid(hand.last,hand.lastSector,probe,sector,hand.touching ? MonkeReleaseRadius : MonkeHandRadius,contact))
        {
            // The hand stays where it holds on (where it first touched; along a wall it may slide);
            // the body takes the movement instead.
            vec3_t const pin=hand.touching ? vec3_t{hand.last.x,hand.last.y,hand.last.z} : contact;
            move.x+=pin.x-current.x; move.y+=pin.y-current.y; move.z+=pin.z-current.z;
            ++touches;
            hand.touching=true;
            hand.last=pin;
        }
        else
        {
            hand.touching=false; hand.last=current; hand.lastSector=sector;
        }
    }
    if (touches==2) { move.x/=2; move.y/=2; move.z/=2; }

    bool const wasTouching=monke.touching && !interrupted && !monke.guard;
    monke.touching=touches>0 && !monke.guard;
    if (monke.touching && !wasTouching)
    {
        for (auto &v:monke.velocity) v={0,0,0};
        monke.contactZ=monke.lastHeldZ=p->pos.z;
        // Measure a low floor push from standing eye height. Ignore normal
        // landing tolerance and never grant a crouch bonus for climbing in air.
        if (p->on_ground && sprite[p->i].yrepeat>=32 && (p->spritebridge || sector[p->cursectnum].lotag!=ST_1_ABOVE_WATER))
        {
            int32_t const below=p->pos.z-(actor[p->i].floorz-p->floorzoffset);
            if (below>2*p->floorzcutoff)
                monke.contactZ-=std::min(below,2*int32_t(p->crouchzincrement));
        }
    }
    if (monke.touching)
    {
        monke.ascent=0.f;
        vec3_t const before=p->pos;
        // During a crouched push the eye crosses the previous player sprite.
        // Exclude our own body just as the native Fury floor probe does.
        auto &body=sprite[p->i];
        auto const savedCstat=body.cstat;
        body.cstat &= ~CSTAT_SPRITE_BLOCK;
        vec3_t pos=p->pos;
        int16_t sector=p->cursectnum;
        if (move.x || move.y)
            clipmove(&pos,&sector,move.x*(1<<14),move.y*(1<<14),p->clipdist,4<<8,4<<8,CLIPMASK0);
        if (sector>=0)
        {
            int32_t ceilZ,ceilHit,floorZ,floorHit;
            getzrange(&pos,sector,&ceilZ,&ceilHit,&floorZ,&floorHit,163,CLIPMASK0);
            // Never below the height the player already has (crouching stays crouched), nor above
            // standing height on the floor through a hand pulling down.
            pos.z=std::max(ceilZ+PMINHEIGHT,std::min(pos.z+move.z,std::max(p->pos.z,floorZ-p->floorzoffset)));
            p->pos=pos; p->cursectnum=sector;
        }
        body.cstat=savedCstat;
        // Holding on: no falling, no fall damage building up.
        p->vel={0,0,0};
        p->falling_counter=0;
        p->jumping_counter=0;

        // Ignore stick input. Measure Z between held positions so cancelling
        // gravity each tick while hanging still cannot charge a jump.
        monke.velocity[monke.velocityIndex]={p->pos.x-before.x,p->pos.y-before.y,p->pos.z-monke.lastHeldZ};
        monke.lastHeldZ=p->pos.z;
        monke.velocityIndex=(monke.velocityIndex+1)%MonkeHistory;
    }
    if (wasTouching && !monke.touching)
    {
        // Let go: fling with the recent body velocity, faster than it, up to a native jump.
        float vx=0,vy=0,vz=0;
        for (auto const &v:monke.velocity) { vx+=v.x; vy+=v.y; vz+=v.z; }
        vx/=MonkeHistory; vy/=MonkeHistory; vz/=MonkeHistory;
        float const speed=std::sqrt(vx*vx*256.f+vy*vy*256.f+vz*vz);   // Z units per tick (XY are 16 times larger)
        float const metresPerSecond=speed/ZUnitsPerMetre*REALGAMETICSPERSEC;
        if (metresPerSecond>MonkeVelocityLimit)
        {
            float k=MonkeJumpMultiplier;
            if (speed*k>MonkeMaxLaunch) k=MonkeMaxLaunch/speed;
            p->vel.x=int32_t(std::lround(vx*k))*(1<<14);
            p->vel.y=int32_t(std::lround(vy*k))*(1<<14);
            float const upwardSpeed=-vz/ZUnitsPerMetre*REALGAMETICSPERSEC;
            if (upwardSpeed>MonkeVelocityLimit && !p->jumping_counter && VM_OnEvent(EVENT_JUMP,p->i,playerNum)==0)
            {
                // A push replaces the two grounded wind-up ticks (counter 1 -> 181 -> 361).
                // Resume at the first upward impulse. Cancel the extra gravity tick
                // because the hand has already lifted the player clear of the ground.
                p->jumping_counter=361;
                p->vel.z=-p->gravity;
                p->on_ground=0;
                float const effort=std::min(1.f,-vz*k/MonkeMaxLaunch);
                monke.ascent=MonkeSpring*effort*effort;
                monke.liftBalance=int32_t(std::lround(effort*effort*(monke.contactZ-p->pos.z)));
            }
            if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MONKE"))
                LOG_F(INFO,"VR monke: fling %.2f m/s -> vel %d,%d,%d.",metresPerSecond,int(p->vel.x>>14),int(p->vel.y>>14),int(p->vel.z));
        }
    }
    {
        static int airTicks;   // test log: the flight after a fling, tick by tick
        if (wasTouching && !monke.touching && p->vel.z<0) airTicks=24;
        if (airTicks>0 && !monke.touching && sdlayer_getenv_cached("EDUKE32_XR_TEST_MONKE"))
        { --airTicks; LOG_F(INFO,"VR monke: air z=%d vel.z=%d on_ground=%d falling=%d.",p->pos.z,p->vel.z,int(p->on_ground),int(p->falling_counter)); }
    }
    if (touches && sdlayer_getenv_cached("EDUKE32_XR_TEST_MONKE"))
    {
        static int logged;
        if (logged++%5==0)
            LOG_F(INFO,"VR monke: touching=%d,%d move=%d,%d,%d pos=%d,%d,%d.",int(monke.hand[0].touching),int(monke.hand[1].touching),
                  move.x,move.y,move.z,p->pos.x,p->pos.y,p->pos.z);
    }
}

namespace
{
static float nativePitch(fix16_t horizon) { return std::atan((fix16_to_float(horizon)-100.f)/128.f); }
static float clampNativePitch(float pitch)
{
    return std::max(nativePitch(F16(HORIZ_MIN)),std::min(pitch,nativePitch(F16(HORIZ_MAX))));
}
static XrQuaternionf pitchRoll(float pitch, float roll)
{
    return multiply({std::sin(pitch*.5f),0,0,std::cos(pitch*.5f)},
                    {0,0,std::sin(roll*.5f),std::cos(roll*.5f)});
}
static bool localAimCamera()
{
    auto const p=g_player[myconnectindex].ps;
    return aimHand()!=-2 && inputRuntime && inputRuntime->generation()==inputGeneration
        && screenpeek==myconnectindex && !ud.recstat && (p->gm & MODE_GAME)
        && p->newowner<0 && ud.camerasprite<0 && !p->over_shoulder_on;
}
static Camera lastLiveCamera{};
static bool liveCameraValid=false;
static Camera aimBodyCamera(Camera c)
{
    if (localAimCamera())
    {
        auto const p=g_player[myconnectindex].ps;
        bool const dead=p->dead_flag || unsigned(p->i)>=MAXSPRITES || sprite[p->i].extra<=0;
        // Keep the last level body transform, then apply fresh HMD motion as usual.
        // Never inherit the corpse's spin, roll or trip through a death sector.
        if (dead && liveCameraValid && unsigned(lastLiveCamera.sector)<unsigned(numsectors))
            return lastLiveCamera;
        c.angle=(c.angle-fix16_from_float(aimYawOffset*1024.f/Pi)) & 0x7FFFFFF;
        // Head-owned pitch keeps the rendered body level from the first frame.
        c.horizon=!stickPitchAllowed() ? F16(100)
            : fix16_from_float(100.f+128.f*std::tan(nativePitch(c.horizon)-aimPitchOffset));
        if (!dead && unsigned(c.sector)<unsigned(numsectors))
        {
            lastLiveCamera=c;
            lastLiveCamera.roll=0.f;
            liveCameraValid=true;
        }
    }
    return c;
}

bool testFailure(char const *point)
{
    static bool injected;
    char const *requested = sdlayer_getenv_cached("EDUKE32_XR_TEST_FAIL");
    if (!injected && requested && !Bstrcmp(requested,point))
    {
        injected=true;
        return true;
    }
    return false;
}


// Keep a tracked eye inside the level instead of dropping the frame: clamp
// its height to the sector and pull it back towards the body camera until the
// native sector lookup and line of sight agree.
static bool placeEye(Camera const &base, vec3_t target, Camera &eye)
{
    auto const valid=[&](vec3_t p, int16_t &sector) {
        sector=base.sector;
        updatesector(p.x,p.y,&sector);
        if (sector<0) return false;
        int32_t ceiling, floor;
        getzsofslope(sector,p.x,p.y,&ceiling,&floor);
        int32_t const margin=4<<8;
        if (floor-ceiling<=2*margin) return false;
        p.z=std::max(ceiling+margin,std::min(p.z,floor-margin));
        updatesectorz(p.x,p.y,p.z,&sector);
        if (sector<0 || !cansee(base.pos.x,base.pos.y,base.pos.z,base.sector,p.x,p.y,p.z,sector)) return false;
        eye.pos=p;
        return true;
    };
    int16_t sector;
    if (valid(target,sector)) { eye.sector=sector; return true; }
    float low=0.f, high=1.f;
    bool found=false;
    for (int step=0;step<10;++step)
    {
        float const t=(low+high)*.5f;
        vec3_t const p{base.pos.x+int32_t(std::lround((target.x-base.pos.x)*t)),
                       base.pos.y+int32_t(std::lround((target.y-base.pos.y)*t)),
                       base.pos.z+int32_t(std::lround((target.z-base.pos.z)*t))};
        int16_t candidate;
        if (valid(p,candidate)) { low=t; sector=candidate; found=true; }
        else high=t;
    }
    if (!found)
    {
        eye.pos=base.pos;
        sector=base.sector;
    }
    eye.sector=sector;
    return sector>=0;
}

static fix16_t horizonFromTan(float tangent)
{
    // Native Q16 horizon range; explicit pitch carries the exact angle.
    return fix16_from_float(100.f+128.f*std::max(-200.f,std::min(tangent,200.f)));
}

// Correction (Build units) applied to both eyes this frame: the tracked head pushed into a wall
// slides along it instead (see clipHead), so both eyes stay on the same side of the wall.
static vec2_t headShift;

// Tracked head position for this frame, in Build units around the body camera.
static vec3_t trackedHead(Camera const &base, XrVector3f position)
{
    float const pitch = std::atan((fix16_to_float(base.horizon)-100.f)/128.f);
    XrQuaternionf const bodyPitch {std::sin(pitch*.5f),0,0,std::cos(pitch*.5f)};
    XrQuaternionf const bodyRoll {0,0,std::sin(base.roll*.5f),std::cos(base.roll*.5f)};
    auto const p = rotate(multiply(multiply(bodyPitch,bodyRoll),inverseYaw),
                          {position.x-origin.x,position.y-origin.y,position.z-origin.z});
    float const body = fix16_to_float(base.angle)*Pi/1024.f;
    float const co = std::cos(body), si = std::sin(body);
    return {base.pos.x+int32_t(std::lround((-p.z*co-p.x*si)*UnitsPerMetre)),
            base.pos.y+int32_t(std::lround((-p.z*si+p.x*co)*UnitsPerMetre)),
            base.pos.z-int32_t(std::lround(p.y*ZUnitsPerMetre))};
}

// Leaning into a wall: move the head out from the body with the engine's wall collision, keeping
// ~15 cm from walls (eyes at the wall plane see through it and lose stereo depth).
static void clipHead(Camera const &base, XrVector3f position)
{
    headShift={0,0};
    if (base.sector<0) return;
    vec3_t const head=trackedHead(base,position);
    vec3_t pos{base.pos.x,base.pos.y,head.z};
    int16_t sector=base.sector;
    int32_t const dx=head.x-base.pos.x, dy=head.y-base.pos.y;
    if (!dx && !dy) return;
    constexpr int32_t HeadWallDistance=56; // Build units (384 per metre): ~15 cm
    clipmove(&pos,&sector,dx*(1<<14),dy*(1<<14),HeadWallDistance,4<<8,4<<8,CLIPMASK0&0xffff);
    headShift={pos.x-head.x,pos.y-head.y};
}

bool makeEye(XrView const &view, Camera const &base, float aspect, Eye &eye, char const *&rejection)
{
    float const pitch = std::atan((fix16_to_float(base.horizon)-100.f)/128.f);
    XrQuaternionf const bodyPitch {std::sin(pitch*.5f),0,0,std::cos(pitch*.5f)};
    // Native camera rotation is pitch * roll; positive native roll uses +Z in
    // XR's right/up/back coordinates. One rigid transform applies to both the
    // eye position and orientation before conversion to Build's unequal units.
    XrQuaternionf const bodyRoll {0,0,std::sin(base.roll*.5f),std::cos(base.roll*.5f)};
    auto const trackingRotation = multiply(multiply(bodyPitch,bodyRoll),inverseYaw);
    auto const p = rotate(trackingRotation, {view.pose.position.x-origin.x,
                                           view.pose.position.y-origin.y, view.pose.position.z-origin.z});
    float const body = fix16_to_float(base.angle)*Pi/1024.f;
    float const co = std::cos(body), si = std::sin(body);
    eye.camera = base;
    eye.split = false; eye.upSin=0.f; eye.upCos=1.f;
    vec3_t const target{base.pos.x+int32_t(std::lround((-p.z*co-p.x*si)*UnitsPerMetre))+headShift.x,
                        base.pos.y+int32_t(std::lround((-p.z*si+p.x*co)*UnitsPerMetre))+headShift.y,
                        base.pos.z-int32_t(std::lround(p.y*ZUnitsPerMetre))};
    if (!placeEye(base,target,eye.camera))
    {
        rejection="collision";
        return false;
    }

    auto const q = multiply(trackingRotation,view.pose.orientation);
    auto forward = rotate(q,{0,0,-1});
    float const horizontal = std::hypot(forward.x,forward.z);
    // The pass yaw follows the view direction. Looking straight up or down,
    // the view's own up vector (or its opposite) gives the same heading.
    XrVector3f yawForward{forward.x,0,forward.z};
    if (horizontal < 1e-3f)
    {
        auto const up=rotate(q,{0,1,0});
        float const sign=forward.y<0.f ? 1.f : -1.f;
        yawForward={up.x*sign,0,up.z*sign};
    }
    float const yawLength=std::hypot(yawForward.x,yawForward.z);
    if (!(yawLength > 1e-6f))
    { rejection="vertical"; return false; }
    yawForward={yawForward.x/yawLength,0,yawForward.z/yawLength};
    XrVector3f const right {-yawForward.z,0,yawForward.x};
    float const along=dot(forward,yawForward);
    float const pitchAngle=std::atan2(forward.y,along);
    XrVector3f const pitchForward{yawForward.x*std::cos(pitchAngle),std::sin(pitchAngle),yawForward.z*std::cos(pitchAngle)};
    auto const up = cross(right,pitchForward);
    auto actualRight = rotate(q,{1,0,0});
    eye.camera.angle = fix16_from_float((body+std::atan2(yawForward.x,-yawForward.z))*1024.f/Pi) & 0x7FFFFFF;
    eye.camera.horizon = horizonFromTan(std::tan(pitchAngle));
    eye.camera.roll = std::atan2(dot(actualRight,up),dot(actualRight,right));
    eye.left = std::tan(view.fov.angleLeft); eye.right = std::tan(view.fov.angleRight);
    eye.down = std::tan(view.fov.angleDown); eye.up = std::tan(view.fov.angleUp);
    eye.cover = std::max({std::fabs(eye.left),std::fabs(eye.right),
                         std::fabs(eye.down)*aspect,std::fabs(eye.up)*aspect});
    if (!(eye.cover > 0.f && eye.cover < 16.f))
    { rejection="fov"; return false; }
    // Native Polymost clips CPU rays to the yaw-forward half-space. When any
    // part of the frustum leaves it, add the complementary back pass.
    for (float x : {eye.left,eye.right})
        for (float y : {eye.down,eye.up})
        {
            auto const corner=rotate(q,{x,y,-1});
            if (dot(corner,yawForward) <= .02f*std::sqrt(dot(corner,corner)))
                eye.split=true;
        }
    eye.passes[0].camera=eye.camera;
    if (eye.split)
    {
        eye.upSin=std::sin(pitchAngle); eye.upCos=std::cos(pitchAngle);
        auto &back=eye.passes[1].camera;
        back=eye.camera;
        back.angle=(eye.camera.angle+F16(1024)) & 0x7FFFFFF;
        back.horizon=horizonFromTan(-std::tan(pitchAngle));
        back.roll=wrapRadians(eye.camera.roll+Pi);
    }
    return true;
}
void eyeState(Eye const &eye, unsigned pass=0)
{
    install(pass ? eye.passes[1].camera : eye.camera);
    renderSetAspect(std::lround(eye.cover*65536.f),81920);
    polymost_xrProjection(eye.left,eye.right,eye.down,eye.up);
    if (eye.split)
        polymost_xrViewPitch(eye.upSin,pass ? -eye.upCos : eye.upCos,SplitViewportClip,SplitNearClip);
}

struct WorldModelSample
{
    XrVector3f fraction{};
    md3drawcontext_t context{};
    vec3_t root{};
    int16_t sector=-1;
    vec3f_t pivot{};
    XrVector3f basis[3]{}; // Canonical model unit to physical Build X/Y/Z-down.
};

struct HandModelSample : WorldModelSample
{
    XRWeaponPresentation presentation{};
    vec3f_t grip{};
    VRShotInput shot{};
};

struct GripModelSample : WorldModelSample
{
    XrPosef pose{};
    int state=0; // rest, index-ready, trigger-pressed (not MD3 frame indices).
};

struct BodyModelSample : WorldModelSample {};

// Test-only: report why the held weapon model was not drawn (on change).
static void heldReject(char const *where)
{
    static std::string last;
    static std::vector<std::string> seen;
    if (!sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD") || last==where) return;
    last=where;
    // Alternating reasons would flood the log: report each reason once per weapon.
    std::string const key=std::string(where)+"/"+std::to_string(g_player[myconnectindex].ps->curr_weapon);
    if (std::find(seen.begin(),seen.end(),key)!=seen.end() && Bstrcmp(sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"),"2")) return;
    seen.push_back(key);
    LOG_F(INFO,"OpenXR held model skipped: %s weapon=%d.",where,g_player[myconnectindex].ps->curr_weapon);
}

// A held model's muzzle in tracking space: its palm tag on the controller grip position, the model
// turned with the aim orientation (model +X forward, +Y right, +Z up; 64 model units per metre).
// Shared by the game and the model viewer (G_XRModelView).
static XrVector3f heldMuzzlePosition(XrVector3f grip, XrQuaternionf aim, vec3f_t const &muzzle, vec3f_t const &palm)
{
    auto const d=rotate(aim,{(muzzle.y-palm.y)/64.f,(muzzle.z-palm.z)/64.f,-(muzzle.x-palm.x)/64.f});
    return {grip.x+d.x,grip.y+d.y,grip.z+d.z};
}

// The held model's Build root (its muzzle, at the tracking position) and basis (model unit ->
// Build) for this body camera and aim orientation.
static void heldModelTransform(Camera const &body, XrVector3f position, XrQuaternionf aim, vec3_t &root, XrVector3f (&basis)[3])
{
    auto const tracking=multiply(pitchRoll(nativePitch(body.horizon),body.roll),inverseYaw);
    float const yaw=fix16_to_float(body.angle)*Pi/1024.f, co=std::cos(yaw), si=std::sin(yaw);
    auto const toBuild=[&](XrVector3f v) {
        return XrVector3f{(-v.z*co-v.x*si)*UnitsPerMetre,(-v.z*si+v.x*co)*UnitsPerMetre,-v.y*ZUnitsPerMetre};
    };
    auto const delta=toBuild(rotate(tracking,{position.x-origin.x,position.y-origin.y,position.z-origin.z}));
    root={body.pos.x+int32_t(std::lround(delta.x)),body.pos.y+int32_t(std::lround(delta.y)),body.pos.z+int32_t(std::lround(delta.z))};
    auto const orientation=multiply(tracking,aim);
    XrVector3f const axes[]={{0,0,-1},{1,0,0},{0,1,0}};
    for (unsigned axis=0;axis<3;++axis)
    {
        auto const v=toBuild(rotate(orientation,axes[axis]));
        basis[axis]={v.x/64.f,v.y/64.f,v.z/64.f};
    }
}

// Sights (iron sights: the model's tag_sight_rear -> tag_sight_front; a scope: tag_scope_eye, the eyepiece ->
// tag_scope, the objective). Measured on the hand's own pose (before any aim-down-sights move): which eye is
// nearest which sight line, how far off it and how far behind its start. While a game's aim-down-sights mode
// is on (profile `ads FUNCTION VAR`, A.W.O.L.'s `sighting`) the held weapon is brought to that eye: moved
// (never turned, so it still points where the hand points) until the line passes through the eye, eased in
// over about 0.1 s. While an eye is on the sights the shot goes from the muzzle to the point the eye sees over
// the front post (iron sights) or under the reticle's centre (a scope's axis): zeroed at whatever the sights
// are on, so a shot lands on the post at any range.
struct SightPick { bool valid=false, scope=false; float perp=1e9f, behind=0.f; XrVector3f eye{}, start{}, through{}, dir{}; };
static struct SightState
{
    SightPick pick;                 // this frame, the hand's own pose
    bool onLine=false;              // an eye is on the sight line (hysteresis: on within 3.5 cm, off past 7 cm)
    bool snap=false;                // the weapon is brought to the eye (the game's aim-down-sights mode)
    float blend=0.f;                // 0..1 eased snap
    double last=0.;
    XrVector3f target{};            // the move at full snap (tracking space, metres)
    int model=-1, hand=-1;
    uint32_t frame=0;               // g_frameCounter of the last update (the held weapon was placed)
} sights;

static bool gameAdsOn()
{
    auto const &profile=gameProfile();
    auto const p=g_player[myconnectindex].ps;
    if (profile.adsFunction<0 || !profile.adsState[0] || !p || (unsigned)p->i>=MAXSPRITES) return false;
    return Gv_GetVarByLabel(profile.adsState,0,p->i,myconnectindex)!=0;
}

static SightPick pickSight(int model, XrVector3f grip, XrQuaternionf aim, vec3f_t const &palm)
{
    SightPick best;
    if (model<0 || !rawInput.headValid || !validPose(rawInput.headPose)) return best;
    auto const &head=rawInput.headPose;
    XrVector3f const right=rotate(head.orientation,{1,0,0});
    char const *const lines[2][2]={{"tag_sight_rear","tag_sight_front"},{"tag_scope_eye","tag_scope"}};
    vec3f_t probe;
    // A scoped weapon is aimed through its scope (iron sights under a scope are not used).
    bool const scoped=md3_gettagposition(model,"tag_scope_eye",&probe) && md3_gettagposition(model,"tag_scope",&probe);
    for (int line=scoped ? 1 : 0;line<2;++line)
    {
        vec3f_t a, b;
        if (!md3_gettagposition(model,lines[line][0],&a) || !md3_gettagposition(model,lines[line][1],&b)) continue;
        XrVector3f const s=heldMuzzlePosition(grip,aim,a,palm), t=heldMuzzlePosition(grip,aim,b,palm);
        XrVector3f dir={t.x-s.x,t.y-s.y,t.z-s.z};
        float const length=std::sqrt(dot(dir,dir));
        if (!(length>.01f)) continue;
        dir={dir.x/length,dir.y/length,dir.z/length};
        for (int eye=-1;eye<=1;eye+=2)
        {
            XrVector3f const e={head.position.x+right.x*.032f*eye,head.position.y+right.y*.032f*eye,head.position.z+right.z*.032f*eye};
            XrVector3f const rel={e.x-s.x,e.y-s.y,e.z-s.z};
            float const along=dot(rel,dir);
            XrVector3f const off={rel.x-dir.x*along,rel.y-dir.y*along,rel.z-dir.z*along};
            float const perp=std::sqrt(dot(off,off));
            if (-along>0.f && perp<best.perp)
            {
                best.valid=true; best.scope=line==1; best.perp=perp; best.behind=-along;
                best.eye=e; best.start=s; best.through=t; best.dir=dir;
            }
        }
    }
    return best;
}

// The move that brings the sights to the eye for this hand's held model (zero unless the game aims down the sights).
} // namespace
// The local player's shot is aimed by the sights (no random spread then: sights put it on the post).
bool G_XRSightsAimed()
{
    return sights.pick.valid && sights.model>=0 && g_frameCounter-sights.frame<=2 && (sights.onLine || sights.blend>.5f)
        && G_XRModelsEnabled();
}
namespace
{

static XrVector3f sightShift(int hand, int model, XrVector3f grip, XrQuaternionf aim, vec3f_t const &palm)
{
    if (hand!=aimHand()) return {0,0,0};
    auto const pick=pickSight(model,grip,aim,palm);
    if (sights.model!=model || sights.hand!=hand) { sights=SightState{}; sights.model=model; sights.hand=hand; }
    bool const was=sights.onLine;
    sights.pick=pick;
    sights.frame=g_frameCounter;
    sights.onLine=pick.valid && (!was ? pick.perp<.035f && pick.behind>.03f && pick.behind<.75f
                                      : pick.perp<.07f && pick.behind<.9f);
    // Only a game with an aiming mode (profile `ads`): while the mode is on, while its button is held, or (Automatic)
    // while an eye is on the sights of a weapon the game has no mode for.
    bool snap=pick.valid && gameProfile().adsFunction>=0 && (gameAdsOn() || adsButtonDown || (vr_ads && sights.onLine));
    XrVector3f target{};
    if (snap)
    {
        // Moved across the line only (the eye's distance behind the sights is kept, at least the eye relief).
        float const relief=std::max(pick.scope ? .05f : .06f,std::min(.75f,pick.behind));
        target={pick.eye.x+pick.dir.x*relief-pick.start.x,pick.eye.y+pick.dir.y*relief-pick.start.y,
                pick.eye.z+pick.dir.z*relief-pick.start.z};
        snap=dot(target,target)<.45f*.45f;
    }
    double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
    float const dt=sights.last>0. ? float(std::min(now-sights.last,.1)) : 0.f;
    sights.last=now;
    if (snap) sights.target=target;
    sights.blend=std::max(0.f,std::min(1.f,sights.blend+(snap ? dt : -dt)/.12f));
    if (snap!=sights.snap && sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
        LOG_F(INFO,"OpenXR sights to the eye: %s (%s, eye %.3f m off the line, %.3f m behind it, move %.3f m = %.4f,%.4f,%.4f tracking).",
              snap ? "on" : "off",pick.scope ? "scope" : "iron sights",pick.perp,pick.behind,std::sqrt(dot(sights.target,sights.target)),
              sights.target.x,sights.target.y,sights.target.z);
    sights.snap=snap;
    float const k=sights.blend*sights.blend*(3.f-2.f*sights.blend);
    return {sights.target.x*k,sights.target.y*k,sights.target.z*k};
}

// Stable palette-zero metadata is shared by native input and local visuals.
// Texture availability, HUD counters and material state never choose a muzzle.
bool weaponMuzzle(XRWeaponFamily family, int hand, int &model, vec3f_t &muzzle, vec3f_t &palm, XrVector3f &position)
{
    if (unsigned(hand)>=2) { heldReject("weaponMuzzle#1"); return false; }
    auto const &input=rawInput.hands[hand];
    model=md_tilehasmodel(weaponModelTile(family),0);
    if (!input.gripValid || !validPose(input.gripPose) || !input.aimValid || !validPose(input.aimPose)
        || !md3_gettagposition(model,"tag_muzzle",&muzzle)) { heldReject("weaponMuzzle#2"); return false; }
    if (!md3_gettagposition(model,hand ? "tag_palm_right" : "tag_palm_left",&palm)
        && ((family!=XRWeaponFamily::StockHeld && family!=XRWeaponFamily::HudMapped)
            || !md3_gettagposition(model,"tag_grip",&palm))) { heldReject("weaponMuzzle#3"); return false; }
    position=heldMuzzlePosition(input.gripPose.position,input.aimPose.orientation,muzzle,palm);
    auto const shift=sightShift(hand,model,input.gripPose.position,input.aimPose.orientation,palm);
    position={position.x+shift.x,position.y+shift.y,position.z+shift.z};
    return std::isfinite(position.x) && std::isfinite(position.y) && std::isfinite(position.z);
}

static bool resolveWeaponVisual(WeaponVisual &visual, Camera const &body, bool weaponHand);
static void prepareOffWeaponVisual(Camera const &body, eduke_xr::Runtime *runtime);
// One current-frame visual, owned by the existing world/HUD presentation.
// This never polls input or writes the native shot stream. Simulation remains
// 30 Hz; local hands and the aiming preview follow acquired XR frame poses.
void prepareWeaponVisual(Camera const &body, eduke_xr::Runtime *runtime)
{
    auto &visual=crosshairViews.weapon;
    visual={}; crosshairViews.offWeapon={}; crosshairViews.body=body;
    visual.family=handShotsRequested() && aimHand()>=0 ? mountedWeaponFamily() : XRWeaponFamily::Unsupported;
    visual.selected=visual.family!=XRWeaponFamily::Unsupported;
    if (!visual.selected) { heldReject("prepareWeaponVisual#1"); return; }
    visual.player=myconnectindex; visual.hand=aimHand();
    if (!overlayEnabled() || !handShotsRequested() || !localAimCamera() || !aimPoseUsable() || !recentered
        || inputRuntime!=runtime || inputGeneration!=runtime->generation() || shotReferenceInvalidated || !shotLookAllowed
        || !G_VRShotValid(myconnectindex)) { heldReject("prepareWeaponVisual#2"); return; }
    resolveWeaponVisual(visual,body,true);
    prepareOffWeaponVisual(body,runtime);
}

// The muzzle pose of a held gun (the weapon hand's, or the off hand's akimbo gun), resolved against walls like a shot.
static bool resolveWeaponVisual(WeaponVisual &visual, Camera const &body, bool weaponHand)
{
    vec3f_t muzzle{}, palm{}; XrVector3f position;
    if (!weaponMuzzle(visual.family,visual.hand,visual.model,muzzle,palm,position)) { heldReject("prepareWeaponVisual#3"); return false; }
    visual.pose=rawInput.hands[visual.hand].aimPose;
    auto const &motion=weaponHand ? xrMelee : xrMeleeOff;
    if ((weaponHand ? meleeSwingWeapon() : vr_melee && motion.offEntry) && motion.simValid && motion.hand==visual.hand)
    {
        // Inertia and the bonk: the swung weapon turns about the grip toward its lagging (or stopped) tip.
        auto const q=quatBetween(motion.axis,motion.simAxis);
        auto const grip=rawInput.hands[visual.hand].gripPose.position;
        visual.pose.orientation=multiply(q,visual.pose.orientation);
        position=vadd(grip,rotate(q,vsub(position,grip)));
    }
    visual.pose.position=position;
    auto const tracking=multiply(pitchRoll(nativePitch(body.horizon),body.roll),inverseYaw);
    float const yaw=fix16_to_float(body.angle)*Pi/1024.f, co=std::cos(yaw), si=std::sin(yaw);
    auto const toBuild=[&](XrVector3f v) {
        return XrVector3f{(-v.z*co-v.x*si)*UnitsPerMetre,(-v.z*si+v.x*co)*UnitsPerMetre,-v.y*ZUnitsPerMetre};
    };
    auto const delta=toBuild(rotate(tracking,{position.x-origin.x,position.y-origin.y,position.z-origin.z}));
    double const requested[]={double(body.pos.x)+std::round(delta.x),double(body.pos.y)+std::round(delta.y),
                              double(body.pos.z)+std::round(delta.z)};
    auto const p=g_player[myconnectindex].ps;
    double const anchor[]={double(p->pos.x),double(p->pos.y),double(p->pos.z)+p->pyoff};
    auto const orientation=multiply(tracking,visual.pose.orientation);
    XrVector3f const axes[]={{0,0,-1},{1,0,0},{0,1,0}};
    for (unsigned axis=0;axis<3;++axis)
    {
        // The resolver's optional position does not enforce the shot reach
        // limit itself. Validate against the actual native anchor explicitly.
        double const offset=requested[axis]-anchor[axis];
        if (!std::isfinite(requested[axis]) || requested[axis]<INT32_MIN || requested[axis]>INT32_MAX
            || !std::isfinite(offset) || std::fabs(offset)>=32767.) { heldReject("prepareWeaponVisual#4"); return false; }
        visual.ray.offset[axis]=int16_t(offset);
        auto const v=toBuild(rotate(orientation,axes[axis]));
        visual.basis[axis]={v.x/64.f,v.y/64.f,v.z/64.f};
    }
    float const forward[]={visual.basis[0].x*64.f/UnitsPerMetre,visual.basis[0].y*64.f/UnitsPerMetre,
                           visual.basis[0].z*64.f/ZUnitsPerMetre};
    for (unsigned axis=0;axis<3;++axis)
        visual.ray.direction[axis]=int16_t(std::lround(std::max(-1.f,std::min(1.f,forward[axis]))*32767.f));
    visual.ray.flags=VRShotEnabled|VRShotValid;
    if (!G_VRValidateShot(visual.ray)) { heldReject("prepareWeaponVisual#5"); return false; }
    vec3_t const desired={int32_t(requested[0]),int32_t(requested[1]),int32_t(requested[2])};
    // A shot can back up in discrete steps to clear an actor. Applying those
    // steps to a tracked model makes it jump when a sprite crosses the hand.
    // Trace only map geometry, from this frame's interpolated camera anchor.
    if (unsigned(body.sector)>=unsigned(numsectors)) return false;
    float scale=1.f;
    float const reach=std::sqrt(delta.x*delta.x+delta.y*delta.y+delta.z*delta.z/256.f);
    if (reach>1.f)
    {
        hitdata_t hit;
        hitscan(&body.pos,body.sector,desired.x-body.pos.x,desired.y-body.pos.y,desired.z-body.pos.z,&hit,CLIPMASK1 & 0xffff);
        if (hit.sect>=0)
        {
            double const x=double(hit.x)-body.pos.x, y=double(hit.y)-body.pos.y, z=(double(hit.z)-body.pos.z)/16.;
            scale=std::max(0.f,std::min(1.f,(float(std::sqrt(x*x+y*y+z*z))-16.f)/reach));
        }
    }
    XrVector3f const d={delta.x*scale,delta.y*scale,delta.z*scale};
    vec3_t const step={int32_t(std::lround(d.x)),int32_t(std::lround(d.y)),int32_t(std::lround(d.z))};
    visual.root={body.pos.x+step.x,body.pos.y+step.y,body.pos.z+step.z};
    visual.sector=body.sector;
    updatesectorz(visual.root.x,visual.root.y,visual.root.z,&visual.sector);
    if (visual.sector<0 || !cansee(body.pos.x,body.pos.y,body.pos.z,body.sector,
                                  visual.root.x,visual.root.y,visual.root.z,visual.sector)) return false;
    visual.clamped=scale<1.f;
    visual.correction={visual.root.x-desired.x,visual.root.y-desired.y,visual.root.z-desired.z};
    // Keep sub-unit tracking precision through the model-to-eye transform.
    visual.fraction={d.x-step.x,d.y-step.y,d.z-step.z};
    if (visual.clamped)
        visual.pose.position=vadd(origin,{(position.x-origin.x)*scale,(position.y-origin.y)*scale,(position.z-origin.z)*scale});
    visual.valid=true;
    return true;
}

// Akimbo: the off hand's gun, the same model as the weapon hand's (one gun of the pair).
static void prepareOffWeaponVisual(Camera const &body, eduke_xr::Runtime *runtime)
{
    auto &off=crosshairViews.offWeapon;
    off={};
    auto const &main=crosshairViews.weapon;
    if (!main.selected || !akimboActive() || !akimboOffPoseValid() || inputRuntime!=runtime) return;
    off.family=main.family; off.selected=true; off.player=myconnectindex; off.hand=akimboOffHand();
    if (!rawInput.hands[off.hand].gripValid || !validPose(rawInput.hands[off.hand].gripPose)) return;
    resolveWeaponVisual(off,body,false);
}

bool weaponVisualOwned()
{
    auto const &visual=crosshairViews.weapon;
    return crosshairViews.valid && visual.valid && visual.player==myconnectindex && visual.hand==aimHand()
        && visual.family==effectiveWeaponFamily() && visual.model==md_tilehasmodel(weaponModelTile(visual.family),0)
        && inputRuntime==menuRuntime && inputGeneration==menuGeneration && inputValid()
        && aimPoseUsable() && rawInput.hands[visual.hand].gripValid
        && G_VRShotValid(myconnectindex);
}

int gripModelTile(unsigned hand)
{
    auto value=sdlayer_xr_option(hand ? "EDUKE32_XR_HAND_RIGHT_TILE" : "EDUKE32_XR_HAND_LEFT_TILE");
    if (!value || !*value) return -1;
    unsigned tile=0;
    for (;*value;++value)
    {
        if (*value<'0' || *value>'9') return -1;
        unsigned const digit=*value-'0';
        if (tile>(MAXTILES-1-digit)/10u) return -1;
        tile=tile*10+digit;
    }
    return XRTileFromFile(int(tile));   // logical 30000.. numbers follow the (AMC) VR tile block
}

bool prepareGripModel(GripModelSample &sample, unsigned hand, Camera const &body, eduke_xr::Runtime *runtime)
{
    int const tile=gripModelTile(hand);
    auto const p=g_player[myconnectindex].ps;
    auto const &input=rawInput.hands[hand];
    if (tile<0 || !G_XRModelsEnabled() || !overlayEnabled() || !recentered || !inputValid()
        || inputRuntime!=runtime || inputGeneration!=runtime->generation()
        || !rawInput.headValid || !validPose(rawInput.headPose) || !input.gripValid || !validPose(input.gripPose)
        || screenpeek!=myconnectindex || ud.recstat || ud.show_help || ud.overhead_on || ud.camerasprite>=0
        || ud.drawweapon!=1 || !(p->gm & MODE_GAME) || (p->gm & MODE_MENU) || p->newowner>=0
        || p->over_shoulder_on || p->dead_flag || unsigned(p->i)>=MAXSPRITES || sprite[p->i].extra<=0
        || unsigned(body.sector)>=unsigned(numsectors)) return false;
#ifdef SPLITSCREEN_MOD_HACKS
    if (g_fakeMultiMode) return false;
#endif
    sample.pose=input.gripPose;
    uint32_t const buttons=input.buttons & input.activeButtons;
    sample.state=(buttons & eduke_xr::ButtonSelect) ? 2 : (buttons & eduke_xr::ButtonGrip) ? 1 : 0;
    // These authored poses name the extended ready index "trigger" and the
    // curled firing index "grip". Bind geometry, not an inferred naming rule.
    char const *const frames[]={"rest","trigger","grip"};
    sample.context.instance=hand+1;
    sample.context.modelid=md_tilehasmodel(tile,0);
    sample.context.skinnum=tile2model[Ptile2tile(tile,0)].skinnum;
    sample.context.shade=min<int32_t>(sprite[p->i].shade,24);
    sample.context.cframe=sample.context.nframe=md3_getframeindex(sample.context.modelid,frames[sample.state]);
    if (sample.context.cframe<0 || !md3_gettagposition(sample.context.modelid,"tag_palm",&sample.pivot)) return false;
    sample.context.modelToEye[0]=sample.context.modelToEye[5]=sample.context.modelToEye[10]=sample.context.modelToEye[15]=1.f;
    if (!md3_preflightcontext(&sample.context)) return false;

    // Use exactly the frozen interpolated body used for the eyes, never the
    // simulation shot sample or the camera left behind by a native callback.
    auto const tracking=multiply(pitchRoll(nativePitch(body.horizon),body.roll),inverseYaw);
    float const yaw=fix16_to_float(body.angle)*Pi/1024.f, co=std::cos(yaw), si=std::sin(yaw);
    auto const toBuild=[&](XrVector3f v) {
        return XrVector3f{(-v.z*co-v.x*si)*UnitsPerMetre,(-v.z*si+v.x*co)*UnitsPerMetre,-v.y*ZUnitsPerMetre};
    };
    auto const delta=toBuild(rotate(tracking,{sample.pose.position.x-origin.x,
                                            sample.pose.position.y-origin.y,sample.pose.position.z-origin.z}));
    double const offsets[]={delta.x,delta.y,delta.z};
    int32_t const anchor[]={body.pos.x,body.pos.y,body.pos.z};
    int32_t *const root[]={&sample.root.x,&sample.root.y,&sample.root.z};
    for (unsigned axis=0;axis<3;++axis)
    {
        double const value=anchor[axis]+std::round(offsets[axis]);
        if (!std::isfinite(value) || value<INT32_MIN || value>INT32_MAX) return false;
        *root[axis]=int32_t(value);
    }
    auto const &visual=crosshairViews.weapon;
    if (visual.selected && visual.hand==int(hand))
    {
        if (!visual.valid || visual.family!=effectiveWeaponFamily()) return false;
        // One collision translation for the gun and its holding hand. Validate
        // the translated palm below; independent clamping would break contact.
        int32_t const correction[]={visual.correction.x,visual.correction.y,visual.correction.z};
        for (unsigned axis=0;axis<3;++axis)
        {
            int64_t const value=int64_t(*root[axis])+correction[axis];
            if (value<INT32_MIN || value>INT32_MAX) return false;
            *root[axis]=int32_t(value);
        }
    }
    sample.sector=body.sector;
    updatesectorz(sample.root.x,sample.root.y,sample.root.z,&sample.sector);
    if (sample.sector<0 || !cansee(body.pos.x,body.pos.y,body.pos.z,body.sector,
        sample.root.x,sample.root.y,sample.root.z,sample.sector)) return false;

    // Canonical MD3 +X fingers, +Y right, +Z dorsal. OpenXR core grip +X
    // points away from the left palm/into the right; -Z is little→index.
    // tag_palm→core grip is approximate across controllers (not grip_surface).
    float const side=hand ? 1.f : -1.f;
    XrVector3f const axes[3]={{0,-1,0},{0,0,-side},{side,0,0}};
    auto const orientation=multiply(tracking,sample.pose.orientation);
    for (unsigned axis=0;axis<3;++axis)
    {
        auto const v=toBuild(rotate(orientation,axes[axis]));
        sample.basis[axis]={v.x/64.f,v.y/64.f,v.z/64.f};
    }
    return true;
}

// Local first-person body (torso/legs, no head or arms) under the tracked
// head. Presentation only: the native player sprite and collision are unchanged.
static int bodyModelTile()
{
    auto value=sdlayer_xr_option("EDUKE32_XR_BODY_TILE");
    int const tile=value ? XRTileFromFile(std::atoi(value)) : -1;
    if (tile<=0 || tile>=MAXTILES) return -1;
    // The dedicated torso/legs shell (no head or arms to hide) when the asset pack has it.
    constexpr int BodyShellTile=XRTile(30066);
    return md_tilehasmodel(BodyShellTile,0)>=0 ? BodyShellTile : tile;
}

// Walking speed of a body (Build units/s): the game moves players on its 30 Hz ticks, slower than
// the headset's frames, so the distance per frame is lumpy (zero on most frames). Measured between
// position updates and smoothed, it drives a steady stride.
struct WalkSpeed
{
    float speed=0.f;
    vec3_t lastPos{};
    double lastTime=0., lastMove=0.;
    bool valid=false;
    // Seconds since the last update (0 for a second call in the same frame).
    float update(vec3_t const &pos)
    {
        double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
        if (!valid) { speed=0.f; lastPos=pos; lastTime=lastMove=now; valid=true; }
        float const dt=float(std::min(.1,std::max(0.,now-lastTime)));
        lastTime=now;
        float const moved=std::hypot(float(pos.x-lastPos.x),float(pos.y-lastPos.y));
        float target=speed;
        if (moved>0.f)
        {
            float const span=float(std::max(1./120.,now-lastMove));
            target=moved<4.f*DukeUnitsPerMetre ? moved/span : 0.f;   // a teleport is not a step
            lastPos=pos; lastMove=now;
        }
        else if (now-lastMove>.15)
            target=0.f;   // no update for longer than a few game ticks: standing
        if (dt>0.f)
        {
            speed+=(target-speed)*(1.f-std::exp(-dt/.12f));
            if (speed<.05f*DukeUnitsPerMetre && target==0.f) speed=0.f;
        }
        return dt;
    }
};

bool prepareBodyModel(BodyModelSample &sample, Camera const &body, eduke_xr::Runtime *runtime)
{
    static float bodyYaw, stride;
    static WalkSpeed walk;
    static bool yawValid;
    int const tile=bodyModelTile();
    auto const p=g_player[myconnectindex].ps;
    if (tile<0 || !G_XRModelsEnabled() || !overlayEnabled() || !recentered || !inputValid()
        || inputRuntime!=runtime || inputGeneration!=runtime->generation()
        || !rawInput.headValid || !validPose(rawInput.headPose)
        || screenpeek!=myconnectindex || ud.recstat || ud.overhead_on || ud.camerasprite>=0
        || !(p->gm & MODE_GAME) || (p->gm & MODE_MENU) || p->newowner>=0 || p->over_shoulder_on
        || p->dead_flag || unsigned(p->i)>=MAXSPRITES || sprite[p->i].extra<=0
        || unsigned(body.sector)>=unsigned(numsectors) || md_tilehasmodel(tile,0)<0)
    { yawValid=walk.valid=false; return false; }
    sample.context.instance=3;
    sample.context.modelid=md_tilehasmodel(tile,0);
    sample.context.skinnum=tile2model[Ptile2tile(tile,0)].skinnum;
    sample.context.shade=min<int32_t>(sprite[p->i].shade,24);
    vec3f_t neck{};
    if (!md3_gettagposition(sample.context.modelid,"tag_neck",&neck)) return false;

    // Head yaw relative to the body camera; the torso follows with a 45 degree
    // deadzone, and lines up with the head while moving.
    auto const headForward=rotate(multiply(inverseYaw,rawInput.headPose.orientation),{0,0,-1});
    if (std::hypot(headForward.x,headForward.z)<1e-3f) return false;
    float const headYaw=std::atan2(headForward.x,-headForward.z);
    float const dt=walk.update(p->pos);
    bool const moving=walk.speed>.25f*DukeUnitsPerMetre;
    if (!yawValid) { bodyYaw=headYaw; stride=0.f; yawValid=true; }
    float const lag=wrapRadians(headYaw-bodyYaw), limit=Pi/4.f;
    if (lag>limit) bodyYaw=headYaw-limit; else if (lag<-limit) bodyYaw=headYaw+limit;
    bodyYaw+=wrapRadians(headYaw-bodyYaw)*(1.f-std::exp(-dt/(moving ? .08f : .18f)));

    // Feet on the player's floor, neck kept below the eyes.
    auto const tracking=multiply(pitchRoll(nativePitch(body.horizon),body.roll),inverseYaw);
    float const yaw=fix16_to_float(body.angle)*Pi/1024.f, co=std::cos(yaw), si=std::sin(yaw);
    auto const toBuild=[&](XrVector3f v) {
        return XrVector3f{(-v.z*co-v.x*si)*UnitsPerMetre,(-v.z*si+v.x*co)*UnitsPerMetre,-v.y*ZUnitsPerMetre};
    };
    auto const head=toBuild(rotate(tracking,{rawInput.headPose.position.x-origin.x,
                                           rawInput.headPose.position.y-origin.y,rawInput.headPose.position.z-origin.z}));
    float const facing=yaw+bodyYaw;
    float const fx=std::cos(facing), fy=std::sin(facing);
    float const eyeX=body.pos.x+head.x, eyeY=body.pos.y+head.y, eyeZ=body.pos.z+head.z;
    float const feetZ=float(sprite[p->i].z);
    float const eyeHeight=(feetZ-eyeZ)/DukeZUnitsPerMetre;
    bool const airborne=!p->on_ground && p->jumping_counter;
    bool const crouched=!airborne && eyeHeight<1.15f;
    stride+=walk.speed*dt/(1.4f*DukeUnitsPerMetre);
    stride-=std::floor(stride);
    // Frames of the shared third-person Duke model (4-step cycles), falling
    // back to a dedicated body's 8-step names, then the rest pose.
    int const step=1+int(stride*4.f)%4;
    char name[24];
    int frame=-1;
    auto const tryFrame=[&](char const *format,int index) {
        if (frame>=0) return;
        Bsnprintf(name,sizeof(name),format,index);
        frame=md3_getframeindex(sample.context.modelid,name);
    };
    if (airborne) { tryFrame(p->vel.z>0 ? "fall" : "jump",0); tryFrame("jump",0); }
    else if (crouched) { if (moving) tryFrame("crouch_walk_%02d",step); tryFrame("crouch",0); }
    else if (moving)
    {
        if (walk.speed>3.f*DukeUnitsPerMetre) tryFrame("run_%02d",step);
        tryFrame("walk_%02d",step);
        tryFrame("walk_%02d",1+int(stride*8.f)%8);
    }
    tryFrame("stand",0);
    tryFrame("rest",0);
    if (frame<0) frame=0;
    // First person never draws Duke's own head or arms (floating hands do).
    sample.context.hiddenSurfaces=0;
    for (char const *hidden:{"head","arm_left","arm_right"})
    {
        int const surface=md3_getsurfaceindex(sample.context.modelid,hidden);
        if (surface>=0 && surface<32) sample.context.hiddenSurfaces|=1u<<surface;
    }
    sample.context.cframe=sample.context.nframe=frame;
    sample.context.modelToEye[0]=sample.context.modelToEye[5]=sample.context.modelToEye[10]=sample.context.modelToEye[15]=1.f;
    if (!md3_preflightcontext(&sample.context)) return false;

    // The neck sits behind and well below the eyes so looking down shows the
    // chest, belt and legs rather than the inside of the shoulders.
    constexpr float NeckBehind=.24f, NeckBelow=.32f;
    float const neckMetres=neck.z/64.f;
    float const sink=std::max(0.f,neckMetres-(eyeHeight-NeckBelow));
    sample.root={int32_t(std::lround(eyeX-fx*NeckBehind*DukeUnitsPerMetre)),int32_t(std::lround(eyeY-fy*NeckBehind*DukeUnitsPerMetre)),
                 int32_t(std::lround(feetZ+sink*DukeZUnitsPerMetre))};
    sample.pivot={0,0,0};
    sample.sector=body.sector;
    updatesector(sample.root.x,sample.root.y,&sample.sector);
    if (sample.sector<0) sample.sector=body.sector;
    float const scale=DukeUnitsPerMetre/64.f;
    sample.basis[0]={fx*scale,fy*scale,0};
    sample.basis[1]={-fy*scale,fx*scale,0};
    sample.basis[2]={0,0,-DukeZUnitsPerMetre/64.f};
    return true;
}

// Segmented finger-tracking hands (EDUKE32_XR_HAND_RIG, written by the
// launcher from the asset's hand_poses_flat.json):
//   segment <side> <tile> <joint>            one rigid MD3 per bone segment
//   pose <side> <name> <frame>               frame 0 = controller grip, 1 = weapon model
//     followed by 26 lines "px py pz qx qy qz qw" (metres, XR_EXT_hand_tracking order)
//   hold <weaponModelTile> <poseName>        pose used while holding that model
struct HandRigPose { bool weaponFrame=false; std::array<XrPosef,eduke_xr::HandInput::JointCount> joints{}; };
struct HandRig
{
    struct Segment { int tile, joint; };
    std::array<std::vector<Segment>,2> segments;
    std::array<std::vector<std::pair<std::string,HandRigPose>>,2> poses;
    std::vector<std::pair<int,std::string>> holds;
    std::vector<std::pair<int,std::string>> supports;   // off-hand support pose per held model (two-handed)
    // Single-shell hand: one skinned MD3 per side; each vertex follows up to two joints, its
    // position given in each joint's local frame (the segment MD3 frames, model units).
    struct ShellVertex { uint8_t joint[2]; float weight; XrVector3f local[2]; };
    std::array<int,2> shellTile{{-1,-1}};
    std::array<std::vector<ShellVertex>,2> shell;
    // Wrist-cut shells (no forearm) used when the full IK body supplies the arms.
    std::array<int,2> wristShellTile{{-1,-1}};
    std::array<std::vector<ShellVertex>,2> wristShell;
    // Per-character hands: Alien Armageddon pchar 1..7, AMC Squad CHAR 0..20, Demon Throne character 0..1. The
    // gamevar that names the character (rig line "charvar NAME", default pchar), the characters' names ("charname
    // INDEX NAME", for the model viewer) and "charonly": a character without its own hands shows no held models
    // (its 2D weapon sprites, which draw its own arms, stay).
    static constexpr int MaxCharacters=32;
    std::array<std::array<int,2>,MaxCharacters> charShellTile{};
    std::array<std::array<std::vector<ShellVertex>,2>,MaxCharacters> charShell;
    std::string charVar="pchar";
    std::vector<std::pair<int,std::string>> charNames;
    // A character's own kick boot ("charboot CHARACTER TILE", instead of the boot on XRBootModelTile) and the game's
    // worn shield ("shieldmodel TILE", model frame: the hand's grip, +X forward, +Y out of the back of the hand, +Z up).
    std::array<int,MaxCharacters> charBootTile=[]{ std::array<int,MaxCharacters> a; a.fill(-1); return a; }();
    int shieldTile=-1;
    int bikeTile[3]={-1,-1,-1};
    bool charOnly=false;
    // A character's other looks (AMC Squad's per-episode outfits): "charlook CHARACTER SIDE TILE SKIN VAR MODE VALUE",
    // used instead of its own hands while gamevar VAR is / is not / is below / is above / has the bits VALUE.
    struct Look { int character, tile[2]={-1,-1}; std::vector<ShellVertex> shell[2]; VRGameProfile::RestGate gate; std::string name; };
    std::vector<Look> looks;
    // Full IK body (vr_duke_ik): skeleton in model space and a skin of up to four bones per vertex.
    struct IkBone { std::string name; int parent; XrVector3f position; XrQuaternionf rotation; };
    struct IkVertex { uint8_t count; uint8_t bone[4]; float weight[4]; XrVector3f local[4]; };
    struct IkBody
    {
        int tile=-1;
        std::vector<IkBone> bones;
        std::vector<IkVertex> vertices;
        std::vector<uint8_t> hide;   // 1 head, 2 left hand, 4 right hand
        // The body has its own hands (rig line "ikhands"): its finger bones follow the hand joints
        // and no separate hand shells are drawn with it.
        bool hands=false;
        // Eyes relative to the head bone in the bind pose (model units, +X forward, +Z up).
        float eyeForward=.09f*64.f, eyeUp=.06f*64.f;
        int find(char const *name) const
        {
            for (size_t i=0;i<bones.size();++i) if (bones[i].name==name) return int(i);
            return -1;
        }
    } ik;
    HandRigPose const *pose(unsigned side,char const *name) const
    {
        for (auto const &p:poses[side]) if (p.first==name) return &p.second;
        return nullptr;
    }
};
static HandRig const *handRig()
{
    static bool loaded;
    static HandRig rig;
    static bool usable;
    if (loaded) return usable ? &rig : nullptr;
    loaded=true;
    for (auto &tiles:rig.charShellTile) tiles={{-1,-1}};
    // The pack's rig (vrpack/hand-rig.txt; Alien Armageddon: hand-rig-aa.txt), or an override path. None for another
    // game whose overlay the pack does not have.
    auto path=sdlayer_xr_option("EDUKE32_XR_HAND_RIG");
    if (!path && g_vrPackSuppressed) return nullptr;
    if (!path) path=aaGame() ? "vrpack/hand-rig-aa.txt" : "vrpack/hand-rig.txt";
    FILE *file=openPackFile(path);
    if (!file) return nullptr;
    char word[64], name[128];
    while (std::fscanf(file,"%63s",word)==1)
    {
        if (!Bstrcmp(word,"segment"))
        {
            int side,tile,joint;
            if (std::fscanf(file,"%d %d %d",&side,&tile,&joint)==3 && unsigned(side)<2 && unsigned(tile=XRTileFromFile(tile))<MAXTILES
                && unsigned(joint)<eduke_xr::HandInput::JointCount)
                rig.segments[side].push_back({tile,joint});
        }
        else if (!Bstrcmp(word,"pose"))
        {
            int side,frame;
            HandRigPose pose;
            if (std::fscanf(file,"%d %127s %d",&side,name,&frame)!=3 || unsigned(side)>=2) break;
            pose.weaponFrame=frame==1;
            bool good=true;
            for (auto &joint:pose.joints)
                good=good && std::fscanf(file,"%f %f %f %f %f %f %f",&joint.position.x,&joint.position.y,&joint.position.z,
                                         &joint.orientation.x,&joint.orientation.y,&joint.orientation.z,&joint.orientation.w)==7;
            if (!good) break;
            rig.poses[side].emplace_back(name,pose);
        }
        else if (!Bstrcmp(word,"hold") || !Bstrcmp(word,"support"))
        {
            int tile;
            if (std::fscanf(file,"%d %127s",&tile,name)==2) (word[0]=='h' ? rig.holds : rig.supports).emplace_back(XRTileFromFile(tile),name);
        }
        else if (!Bstrcmp(word,"shell") || !Bstrcmp(word,"shellwrist") || !Bstrcmp(word,"charshell"))
        {
            // shell <side> <tile> <skin file>: "skin 1 <n>" then n lines "j0 w0 x0 y0 z0 j1 x1 y1 z1".
            // charshell <pchar> <side> <tile> <skin file>
            int side,tile,character=-1;
            char skinPath[1024];
            if (!Bstrcmp(word,"charshell") && (std::fscanf(file,"%d",&character)!=1 || character<0 || character>=HandRig::MaxCharacters)) break;
            if (std::fscanf(file,"%d %d %1023s",&side,&tile,skinPath)!=3 || unsigned(side)>=2 || unsigned(tile=XRTileFromFile(tile))>=MAXTILES) break;
            std::vector<HandRig::ShellVertex> vertices;
            if (FILE *skin=openPackFile(skinPath))
            {
                int version=0, count=0;
                // Up to 16384 vertices: voxel-style hands are dense (skinned on the CPU, ~0.1 ms per hand).
                if (std::fscanf(skin,"skin %d %d",&version,&count)==2 && version==1 && count>0 && count<=16384)
                {
                    vertices.resize(count);
                    for (auto &v:vertices)
                    {
                        int j0,j1;
                        if (std::fscanf(skin,"%d %f %f %f %f %d %f %f %f",&j0,&v.weight,&v.local[0].x,&v.local[0].y,&v.local[0].z,
                                        &j1,&v.local[1].x,&v.local[1].y,&v.local[1].z)!=9
                            || unsigned(j0)>=eduke_xr::HandInput::JointCount || unsigned(j1)>=eduke_xr::HandInput::JointCount
                            || !(v.weight>=0.f && v.weight<=1.f)) { vertices.clear(); break; }
                        v.joint[0]=uint8_t(j0); v.joint[1]=uint8_t(j1);
                    }
                }
                std::fclose(skin);
            }
            if (!vertices.empty())
            {
                if (character>=0) { rig.charShellTile[character][side]=tile; rig.charShell[character][side]=std::move(vertices); }
                else if (!Bstrcmp(word,"shellwrist")) { rig.wristShellTile[side]=tile; rig.wristShell[side]=std::move(vertices); }
                else { rig.shellTile[side]=tile; rig.shell[side]=std::move(vertices); }
            }
            else LOG_F(WARNING,"OpenXR hand rig: unreadable shell skin %s.",skinPath);
        }
        else if (!Bstrcmp(word,"ikhands"))
            rig.ik.hands=true;
        else if (!Bstrcmp(word,"charvar"))
        {
            if (std::fscanf(file,"%127s",name)!=1) break;
            rig.charVar=name;
        }
        else if (!Bstrcmp(word,"charname"))
        {
            int character;
            if (std::fscanf(file,"%d %127s",&character,name)!=2) break;
            rig.charNames.emplace_back(character,name);
        }
        else if (!Bstrcmp(word,"charonly"))
            rig.charOnly=true;
        else if (!Bstrcmp(word,"charboot"))
        {
            int character, tile;
            if (std::fscanf(file,"%d %d",&character,&tile)!=2) break;
            tile=XRTileFromFile(tile);
            if (character>=0 && character<HandRig::MaxCharacters && (unsigned)tile<MAXTILES) rig.charBootTile[character]=tile;
        }
        else if (!Bstrcmp(word,"bikemodel"))
        {
            int chassis, bars, dash;
            if (std::fscanf(file,"%d%d%d",&chassis,&bars,&dash)!=3) break;
            rig.bikeTile[0]=XRTileFromFile(chassis);
            rig.bikeTile[1]=XRTileFromFile(bars);
            rig.bikeTile[2]=XRTileFromFile(dash);
        }
        else if (!Bstrcmp(word,"shieldmodel"))
        {
            int tile;
            if (std::fscanf(file,"%d",&tile)!=1) break;
            tile=XRTileFromFile(tile);
            if ((unsigned)tile<MAXTILES) rig.shieldTile=tile;
        }
        else if (!Bstrcmp(word,"charlook"))
        {
            // charlook <character> <side> <tile> <skin file> <gamevar> is|not|below|above|bits <value> <name>
            int character, side, tile, value;
            char skinPath[1024], var[64], mode[16], lookName[64];
            if (std::fscanf(file,"%d %d %d %1023s %63s %15s %d %63s",&character,&side,&tile,skinPath,var,mode,&value,lookName)!=8) break;
            tile=XRTileFromFile(tile);
            int const label=hash_find(&h_gamevars,var);
            static char const *const modes[]={"","is","not","below","above","","bits"};
            int m=-1;
            for (int i=1;i<7;++i) if (modes[i][0] && !Bstrcasecmp(mode,modes[i])) m=i;
            if (label<0 || m<0 || unsigned(side)>=2 || unsigned(tile)>=MAXTILES || character<0 || character>=HandRig::MaxCharacters)
            { LOG_F(WARNING,"OpenXR hand rig: look %s ignored (gamevar %s, mode %s).",lookName,var,mode); continue; }
            std::vector<HandRig::ShellVertex> vertices;
            if (FILE *skin=openPackFile(skinPath))
            {
                int version=0, count=0;
                if (std::fscanf(skin,"skin %d %d",&version,&count)==2 && version==1 && count>0 && count<=16384)
                {
                    vertices.resize(count);
                    for (auto &v:vertices)
                    {
                        int j0,j1;
                        if (std::fscanf(skin,"%d %f %f %f %f %d %f %f %f",&j0,&v.weight,&v.local[0].x,&v.local[0].y,&v.local[0].z,
                                        &j1,&v.local[1].x,&v.local[1].y,&v.local[1].z)!=9
                            || unsigned(j0)>=eduke_xr::HandInput::JointCount || unsigned(j1)>=eduke_xr::HandInput::JointCount
                            || !(v.weight>=0.f && v.weight<=1.f)) { vertices.clear(); break; }
                        v.joint[0]=uint8_t(j0); v.joint[1]=uint8_t(j1);
                    }
                }
                std::fclose(skin);
            }
            if (vertices.empty()) { LOG_F(WARNING,"OpenXR hand rig: unreadable look skin %s.",skinPath); continue; }
            HandRig::Look *look=nullptr;
            for (auto &l:rig.looks) if (l.name==lookName && l.character==character) look=&l;
            if (!look)
            {
                rig.looks.emplace_back();
                look=&rig.looks.back();
                look->character=character; look->name=lookName;
                look->gate.var=label; look->gate.mode=m; look->gate.value=value;
            }
            look->tile[side]=tile; look->shell[side]=std::move(vertices);
        }
        else if (!Bstrcmp(word,"ikbody"))
        {
            // ikbody <tile> <skel> <skin> <headverts> <handverts_l> <handverts_r>
            int tile;
            char paths[5][1024];
            if (std::fscanf(file,"%d %1023s %1023s %1023s %1023s %1023s",&tile,paths[0],paths[1],paths[2],paths[3],paths[4])!=6) break;
            HandRig::IkBody ik;
            tile=XRTileFromFile(tile);
            bool good=unsigned(tile)<MAXTILES;
            if (FILE *skel=good ? openPackFile(paths[0]) : nullptr)
            {
                int version=0, count=0;
                good=std::fscanf(skel,"skel %d %d",&version,&count)==2 && version==1 && count>0 && count<256;
                for (int i=0;good && i<count;++i)
                {
                    char bone[64]; HandRig::IkBone b;
                    good=std::fscanf(skel,"%63s %d %f %f %f %f %f %f %f",bone,&b.parent,&b.position.x,&b.position.y,&b.position.z,
                                     &b.rotation.x,&b.rotation.y,&b.rotation.z,&b.rotation.w)==9 && b.parent<i;
                    b.name=bone; ik.bones.push_back(b);
                }
                std::fclose(skel);
            }
            else good=false;
            if (FILE *skin=good ? openPackFile(paths[1]) : nullptr)
            {
                int version=0, count=0;
                good=std::fscanf(skin,"skin %d %d",&version,&count)==2 && version==2 && count>0 && count<=32768;   // voxel bodies are dense (16-bit indices allow 65535)
                if (good) ik.vertices.resize(count);
                for (auto &v:ik.vertices)
                {
                    int k=0;
                    if (!good || std::fscanf(skin,"%d",&k)!=1 || k<1 || k>4) { good=false; break; }
                    v.count=uint8_t(k);
                    for (int j=0;j<k && good;++j)
                    {
                        int bone;
                        good=std::fscanf(skin,"%d %f %f %f %f",&bone,&v.weight[j],&v.local[j].x,&v.local[j].y,&v.local[j].z)==5
                            && unsigned(bone)<ik.bones.size();
                        v.bone[j]=uint8_t(bone);
                    }
                }
                std::fclose(skin);
            }
            else good=false;
            if (good)
            {
                ik.hide.assign(ik.vertices.size(),0);
                for (int list=0;list<3;++list)
                    if (FILE *f=openPackFile(paths[2+list]))
                    {
                        int index;
                        while (std::fscanf(f,"%d",&index)==1)
                            if (unsigned(index)<ik.hide.size()) ik.hide[index]|=uint8_t(1<<list);
                        std::fclose(f);
                    }
                for (char const *name:{"pelvis","spine","chest","neck","head","upperarm_l","forearm_l","hand_l",
                                        "upperarm_r","forearm_r","hand_r","thigh_l","calf_l","foot_l","thigh_r","calf_r","foot_r"})
                    good=good && ik.find(name)>=0;
                // Eyes from the hidden head's bind shape: 2 cm behind the face, 11.5 cm below the crown.
                float front=-FLT_MAX, crown=-FLT_MAX;
                for (size_t i=0;good && i<ik.vertices.size();++i)
                {
                    if (!(ik.hide[i]&1)) continue;
                    auto const &v=ik.vertices[i];
                    XrVector3f bindPos{0,0,0};
                    for (unsigned j=0;j<v.count;++j)
                    {
                        auto const &b=ik.bones[v.bone[j]];
                        auto const r=rotate(b.rotation,v.local[j]);
                        bindPos.x+=v.weight[j]*(b.position.x+r.x); bindPos.z+=v.weight[j]*(b.position.z+r.z);
                    }
                    front=std::max(front,bindPos.x); crown=std::max(crown,bindPos.z);
                }
                if (good && front>-FLT_MAX)
                {
                    auto const &head=ik.bones[ik.find("head")].position;
                    float const forward=front-.02f*64.f-head.x, up=crown-.115f*64.f-head.z;
                    if (forward>0.f && forward<.2f*64.f && up>-.05f*64.f && up<.25f*64.f) ik.eyeForward=forward, ik.eyeUp=up;
                }
            }
            if (good) { ik.tile=tile; rig.ik=std::move(ik); }
            else LOG_F(WARNING,"OpenXR hand rig: unusable IK body %s / %s.",paths[0],paths[1]);
        }
        else break;
    }
    std::fclose(file);
    // A rig is usable with finger segments or with skinned shells alone (a set that ships only shells).
    usable=!rig.segments[0].empty() || !rig.segments[1].empty() || rig.shellTile[0]>=0 || rig.shellTile[1]>=0;
    // Standalone AMC overlays can provide only per-character shells.
    for (auto const &pair:rig.charShellTile)
        if (pair[0]>=0 && pair[1]>=0) usable=true;
    LOG_F(INFO,"OpenXR hand rig: %zu+%zu segments, %zu+%zu poses, %zu holds, shells %zu+%zu vertices, IK body %zu bones %zu vertices.",
          rig.segments[0].size(),rig.segments[1].size(),rig.poses[0].size(),rig.poses[1].size(),rig.holds.size(),
          rig.shell[0].size(),rig.shell[1].size(),rig.ik.bones.size(),rig.ik.vertices.size());
    return usable ? &rig : nullptr;
}

struct HandSegmentSample : WorldModelSample {};

// Joint transforms of each hand from this frame's prepareHandSegments (Build space): the full
// IK body reaches its arms to the same wrist the floating hand is drawn at.
static struct HandJointCache
{
    bool valid=false;
    std::array<vec3_t,eduke_xr::HandInput::JointCount> roots{};
    std::array<std::array<XrVector3f,3>,eduke_xr::HandInput::JointCount> bases{};
} handJoints[2];
static bool fullBodyFrame;   // the IK body draws the arms this frame (wrist-cut hand shells)
static uint8_t handFistMode[2];   // this frame: 1 the bare-hand weapon (a fist, points with the grip alone), 2 holds the shield
static uint32_t fistHandFrame=~0u;   // the last frame the bare-hand weapon's VR hand was drawn as the weapon
// The playable character: the rig's charvar (Alien Armageddon pchar, 0 Duke; AMC Squad CHAR; Demon Throne
// character). Without the gamevar: 0 (Duke).
static int playerCharacter()
{
    static int const missing=INT32_MIN;
    auto const rig=handRig();
    int const value=Gv_GetVarByLabel(rig ? rig->charVar.c_str() : "pchar",missing,g_player[myconnectindex].ps->i,myconnectindex);
    return value==missing ? 0 : value;
}
// The character's current look for this side (charlook lines whose gamevar condition holds), else null.
static HandRig::Look const *characterLook(HandRig const &rig, int character, unsigned side)
{
    auto const p=g_player[myconnectindex].ps;
    if (!p || (unsigned)p->i>=MAXSPRITES) return nullptr;
    for (auto const &look:rig.looks)
        if (look.character==character && look.tile[side]>=0 && md_tilehasmodel(look.tile[side],0)>=0 && !look.shell[side].empty()
            && gateHolds(look.gate,p->i,myconnectindex))
            return &look;
    return nullptr;
}
// The character's own hand shell tile for this side (its current look's, else its base hands), or -1 (the rig's
// shared hands).
static int characterShellTile(HandRig const &rig, int character, unsigned side)
{
    if (character<0 || character>=HandRig::MaxCharacters || side>1) return -1;
    if (auto const look=characterLook(rig,character,side)) return look->tile[side];
    int const tile=rig.charShellTile[character][side];
    return tile>=0 && md_tilehasmodel(tile,0)>=0 && !rig.charShell[character][side].empty() ? tile : -1;
}
static std::vector<HandRig::ShellVertex> const &characterShell(HandRig const &rig, int character, unsigned side)
{
    if (auto const look=characterLook(rig,character,side)) return look->shell[side];
    return rig.charShell[character][side];
}
static bool characterHandsMissing()
{
    auto const rig=handRig();
    if (!rig || !rig->charOnly) return false;
    int const character=playerCharacter();
    bool const missing=characterShellTile(*rig,character,0)<0 || characterShellTile(*rig,character,1)<0;
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
    {
        static int last=INT32_MIN;
        if (last!=character)
            LOG_F(INFO,"OpenXR character hands: %s=%d %s.",rig->charVar.c_str(),character,
                  missing ? "has no VR hands: its 2D weapon sprites are drawn" : "has its own VR hands");
        last=character;
    }
    return missing;
}

// Solid pickups (vr_fatsprites): the held weapon has no model of its own, so its pickup picture (the wheel's icon:
// the game profile's per-weapon / per-loadout pickup tile, or Duke's pickup sprite) is extruded into a solid object
// (vrfat.cpp) and held with the rig's pistol hold. A few VR tiles carry the models of the recently held ones.
static int mappedSeenWeapon=-1;   // the weapon in hand, once its own HUD-mapped model was seen
constexpr int FatTileFirst=30050, FatTileCount=8;
static int fatPickup[FatTileCount]={-1,-1,-1,-1,-1,-1,-1,-1}, fatModel[FatTileCount]={-1,-1,-1,-1,-1,-1,-1,-1}, fatNext;
static char const *fatHoldName(HandRig const &rig, unsigned side)
{
    for (char const *name:{"hold_pistol","hold_awol_beretta","hold_glock"})
        if (auto const pose=rig.pose(side,name)) if (pose->weaponFrame) return name;
    for (auto const &h:rig.holds) if (auto const pose=rig.pose(side,h.second.c_str())) if (pose->weaponFrame) return h.second.c_str();
    return nullptr;
}
static HandRigPose const *fatHoldPose(HandRig const &rig, unsigned side)
{
    char const *const name=fatHoldName(rig,side);
    return name ? rig.pose(side,name) : nullptr;
}
static bool isFatTile(int tile) { return tile>=XRTile(FatTileFirst) && tile<XRTile(FatTileFirst+FatTileCount); }
static int currentPickupTile()
{
    auto const p=g_player[myconnectindex].ps;
    if (!p) return -1;
    if (profileWheel())
    {
        auto const &list=gameProfile().weapons;
        for (size_t i=0;i<list.size();++i)
            if (list[i].weapon==p->curr_weapon && profileWeaponApplies(list[i]) && itemIsCurrent(p,ProfileItemBase+int(i)))
                return wheelIconTile(p,ProfileItemBase+int(i));
        return -1;
    }
    return (unsigned)p->curr_weapon<MAX_WEAPONS ? wheelIconTile(p,p->curr_weapon) : -1;
}
static int32_t fatModelTile()
{
    auto const p=g_player[myconnectindex].ps;
    if (!vr_fatsprites || !p || footWeapon(p->curr_weapon) || (unsigned)p->curr_weapon>=MAX_WEAPONS || !(p->gotweapon & (1<<p->curr_weapon)))
        return -1;
    // A weapon with its own model shows it once its HUD tiles are seen (a switch takes a few frames, and the old gun
    // may still be lowered): a solid pickup only after 0.6 s in hand without any.
    double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
    static int heldWeapon=-1; static double heldSince=0.;
    if (heldWeapon!=p->curr_weapon) { heldWeapon=p->curr_weapon; heldSince=now; }
    // (A weapon whose own model was seen since it came to hand keeps it, or its 2D sprite on unmapped tiles.)
    // (Mapped tiles right after the switch can be the old gun going down: G_XREndWeapon tells them apart.)
    if (now-heldSince<.6 || mappedSeenWeapon==p->curr_weapon) return -1;
    int const pickup=currentPickupTile();
    auto const rig=handRig();
    if (pickup<=0 || !rig) return -1;
    static int32_t builtWidth=vr_fatwidth;
    if (builtWidth!=vr_fatwidth) { builtWidth=vr_fatwidth; for (auto &t:fatPickup) t=-1; }   // rebuilt at the new width
    for (int i=0;i<FatTileCount;++i)
        if (fatPickup[i]==pickup) return fatModel[i]>=0 ? XRTile(FatTileFirst+i) : -1;
    auto const pose=fatHoldPose(*rig,1);
    float const palm[3]={pose ? pose->joints[0].position.x : 0.f,pose ? pose->joints[0].position.y : .04f,pose ? pose->joints[0].position.z : 0.f};
    int const slot=fatNext++%FatTileCount;
    fatPickup[slot]=pickup;
    XRFatInfo info;
    fatModel[slot]=G_XRFatModel(pickup,palm,&info);
    if (fatModel[slot]<0) return -1;
    md_defineframe(fatModel[slot],"rest",XRTile(FatTileFirst+slot),0,0.f,0);
    LOG_F(INFO,"OpenXR solid pickup: weapon %d, pickup tile %d on VR tile %d.",p->curr_weapon,pickup,XRTile(FatTileFirst+slot));
    return XRTile(FatTileFirst+slot);
}

// Tracking-space vectors to Build for this frame's body camera (directions keep metres, z up).
struct TrackingToBuild
{
    XrQuaternionf tracking;
    float co, si;
    explicit TrackingToBuild(Camera const &body)
        : tracking(multiply(pitchRoll(nativePitch(body.horizon),body.roll),inverseYaw)),
          co(std::cos(fix16_to_float(body.angle)*Pi/1024.f)), si(std::sin(fix16_to_float(body.angle)*Pi/1024.f)) {}
    XrVector3f offset(XrVector3f v) const   // Build units (z down)
    {
        v=rotate(tracking,v);
        return {(-v.z*co-v.x*si)*UnitsPerMetre,(-v.z*si+v.x*co)*UnitsPerMetre,-v.y*ZUnitsPerMetre};
    }
    XrVector3f direction(XrVector3f v) const   // isotropic, z up
    {
        v=rotate(tracking,v);
        return {-v.z*co-v.x*si,-v.z*si+v.x*co,v.y};
    }
};

using HandRoots=std::array<vec3_t,eduke_xr::HandInput::JointCount>;
using HandBases=std::array<std::array<XrVector3f,3>,eduke_xr::HandInput::JointCount>;
using HandJoints=std::array<XrPosef,eduke_xr::HandInput::JointCount>;

// A hand pose's frame in Build space: a joint at p metres sits at root + axes*p (axes are Build units
// per metre): the controller grip for named poses, the held model (pivot applied) for holds.
struct HandFrame { float root[3]{}; XrVector3f axes[3]{}; };

// What this frame's hands showed, for other players' views (VRBodyPose).
static struct HandWire { uint8_t kind=VRHandNone; float pull=0.f; HandFrame frame; } handWire[2];

// Trigger pull: the index finger curls a little at each joint (pull 0..1). Rotations act in the
// hold's right-handed W frame (W = MD3 +Y, +Z, -X) about each joint's own flexion (+X) axis.
static void curlIndexFinger(HandJoints &joints, float pull)
{
    if (!(pull>0.f)) return;
    auto const toW=[](XrVector3f m) { return XrVector3f{m.y,m.z,-m.x}; };
    auto const toM=[](XrVector3f w) { return XrVector3f{-w.z,w.x,w.y}; };
    // Joint indices in XR_HAND_JOINT order: index proximal 7, intermediate 8, distal 9, tip 10.
    static constexpr unsigned chain[]={7,8,9,10};
    static constexpr float degrees[]={8.f,16.f,12.f};
    for (unsigned link=0;link<3;++link)
    {
        auto const &pivot=joints[chain[link]];
        auto const axis=rotate(pivot.orientation,{1,0,0});
        float const half=-degrees[link]*pull*Pi/360.f, sh=std::sin(half);
        XrQuaternionf const turn={axis.x*sh,axis.y*sh,axis.z*sh,std::cos(half)};
        auto const origin=toW(pivot.position);
        for (unsigned k=link;k<4;++k)
        {
            auto &j=joints[chain[k]];
            if (k>link)
            {
                auto const w=toW(j.position);
                auto const r=rotate(turn,{w.x-origin.x,w.y-origin.y,w.z-origin.z});
                j.position=toM({origin.x+r.x,origin.y+r.y,origin.z+r.z});
            }
            j.orientation=multiply(turn,j.orientation);
        }
    }
}

// Joint roots and axes (Build units per model unit) of a pose placed in its frame. Weapon-frame
// (hold) rotations use the weapon's right-handed aim frame W=(MD3 +Y, MD3 +Z, MD3 -X).
// A pinch for holding out the tip wad: per finger between the rig's relaxed and fist poses
// (thumb and index part-way so their tips meet, the other fingers curled in).
static bool pinchPose(HandJoints &out, HandRigPose const *relaxed, HandRigPose const *fist)
{
    if (!relaxed || !fist || relaxed->weaponFrame || fist->weaponFrame) return false;
    // XR_HAND_JOINT order: palm 0, wrist 1, thumb 2-5, index 6-10, middle 11-15, ring 16-20, little 21-25.
    auto const weight=[](unsigned joint) {
        return joint<2 ? 0.f : joint<6 ? .6f : joint<11 ? .45f : joint<16 ? .6f : joint<21 ? .85f : .9f;
    };
    for (unsigned j=0;j<out.size();++j)
    {
        float const t=weight(j);
        auto const &a=relaxed->joints[j], &b=fist->joints[j];
        out[j].position={a.position.x+(b.position.x-a.position.x)*t,a.position.y+(b.position.y-a.position.y)*t,
                         a.position.z+(b.position.z-a.position.z)*t};
        float const sign=a.orientation.x*b.orientation.x+a.orientation.y*b.orientation.y+a.orientation.z*b.orientation.z
            +a.orientation.w*b.orientation.w<0.f ? -1.f : 1.f;
        XrQuaternionf q={a.orientation.x+(sign*b.orientation.x-a.orientation.x)*t,a.orientation.y+(sign*b.orientation.y-a.orientation.y)*t,
                         a.orientation.z+(sign*b.orientation.z-a.orientation.z)*t,a.orientation.w+(sign*b.orientation.w-a.orientation.w)*t};
        float const n=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);
        out[j].orientation=n>0.f ? XrQuaternionf{q.x/n,q.y/n,q.z/n,q.w/n} : a.orientation;
    }
    return true;
}

static void placeHandJoints(HandJoints const &joints, bool weaponFrame, HandFrame const &frame, HandRoots &roots, HandBases &bases)
{
    XrVector3f const axes[3]={{1,0,0},{0,1,0},{0,0,1}};
    for (unsigned joint=0;joint<eduke_xr::HandInput::JointCount;++joint)
    {
        auto const &j=joints[joint];
        float const m[3]={j.position.x,j.position.y,j.position.z};
        float pos[3]={frame.root[0],frame.root[1],frame.root[2]};
        for (unsigned k=0;k<3;++k)
        { pos[0]+=frame.axes[k].x*m[k]; pos[1]+=frame.axes[k].y*m[k]; pos[2]+=frame.axes[k].z*m[k]; }
        roots[joint]={int32_t(std::lround(pos[0])),int32_t(std::lround(pos[1])),int32_t(std::lround(pos[2]))};
        for (unsigned axis=0;axis<3;++axis)
        {
            auto const r=rotate(j.orientation,axes[axis]);
            float const c[3]={weaponFrame ? -r.z : r.x,weaponFrame ? r.x : r.y,weaponFrame ? r.y : r.z};
            XrVector3f b{};
            for (unsigned k=0;k<3;++k)
            { b.x+=frame.axes[k].x*c[k]/64.f; b.y+=frame.axes[k].y*c[k]/64.f; b.z+=frame.axes[k].z*c[k]/64.f; }
            bases[joint][axis]=b;
        }
    }
}

// One continuous skinned hand shell, as Build offsets from the wrist.
static bool skinHandShell(HandSegmentSample &sample, std::vector<vec3f_t> &vertices, std::vector<HandRig::ShellVertex> const &skin,
                          int shellTile, HandRoots const &roots, HandBases const &bases, int32_t shade, int instance, int16_t sector)
{
    int const shellModel=shellTile>=0 ? md_tilehasmodel(shellTile,0) : -1;
    if (shellModel<0 || skin.empty()) return false;
    vertices.resize(skin.size());
    vec3_t const anchor=roots[1];   // wrist
    for (size_t i=0;i<skin.size();++i)
    {
        auto const &v=skin[i];
        float acc[3]={0,0,0};
        for (unsigned k=0;k<2;++k)
        {
            float const w=k ? 1.f-v.weight : v.weight;
            if (w<=0.f) continue;
            unsigned const j=v.joint[k];
            auto const &l=v.local[k];
            auto const &b=bases[j];
            acc[0]+=w*(float(roots[j].x-anchor.x)+b[0].x*l.x+b[1].x*l.y+b[2].x*l.z);
            acc[1]+=w*(float(roots[j].y-anchor.y)+b[0].y*l.x+b[1].y*l.y+b[2].y*l.z);
            acc[2]+=w*(float(roots[j].z-anchor.z)+b[0].z*l.x+b[1].z*l.y+b[2].z*l.z);
        }
        vertices[i]={acc[0],acc[1],acc[2]};
    }
    sample.context.instance=instance;
    sample.context.modelid=shellModel;
    sample.context.skinnum=tile2model[Ptile2tile(shellTile,0)].skinnum;
    sample.context.shade=shade;
    sample.context.cframe=sample.context.nframe=0;
    sample.context.modelToEye[0]=sample.context.modelToEye[5]=sample.context.modelToEye[10]=sample.context.modelToEye[15]=1.f;
    sample.context.vertices=vertices.data();
    sample.context.vertexCount=int32_t(vertices.size());
    if (!md3_preflightcontext(&sample.context)) return false;
    // Vertices are already Build offsets from the wrist: identity basis.
    sample.root=anchor;
    sample.pivot={0,0,0};
    sample.basis[0]={1,0,0}; sample.basis[1]={0,1,0}; sample.basis[2]={0,0,1};
    sample.sector=sector;
    updatesector(sample.root.x,sample.root.y,&sample.sector);
    if (sample.sector<0) sample.sector=sector;
    return true;
}

// Automatic aim-down-sights: is an eye at the held weapon's sights? The sight line runs through the model's
// tag_sight_rear and tag_sight_front; an eye within 3.5 cm of that line and 3-75 cm behind the rear sight
// enters, and it leaves beyond 7 cm or once the eye is no longer behind the sight (hysteresis, no flicker).
static void updateAutoAds(Camera const &body, WorldModelSample const *held)
{
    bool const was=autoAdsActive;
    float best=1e9f, behind=0.f;
    bool known=false;
    vec3f_t rear, front;
    if (held && sdlayer_getenv_cached("EDUKE32_XR_TEST_ADS")
        && md3_gettagposition(held->context.modelid,"tag_sight_rear",&rear)
        && md3_gettagposition(held->context.modelid,"tag_sight_front",&front))
    {
        // Test reports, for any game: where the line over a model's sights meets its shot (the shot leaves the
        // muzzle, the model's pivot, along the model's x axis), and how the drawn model's sight line and bore lie
        // against the direction the game really shoots in (Build world axes, z down, metric).
        static int zeroReported=-1;
        static uint32_t lastAngle=0;
        if (zeroReported!=held->context.modelid)
        {
            zeroReported=held->context.modelid;
            float const run=front.x-rear.x, slope=run>1e-3f ? (front.z-rear.z)/run : 0.f;
            float const height=(rear.z+(held->pivot.x-rear.x)*slope-held->pivot.z)/64.f;
            LOG_F(INFO,"OpenXR sights: model=%d sight radius %.3f m, line %.4f m above the bore at the muzzle, dips %.4f degrees, meets the shot %.1f m ahead.",
                  zeroReported,run/64.f,height,-std::atan(slope)*180.f/Pi,slope<-1e-6f ? height/-slope : 0.f);
        }
        if (g_frameCounter-lastAngle>=40 && G_VRShotValid(myconnectindex))
        {
            lastAngle=g_frameCounter;
            auto const metric=[&](float const local[3]) {
                XrVector3f v{0.f,0.f,0.f};
                for (unsigned k=0;k<3;++k) { v.x+=held->basis[k].x*local[k]; v.y+=held->basis[k].y*local[k]; v.z+=held->basis[k].z*local[k]/16.f; }
                float const n=std::sqrt(dot(v,v));
                return n>0.f ? XrVector3f{v.x/n,v.y/n,v.z/n} : v;
            };
            float const sightLocal[3]={front.x-rear.x,front.y-rear.y,front.z-rear.z}, boreLocal[3]={1.f,0.f,0.f};
            XrVector3f const sight=metric(sightLocal), bore=metric(boreLocal);
            auto const input=G_VRGetShotInput(myconnectindex);
            XrVector3f shot={float(input.direction[0]),float(input.direction[1]),float(input.direction[2])};
            float const n=std::sqrt(dot(shot,shot));
            if (n>0.f)
            {
                shot={shot.x/n,shot.y/n,shot.z/n};
                auto const angle=[&](XrVector3f const &v) { return std::acos(std::max(-1.f,std::min(1.f,dot(v,shot))))*180.f/Pi; };
                auto const pitch=[&](XrVector3f const &v) { return std::atan2(-v.z,std::sqrt(v.x*v.x+v.y*v.y))*180.f/Pi; };
                LOG_F(INFO,"OpenXR sights: model=%d drawn sight line %.3f degrees from the shot direction (pitch %.3f against the shot's %.3f), bore %.3f degrees from it.",
                      held->context.modelid,angle(sight),pitch(sight),pitch(shot),angle(bore));
                if (rawInput.headValid && validPose(rawInput.headPose))
                {
                    // The left eye (the lab's captures) against the sight line: metres along it behind the rear sight, beside it and above it.
                    TrackingToBuild const build(body);
                    float const unit=std::sqrt(held->basis[0].x*held->basis[0].x+held->basis[0].y*held->basis[0].y+held->basis[0].z*held->basis[0].z/256.f)*64.f;
                    float const local[3]={rear.x-held->pivot.x,rear.y-held->pivot.y,rear.z-held->pivot.z};
                    XrVector3f r={float(held->root.x-body.pos.x),float(held->root.y-body.pos.y),float(held->root.z-body.pos.z)};
                    for (unsigned k=0;k<3;++k) { r.x+=held->basis[k].x*local[k]; r.y+=held->basis[k].y*local[k]; r.z+=held->basis[k].z*local[k]; }
                    auto const &head=rawInput.headPose;
                    XrVector3f const right=rotate(head.orientation,{1,0,0});
                    auto const d=build.offset({head.position.x-right.x*.032f-origin.x,head.position.y-right.y*.032f-origin.y,head.position.z-right.z*.032f-origin.z});
                    if (unit>0.f)
                    {
                        XrVector3f const rel={(d.x-r.x)/unit,(d.y-r.y)/unit,(d.z-r.z)/(16.f*unit)};
                        float const along=dot(rel,sight);
                        XrVector3f const off={rel.x-sight.x*along,rel.y-sight.y*along,rel.z-sight.z*along};
                        LOG_F(INFO,"OpenXR sights: left eye %.3f m behind the rear sight, %.4f m above the sight line, %.4f m beside it.",
                              -along,-off.z,std::sqrt(off.x*off.x+off.y*off.y));
                    }
                }
            }
        }
    }
    // The eye against the sights, measured on the hand's own pose (sightShift): the weapon brought to the eye does
    // not hold the mode on by itself.
    if (vr_ads && gameProfile().adsFunction>=0 && held && sights.model==held->context.modelid && sights.pick.valid)
    {
        known=true;
        best=sights.pick.perp;
        behind=sights.pick.behind;
    }
    autoAdsActive=known && sights.onLine;
    if (known && sdlayer_getenv_cached("EDUKE32_XR_TEST_ADS"))
    {
        static unsigned frames;
        if (!(frames++%20)) LOG_F(INFO,"OpenXR ADS probe: eye %.3f m from the sight line, %.3f m behind the rear sight, active=%d.",best,behind,int(autoAdsActive));
    }
    if (was!=autoAdsActive && sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
        LOG_F(INFO,"OpenXR auto ADS: %s (eye %.3f m from the sight line, %.3f m behind the rear sight).",
              autoAdsActive ? "on" : "off",best,behind);
}

// Shell casings leave the held model's ejection port (the model's tag_casing, a `casing` mark of its recipe).
// Presentation only: the game spawns and moves SHELL / SHOTGUNSHELL at the body exactly as before (the same on
// every peer); the local player's own fresh casings are drawn from the port, their flight turned to the
// weapon's heading, and they ease back to the simulated height before they reach the floor.
struct CasingPort { bool valid=false; float at[3]{}; float forward[2]{}, out[2]{}, facing[2]{}; };
static CasingPort casingPort;
static void updateCasingPort(WorldModelSample const *held)
{
    casingPort.valid=false;
    vec3f_t tag;
    if (!held || !md3_gettagposition(held->context.modelid,"tag_casing",&tag)) return;
    float const local[3]={tag.x-held->pivot.x,tag.y-held->pivot.y,tag.z-held->pivot.z};
    float at[3]={float(held->root.x),float(held->root.y),float(held->root.z)};
    for (unsigned k=0;k<3;++k) { at[0]+=held->basis[k].x*local[k]; at[1]+=held->basis[k].y*local[k]; at[2]+=held->basis[k].z*local[k]; }
    float const fx=held->basis[0].x, fy=held->basis[0].y, length=std::sqrt(fx*fx+fy*fy);
    if (!(length>1e-4f)) return;
    float const a=fix16_to_float(g_player[myconnectindex].ps->q16ang)*Pi/1024.f, pc=std::cos(a), ps=std::sin(a);
    // Out of the port: the model's side axis, towards the side of the weapon the port is on.
    float ox=held->basis[1].x, oy=held->basis[1].y;
    float const olength=std::sqrt(ox*ox+oy*oy), side=local[1]<0.f ? -1.f : 1.f;
    if (olength>1e-4f) { ox*=side/olength; oy*=side/olength; } else { ox=-fy/length; oy=fx/length; }
    casingPort.forward[0]=fx/length; casingPort.forward[1]=fy/length;
    casingPort.out[0]=ox; casingPort.out[1]=oy;
    casingPort.facing[0]=pc; casingPort.facing[1]=ps;
    for (unsigned k=0;k<3;++k) casingPort.at[k]=at[k];
    casingPort.valid=true;
    static int reported=-1;
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD") && reported!=held->context.modelid)
    {
        reported=held->context.modelid;
        LOG_F(INFO,"OpenXR casing port: model=%d at %.0f,%.0f,%.0f.",reported,at[0],at[1],at[2]);
    }
}
// noted: another game's casing (vrgame.txt "casing"), followed until its sprite is reused for a new one (its
// script may change the speed after the shot, so Duke's "faster again = a new casing" test does not apply).
struct CasingTrack { int sprite=-1; int32_t born=0; int lastXvel=0; float from[3]{}; CasingPort port; bool noted=false; };
static std::vector<CasingTrack> casingTracks;
// Casings of another game the local player just shot: sprite, totalclock and where it was spawned.
struct NotedCasing { int sprite; int32_t at; float from[3]; };
static bool profileCasingTile(int tile)
{
    auto const &tiles=gameProfile().casingTiles;
    return std::find(tiles.begin(),tiles.end(),tile)!=tiles.end();
}
static std::vector<NotedCasing> notedCasings;
static bool casingLog()
{
    static int lines;
    return sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD") && lines++<400;
}
static bool takeNotedCasing(int spriteNum, int32_t now, NotedCasing &taken)
{
    bool found=false;
    for (size_t k=0;k<notedCasings.size();)
    {
        auto const &c=notedCasings[k];
        // Two seconds: the track starts from where and when the casing was shot, so a late first sight (a slow
        // frame, a casing out of view) still flies from the port; after that it is left as the game has it.
        bool const stale=now-c.at>240 || now<c.at;
        if (c.sprite==spriteNum && !stale) { found=true; taken=c; }
        if (stale && casingLog()) LOG_F(INFO,"OpenXR casing note dropped: sprite=%d age=%d.",c.sprite,int(now-c.at));
        if (c.sprite==spriteNum || stale) { notedCasings[k]=notedCasings.back(); notedCasings.pop_back(); continue; }
        ++k;
    }
    return found;
}
}

void G_XRNoteCasing(int playerNum, int tile, int spriteNum)
{
    if (playerNum!=myconnectindex || (unsigned)spriteNum>=MAXSPRITES || !profileCasingTile(tile)) return;
    if (notedCasings.size()>=32) notedCasings.erase(notedCasings.begin());
    auto const &s=sprite[spriteNum];
    notedCasings.push_back({spriteNum,(int32_t)totalclock,{float(s.x),float(s.y),float(s.z)}});
    if (casingLog()) LOG_F(INFO,"OpenXR casing noted: sprite=%d clock=%d.",spriteNum,int(totalclock));
    // The sprite slot of an older casing, reused: that one is gone.
    casingTracks.erase(std::remove_if(casingTracks.begin(),casingTracks.end(),
                                      [&](CasingTrack const &c) { return c.sprite==spriteNum; }),casingTracks.end());
}

void G_XRProfileCasingSprite(int spriteNum, tspritetype *t)
{
    if ((notedCasings.empty() && casingTracks.empty()) || (unsigned)spriteNum>=MAXSPRITES) return;
    if (profileCasingTile(sprite[spriteNum].picnum))
        G_XRShellSprite(spriteNum,t);
}

void G_XRShellSprite(int spriteNum, tspritetype *t)
{
    if (!casingPort.valid && casingTracks.empty()) return;
    auto const p=g_player[myconnectindex].ps;
    if ((unsigned)spriteNum>=MAXSPRITES || !t || !p || screenpeek!=myconnectindex) return;
    auto const &s=sprite[spriteNum];
    int32_t const now=(int32_t)totalclock;
    CasingTrack *track=nullptr;
    for (size_t k=0;k<casingTracks.size();)
    {
        auto &c=casingTracks[k];
        // A track ends with its sprite, after four seconds, or when its slot holds a newer casing. Another game's
        // (noted) casing may lie on the floor for good (Ion Fury queues them): it keeps its track, so it does not
        // jump back to the game's spot, until its sprite is deleted or reused (G_XRNoteCasing).
        auto const &cs=sprite[c.sprite];
        bool const gone=now<c.born || (c.noted ? cs.statnum==MAXSTATUS || !profileCasingTile(cs.picnum)
                                               : now-c.born>480 || (c.sprite==spriteNum && s.xvel>c.lastXvel));
        if (gone) { c=casingTracks.back(); casingTracks.pop_back(); continue; }
        if (c.sprite==spriteNum) track=&c;
        ++k;
    }
    if (!track)
    {
        // Fresh from the local player: the first tics of its flight (it leaves at 20 or 30, 32 faster from a
        // chaingun, slowing by one a tic, and has hardly begun to fall).
        int const v=s.xvel;
        // Duke's: by their launch speeds. Another game's (vrgame.txt "casing"): noted when the player shot them,
        // followed from where they were spawned.
        NotedCasing noted{};
        bool const fromNote=takeNotedCasing(spriteNum,now,noted);
        bool const fresh=fromNote
            || (s.zvel<180 && ((v>=17 && v<=20) || (v>=27 && v<=30) || (v>=49 && v<=52) || (v>=59 && v<=62)));
        if (fromNote && (!casingPort.valid || s.owner!=p->i) && casingLog())
            LOG_F(INFO,"OpenXR casing not taken: sprite=%d port=%d owner=%d player=%d.",spriteNum,int(casingPort.valid),int(s.owner),int(p->i));
        if (!casingPort.valid || s.owner!=p->i || !fresh) return;
        if (casingTracks.size()>=64)
        {
            if (!fromNote) return;
            // The oldest track gives way (it then lies where the game has it).
            auto oldest=std::min_element(casingTracks.begin(),casingTracks.end(),
                                         [](CasingTrack const &a, CasingTrack const &b) { return a.born<b.born; });
            *oldest=casingTracks.back(); casingTracks.pop_back();
        }
        casingTracks.push_back({});
        track=&casingTracks.back();
        track->sprite=spriteNum; track->born=fromNote ? noted.at : now; track->lastXvel=v; track->noted=fromNote;
        track->from[0]=fromNote ? noted.from[0] : float(t->x); track->from[1]=fromNote ? noted.from[1] : float(t->y);
        track->from[2]=fromNote ? noted.from[2] : float(t->z);
        track->port=casingPort;
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
            LOG_F(INFO,"OpenXR casing: sprite=%d tile=%d from the port %.0f,%.0f,%.0f (game spawn %d,%d,%d).",spriteNum,int(s.picnum),
                  track->port.at[0],track->port.at[1],track->port.at[2],int(t->x),int(t->y),int(t->z));
    }
    track->lastXvel=s.xvel;
    float const dx=float(t->x)-track->from[0], dy=float(t->y)-track->from[1];
    float const age=float(now-track->born)/4.f;                       // game tics
    float const keep=std::max(0.f,std::min(1.f,1.f-(age-6.f)/14.f));   // the height offset eases out over tics 6-20
    // The game throws it sideways from the body: along the weapon it keeps that travel, across it flies out of the port.
    auto const &port=track->port;
    float const along=dx*port.facing[0]+dy*port.facing[1], across=std::fabs(-dx*port.facing[1]+dy*port.facing[0]);
    t->x=int32_t(std::lround(port.at[0]+port.forward[0]*along+port.out[0]*across));
    t->y=int32_t(std::lround(port.at[1]+port.forward[1]*along+port.out[1]*across));
    t->z+=int32_t(std::lround((port.at[2]-track->from[2])*keep));
}

namespace
{
// Picture-in-picture scopes. A model with a scope carries two tags: tag_scope (the objective lens: where the
// view is taken from) and tag_scope_eye (the eyepiece: where the picture is shown). While an eye is behind the
// eyepiece the world is drawn from the objective, magnified, into a small lens tile (the software renderer, as
// for a camera monitor), with a reticle whose centre is where the shot goes; the tile is shown as a disc
// on the eyepiece. The view is that of the previous frame's weapon pose.
constexpr int ScopeTileSize=64;            // pixels across the lens picture
constexpr float ScopeLensMetres=.042f;     // a 64 pixel tile at the smallest sprite scale
struct ScopeView { bool active=false; vec3_t camera{}; fix16_t angle=0, horizon=0; int16_t sector=-1; int32_t range=65536; uint32_t frame=0; };
static ScopeView scopeView;
static void updateScope(Camera const &body, WorldModelSample const *held, std::vector<tspritetype> &sprites)
{
    bool const was=scopeView.active;
    scopeView.active=false;
    vec3f_t lens, eyepiece;
    auto const p=g_player[myconnectindex].ps;
    if (!held || !rawInput.headValid || !validPose(rawInput.headPose) || !G_XRModelsEnabled()
        || !md3_gettagposition(held->context.modelid,"tag_scope",&lens)
        || !md3_gettagposition(held->context.modelid,"tag_scope_eye",&eyepiece)) return;
    // AMC holozoom_altfire toggles bit 16384. The physical reflex
    // window stays transparent until the player requests magnification.
    vec3f_t reflex;
    if (md3_gettagposition(held->context.modelid,"tag_reflex",&reflex)
        && (!p || (unsigned)p->i>=MAXSPRITES || !(Gv_GetVarByLabel("gun_firemode",0,p->i,myconnectindex)&16384)))
        return;
    float const unit=std::sqrt(held->basis[0].x*held->basis[0].x+held->basis[0].y*held->basis[0].y
                               +held->basis[0].z*held->basis[0].z/256.f)*64.f;   // Build units per metre
    if (!(unit>0.f)) return;
    auto const world=[&](vec3f_t const &tag, float out[3]) {
        float const local[3]={tag.x-held->pivot.x,tag.y-held->pivot.y,tag.z-held->pivot.z};
        out[0]=float(held->root.x); out[1]=float(held->root.y); out[2]=float(held->root.z);
        for (unsigned k=0;k<3;++k) { out[0]+=held->basis[k].x*local[k]; out[1]+=held->basis[k].y*local[k]; out[2]+=held->basis[k].z*local[k]; }
    };
    float at[3], from[3];
    world(eyepiece,at); world(lens,from);
    // Metric vectors (z up): the scope's axis, and the eyepiece to the head.
    XrVector3f axis={(from[0]-at[0])/unit,(from[1]-at[1])/unit,-(from[2]-at[2])/(16.f*unit)};
    float const length=std::sqrt(dot(axis,axis));
    if (!(length>.005f)) return;
    axis={axis.x/length,axis.y/length,axis.z/length};
    TrackingToBuild const build(body);
    auto const &head=rawInput.headPose;
    auto const d=build.offset({head.position.x-origin.x,head.position.y-origin.y,head.position.z-origin.z});
    XrVector3f const rel={(float(body.pos.x)+d.x-at[0])/unit,(float(body.pos.y)+d.y-at[1])/unit,-(float(body.pos.z)+d.z-at[2])/(16.f*unit)};
    float const behind=-dot(rel,axis);
    XrVector3f const off={rel.x+axis.x*behind,rel.y+axis.y*behind,rel.z+axis.z*behind};
    float const aside=std::sqrt(dot(off,off));
    // Either eye can be at the lens: the head's centre within a cone behind the eyepiece.
    if (!(behind>.01f && behind<.6f && aside<.06f+behind*.3f)) return;
    // The view: from the objective along the scope's own axis (eyepiece to objective). The shot goes to what the
    // reticle's centre is on (G_XRUpdateShotInput), so the scope needs no zero range of its own.
    float const to[3]={axis.x*unit,axis.y*unit,-axis.z*16.f*unit};
    float const flat=std::sqrt(to[0]*to[0]+to[1]*to[1]);
    if (!(flat>1.f)) return;
    scopeView.camera={int32_t(std::lround(from[0])),int32_t(std::lround(from[1])),int32_t(std::lround(from[2]))};
    int16_t sect=held->sector>=0 ? held->sector : body.sector;
    updatesectorz(scopeView.camera.x,scopeView.camera.y,scopeView.camera.z,&sect);
    if (sect<0) { scopeView.camera=body.pos; sect=body.sector; }   // the objective is inside a wall: look from the eye
    if (sect<0) return;
    scopeView.sector=sect;
    float angle=std::atan2(to[1],to[0])*1024.f/Pi;
    if (angle<0.f) angle+=2048.f;
    scopeView.angle=fix16_from_float(angle) & 0x7FFFFFF;
    // A square software view: 160 horizon units per unit of slope.
    scopeView.horizon=fix16_from_float(std::max(-200.f,std::min(400.f,100.f+160.f*(-to[2]/16.f)/flat)));
    // The lens as seen from 12 cm shows 1/magnification of the angle it covers.
    scopeView.range=std::max(512,int32_t(65536.f*(ScopeLensMetres*.5f/.12f)/gameProfile().scopeMagnification));
    scopeView.frame=g_frameCounter;
    scopeView.active=true;
    if (waloff[VRScopeTile] && sprites.size()<MAXSPRITESONSCREEN-1 && sprites.size()<membership.size() && (unsigned)p->i<MAXSPRITES)
    {
        tspritetype lensSprite{};
        // 6 mm out of the eyepiece's rear face towards the eye, so the face never hides it.
        float const out=.006f*unit;
        lensSprite.x=int32_t(std::lround(at[0]-axis.x*out)); lensSprite.y=int32_t(std::lround(at[1]-axis.y*out));
        lensSprite.z=int32_t(std::lround(at[2]+axis.z*out*16.f));
        lensSprite.cstat=128;                    // a disc facing the eye, centred on the eyepiece
        lensSprite.picnum=VRScopeTile;
        lensSprite.xrepeat=lensSprite.yrepeat=1; // 64 pixels = 4.2 cm
        lensSprite.sectnum=held->sector>=0 ? held->sector : body.sector;
        lensSprite.statnum=TSPR_TEMP;
        lensSprite.owner=p->i;
        lensSprite.clipdist=1;
        membership[sprites.size()]=0xff;
        sprites.push_back(lensSprite);
    }
    if (was!=scopeView.active && sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
        LOG_F(INFO,"OpenXR scope: on (eye %.3f m behind the eyepiece, %.3f m off its axis; view from %d,%d,%d ang %.1f horizon %.1f range %d).",
              behind,aside,scopeView.camera.x,scopeView.camera.y,scopeView.camera.z,fix16_to_float(scopeView.angle),
              fix16_to_float(scopeView.horizon),scopeView.range);
}
}

void G_XRScopeView(int smoothRatio)
{
    if (!scopeView.active || g_frameCounter-scopeView.frame>2 || !(g_player[myconnectindex].ps->gm & MODE_GAME)) return;
    static bool made;
    if (!made)
    {
        made=true;
        if (tileCreate(VRScopeTile,ScopeTileSize,ScopeTileSize)) picanm[VRScopeTile].xofs=picanm[VRScopeTile].yofs=0;
    }
    auto const pixels=(uint8_t *)waloff[VRScopeTile];
    if (!pixels || tilesiz[VRScopeTile].x!=ScopeTileSize) return;
    G_RenderViewToTile(VRScopeTile,scopeView.camera,scopeView.angle,scopeView.horizon,scopeView.sector,scopeView.range,smoothRatio);
    // The lens: a disc with a dark rim; the reticle is a fine cross open at the centre, with three range
    // marks below it (tiles are stored in columns).
    int const n=ScopeTileSize;
    float const c=(n-1)*.5f;
    uint8_t const ink=uint8_t(paletteGetClosestColorUpToIndex(0,0,0,254));
    for (int x=0;x<n;++x)
        for (int y=0;y<n;++y)
        {
            float const r=std::sqrt((x-c)*(x-c)+(y-c)*(y-c));
            auto &pixel=pixels[x*n+y];
            if (r>c+.3f) pixel=255;
            else if (r>c-2.f) pixel=ink;
            else if (pixel==255) pixel=ink;      // nothing drawn there (outside the map)
        }
    int const m=n/2;                              // the aim point lies between pixels m-1 and m
    for (int k=4;k<m-3;++k)
    {
        pixels[(m-1-k)*n+m]=pixels[(m+k)*n+m]=ink;                 // left and right arms
        if (k<m-3) pixels[m*n+(m+k)]=ink;                          // the lower post
    }
    for (int k=4;k<10;++k) pixels[m*n+(m-1-k)]=ink;                // a short upper mark
    for (int mark=1;mark<=3;++mark)
        for (int k=-2;k<=2;++k) pixels[(m+k)*n+(m+mark*6)]=ink;    // range marks on the lower post
    tileInvalidate(VRScopeTile,-1,255);
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
    {
        static int reported;
        if (reported++<3)
        {
            int drawn=0, distinct=0; bool seen[256]{};
            for (int i=0;i<n*n;++i) if (pixels[i]!=255 && pixels[i]!=ink) { ++drawn; if (!seen[pixels[i]]) { seen[pixels[i]]=true; ++distinct; } }
            LOG_F(INFO,"OpenXR scope picture: %d of %d lens pixels drawn, %d colours (magnification %.1f).",drawn,n*n,distinct,
                  gameProfile().scopeMagnification);
        }
    }
}

namespace
{
static HandFrame heldModelFrame(WorldModelSample const &model)
{
    HandFrame frame;
    frame.root[0]=float(model.root.x)+model.fraction.x; frame.root[1]=float(model.root.y)+model.fraction.y; frame.root[2]=float(model.root.z)+model.fraction.z;
    float const pivot[3]={model.pivot.x,model.pivot.y,model.pivot.z};
    for (unsigned k=0;k<3;++k)
    {
        frame.root[0]-=model.basis[k].x*pivot[k]; frame.root[1]-=model.basis[k].y*pivot[k]; frame.root[2]-=model.basis[k].z*pivot[k];
        frame.axes[k]={model.basis[k].x*64.f,model.basis[k].y*64.f,model.basis[k].z*64.f};
    }
    return frame;
}

// Pose one hand's segments. Joint sources in priority order: the weapon hold
// pose (fingers wrap the held model's grip), tracked XR_EXT_hand_tracking
// joints, then a controller-button pose in the grip frame.
// Mounted view in recentered tracking space (right, up, back). Coordinates
// match the stem and grips in road.py. Head motion never steers the bike.
static constexpr float BarSpan=.27f, BarLock=.53f;
static constexpr XrVector3f BarHub={0.f,-.37f,-.46f};

static XrVector3f barRotation(XrVector3f v)
{
    float const a=ride.turn*BarLock, c=std::cos(a), s=std::sin(a);
    return {c*v.x-s*v.z,v.y,s*v.x+c*v.z};
}

static XrVector3f barEnd(unsigned side)
{
    auto v=barRotation({side ? BarSpan : -BarSpan,0,0});
    return {BarHub.x+v.x,BarHub.y,BarHub.z+v.z};
}

static bool steerRide(uint32_t *down, float stick, bool blocked)
{
    auto const *p=g_player[myconnectindex].ps;
    if (!FURY || !p || p->curr_weapon!=11 || p->dead_flag || !(p->gm&MODE_GAME)
        || p->newowner>=0 || !recentered || !inputValid() || screenpeek!=myconnectindex)
    {
        ride={};
        return false;
    }
    int const id=hash_find(&h_gamevars,"akira");
    if (id<0 || !Gv_GetVar(id,p->i,myconnectindex))
    {
        ride={};
        return false;
    }
    if (blocked || (p->gm&MODE_MENU) || ud.pause_on)
    {
        ride={};
        return true;
    }
    double const now=meleeNow();
    float const dt=ride.last>0 ? float(std::min(.1,std::max(0.,now-ride.last))) : .016f;
    ride.last=now;
    float demand=0;
    unsigned count=0;
    for (unsigned h=0;h<2;++h)
    {
        auto const &in=rawInput.hands[h];
        bool const held=(down[h]&eduke_xr::ButtonGrip) && in.gripValid && validPose(in.gripPose);
        if (!held || !ride.shown || !G_XRModelsEnabled())
        {
            ride.grab[h]=false;
            continue;
        }
        auto const pos=in.gripPose.position;
        auto const v=rotate(inverseYaw,{pos.x-origin.x,pos.y-origin.y,pos.z-origin.z});
        auto const end=barEnd(h);
        float const dx=v.x-end.x, dy=v.y-end.y, dz=v.z-end.z;
        float const range=ride.grab[h] ? .36f : .18f;
        if (dx*dx+dy*dy+dz*dz>range*range)
        {
            ride.grab[h]=false;
            continue;
        }
        float const side=h ? 1.f : -1.f;
        float const angle=std::atan2(side*(v.z-BarHub.z),std::max(.08f,side*v.x));
        if (!ride.grab[h]) ride.zero[h]=angle-ride.turn*BarLock;
        ride.grab[h]=true;
        down[h]&=~eduke_xr::ButtonGrip;
        demand+=(angle-ride.zero[h])/BarLock;
        ++count;
    }
    if (count) demand/=count;
    float const magnitude=std::max(0.f,(std::fabs(demand)-.07f)/.93f);
    float const target=std::max(-1.f,std::min(1.f,stick+std::copysign(magnitude,demand)));
    ride.turn+=(target-ride.turn)*(1.f-std::exp(-18.f*dt));
    if (std::fabs(ride.turn)<.002f) ride.turn=0;
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_RIDE"))
        LOG_F(INFO,"XR ride: shown=%d grips=%d,%d stick=%.3f turn=%.3f",int(ride.shown),int(ride.grab[0]),int(ride.grab[1]),stick,ride.turn);
    return true;
}

static bool prepareRide(HandSegmentSample *parts, Camera const &body)
{
    auto const *p=g_player[myconnectindex].ps;
    if (!ride.last || !p || p->curr_weapon!=11 || !FURY || !G_XRModelsEnabled() || !overlayEnabled()
        || !recentered || !inputValid() || ud.overhead_on || ud.camerasprite>=0 || p->over_shoulder_on
        || p->dead_flag || p->newowner>=0 || (p->gm&MODE_MENU) || screenpeek!=myconnectindex) return false;
    auto const *rig=handRig();
    if (!rig) return false;
    TrackingToBuild build(body);
    build.tracking=pitchRoll(nativePitch(body.horizon),body.roll);
    auto const d=build.offset(BarHub);
    for (int k=0;k<3;++k)
    {
        int const tile=rig->bikeTile[k];
        if (tile<0 || md_tilehasmodel(tile,0)<0) return false;
        auto &sample=parts[k];
        auto &ctx=sample.context;
        ctx.instance=123+k;
        if (k==2)
        {
            // Quad order matches build_dash in road.py. Read the expansion's
            // smoothed speed and boost reserve once, shared between eyes.
            auto const value=[&](char const *name) {
                int const var=hash_find(&h_gamevars,name);
                return var>=0 ? int(Gv_GetVar(var,p->i,myconnectindex)) : 0;
            };
            auto const light=[&](unsigned q) { ctx.litQuads[q/32]|=1u<<(q%32); };
            light(0);
            int const speed=std::max(0,value("gradual_xvel")/2);
            int const counters[]={speed,sprite[p->i].extra,p->ammo_amount[11]};
            for (int row=0;row<3;++row)
            {
                int number=std::max(0,std::min(999,counters[row]));
                for (int slot=2;slot>=0;--slot,number/=10)
                    if (number || slot==2) light(1+30*row+10*slot+number%10);
            }
            for (int i=0;i<std::min(26,(speed+9)/10);++i) light(91+i);
            int const boosts=value("p_bike_boost_num");
            for (int i=0;i<std::min(3,boosts);++i) light(117+i);
            if (sdlayer_getenv_cached("EDUKE32_XR_TEST_RIDE"))
                LOG_F(INFO,"XR dash: speed=%d HP=%d ammo=%d boosts=%d",speed,counters[1],counters[2],boosts);
        }
        ctx.modelid=md_tilehasmodel(tile,0);
        ctx.skinnum=tile2model[Ptile2tile(tile,0)].skinnum;
        ctx.shade=min<int32_t>(sprite[p->i].shade,24);
        ctx.modelToEye[0]=ctx.modelToEye[5]=ctx.modelToEye[10]=ctx.modelToEye[15]=1.f;
        if (!md3_preflightcontext(&ctx)) return false;
        sample.root={body.pos.x+int32_t(std::lround(d.x)),body.pos.y+int32_t(std::lround(d.y)),body.pos.z+int32_t(std::lround(d.z))};
        sample.sector=body.sector;
        sample.pivot={0,0,0};
        XrVector3f const axes[3]={{0,0,-1},{-1,0,0},{0,1,0}};
        for (int i=0;i<3;++i)
        {
            auto b=build.offset(k==1 ? barRotation(axes[i]) : axes[i]);
            sample.basis[i]={b.x/64.f,b.y/64.f,b.z/64.f};
        }
    }
    return true;
}

static unsigned prepareHandSegments(std::vector<HandSegmentSample> &out, unsigned hand, Camera const &body,
                                    eduke_xr::Runtime *runtime, HandModelSample const *heldModel, int heldTile,
                                    bool support=false)
{
    auto const *rig=handRig();
    auto const p=g_player[myconnectindex].ps;
    auto const &input=rawInput.hands[hand];
    // (a set may hold characters' own hands only, no shared pair)
    if (!rig || (rig->segments[hand].empty() && rig->shellTile[hand]<0 && characterShellTile(*rig,playerCharacter(),hand)<0)
        || !G_XRModelsEnabled() || !overlayEnabled() || !recentered || !inputValid()
        || inputRuntime!=runtime || inputGeneration!=runtime->generation()
        || screenpeek!=myconnectindex || ud.recstat || ud.overhead_on || ud.camerasprite>=0
        || !(p->gm & MODE_GAME) || (p->gm & MODE_MENU) || p->newowner>=0 || p->over_shoulder_on
        || p->dead_flag || unsigned(p->i)>=MAXSPRITES || sprite[p->i].extra<=0
        || unsigned(body.sector)>=unsigned(numsectors)) return 0;
    // (AMC Squad) a character without its own VR hands: none, never another character's.
    if (characterHandsMissing()) return 0;

    TrackingToBuild const build(body);
    XrVector3f const axes[3]={{1,0,0},{0,1,0},{0,0,1}};
    // The controller grip as a pose frame (Build root, Build units per metre).
    auto const gripFrame=[&](XrPosef const &g) {
        HandFrame frame;
        auto const d=build.offset({g.position.x-origin.x,g.position.y-origin.y,g.position.z-origin.z});
        frame.root[0]=float(body.pos.x)+d.x; frame.root[1]=float(body.pos.y)+d.y; frame.root[2]=float(body.pos.z)+d.z;
        for (unsigned axis=0;axis<3;++axis) frame.axes[axis]=build.offset(rotate(g.orientation,axes[axis]));
        return frame;
    };
    HandRoots roots;
    HandBases bases;
    auto fromLocal=[&](unsigned joint,XrPosef const &pose) {
        auto const d=build.offset({pose.position.x-origin.x,pose.position.y-origin.y,pose.position.z-origin.z});
        roots[joint]={body.pos.x+int32_t(std::lround(d.x)),body.pos.y+int32_t(std::lround(d.y)),body.pos.z+int32_t(std::lround(d.z))};
        for (unsigned axis=0;axis<3;++axis)
        {
            auto const b=build.offset(rotate(pose.orientation,axes[axis]));
            bases[joint][axis]={b.x/64.f,b.y/64.f,b.z/64.f};
        }
    };
    char const *source=nullptr;
    HandRigPose const *hold=nullptr;
    // The main hand's hold, or the off hand's support grip on the same model (two-handed).
    if (heldModel && heldTile>=0)
        for (auto const &h:support ? rig->supports : rig->holds)
            if (h.first==heldTile) { hold=rig->pose(hand,h.second.c_str()); break; }
    if (heldModel && !hold && !support && isFatTile(heldTile)) hold=fatHoldPose(*rig,hand);   // a solid pickup
    auto &wire=handWire[hand];
    HandJoints pinch;
    if (ride.shown && ride.grab[hand] && rig->pose(hand,"fist"))
    {
        auto anchor=barEnd(hand);
        auto mount=build;
        mount.tracking=pitchRoll(nativePitch(body.horizon),body.roll);
        auto const d=mount.offset(anchor);
        wire.kind=VRHandFist;
        wire.frame.root[0]=body.pos.x+d.x;
        wire.frame.root[1]=body.pos.y+d.y;
        wire.frame.root[2]=body.pos.z+d.z;
        float const sign=hand ? 1.f : -1.f;
        XrVector3f const gripAxes[3]={{0,sign,0},{0,0,1},{sign,0,0}};
        for (int k=0;k<3;++k) wire.frame.axes[k]=mount.offset(barRotation(gripAxes[k]));
        placeHandJoints(rig->pose(hand,"fist")->joints,false,wire.frame,roots,bases);
        source="handlebar";
    }
    else if (hold && hold->weaponFrame)
    {
        // While this hand's trigger is held the index finger curls (eased over ~80 ms; the trigger
        // action is digital).
        static float pull[2];
        static double last[2];
        double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
        float const step=last[hand]>0. ? float(std::min(now-last[hand],.1)/.08) : 1.f;
        last[hand]=now;
        float const target=!support && (input.buttons & input.activeButtons & eduke_xr::ButtonSelect) ? 1.f : 0.f;
        pull[hand]+=std::max(-step,std::min(step,target-pull[hand]));
        auto joints=hold->joints;
        curlIndexFinger(joints,pull[hand]);
        // Weapon model frame (metres) -> model units -> Build through the held model's own transform.
        wire={support ? VRHandSupport : VRHandHold,pull[hand],heldModelFrame(*heldModel)};
        if (support && xrBow.held)
            for (auto &joint:joints) { joint.position.x+=xrBow.shift[0]-xrBow.draw; joint.position.y+=xrBow.shift[1]; joint.position.z+=xrBow.shift[2]; }
        placeHandJoints(joints,true,wire.frame,roots,bases);
        // Others know the support pose only at the undrawn string: they see this fist where the hand is.
        if (support && xrBow.held && input.gripValid && validPose(input.gripPose)) wire={VRHandFist,0.f,gripFrame(input.gripPose)};
        source=support ? "support" : "hold";
    }
    else if (tipWadShown() && hand==tipWadHand() && input.gripValid && validPose(input.gripPose)
             && pinchPose(pinch,rig->pose(hand,"relaxed"),rig->pose(hand,"fist")))
    {
        // Holding out the tip wad: pinched between thumb and fingers, whatever the tracked fingers do.
        wire={VRHandRelaxed,0.f,gripFrame(input.gripPose)};
        placeHandJoints(pinch,false,wire.frame,roots,bases);
        source="pinch";
    }
    else if (input.jointsValid && handFistMode[hand]!=2 && sdlayer_xr_option("EDUKE32_XR_FINGER_TRACKING") && !Bstrcmp(sdlayer_xr_option("EDUKE32_XR_FINGER_TRACKING"),"1"))
    {
        for (unsigned joint=0;joint<eduke_xr::HandInput::JointCount;++joint) fromLocal(joint,input.joints[joint]);
        // Others see tracked fingers as the relaxed pose on the grip.
        if (input.gripValid && validPose(input.gripPose)) wire={VRHandRelaxed,0.f,gripFrame(input.gripPose)};
        source="tracked";
    }
    else
    {
        if (!input.gripValid || !validPose(input.gripPose)) return 0;
        uint32_t const buttons=input.buttons & input.activeButtons;
        bool const trigger=buttons & eduke_xr::ButtonSelect, grip=buttons & eduke_xr::ButtonGrip;
        char const *name=grip && trigger ? "fist" : grip ? "point" : trigger ? "trigger" : "relaxed";
        // A hand holding the shield keeps its fist round the handle; the bare-hand weapon is a fist too, except while
        // the grip alone is held (the hand points at the game's menus and panels as always).
        if (handFistMode[hand]==2 || (handFistMode[hand]==1 && !(grip && !trigger))) name="fist";
        auto const *pose=handFistMode[hand]==2 ? rig->pose(hand,"shield") : nullptr;
        if (!pose) pose=rig->pose(hand,name);
        if (!pose) { pose=rig->pose(hand,"relaxed"); name="relaxed"; }
        if (!pose || pose->weaponFrame) return 0;
        wire={uint8_t(!Bstrcmp(name,"fist") ? VRHandFist : !Bstrcmp(name,"point") ? VRHandPoint
                      : !Bstrcmp(name,"trigger") ? VRHandTrigger : VRHandRelaxed),0.f,gripFrame(input.gripPose)};
        placeHandJoints(pose->joints,false,wire.frame,roots,bases);
        source=name;
    }
    unsigned count=0;
    handJoints[hand].valid=true;
    handJoints[hand].roots=roots;
    handJoints[hand].bases=bases;
    // A full body with its own hands draws them itself (AA's other characters keep floating hands).
    if (fullBodyFrame && rig->ik.hands && playerCharacter()==0)
    {
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HANDS"))
        {
            static std::string last[2];
            if (last[hand]!=source)
                LOG_F(INFO,"OpenXR body's own hand: hand=%u source=%s buttons=0x%x.",hand,source,
                      unsigned(input.buttons & input.activeButtons));
            last[hand]=source;
        }
        return 1;
    }
    // One continuous skinned shell (one draw) when the rig has it; segments otherwise. With the
    // full IK body the wrist-cut variant (no forearm) meets the body's own forearm.
    bool const wristCut=fullBodyFrame && rig->wristShellTile[hand]>=0 && md_tilehasmodel(rig->wristShellTile[hand],0)>=0;
    int const character=playerCharacter();
    bool const ownHands=characterShellTile(*rig,character,hand)>=0;
    if (ownHands && sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
    {
        static std::string lastLook[2];
        auto const look=characterLook(*rig,character,hand);
        std::string const now=look ? look->name : "base";
        if (now!=lastLook[hand]) LOG_F(INFO,"OpenXR character look: hand=%u %s=%d hands=%s.",hand,rig->charVar.c_str(),character,now.c_str());
        lastLook[hand]=now;
    }
    int const shellTile=ownHands ? characterShellTile(*rig,character,hand) : wristCut ? rig->wristShellTile[hand] : rig->shellTile[hand];
    {
        static std::vector<vec3f_t> deformed[2];
        auto const &skin=ownHands ? characterShell(*rig,character,hand) : wristCut ? rig->wristShell[hand] : rig->shell[hand];
        HandSegmentSample sample;
        if (skinHandShell(sample,deformed[hand],skin,shellTile,roots,bases,min<int32_t>(sprite[p->i].shade,24),16+hand*32,body.sector))
        {
            out.push_back(sample);
            if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HANDS"))
            {
                static std::string last[2];
                if (last[hand]!=source)
                    LOG_F(INFO,"OpenXR shell hand: hand=%u source=%s vertices=%zu.",hand,source,deformed[hand].size());
                last[hand]=source;
            }
            return 1;
        }
    }
    for (auto const &segment:rig->segments[hand])
    {
        int const modelid=md_tilehasmodel(segment.tile,0);
        if (modelid<0) continue;
        HandSegmentSample sample;
        sample.context.instance=16+hand*32+count;
        sample.context.modelid=modelid;
        sample.context.skinnum=tile2model[Ptile2tile(segment.tile,0)].skinnum;
        sample.context.shade=min<int32_t>(sprite[p->i].shade,24);
        sample.context.cframe=sample.context.nframe=0;
        sample.context.modelToEye[0]=sample.context.modelToEye[5]=sample.context.modelToEye[10]=sample.context.modelToEye[15]=1.f;
        if (!md3_preflightcontext(&sample.context)) continue;
        sample.root=roots[segment.joint];
        sample.pivot={0,0,0};
        for (unsigned axis=0;axis<3;++axis) sample.basis[axis]=bases[segment.joint][axis];
        sample.sector=body.sector;
        updatesector(sample.root.x,sample.root.y,&sample.sector);
        if (sample.sector<0) sample.sector=body.sector;
        out.push_back(sample);
        ++count;
    }
    if (count && sdlayer_getenv_cached("EDUKE32_XR_TEST_HANDS"))
    {
        static std::string last[2];
        if (last[hand]!=source)
            LOG_F(INFO,"OpenXR segmented hand: hand=%u source=%s segments=%u.",hand,source,count);
        last[hand]=source;
    }
    return count;
}

// Weapon wheel models: each slot's held-weapon MD3 scaled to a common size on a ring in front of the
// hand (open-time direction), muzzle to the right in a 3/4 view. Hovered: larger, brighter, spinning;
// unavailable: smaller and dark. Same explicit model path as the held weapon and hands.
// Wheel geometry shared by the 3D parts and the 2D icon panel (tracking space, metres).
static XrVector3f wheelCentre(Wheel const &w, float frac)
{
    // Raised above the aim line so the held weapon sits below the ring instead of across it.
    static float const testDistance=[]() { auto v=sdlayer_getenv_cached("EDUKE32_XR_TEST_WHEEL_DISTANCE"); return v ? float(std::atof(v)) : .36f; }();
    return {w.centre.x+w.forward.x*testDistance*frac+w.faceUp.x*.18f*frac,
            w.centre.y+w.forward.y*testDistance*frac+w.faceUp.y*.18f*frac,
            w.centre.z+w.forward.z*testDistance*frac+w.faceUp.z*.18f*frac};
}
static float wheelRadius(Wheel const &w, float frac) { return (w.gadgets ? .14f : .17f)*frac; }
static float wheelOpenFraction(Wheel const &w)
{
    double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
    return float(std::min(1.0,(now-w.openedAt)/.1));
}

constexpr int VRWheelBubbleTile=XRTile(30061), VRWheelBubbleLitTile=XRTile(30062), VRWheelPointerTile=XRTile(30063), VRWheelBeamTile=XRTile(30064);

static unsigned prepareWheel(Wheel const &w, std::vector<HandSegmentSample> &out, Camera const &body, eduke_xr::Runtime *runtime)
{
    auto const p=g_player[myconnectindex].ps;
    if (!w.open || !w.count || !G_XRModelsEnabled() || !overlayEnabled() || !recentered || !inputValid()
        || inputRuntime!=runtime || inputGeneration!=runtime->generation() || unsigned(body.sector)>=unsigned(numsectors))
    {
        if (w.open && wheelLog())
            LOG_F(INFO,"OpenXR wheel: no models usemodels=%d overlay=%d recentered=%d input=%d runtime=%d.",usemodels,
                  overlayEnabled(),recentered,inputValid(),inputRuntime==runtime);
        return 0;
    }
    double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
    float const frac=w.displayFraction=wheelOpenFraction(w);
    auto const tracking=multiply(pitchRoll(nativePitch(body.horizon),body.roll),inverseYaw);
    float const yaw=fix16_to_float(body.angle)*Pi/1024.f, co=std::cos(yaw), si=std::sin(yaw);
    auto const toBuild=[&](XrVector3f v) {
        return XrVector3f{(-v.z*co-v.x*si)*UnitsPerMetre,(-v.z*si+v.x*co)*UnitsPerMetre,-v.y*ZUnitsPerMetre};
    };
    auto const add=[](XrVector3f a, XrVector3f b, float k) { return XrVector3f{a.x+b.x*k,a.y+b.y*k,a.z+b.z*k}; };
    auto const cross=[](XrVector3f a, XrVector3f b) { return XrVector3f{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; };
    XrVector3f const centre=wheelCentre(w,frac);
    float const radius=wheelRadius(w,frac);
    int const instanceBase=w.gadgets ? 144 : 128;
    unsigned count=0;
    // One MD3 at a tracking-space position with axes (unit vectors) scaled to Build per model unit.
    auto const place=[&](int tile, int instance, int shade, XrVector3f position, XrVector3f const (&axes)[3], float scale,
                         vec3f_t pivot) {
        int const modelid=md_tilehasmodel(tile,0);
        if (modelid<0) return false;
        HandSegmentSample sample;
        sample.context.instance=instance;
        sample.context.modelid=modelid;
        sample.context.skinnum=tile2model[Ptile2tile(tile,0)].skinnum;
        sample.context.shade=shade;
        sample.context.cframe=sample.context.nframe=0;
        sample.context.modelToEye[0]=sample.context.modelToEye[5]=sample.context.modelToEye[10]=sample.context.modelToEye[15]=1.f;
        if (!md3_preflightcontext(&sample.context)) return false;
        auto const d=toBuild(rotate(tracking,{position.x-origin.x,position.y-origin.y,position.z-origin.z}));
        sample.root={body.pos.x+int32_t(std::lround(d.x)),body.pos.y+int32_t(std::lround(d.y)),body.pos.z+int32_t(std::lround(d.z))};
        sample.pivot=pivot;
        for (unsigned axis=0;axis<3;++axis)
        {
            auto const b=toBuild(rotate(tracking,axes[axis]));
            sample.basis[axis]={b.x*scale,b.y*scale,b.z*scale};
        }
        sample.sector=body.sector;
        updatesector(sample.root.x,sample.root.y,&sample.sector);
        if (sample.sector<0) sample.sector=body.sector;
        out.push_back(sample);
        ++count;
        return true;
    };
    XrVector3f const faceAxes[3]={w.faceBack,w.faceRight,w.faceUp};   // bubble disc faces +X
    bool const weaponModels=!w.gadgets && wheelUses3D();
    for (unsigned slot=0;slot<w.count;++slot)
    {
        bool const selectable=slotSelectable(w,p,int(slot)), hovered=int(slot)==w.hovered;
        float const angle=2*Pi*slot/w.count;
        XrVector3f const position=add(add(centre,w.faceRight,radius*std::sin(angle)),w.faceUp,radius*std::cos(angle));
        if (!weaponModels) continue;  // flat icons and their discs share one overlay
        // Bubble behind the slot: lit and larger when hovered, dark when unavailable.
        float const bubble=(w.gadgets ? .055f : .046f)*(hovered ? 1.2f : 1.f)*frac;
        place(hovered ? VRWheelBubbleLitTile : VRWheelBubbleTile,instanceBase+int(slot),hovered ? -16 : selectable ? 0 : 26,
              add(position,w.faceBack,-.035f),faceAxes,bubble/32.f,{0,0,0});
        int const weapon=itemWeapon(w.slots[slot]);
        int const tile=wheelModelTile(p,weapon);
        int const modelid=md_tilehasmodel(tile,0);
        vec3f_t lo, hi;
        if (modelid<0 || !md3_getframebounds(modelid,0,&lo,&hi)) continue;
        lo={lo.x/64.f,lo.y/64.f,lo.z/64.f}; hi={hi.x/64.f,hi.y/64.f,hi.z/64.f};   // raw vertex units -> model units
        float const size=std::max({hi.x-lo.x,hi.y-lo.y,hi.z-lo.z,1.f});
        static float const testScale=[]() { auto v=sdlayer_getenv_cached("EDUKE32_XR_TEST_WHEEL_SCALE"); return v ? float(std::atof(v)) : 1.f; }();
        // Long guns display longer than pistols so they don't shrink to slivers (real length in metres).
        float const length=size/64.f;
        float const shown=std::min(.20f,std::max(.11f,.11f+.11f*(length-.25f)));
        // Keep neighbouring 3D previews apart on full wheels (notably World Tour).
        float const spacing=w.count>1 ? 2.f*radius*std::sin(Pi/w.count) : .22f*frac;
        float const metres=std::min(shown*(hovered ? 1.25f : selectable ? 1.f : .75f)*frac,
                                     spacing*(hovered ? 1.04f : .85f))*testScale;
        // Muzzle to the right, turned 30 degrees away (3/4 view); the hovered weapon spins.
        float const turn=-30.f*Pi/180.f+(hovered ? float(std::fmod(now-w.openedAt,4.0))*Pi*.5f : 0.f);
        XrVector3f const xAxis=add(XrVector3f{w.faceRight.x*std::cos(turn),w.faceRight.y*std::cos(turn),w.faceRight.z*std::cos(turn)},
                                   w.faceBack,-std::sin(turn));
        XrVector3f const zAxis=w.faceUp, yAxis=cross(xAxis,zAxis);
        XrVector3f const axes[3]={xAxis,yAxis,zAxis};
        // A rotating preview must stay in front of the disc, including at 90 degrees.
        auto const preview=add(position,w.faceBack,std::max(0.f,.5f*metres-.028f));
        place(tile,96+int(slot),hovered ? -24 : selectable ? -8 : 24,preview,axes,metres/size,
              {(lo.x+hi.x)*.5f,(lo.y+hi.y)*.5f,(lo.z+hi.z)*.5f});
    }
    // Pointer bead on the ring plane and the beam to it from the hand.
    XrVector3f const bead=add(add(add(centre,w.faceRight,radius*w.pointerX),w.faceUp,radius*w.pointerY),w.faceBack,.01f);
    place(VRWheelPointerTile,160+int(w.gadgets),-32,bead,faceAxes,.011f/32.f,{0,0,0});
    auto const &aim=rawInput.hands[w.hand].aimPose;
    if (rawInput.hands[w.hand].aimValid && validPose(aim))
    {
        XrVector3f const d={bead.x-aim.position.x,bead.y-aim.position.y,bead.z-aim.position.z};
        float const length=std::sqrt(dot(d,d));
        if (length>.02f)
        {
            XrVector3f const f={d.x/length,d.y/length,d.z/length};
            XrVector3f side=std::fabs(f.y)<.95f ? cross(f,XrVector3f{0,1,0}) : XrVector3f{1,0,0};
            float const sl=std::sqrt(dot(side,side));
            side={side.x/sl,side.y/sl,side.z/sl};
            XrVector3f const up=cross(side,f);
            XrVector3f const axes[3]={f,side,up};
            // The beam MD3 is 64 units long: stretch X to the distance, keep its thickness.
            int const modelid=md_tilehasmodel(VRWheelBeamTile,0);
            if (modelid>=0 && place(VRWheelBeamTile,162+int(w.gadgets),-32,aim.position,axes,1.f/64.f,{0,0,0}))
            {
                auto &beam=out.back();
                beam.basis[0]={beam.basis[0].x*length,beam.basis[0].y*length,beam.basis[0].z*length};
            }
        }
    }
    if (wheelLog())
    {
        static double lastLog;
        if (now-lastLog>1.0)
        {
            lastLog=now;
            LOG_F(INFO,"OpenXR %s wheel: parts=%u slots=%u pointer=%.2f,%.2f.",w.gadgets ? "gadget" : "weapon",count,w.count,w.pointerX,w.pointerY);
        }
    }
    return count;
}

// Aiming laser (vr_laser): the vr_laser MD3 (1 m along +X) stretched from the shot origin (the held
// model's muzzle, else the resolved hand origin) to where the native aim ray hits.
// Akimbo: the off hand's gun's ray from the synced sample (its muzzle when it has a model, else the controller),
// resolved against walls like its shots.
static bool akimboOffRay(vec3_t &start, int16_t &sector, bool &clamped, vec3_t &ray)
{
    auto const &visual=crosshairViews.offWeapon;
    if (visual.selected && visual.valid)
    {
        start=visual.root; sector=visual.sector; clamped=visual.clamped;
        ray={visual.ray.direction[0],visual.ray.direction[1],visual.ray.direction[2]*16};
        return true;
    }
    if (!akimboActive()) return false;
    auto const shot=G_VRGetShotSample(myconnectindex);
    auto const &a=shot.akimbo;
    if (!(a.flags & VRAkimboOffValid)) return false;
    auto const p=g_player[myconnectindex].ps;
    vec3_t const desired={p->pos.x+a.offset[0],p->pos.y+a.offset[1],p->pos.z+p->pyoff+a.offset[2]};
    if (!G_VRResolveShot(myconnectindex,start,sector,clamped,&desired)) return false;
    ray={a.direction[0],a.direction[1],a.direction[2]*16};
    return true;
}

static bool prepareLaser(HandSegmentSample &sample, Camera const &body, eduke_xr::Runtime *runtime, bool offHand=false)
{
    auto const p=g_player[myconnectindex].ps;
    int const modelid=md_tilehasmodel(VRLaserTile,0);
    if (!vr_laser || modelid<0 || wheel.open || aimHand()<0 || !handShotsRequested() || !localAimCamera() || !aimPoseUsable()
        || !recentered || !inputValid() || inputRuntime!=runtime || inputGeneration!=runtime->generation()
        || screenpeek!=myconnectindex || ud.recstat || ud.overhead_on || ud.camerasprite>=0
        || !(p->gm & MODE_GAME) || (p->gm & MODE_MENU) || p->newowner>=0 || p->over_shoulder_on || p->dead_flag
        || unsigned(p->i)>=MAXSPRITES || sprite[p->i].extra<=0 || unsigned(body.sector)>=unsigned(numsectors)) return false;
    vec3_t start; int16_t sector; bool clamped=false; vec3_t ray;
    auto const &visual=crosshairViews.weapon;
    if (offHand)
    {
        if (!akimboOffRay(start,sector,clamped,ray)) return false;
    }
    else if (visual.selected && visual.valid)
    {
        start=visual.root; sector=visual.sector;
        ray={visual.ray.direction[0],visual.ray.direction[1],visual.ray.direction[2]*16};
    }
    else
    {
        if (!G_VRHandShotFeature(myconnectindex) || !G_VRShotValid(myconnectindex)) return false;
        start={p->pos.x,p->pos.y,int32_t(p->pos.z+p->pyoff)}; sector=p->cursectnum;
        if (!G_VRResolveShot(myconnectindex,start,sector,clamped)) return false;
        auto const shot=G_VRGetShotInput(myconnectindex);
        ray={shot.direction[0],shot.direction[1],shot.direction[2]*16};
    }
    if (unsigned(sector)>=unsigned(numsectors)) return false;
    hitdata_t hit{}; hit.sect=-1;
    {
        auto &owner=sprite[p->i]; auto const cstat=owner.cstat;
        owner.cstat &= ~(CSTAT_SPRITE_BLOCK|CSTAT_SPRITE_BLOCK_HITSCAN);
        hitscan(&start,sector,ray.x,ray.y,ray.z,&hit,CLIPMASK1);
        owner.cstat=cstat;
    }
    if (hit.sect<0) return false;
    // Metres between the origin and the hit (Build z is 16x finer).
    XrVector3f const d={float(hit.x-start.x)/UnitsPerMetre,float(hit.y-start.y)/UnitsPerMetre,float(hit.z-start.z)/ZUnitsPerMetre};
    float const length=std::sqrt(dot(d,d));
    if (!(length>.02f)) return false;
    XrVector3f const f={d.x/length,d.y/length,d.z/length};
    XrVector3f side=std::fabs(f.z)<.95f ? XrVector3f{-f.y,f.x,0.f} : XrVector3f{1.f,0.f,0.f};
    float const sl=std::sqrt(dot(side,side));
    side={side.x/sl,side.y/sl,side.z/sl};
    XrVector3f const up={f.y*side.z-f.z*side.y,f.z*side.x-f.x*side.z,f.x*side.y-f.y*side.x};
    auto const build=[](XrVector3f m, float k) { return XrVector3f{m.x*UnitsPerMetre*k,m.y*UnitsPerMetre*k,m.z*ZUnitsPerMetre*k}; };
    sample.context.instance=offHand ? 125 : 120;
    sample.context.modelid=modelid;
    sample.context.skinnum=tile2model[Ptile2tile(VRLaserTile,0)].skinnum;
    sample.context.shade=-32;
    sample.context.cframe=sample.context.nframe=0;
    sample.context.modelToEye[0]=sample.context.modelToEye[5]=sample.context.modelToEye[10]=sample.context.modelToEye[15]=1.f;
    if (!md3_preflightcontext(&sample.context)) return false;
    sample.root=start;
    sample.pivot={0,0,0};
    sample.basis[0]=build(f,length/64.f);          // 64 model units = the whole beam
    sample.basis[1]=build(side,1.f/64.f);
    sample.basis[2]=build(up,1.f/64.f);
    sample.sector=sector;
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
    {
        static int logged;
        if (logged++%120==0) LOG_F(INFO,"OpenXR laser: length=%.2fm origin=%s.",length,visual.selected && visual.valid ? "muzzle" : "hand");
    }
    return true;
}

static int bootModelTile()
{
    if (otherGame())
        if (auto const rig=handRig())
        {
            int const character=playerCharacter();
            if (character>=0 && character<HandRig::MaxCharacters && rig->charBootTile[character]>=0
                && md_tilehasmodel(rig->charBootTile[character],0)>=0)
                return rig->charBootTile[character];
        }
    return XRBootModelTile;
}

// The mighty foot (quick kick or KNEE_WEAPON): Duke's boot swings out from under the body toward
// where the head looks, the sole facing forward at full extension. Presentation only; the kick
// itself is the native one (aimed with the head direction of the shot sample).
static bool prepareKickBoot(HandSegmentSample &sample, Camera const &body, eduke_xr::Runtime *runtime)
{
    auto const p=g_player[myconnectindex].ps;
    static double started=-1.;
    static int lastCounter=-1;
    if (!bootModelAvailable() || !overlayEnabled() || !recentered || !inputValid() || inputRuntime!=runtime
        || inputGeneration!=runtime->generation() || !rawInput.headValid || !validPose(rawInput.headPose)
        || screenpeek!=myconnectindex || ud.recstat || ud.overhead_on || ud.camerasprite>=0
        || !(p->gm & MODE_GAME) || (p->gm & MODE_MENU) || p->newowner>=0 || p->over_shoulder_on || p->dead_flag
        || unsigned(p->i)>=MAXSPRITES || sprite[p->i].extra<=0 || unsigned(body.sector)>=unsigned(numsectors))
    { lastCounter=-1; return false; }
    int const counter=p->quick_kick>0 ? 14-p->quick_kick
        : footWeapon(p->curr_weapon) && p->kickback_pic>0 && !meleeHandSlot() ? std::min<int>(p->kickback_pic,14) : -1;
    double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
    if (counter>=0 && (lastCounter<0 || counter<lastCounter)) started=now-counter/30.;
    lastCounter=counter;
    // Test hook EDUKE32_XR_TEST_KICK_HOLD=SECONDS: the boot stays at full extension that long after a kick starts (a
    // slow software lab draws too few frames of a 0.47 s kick to capture one).
    static double const hold=sdlayer_getenv_cached("EDUKE32_XR_TEST_KICK_HOLD") ? std::atof(sdlayer_getenv_cached("EDUKE32_XR_TEST_KICK_HOLD")) : 0.;
    bool const held=hold>0. && started>=0. && now-started<hold;
    if ((counter<0 && !held) || started<0.) return false;
    float const t=held ? .5f : float(std::min(1.,(now-started)/(14./30.)));
    float const extend=std::sin(Pi*t);
    if (extend<=.02f) return false;

    auto const tracking=multiply(pitchRoll(nativePitch(body.horizon),body.roll),inverseYaw);
    float const yaw=fix16_to_float(body.angle)*Pi/1024.f, co=std::cos(yaw), si=std::sin(yaw);
    auto const toBuild=[&](XrVector3f v) {
        v=rotate(tracking,v);
        return XrVector3f{(-v.z*co-v.x*si)*UnitsPerMetre,(-v.z*si+v.x*co)*UnitsPerMetre,-v.y*ZUnitsPerMetre};
    };
    // Head yaw and pitch in tracking space; the kick rises with the gaze (15 degrees above it,
    // -10..+50), high enough to be seen in front of you like the native foot.
    auto const look=rotate(rawInput.headPose.orientation,{0,0,-1});
    float const horizontal=std::hypot(look.x,look.z);
    if (horizontal<1e-3f) return false;
    XrVector3f const forward={look.x/horizontal,0.f,look.z/horizontal};
    XrVector3f const side={-forward.z,0.f,forward.x};               // to the right
    float const gaze=std::max(-10.f*Pi/180.f,std::min(50.f*Pi/180.f,std::atan2(look.y,horizontal)+15.f*Pi/180.f));
    // Leg from the hip: hanging (-80 degrees) to the kick elevation and back.
    float const elevation=-80.f*Pi/180.f+(gaze+80.f*Pi/180.f)*extend;
    XrVector3f const leg={forward.x*std::cos(elevation),std::sin(elevation),forward.z*std::cos(elevation)};
    auto const &head=rawInput.headPose.position;
    XrVector3f const hip={head.x+side.x*.10f,head.y-.75f,head.z+side.z*.10f};
    XrVector3f const ankle={hip.x+leg.x*.85f,hip.y+leg.y*.85f,hip.z+leg.z*.85f};
    // Boot axes (model +X toe, +Y left, +Z up the shin): the toe is the leg turned 90 degrees up.
    XrVector3f const toe={forward.x*std::cos(elevation+Pi/2),std::sin(elevation+Pi/2),forward.z*std::cos(elevation+Pi/2)};
    XrVector3f const shin={-leg.x,-leg.y,-leg.z};
    XrVector3f const left=cross(shin,toe);
    int const bootTile=bootModelTile();
    int const modelid=md_tilehasmodel(bootTile,0);
    sample.context.instance=122;
    sample.context.modelid=modelid;
    sample.context.skinnum=tile2model[Ptile2tile(bootTile,0)].skinnum;
    sample.context.shade=min<int32_t>(sprite[p->i].shade,24);
    sample.context.cframe=sample.context.nframe=0;
    sample.context.modelToEye[0]=sample.context.modelToEye[5]=sample.context.modelToEye[10]=sample.context.modelToEye[15]=1.f;
    if (!md3_preflightcontext(&sample.context)) return false;
    auto const d=toBuild({ankle.x-origin.x,ankle.y-origin.y,ankle.z-origin.z});
    sample.root={body.pos.x+int32_t(std::lround(d.x)),body.pos.y+int32_t(std::lround(d.y)),body.pos.z+int32_t(std::lround(d.z))};
    sample.sector=body.sector;
    sample.pivot={0,0,0};
    XrVector3f const axes[3]={toe,left,shin};
    for (unsigned axis=0;axis<3;++axis)
    {
        auto const b=toBuild(axes[axis]);
        sample.basis[axis]={b.x/64.f,b.y/64.f,b.z/64.f};
    }
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
    {
        static int logged;
        if (logged++%30==0) LOG_F(INFO,"OpenXR kick boot: t=%.2f extend=%.2f counter=%d.",t,extend,counter);
    }
    return true;
}

// The worn shield (profile `shield`, the rig's `shieldmodel`): on its hand's grip, its face out of the back of the hand
// (model +X forward along the fist, +Y the face, +Z up for the left hand; on a right hand it is turned over about the
// fist so the model is never mirrored). Also notes where its face looks in Build angles for the game's blocking actor.
static bool prepareShieldModel(HandSegmentSample &sample, Camera const &body, eduke_xr::Runtime *runtime)
{
    auto const p=g_player[myconnectindex].ps;
    auto const rig=handRig();
    int const hand=shieldHand();
    if (!rig || rig->shieldTile<0 || !G_XRModelsEnabled() || md_tilehasmodel(rig->shieldTile,0)<0 || !shieldHolds()
        || !overlayEnabled() || !recentered || !inputValid() || inputRuntime!=runtime || inputGeneration!=runtime->generation()
        || unsigned(hand)>=2 || !rawInput.hands[hand].gripValid || !validPose(rawInput.hands[hand].gripPose)
        || screenpeek!=myconnectindex || ud.recstat || ud.overhead_on || ud.camerasprite>=0 || wheel.open
        || !(p->gm & MODE_GAME) || (p->gm & MODE_MENU) || p->newowner>=0 || p->over_shoulder_on || p->dead_flag
        || unsigned(p->i)>=MAXSPRITES || sprite[p->i].extra<=0 || unsigned(body.sector)>=unsigned(numsectors))
        return false;
    auto const tracking=multiply(pitchRoll(nativePitch(body.horizon),body.roll),inverseYaw);
    float const yaw=fix16_to_float(body.angle)*Pi/1024.f, co=std::cos(yaw), si=std::sin(yaw);
    auto const toBuild=[&](XrVector3f v) {
        v=rotate(tracking,v);
        return XrVector3f{(-v.z*co-v.x*si)*UnitsPerMetre,(-v.z*si+v.x*co)*UnitsPerMetre,-v.y*ZUnitsPerMetre};
    };
    // The rig's hand in grip space (its poses): the forearm runs to +Y (the wrist), the fist's tube along Z (little finger
    // +Z to thumb -Z), the palm faces +X on the left hand. The shield lies along the forearm: model +X forward = -Y, its
    // face out of the back of the hand, model +Z along the tube to the thumb on the left hand (turned over on the right).
    auto const &grip=rawInput.hands[hand].gripPose;
    XrVector3f const forward=rotate(grip.orientation,{0,-1,0});
    XrVector3f const face=shieldFace(hand);
    XrVector3f const up=rotate(grip.orientation,{0.f,0.f,hand==0 ? -1.f : 1.f});
    int const modelid=md_tilehasmodel(rig->shieldTile,0);
    // Use the mod's accepted guard state, including button blocking and
    // interruptions. Only fall back to the gesture when no state is exposed.
    int const state=gameProfile().shield.stateVar;
    bool const blocking=state>=0 ? Gv_GetVar(state,p->i,myconnectindex)>0 : xrShield.guard;
    sample.context.guardGlow=blocking ? .62f+.08f*std::sin(float(std::fmod(meleeNow(),2.0))*Pi) : 0.f;
    sample.context.instance=126;
    sample.context.modelid=modelid;
    sample.context.skinnum=tile2model[Ptile2tile(rig->shieldTile,0)].skinnum;
    sample.context.shade=min<int32_t>(sprite[p->i].shade,24);
    sample.context.cframe=sample.context.nframe=0;
    sample.context.modelToEye[0]=sample.context.modelToEye[5]=sample.context.modelToEye[10]=sample.context.modelToEye[15]=1.f;
    if (!md3_preflightcontext(&sample.context)) return false;
    auto const d=toBuild({grip.position.x-origin.x,grip.position.y-origin.y,grip.position.z-origin.z});
    sample.root={body.pos.x+int32_t(std::lround(d.x)),body.pos.y+int32_t(std::lround(d.y)),body.pos.z+int32_t(std::lround(d.z))};
    sample.sector=body.sector;
    sample.pivot={0,0,0};
    XrVector3f const axes[3]={forward,face,up};
    for (unsigned axis=0;axis<3;++axis)
    {
        auto const b=toBuild(axes[axis]);
        sample.basis[axis]={b.x/64.f,b.y/64.f,b.z/64.f};
    }
    auto const faceBuild=toBuild(face);
    if (std::hypot(faceBuild.x,faceBuild.y)>1.f)
    {
        xrShield.buildAngle=int16_t(int(std::lround(std::atan2(faceBuild.y,faceBuild.x)*1024./Pi))&2047);
        xrShield.angleValid=true; xrShield.angleFrame=g_frameCounter;
    }
    xrShield.shownFrame=g_frameCounter;
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
    {
        static int logged;
        if (logged++%60==0) LOG_F(INFO,"OpenXR shield model: hand=%d tile=%d face angle=%d.",hand,rig->shieldTile,int(xrShield.buildAngle));
    }
    return true;
}

} // namespace

// Screen rectangle covered by the native 2D sprites of the current overlay segment.
struct SpriteBounds
{
    float x0=FLT_MAX, y0=FLT_MAX, x1=-FLT_MAX, y1=-FLT_MAX;
    bool empty() const { return x1<=x0 || y1<=y0; }
    void add(float ax0,float ay0,float ax1,float ay1) { x0=std::min(x0,ax0); y0=std::min(y0,ay0); x1=std::max(x1,ax1); y1=std::max(y1,ay1); }
    // Overlay texture coordinates (v up) of the rectangle, clamped to the screen.
    void uv(float *rect) const
    {
        rect[0]=std::max(0.f,x0/xdim); rect[2]=std::min(1.f,x1/xdim);
        rect[1]=std::max(0.f,1.f-y1/ydim); rect[3]=std::min(1.f,1.f-y0/ydim);
    }
};
static bool flushHeadPanel()
{
    if (!rawInput.headValid || !validPose(rawInput.headPose)) return false;
    auto const panel=menuRuntime->anchoredScreen(rawInput.headPose);
    std::string error;
    if (!menuRuntime->flushMenuOverlay(panel,eduke_xr::PanelHalfWidth,eduke_xr::PanelHalfWidth*float(ydim)/xdim,
                                       rawInput.headValid && validPose(rawInput.headPose),error))
    { G_XRCancelMenuPresentation(); sdlayer_xr_disableWorld(error.c_str()); return false; }
    return true;
}
static XrQuaternionf quatFromAxes(XrVector3f x, XrVector3f y, XrVector3f z)
{
    float const trace=x.x+y.y+z.z;
    XrQuaternionf q;
    if (trace>0.f)
    {
        float const s=std::sqrt(trace+1.f)*2.f;
        q={(y.z-z.y)/s,(z.x-x.z)/s,(x.y-y.x)/s,.25f*s};
    }
    else if (x.x>y.y && x.x>z.z)
    {
        float const s=std::sqrt(1.f+x.x-y.y-z.z)*2.f;
        q={.25f*s,(y.x+x.y)/s,(z.x+x.z)/s,(y.z-z.y)/s};
    }
    else if (y.y>z.z)
    {
        float const s=std::sqrt(1.f+y.y-x.x-z.z)*2.f;
        q={(y.x+x.y)/s,.25f*s,(z.y+y.z)/s,(z.x-x.z)/s};
    }
    else
    {
        float const s=std::sqrt(1.f+z.z-x.x-y.y)*2.f;
        q={(z.x+x.z)/s,(z.y+y.z)/s,.25f*s,(x.y-y.x)/s};
    }
    return q;
}

// True full body (vr_fullbody, on by default when the pack has vr_duke_ik): Duke's skinned body under
// the headset. Facing follows the head with a 45 degree deadzone (and lines up while moving), the
// spine leans and the pelvis drops toward the head (crouching bends the legs), the arms reach the
// tracked wrists by two-bone IK (the articulated hand shells attach there), the legs walk with a
// stride cycle and the right leg performs the mighty foot. The head is hidden in first person and
// shown in mirrors; the body's own hands are always replaced by the hand shells.
static XrQuaternionf ikConj(XrQuaternionf q) { return {-q.x,-q.y,-q.z,q.w}; }
static XrQuaternionf ikNormalize(XrQuaternionf q)
{
    float const l=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);
    return l>1e-8f ? XrQuaternionf{q.x/l,q.y/l,q.z/l,q.w/l} : XrQuaternionf{0,0,0,1};
}
// Shortest rotation taking direction a onto direction b.
static XrQuaternionf ikBetween(XrVector3f a, XrVector3f b)
{
    float const la=std::sqrt(dot(a,a)), lb=std::sqrt(dot(b,b));
    if (!(la>1e-6f) || !(lb>1e-6f)) return {0,0,0,1};
    a={a.x/la,a.y/la,a.z/la}; b={b.x/lb,b.y/lb,b.z/lb};
    float const c=dot(a,b);
    if (c<-.9999f)
    {
        XrVector3f axis=cross(a,{1,0,0});
        if (dot(axis,axis)<1e-6f) axis=cross(a,{0,1,0});
        float const l=std::sqrt(dot(axis,axis));
        return {axis.x/l,axis.y/l,axis.z/l,0.f};
    }
    auto const axis=cross(a,b);
    return ikNormalize({axis.x,axis.y,axis.z,1.f+c});
}
static XrQuaternionf ikSlerpIdentity(XrQuaternionf q, float t)   // rotation by t of q's angle
{
    q=ikNormalize(q);
    if (q.w<0.f) q={-q.x,-q.y,-q.z,-q.w};
    float const angle=2.f*std::acos(std::min(1.f,q.w))*t, s=std::sqrt(std::max(0.f,1.f-q.w*q.w));
    if (s<1e-6f) return {0,0,0,1};
    float const h=std::sin(angle*.5f)/s;
    return {q.x*h,q.y*h,q.z*h,std::cos(angle*.5f)};
}

static std::vector<vec3f_t> ikDeformed[2];   // first person, with head
static vec3f_t const *ikMirrorVertices() { return ikDeformed[1].data(); }

static bool fullBodyAvailable(bool desktop=false)
{
    auto const *rig=handRig();
    // Duke's body: only while playing Duke (AA's other characters keep floating hands). Desktop play
    // (no headset) still draws other players' VR bodies with the model set loaded.
    return vr_fullbody && (desktop ? vr_models && usemodels : G_XRModelsEnabled()) && rig && rig->ik.tile>=0
        && md_tilehasmodel(rig->ik.tile,0)>=0 && playerCharacter()==0;
}

// What the IK body follows: the local headset, or another player's received pose.
struct IkInput
{
    float eye[3]{};                        // Build
    XrVector3f headForward{}, headUp{};    // unit, Build x and y and up
    float angle=0.f;                       // player yaw (radians): the body's facing turns with it
    bool hand[2]{};
    vec3_t wrist[2]{};                     // hand shell wrist joint (Build)
    std::array<XrVector3f,3> wristBasis[2]{};   // its axes, Build units per model unit
    // Every hand joint's axes (XR_EXT_hand_tracking order), for a body with its own hands.
    std::array<std::array<XrVector3f,3>,eduke_xr::HandInput::JointCount> jointBasis[2]{};
    float feetZ=0.f;
    vec3_t pos{};                          // player position, for the stride
    float kick=0.f;                        // mighty foot leg extension 0..1
    int16_t sector=-1;
    int32_t shade=0, instance=4;
};
struct IkState { float bodyYaw=0.f, stride=0.f; WalkSpeed walk; bool yawValid=false; };

// Skins the IK body to the input into buffers (0: as drawn, 1: always with the head, for mirrors).
static bool solveIkBody(HandSegmentSample &sample, IkInput const &in, IkState &state, bool showHead,
                        std::vector<vec3f_t> (&buffers)[2])
{
    auto const *rig=handRig();
    auto const &ik=rig->ik;
    auto const bone=[&](char const *name) { return ik.find(name); };
    int const pelvis=bone("pelvis"), spine=bone("spine"), chest=bone("chest"), neck=bone("neck"), head=bone("head");
    int const upper[2]={bone("upperarm_l"),bone("upperarm_r")}, fore[2]={bone("forearm_l"),bone("forearm_r")},
              handB[2]={bone("hand_l"),bone("hand_r")};
    int const thigh[2]={bone("thigh_l"),bone("thigh_r")}, calf[2]={bone("calf_l"),bone("calf_r")}, foot[2]={bone("foot_l"),bone("foot_r")};
    auto const &bind=ik.bones;
    float &bodyYaw=state.bodyYaw, &stride=state.stride;

    // Facing: head yaw with a 45 degree deadzone; lines up with the head while moving.
    if (std::hypot(in.headForward.x,in.headForward.y)<1e-3f) return false;
    float const headYaw=wrapRadians(std::atan2(in.headForward.y,in.headForward.x)-in.angle);
    if (!state.yawValid) { bodyYaw=headYaw; stride=0.f; state.walk.valid=false; state.yawValid=true; }
    // A second solve in the same frame (e.g. for a mirror) leaves the walk as it is.
    float const dt=state.walk.update(in.pos);
    float const walk=std::min(1.f,state.walk.speed/(1.2f*DukeUnitsPerMetre));   // full stride from 1.2 m/s
    float const lag=wrapRadians(headYaw-bodyYaw), limit=Pi/4.f;
    if (lag>limit) bodyYaw=headYaw-limit; else if (lag<-limit) bodyYaw=headYaw+limit;
    bodyYaw+=wrapRadians(headYaw-bodyYaw)*(1.f-std::exp(-dt/(walk>.25f ? .08f : .18f)));
    stride+=state.walk.speed*dt/(1.4f*DukeUnitsPerMetre);
    stride-=std::floor(stride);

    float const facing=in.angle+bodyYaw, fx=std::cos(facing), fy=std::sin(facing);
    // Model +Y is left or right depending on the asset: tell from the shoulders.
    bool const yLeft=bind[upper[0]].position.y>bind[upper[1]].position.y;
    float const yx=yLeft ? fy : -fy, yy=yLeft ? -fx : fx;   // Build direction of model +Y

    // Every player is Duke-sized: the model's eye at Duke's standing eye height, whatever the
    // player's own height (the view starts at Duke's eye too). Scaling to the tracked height made
    // tall players, and anyone who had just jumped or fallen, a bigger Duke.
    float const *const eye=in.eye;
    float const feetZ=in.feetZ;
    float const bindEye=(bind[head].position.z+ik.eyeUp)/64.f;
    float const scale=(float(PHEIGHT)/DukeZUnitsPerMetre)/std::max(.5f,bindEye);
    float const unitXY=DukeUnitsPerMetre/64.f*scale, unitZ=DukeZUnitsPerMetre/64.f*scale;

    // Head bone target and orientation in model space (the bind eye offset, measured from the head mesh).
    auto const dirToModel=[&](XrVector3f v) { return XrVector3f{v.x*fx+v.y*fy,v.x*yx+v.y*yy,v.z}; };
    auto const headFwdM=dirToModel(in.headForward);
    auto const headUpM=dirToModel(in.headUp);
    // Root (model origin, between the feet on the floor) under the head bone, by the bind head offset.
    XrVector3f const bindHead=bind[head].position;
    float const headBack=ik.eyeForward, headDown=ik.eyeUp;
    // The body sits a little further back than the skull alone puts it, so looking down shows the
    // chest and feet instead of the inside of the collar.
    float const settle=.04f*64.f;
    // Eye in model axes relative to the root is (bindHead.x + forward offsets...): solve root from the eye.
    XrVector3f const headTargetFromEye={-headFwdM.x*headBack-headUpM.x*headDown,-headFwdM.y*headBack-headUpM.y*headDown,
                                        -headFwdM.z*headBack-headUpM.z*headDown};
    float const rootX=eye[0]-(fx*(bindHead.x+settle-headTargetFromEye.x)+yx*(bindHead.y-headTargetFromEye.y))*unitXY;
    float const rootY=eye[1]-(fy*(bindHead.x+settle-headTargetFromEye.x)+yy*(bindHead.y-headTargetFromEye.y))*unitXY;
    auto const toModel=[&](float const P[3]) {
        float const dx=(P[0]-rootX)/unitXY, dy=(P[1]-rootY)/unitXY;
        return XrVector3f{dx*fx+dy*fy,dx*yx+dy*yy,(feetZ-P[2])/unitZ};
    };
    auto const eyeM=toModel(eye);
    XrVector3f const headTarget={eyeM.x+headTargetFromEye.x-settle,eyeM.y+headTargetFromEye.y,eyeM.z+headTargetFromEye.z};

    // Bind locals.
    size_t const count=bind.size();
    std::vector<XrQuaternionf> localRot(count), worldRot(count);
    std::vector<XrVector3f> localPos(count), worldPos(count);
    std::vector<int8_t> overridden(count,0), placed(count,0);   // rotation / position set explicitly
    for (size_t b=0;b<count;++b)
    {
        int const parent=bind[b].parent;
        if (parent<0) { localRot[b]=bind[b].rotation; localPos[b]=bind[b].position; continue; }
        auto const inv=ikConj(bind[parent].rotation);
        localRot[b]=multiply(inv,bind[b].rotation);
        auto const d=XrVector3f{bind[b].position.x-bind[parent].position.x,bind[b].position.y-bind[parent].position.y,
                                bind[b].position.z-bind[parent].position.z};
        localPos[b]=rotate(inv,d);
    }
    auto const fk=[&](size_t from) {
        for (size_t b=from;b<count;++b)
        {
            int const parent=bind[b].parent;
            if (parent<0) { if (!overridden[b]) worldRot[b]=localRot[b]; if (!placed[b]) worldPos[b]=localPos[b]; continue; }
            if (!overridden[b]) worldRot[b]=multiply(worldRot[parent],localRot[b]);
            if (placed[b]) continue;
            auto const o=rotate(worldRot[parent],localPos[b]);
            worldPos[b]={worldPos[parent].x+o.x,worldPos[parent].y+o.y,worldPos[parent].z+o.z};
        }
    };
    // Pelvis: drops when the head is lower than standing (legs bend), leans toward the head.
    float const drop=std::max(0.f,bindHead.z-headTarget.z);
    worldPos[pelvis]={bind[pelvis].position.x+(headTarget.x-bindHead.x)*.35f,bind[pelvis].position.y+(headTarget.y-bindHead.y)*.35f,
                      bind[pelvis].position.z-drop*.9f};
    worldRot[pelvis]=bind[pelvis].rotation; overridden[pelvis]=placed[pelvis]=1;
    fk(0);
    // Spine and chest bend so the neck heads for the head target.
    {
        auto const s0=worldPos[spine];
        XrVector3f const current={worldPos[neck].x-s0.x,worldPos[neck].y-s0.y,worldPos[neck].z-s0.z};
        XrVector3f const wanted={headTarget.x-s0.x,headTarget.y-s0.y,headTarget.z-s0.z-(bindHead.z-bind[neck].position.z)};
        auto const bend=ikSlerpIdentity(ikBetween(current,wanted),.5f);
        worldRot[spine]=multiply(bend,worldRot[spine]); overridden[spine]=1; fk(size_t(spine)+1);
        worldRot[chest]=multiply(bend,worldRot[chest]); overridden[chest]=1; fk(size_t(chest)+1);
    }
    // Head and neck follow the headset (relative to the model's forward/up).
    {
        // Rotation taking the model's forward/up onto the head's (as coordinates: proper either way).
        auto const target=quatFromAxes(headFwdM,cross(headUpM,headFwdM),headUpM);
        auto const chestDelta=multiply(worldRot[chest],ikConj(bind[chest].rotation));
        auto const relative=multiply(target,ikConj(chestDelta));
        worldRot[neck]=multiply(ikSlerpIdentity(relative,.4f),multiply(chestDelta,bind[neck].rotation)); overridden[neck]=1;
        fk(size_t(neck)+1);
        worldRot[head]=multiply(target,bind[head].rotation); overridden[head]=1;
        fk(size_t(head)+1);
    }
    // Per-bone stretch along the bone (toward its child): arms lengthen to reach the hands.
    std::vector<float> stretch(count,1.f);
    std::vector<XrVector3f> stretchAxis(count,XrVector3f{0,0,0});
    // Two-bone IK: root bone b0 at a, mid bone b1, end bone b2 reaching t with the bend toward pole.
    // With canStretch both bones lengthen equally when t is out of reach (up to MaxArmStretch).
    auto const twoBone=[&](int b0, int b1, int b2, XrVector3f t, XrVector3f pole, bool canStretch) {
        auto const a=worldPos[b0];
        float L1=std::sqrt(dot(localPos[b1],localPos[b1])), L2=std::sqrt(dot(localPos[b2],localPos[b2]));
        XrVector3f d={t.x-a.x,t.y-a.y,t.z-a.z};
        float dist=std::sqrt(dot(d,d));
        if (!(dist>1e-4f) || !(L1>1e-4f) || !(L2>1e-4f)) return;
        float constexpr MaxArmStretch=1.6f;
        float const reach=(L1+L2)*.995f;
        if (canStretch && dist>reach)
        {
            float const k=std::min(MaxArmStretch,dist/reach);
            for (int b:{b0,b1})
            {
                int const child=b==b0 ? b1 : b2;
                float const l=std::sqrt(dot(localPos[child],localPos[child]));
                stretch[b]=k; stretchAxis[b]={localPos[child].x/l,localPos[child].y/l,localPos[child].z/l};
                localPos[child]={localPos[child].x*k,localPos[child].y*k,localPos[child].z*k};
            }
            L1*=k; L2*=k;
            fk(size_t(b0)+1);
        }
        XrVector3f const dir={d.x/dist,d.y/dist,d.z/dist};
        dist=std::max(std::fabs(L1-L2)+1e-3f,std::min(L1+L2-1e-3f,dist));
        float const cosA=std::max(-1.f,std::min(1.f,(L1*L1+dist*dist-L2*L2)/(2.f*L1*dist))), sinA=std::sqrt(1.f-cosA*cosA);
        float const pd=dot(pole,dir);
        XrVector3f perp={pole.x-dir.x*pd,pole.y-dir.y*pd,pole.z-dir.z*pd};
        float const pl=std::sqrt(dot(perp,perp));
        if (pl<1e-5f) perp=std::fabs(dir.z)<.9f ? cross(dir,{0,0,1}) : cross(dir,{1,0,0});
        else perp={perp.x/pl,perp.y/pl,perp.z/pl};
        XrVector3f const elbow={a.x+dir.x*L1*cosA+perp.x*L1*sinA,a.y+dir.y*L1*cosA+perp.y*L1*sinA,a.z+dir.z*L1*cosA+perp.z*L1*sinA};
        XrVector3f const end={a.x+dir.x*dist,a.y+dir.y*dist,a.z+dir.z*dist};
        // Swing each bone from its current direction (parent-carried bind) onto the solved one.
        auto const cur1=rotate(worldRot[b0],localPos[b1]);
        worldRot[b0]=multiply(ikBetween(cur1,{elbow.x-a.x,elbow.y-a.y,elbow.z-a.z}),worldRot[b0]); overridden[b0]=1;
        fk(size_t(b0)+1);
        auto const cur2=rotate(worldRot[b1],localPos[b2]);
        worldRot[b1]=multiply(ikBetween(cur2,{end.x-elbow.x,end.y-elbow.y,end.z-elbow.z}),worldRot[b1]); overridden[b1]=1;
        fk(size_t(b1)+1);
    };
    // Arms to the tracked wrists (the hand shell's wrist joint), hanging when untracked.
    for (unsigned side=0;side<2;++side)
    {
        float const out=bind[upper[side]].position.y>0.f ? 1.f : -1.f;
        XrVector3f target;
        if (in.hand[side])
        {
            auto const &w=in.wrist[side];
            float const P[3]={float(w.x),float(w.y),float(w.z)};
            target=toModel(P);
        }
        else target={worldPos[upper[side]].x+4.f,worldPos[upper[side]].y+out*6.f,worldPos[upper[side]].z-40.f};
        twoBone(upper[side],fore[side],handB[side],target,{-.4f,out*.8f,-1.f},in.hand[side]);
        if (in.hand[side])
        {
            // Hand bone along the wrist joint frame (XR: -Z toward the fingers, +Y back of the hand).
            auto const &bs=in.wristBasis[side];
            auto const axis=[&](XrVector3f b) {
                XrVector3f const m={(b.x*fx+b.y*fy)/unitXY,(b.x*yx+b.y*yy)/unitXY,-b.z/unitZ};
                float const l=std::sqrt(dot(m,m));
                return l>1e-6f ? XrVector3f{m.x/l,m.y/l,m.z/l} : XrVector3f{1,0,0};
            };
            worldRot[handB[side]]=quatFromAxes(axis(bs[0]),axis(bs[1]),axis(bs[2])); overridden[handB[side]]=1;
            if (ik.hands)
            {
                // Finger bones share the hand joints' frame convention (bind: fingers along the
                // hand bone), so each takes its joint's axes like the hand bone does.
                static char const *const fingers[]={"thumb_metacarpal","thumb_proximal","thumb_distal",
                    "index_proximal","index_intermediate","index_distal","middle_proximal","middle_intermediate","middle_distal",
                    "ring_proximal","ring_intermediate","ring_distal","little_proximal","little_intermediate","little_distal"};
                static int const joints[]={2,3,4,7,8,9,12,13,14,17,18,19,22,23,24};
                for (size_t f=0;f<sizeof(joints)/sizeof(joints[0]);++f)
                {
                    char name[48];
                    Bsnprintf(name,sizeof(name),"%s_%c",fingers[f],side ? 'r' : 'l');
                    int const b=bone(name);
                    if (b<0) continue;
                    auto const &jb=in.jointBasis[side][joints[f]];
                    worldRot[b]=quatFromAxes(axis(jb[0]),axis(jb[1]),axis(jb[2])); overridden[b]=1;
                }
            }
            fk(size_t(handB[side])+1);
        }
    }
    // Legs: feet planted (stride cycle while moving), right leg kicks for the mighty foot.
    float const kickExtend=in.kick;
    for (unsigned side=0;side<2;++side)
    {
        float const phase=(stride+(side ? .5f : 0.f))*2.f*Pi;
        float const amount=walk;
        XrVector3f target=bind[foot[side]].position;
        target.x+=std::sin(phase)*.18f*64.f*amount;
        target.z+=std::max(0.f,std::cos(phase))*.08f*64.f*amount;
        if (side==1 && kickExtend>0.f)
        {
            float const gaze=std::max(-10.f,std::min(50.f,std::atan2(headFwdM.z,std::hypot(headFwdM.x,headFwdM.y))*180.f/Pi+15.f))*Pi/180.f;
            auto const hip=worldPos[thigh[side]];
            float const reach=(std::sqrt(dot(localPos[calf[side]],localPos[calf[side]]))+std::sqrt(dot(localPos[foot[side]],localPos[foot[side]])))*.95f;
            XrVector3f const kick={hip.x+std::cos(gaze)*reach,hip.y,hip.z+std::sin(gaze)*reach};
            target={target.x+(kick.x-target.x)*kickExtend,target.y+(kick.y-target.y)*kickExtend,target.z+(kick.z-target.z)*kickExtend};
        }
        twoBone(thigh[side],calf[side],foot[side],target,{1.f,0.f,.2f},false);
    }

    // Skin on the CPU (model units, model space): first person without the head, and a copy with
    // the head for mirrors.
    auto &deformed=buffers[0], &withHead=buffers[1];
    deformed.resize(ik.vertices.size()); withHead.resize(ik.vertices.size());
    // Bone rotations as 3x3 matrices once, rather than two quaternion products per vertex weight.
    std::vector<std::array<float,9>> boneMatrix(count);
    for (size_t b=0;b<count;++b)
    {
        auto const q=ikNormalize(worldRot[b]);
        float const xx=q.x*q.x, yy=q.y*q.y, zz=q.z*q.z, xy=q.x*q.y, xz=q.x*q.z, yz=q.y*q.z, wx=q.w*q.x, wy=q.w*q.y, wz=q.w*q.z;
        boneMatrix[b]={1.f-2.f*(yy+zz),2.f*(xy-wz),2.f*(xz+wy),
                       2.f*(xy+wz),1.f-2.f*(xx+zz),2.f*(yz-wx),
                       2.f*(xz-wy),2.f*(yz+wx),1.f-2.f*(xx+yy)};
    }
    for (size_t i=0;i<ik.vertices.size();++i)
    {
        auto const &v=ik.vertices[i];
        uint8_t const hide=ik.hide[i];
        int collapse=-1;
        if (hide&2) collapse=handB[0];
        else if (hide&4) collapse=handB[1];
        if (collapse>=0) { deformed[i]=withHead[i]={worldPos[collapse].x,worldPos[collapse].y,worldPos[collapse].z}; continue; }
        float acc[3]={0,0,0};
        for (unsigned j=0;j<v.count;++j)
        {
            auto const &m=boneMatrix[v.bone[j]];
            XrVector3f l=v.local[j];
            if (stretch[v.bone[j]]!=1.f)
            {
                auto const &axis=stretchAxis[v.bone[j]];
                float const along=dot(l,axis)*(stretch[v.bone[j]]-1.f);
                l={l.x+axis.x*along,l.y+axis.y*along,l.z+axis.z*along};
            }
            auto const &o=worldPos[v.bone[j]];
            acc[0]+=v.weight[j]*(o.x+m[0]*l.x+m[1]*l.y+m[2]*l.z);
            acc[1]+=v.weight[j]*(o.y+m[3]*l.x+m[4]*l.y+m[5]*l.z);
            acc[2]+=v.weight[j]*(o.z+m[6]*l.x+m[7]*l.y+m[8]*l.z);
        }
        withHead[i]={acc[0],acc[1],acc[2]};
        deformed[i]=(hide&1) && !showHead ? vec3f_t{worldPos[neck].x,worldPos[neck].y,worldPos[neck].z} : withHead[i];
    }
    sample.context.instance=in.instance;
    sample.context.modelid=md_tilehasmodel(ik.tile,0);
    sample.context.skinnum=tile2model[Ptile2tile(ik.tile,0)].skinnum;
    sample.context.shade=in.shade;
    sample.context.cframe=sample.context.nframe=0;
    sample.context.modelToEye[0]=sample.context.modelToEye[5]=sample.context.modelToEye[10]=sample.context.modelToEye[15]=1.f;
    sample.context.vertices=deformed.data();
    sample.context.vertexCount=int32_t(deformed.size());
    if (!md3_preflightcontext(&sample.context)) return false;
    sample.root={int32_t(std::lround(rootX)),int32_t(std::lround(rootY)),int32_t(std::lround(feetZ))};
    sample.pivot={0,0,0};
    sample.basis[0]={fx*unitXY,fy*unitXY,0};
    sample.basis[1]={yx*unitXY,yy*unitXY,0};
    sample.basis[2]={0,0,-unitZ};
    sample.sector=in.sector;
    updatesector(sample.root.x,sample.root.y,&sample.sector);
    if (sample.sector<0) sample.sector=in.sector;
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HANDS") && in.instance==4)
    {
        static int logged;
        if (logged++%(sdlayer_getenv_cached("EDUKE32_XR_TEST_WALK") ? 1 : 30)==0)
        {
            // How far the left index finger bends from the hand (degrees; 0 = flat bind hand).
            int const finger=bone("index_intermediate_l");
            float bend=-1.f;
            if (finger>=0 && handB[0]>=0)
            {
                auto const &a=worldRot[finger], &b=worldRot[handB[0]];
                float const d=std::fabs(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w);
                bend=2.f*std::acos(std::min(1.f,d))*180.f/Pi;
            }
            LOG_F(INFO,"OpenXR IK body: scale=%.2f eye=%.1f,%.1f drop=%.1f head=%.1f,%.1f,%.1f hands=%d,%d kick=%.2f ownHands=%d indexBend=%.0f walk=%.2fm/s stride=%.2f.",scale,
                  ik.eyeForward,ik.eyeUp,drop,
                  headTarget.x,headTarget.y,headTarget.z,int(in.hand[0]),int(in.hand[1]),kickExtend,int(ik.hands),bend,
                  state.walk.speed/DukeUnitsPerMetre,stride);
        }
    }
    return true;
}


// The mighty foot's leg extension (0..1) from the local player's kick counters.
static float localKickExtend()
{
    auto const p=g_player[myconnectindex].ps;
    static double kickStart=-1.;
    static int lastCounter=-1;
    int const counter=p->quick_kick>0 ? 14-p->quick_kick
        : footWeapon(p->curr_weapon) && p->kickback_pic>0 && !meleeHandSlot() ? std::min<int>(p->kickback_pic,14) : -1;
    double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
    if (counter>=0 && (lastCounter<0 || counter<lastCounter)) kickStart=now-counter/30.;
    lastCounter=counter;
    return counter>=0 && kickStart>=0. ? std::sin(Pi*float(std::min(1.,(now-kickStart)/(14./30.)))) : 0.f;
}

static bool localIkInput(IkInput &in, Camera const &body, eduke_xr::Runtime *runtime)
{
    auto const p=g_player[myconnectindex].ps;
    if (!overlayEnabled() || !recentered || !inputValid() || inputRuntime!=runtime
        || inputGeneration!=runtime->generation() || !rawInput.headValid || !validPose(rawInput.headPose)
        || screenpeek!=myconnectindex || ud.recstat || ud.overhead_on || ud.camerasprite>=0
        || !(p->gm & MODE_GAME) || (p->gm & MODE_MENU) || p->newowner>=0 || p->over_shoulder_on
        || p->dead_flag || unsigned(p->i)>=MAXSPRITES || sprite[p->i].extra<=0 || unsigned(body.sector)>=unsigned(numsectors))
        return false;
    TrackingToBuild const build(body);
    auto const eyeOffset=build.offset({rawInput.headPose.position.x-origin.x,rawInput.headPose.position.y-origin.y,
                                       rawInput.headPose.position.z-origin.z});
    in.eye[0]=body.pos.x+eyeOffset.x; in.eye[1]=body.pos.y+eyeOffset.y; in.eye[2]=body.pos.z+eyeOffset.z;
    in.headForward=build.direction(rotate(rawInput.headPose.orientation,{0,0,-1}));
    in.headUp=build.direction(rotate(rawInput.headPose.orientation,{0,1,0}));
    in.angle=fix16_to_float(body.angle)*Pi/1024.f;
    for (unsigned side=0;side<2;++side)
    {
        in.hand[side]=handJoints[side].valid;
        in.wrist[side]=handJoints[side].roots[1];
        in.wristBasis[side]=handJoints[side].bases[1];
        in.jointBasis[side]=handJoints[side].bases;
    }
    in.feetZ=float(sprite[p->i].z);
    in.pos=p->pos;
    in.kick=localKickExtend();
    in.sector=body.sector;
    in.shade=min<int32_t>(sprite[p->i].shade,24);
    in.instance=4;
    return true;
}

static bool prepareIkBody(HandSegmentSample &sample, Camera const &body, eduke_xr::Runtime *runtime, bool showHead)
{
    static IkState state;
    IkInput in;
    if (!fullBodyAvailable() || !localIkInput(in,body,runtime)) { state.yawValid=false; return false; }
    return solveIkBody(sample,in,state,showHead,ikDeformed);
}

// ---- Other players' VR bodies. Peers send their raw tracking (head, each hand's grip or weapon
// frame with its finger pose, the held model and frame: VRBodyPose); every client solves their
// IK bodies and hands locally with the same rig as its own.

static int16_t clampShort(float v) { return int16_t(std::max(-32767.f,std::min(32767.f,std::round(v)))); }

static VRBodyFrame encodeFrame(HandFrame const &frame, vec3_t const &ref)
{
    VRBodyFrame wire;
    for (unsigned k=0;k<3;++k) wire.root[k]=clampShort(frame.root[k]-float(k==0 ? ref.x : k==1 ? ref.y : ref.z));
    for (unsigned k=0;k<3;++k)
    {
        wire.axes[k*3]=clampShort(frame.axes[k].x/DukeUnitsPerMetre*VRBodyAxisScale);
        wire.axes[k*3+1]=clampShort(frame.axes[k].y/DukeUnitsPerMetre*VRBodyAxisScale);
        wire.axes[k*3+2]=clampShort(frame.axes[k].z/DukeZUnitsPerMetre*VRBodyAxisScale);
    }
    return wire;
}

static HandFrame decodeFrame(VRBodyFrame const &wire, float const ref[3])
{
    HandFrame frame;
    for (unsigned k=0;k<3;++k) frame.root[k]=ref[k]+wire.root[k];
    for (unsigned k=0;k<3;++k)
        frame.axes[k]={wire.axes[k*3]*DukeUnitsPerMetre/VRBodyAxisScale,wire.axes[k*3+1]*DukeUnitsPerMetre/VRBodyAxisScale,
                       wire.axes[k*3+2]*DukeZUnitsPerMetre/VRBodyAxisScale};
    return frame;
}

static void encodeUnit(XrVector3f v, int16_t out[3])
{
    float const l=std::sqrt(dot(v,v));
    if (!(l>1e-6f)) { out[0]=32767; out[1]=out[2]=0; return; }
    out[0]=clampShort(v.x/l*32767.f); out[1]=clampShort(v.y/l*32767.f); out[2]=clampShort(v.z/l*32767.f);
}

// Each world frame in multiplayer: what this player's body shows, for everyone else to solve.
static void publishBodyPose(Camera const &body, eduke_xr::Runtime *runtime, HandModelSample const *held, int heldTile)
{
    if (!g_netServer && !g_netClient) return;
    VRBodyPose pose;
    IkInput in;
    if (localIkInput(in,body,runtime))
    {
        pose.flags|=VRBodyHead;
        pose.eye[0]=clampShort(in.eye[0]-body.pos.x); pose.eye[1]=clampShort(in.eye[1]-body.pos.y);
        pose.eye[2]=clampShort(in.eye[2]-body.pos.z);
        encodeUnit(in.headForward,pose.headForward); encodeUnit(in.headUp,pose.headUp);
        pose.kick=uint8_t(std::lround(std::max(0.f,std::min(1.f,in.kick))*255.f));
        {
            // The body camera removes the head's share of the native angle (head aiming).
            auto const p=g_player[myconnectindex].ps;
            float const native=fix16_to_float(p->q16ang), turn=std::remainder(fix16_to_float(body.angle)-native,2048.f);
            pose.bodyAngle=clampShort(turn*16.f);
        }
        for (unsigned side=0;side<2;++side)
        {
            auto const &wire=handWire[side];
            if ((wire.kind==VRHandHold || wire.kind==VRHandSupport) && !held) continue;
            pose.hand[side]=wire.kind;
            pose.pull[side]=uint8_t(std::lround(std::max(0.f,std::min(1.f,wire.pull))*255.f));
            if (wire.kind!=VRHandNone) pose.handFrame[side]=encodeFrame(wire.frame,body.pos);
        }
        // A solid pickup's tile is this machine's own slot (built as weapons came to hand): on the others it is another
        // object or none. They see closed hands instead.
        if (held && isFatTile(heldTile))
        {
            for (auto &kind:pose.hand) if (kind==VRHandHold || kind==VRHandSupport) kind=VRHandNone;
        }
        else if (held && heldTile>=0)
        {
            pose.flags|=VRBodyWeapon;
            pose.weaponTile=picnum16_t(heldTile);
            pose.weaponFrame=int16_t(held->context.cframe); pose.weaponNextFrame=int16_t(held->context.nframe);
            pose.weaponLerp=uint8_t(std::lround(std::max(0.f,std::min(1.f,held->context.interpol))*255.f));
            pose.weapon=encodeFrame(heldModelFrame(*held),body.pos);
        }
    }
    G_VRPublishBodyPose(pose);
}

// Sprites G_DoSpriteAnimations adds beside a player (copies of its tsprite, so the same owner) that
// stay when a VR body replaces the player: the name tag, the chat-typing marker and the floor shadow.
// The native sprite, its held weapon and the weapon icon go.
static bool G_XRKeptWithRemoteBody(tspritetype const &t)
{
    if (G_IsNametagTile(t.picnum) || t.picnum==RESPAWNMARKERGREEN) return true;
    return t.statnum==TSPR_TEMP && t.shade==127 && (t.cstat & 2);   // the shadow (game.cpp)
}

static struct RemoteBody { IkState ik; std::vector<vec3f_t> body[2], hands[2]; } remoteBodies[MAXPLAYERS];
// Player sprites whose VR body was drawn this frame (their native sprite hidden).
static std::vector<int16_t> remoteBodySprites;

// Remote VR players in view: IK body, hand shells and held model from their latest pose, and their
// native player sprite (with its attached weapon) hidden. Players without a fresh pose stay native.
static void prepareRemoteBodies(std::vector<HandSegmentSample> &out, int32_t smoothRatio, bool desktop=false)
{
    auto const *rig=handRig();
    if (!desktop) remoteBodySprites.clear();
    if ((!g_netServer && !g_netClient) || !fullBodyAvailable(desktop)) return;
    char const *const named[]={nullptr,"relaxed","trigger","point","fist"};
    float const sr=float(smoothRatio)/65536.f;
    for (int k=0;k<MAXPLAYERS;++k)
    {
        if (k==myconnectindex) continue;
        auto &remote=remoteBodies[k];
        auto const ps=g_player[k].ps;
        VRBodyPose pose;
        if (!ps || unsigned(ps->i)>=MAXSPRITES || !G_VRGetBodyPose(k,pose,.5) || !(pose.flags & VRBodyHead)
            || ps->dead_flag || sprite[ps->i].extra<=0)
        { remote.ik.yawValid=false; continue; }
        int view=-1;
        for (int j=0;j<spritesortcnt;++j)
            if (tsprite[j].owner==ps->i && tsprite[j].statnum!=TSPR_TEMP) { view=j; break; }
        if (view<0) continue;   // not in view this frame
        auto const &t=tsprite[view];
        float const ref[3]={ps->opos.x+(ps->pos.x-ps->opos.x)*sr,ps->opos.y+(ps->pos.y-ps->opos.y)*sr,
                            ps->opos.z+(ps->pos.z-ps->opos.z)*sr};
        IkInput in;
        for (unsigned k3=0;k3<3;++k3) in.eye[k3]=ref[k3]+pose.eye[k3];
        in.headForward={pose.headForward[0]/32767.f,pose.headForward[1]/32767.f,pose.headForward[2]/32767.f};
        in.headUp={pose.headUp[0]/32767.f,pose.headUp[1]/32767.f,pose.headUp[2]/32767.f};
        fix16_t const turn=((ps->q16ang-ps->oq16ang+F16(1024))&0x7FFFFFF)-F16(1024);
        in.angle=(fix16_to_float(ps->oq16ang)+fix16_to_float(turn)*sr+pose.bodyAngle/16.f)*Pi/1024.f;
        in.feetZ=float(t.z);
        in.pos=ps->pos;
        in.kick=pose.kick/255.f;
        in.sector=t.sectnum;
        in.shade=min<int32_t>(t.shade,24);
        in.instance=1000+k*8;
        size_t const before=out.size();
        bool const weapon=(pose.flags & VRBodyWeapon) && md_tilehasmodel(pose.weaponTile,0)>=0;
        for (unsigned side=0;side<2;++side)
        {
            HandRigPose const *hp=nullptr;
            uint8_t const kind=pose.hand[side];
            if ((kind==VRHandHold || kind==VRHandSupport) && weapon)
            {
                for (auto const &h:kind==VRHandSupport ? rig->supports : rig->holds)
                    if (h.first==pose.weaponTile) { hp=rig->pose(side,h.second.c_str()); break; }
                if (hp && !hp->weaponFrame) hp=nullptr;
            }
            else if (kind>=VRHandRelaxed && kind<=VRHandFist)
            {
                hp=rig->pose(side,named[kind]);
                if (!hp) hp=rig->pose(side,"relaxed");
                if (hp && hp->weaponFrame) hp=nullptr;
            }
            if (!hp) continue;
            auto joints=hp->joints;
            if (kind==VRHandHold || kind==VRHandSupport) curlIndexFinger(joints,pose.pull[side]/255.f);
            HandRoots roots;
            HandBases bases;
            placeHandJoints(joints,hp->weaponFrame,decodeFrame(pose.handFrame[side],ref),roots,bases);
            in.hand[side]=true; in.wrist[side]=roots[1]; in.wristBasis[side]=bases[1];
            for (size_t j=0;j<in.jointBasis[side].size();++j) in.jointBasis[side][j]=bases[j];
            if (rig->ik.hands) continue;   // the body's own hands
            bool const wristCut=rig->wristShellTile[side]>=0 && md_tilehasmodel(rig->wristShellTile[side],0)>=0;
            HandSegmentSample sample;
            if (skinHandShell(sample,remote.hands[side],wristCut ? rig->wristShell[side] : rig->shell[side],
                              wristCut ? rig->wristShellTile[side] : rig->shellTile[side],roots,bases,in.shade,
                              in.instance+1+int(side),in.sector))
                out.push_back(sample);
        }
        if (weapon)
        {
            HandSegmentSample sample;
            sample.context.instance=in.instance+3;
            sample.context.modelid=md_tilehasmodel(pose.weaponTile,0);
            sample.context.skinnum=tile2model[Ptile2tile(pose.weaponTile,0)].skinnum;
            sample.context.shade=in.shade;
            sample.context.cframe=pose.weaponFrame; sample.context.nframe=pose.weaponNextFrame;
            sample.context.interpol=pose.weaponLerp/255.f;
            sample.context.modelToEye[0]=sample.context.modelToEye[5]=sample.context.modelToEye[10]=sample.context.modelToEye[15]=1.f;
            if (md3_preflightcontext(&sample.context))
            {
                auto const frame=decodeFrame(pose.weapon,ref);
                sample.root={int32_t(std::lround(frame.root[0])),int32_t(std::lround(frame.root[1])),int32_t(std::lround(frame.root[2]))};
                sample.pivot={0,0,0};
                for (unsigned a=0;a<3;++a) sample.basis[a]={frame.axes[a].x/64.f,frame.axes[a].y/64.f,frame.axes[a].z/64.f};
                sample.sector=in.sector;
                updatesector(sample.root.x,sample.root.y,&sample.sector);
                if (sample.sector<0) sample.sector=in.sector;
                out.push_back(sample);
            }
        }
        HandSegmentSample bodySample;
        if (!solveIkBody(bodySample,in,remote.ik,true,remote.body)) { out.resize(before); continue; }
        out.push_back(bodySample);
        int tags=0;
        for (int j=0;j<spritesortcnt;++j)   // keeps their name tag, chat marker and floor shadow
            if (tsprite[j].owner==ps->i)
            {
                if (G_IsNametagTile(tsprite[j].picnum)) ++tags;
                else if (!G_XRKeptWithRemoteBody(tsprite[j])) tsprite[j].xrepeat=tsprite[j].yrepeat=0;
            }
        if (!desktop) remoteBodySprites.push_back(ps->i);
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_BODY_POSES"))
        {
            static uint32_t logged[MAXPLAYERS];
            static uint8_t lastKick[MAXPLAYERS];
            bool const kickStarted=pose.kick && !lastKick[k];
            lastKick[k]=pose.kick;
            if (logged[k]++%30==0 || kickStarted)
            {
                // Wrists relative to the eye in the player's own frame (forward, left; Build units), z down.
                float const c=std::cos(in.angle), sn=std::sin(in.angle);
                int w[2][3]{};
                for (unsigned side=0;side<2;++side)
                    if (in.hand[side])
                    {
                        float const dx=in.wrist[side].x-in.eye[0], dy=in.wrist[side].y-in.eye[1];
                        w[side][0]=int(std::lround(dx*c+dy*sn)); w[side][1]=int(std::lround(dx*sn-dy*c));
                        w[side][2]=int(std::lround(in.wrist[side].z-in.eye[2]));
                    }
                LOG_F(INFO,"VR remote body: player=%d sequence=%u hands=%d,%d kinds=%u,%u weapon=%d models=%zu kick=%u "
                      "headyaw=%.1f left=%d,%d,%d right=%d,%d,%d.",
                      k,unsigned(pose.sequence),int(in.hand[0]),int(in.hand[1]),unsigned(pose.hand[0]),unsigned(pose.hand[1]),
                      weapon ? int(pose.weaponTile) : -1,out.size()-before,unsigned(pose.kick),
                      wrapRadians(std::atan2(in.headForward.y,in.headForward.x)-in.angle)*180.f/Pi,
                      w[0][0],w[0][1],w[0][2],w[1][0],w[1][1],w[1][2]);
                LOG_F(INFO,"VR remote body name tags: player=%d shown=%d.",k,tags);
            }
        }
    }
}

// Tipping ("shake it baby"): Duke's native tip shows a hand holding money on the HUD; in the
// headset the off hand holds a wad of bills (vr_money, made from the game's MONEY art) across
// the palm while the tip plays, and a moment after.
static bool prepareTipWad(HandSegmentSample &sample, Camera const &body)
{
    auto const p=g_player[myconnectindex].ps;
    int const modelid=md_tilehasmodel(VRMoneyTile,0);
    if (!tipWadShown() || modelid<0 || !G_XRModelsEnabled()) return false;
    unsigned const hand=tipWadHand();
    if (!handJoints[hand].valid) return false;
    auto const &roots=handJoints[hand].roots;
    auto const &b=handJoints[hand].bases[0];   // palm joint axes (Build units per model unit)
    // Held out between thumb and index (the pinch pose above): centred where the two tips meet,
    // the bills' thickness along the thumb-to-index line and their long side pointing out past the
    // fingers, with ~2 cm of the stack inside the pinch. Directions are solved in the palm frame
    // (model units, metric) and mapped back through its axes, as Build's units are anisotropic.
    auto const toLocal=[&](XrVector3f d) {
        auto const det3=[](XrVector3f a, XrVector3f c, XrVector3f e) {
            return a.x*(c.y*e.z-c.z*e.y)-c.x*(a.y*e.z-a.z*e.y)+e.x*(a.y*c.z-a.z*c.y);
        };
        float const det=det3(b[0],b[1],b[2]);
        if (std::fabs(det)<1e-9f) return XrVector3f{0,0,0};
        return XrVector3f{det3(d,b[1],b[2])/det,det3(b[0],d,b[2])/det,det3(b[0],b[1],d)/det};
    };
    auto const unit=[](XrVector3f v) { float const n=std::sqrt(dot(v,v)); return n>1e-6f ? XrVector3f{v.x/n,v.y/n,v.z/n} : XrVector3f{0,0,0}; };
    vec3_t const thumb=roots[5], index=roots[10];   // XR_HAND_JOINT thumb tip, index tip
    XrVector3f const pinchAxis=unit(toLocal({float(index.x-thumb.x),float(index.y-thumb.y),float(index.z-thumb.z)}));
    if (!(dot(pinchAxis,pinchAxis)>.5f)) return false;
    XrVector3f const fingers{0,0,-1};   // palm frame: -Z toward the fingers
    XrVector3f const length=unit({fingers.x-pinchAxis.x*dot(fingers,pinchAxis),fingers.y-pinchAxis.y*dot(fingers,pinchAxis),
                                  fingers.z-pinchAxis.z*dot(fingers,pinchAxis)});
    if (!(dot(length,length)>.5f)) return false;
    XrVector3f const width=cross(pinchAxis,length);
    auto const toBuild=[&](XrVector3f v) {
        return XrVector3f{b[0].x*v.x+b[1].x*v.y+b[2].x*v.z,b[0].y*v.x+b[1].y*v.y+b[2].y*v.z,b[0].z*v.x+b[1].z*v.y+b[2].z*v.z};
    };
    float inside=.02f;   // metres of the stack inside the pinch (test override EDUKE32_XR_TEST_WAD=inside)
    if (auto const test=sdlayer_getenv_cached("EDUKE32_XR_TEST_WAD")) std::sscanf(test,"%f",&inside);
    float const reach=(.156f*.5f-inside)*64.f;   // model units from the pinch to the stack's centre
    sample.basis[0]=toBuild(length);
    sample.basis[1]=toBuild(width);
    sample.basis[2]=toBuild(pinchAxis);
    sample.root={(thumb.x+index.x)/2+int32_t(std::lround(sample.basis[0].x*reach)),(thumb.y+index.y)/2+int32_t(std::lround(sample.basis[0].y*reach)),
                 (thumb.z+index.z)/2+int32_t(std::lround(sample.basis[0].z*reach))};
    sample.pivot={0,0,0};
    sample.context.instance=124;
    sample.context.modelid=modelid;
    sample.context.skinnum=tile2model[Ptile2tile(VRMoneyTile,0)].skinnum;
    sample.context.shade=min<int32_t>(sprite[p->i].shade,24);
    sample.context.cframe=sample.context.nframe=0;
    sample.context.modelToEye[0]=sample.context.modelToEye[5]=sample.context.modelToEye[10]=sample.context.modelToEye[15]=1.f;
    if (!md3_preflightcontext(&sample.context)) return false;
    sample.sector=body.sector;
    updatesector(sample.root.x,sample.root.y,&sample.sector);
    if (sample.sector<0) sample.sector=body.sector;
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
    {
        static int logged;
        if (logged++%30==0) LOG_F(INFO,"OpenXR tip wad: hand=%u tipincs=%d.",hand,p->tipincs);
    }
    return true;
}

static SpriteBounds wheelPanelBounds;
static void wheelPanelSprite(float x0,float y0,float x1,float y1) { wheelPanelBounds.add(x0,y0,x1,y1); }

// Ammo rings (after the Serious Sam VR wheels): around every slot a faint track, filled clockwise
// from 12 o'clock with the slot's ammo (or a gadget's charge): green, yellow below two thirds, red
// below one third; a sliver stays while any is left, so "almost empty" never reads as empty. Drawn
// from short rotated segments of small solid tiles in the nearest palette colours.
enum { RingTrack, RingGreen, RingYellow, RingRed, RingCount };
static constexpr int RingTileBase=XRTile(30500), RingSegments=40;
static bool makeRingTiles()
{
    static int made=-1;
    if (made>=0) return made;
    static uint8_t const colours[RingCount][3]={{200,200,205},{60,220,80},{242,194,48},{232,68,60}};
    made=1;
    for (int i=0;i<RingCount;++i)
    {
        int const tile=RingTileBase+i;
        auto const pixels=(uint8_t *)tileCreate(tile,6,7);
        if (!pixels) { made=0; break; }
        Bmemset(pixels,paletteGetClosestColorUpToIndex(colours[i][0],colours[i][1],colours[i][2],254),6*7);
        picanm[tile].xofs=picanm[tile].yofs=0;
    }
    return made;
}

static float slotFraction(Wheel const &w, DukePlayer_t const *p, int item, int &amount)
{
    if (w.gadgets)
    {
        amount=gadgetAmount(p,item);
        return float(amount)/std::max(1,gadgetFull(item));
    }
    if (auto const entry=itemEntry(item))
        if (entry->ammoVar>=0)
        {
            amount=entryVar(p,entry->ammoVar);
            return entry->ammoMax>0 ? float(amount)/entry->ammoMax : amount>0 ? 1.f : 0.f;
        }
    item=itemWeapon(item);
    amount=p->ammo_amount[item];
    int const most=p->max_ammo_amount[item];
    return most>0 ? float(amount)/most : amount>0 ? 1.f : 0.f;
}

// rotatesprite's 320x200 scale with auto sizing (RS_AUTO|RS_NOCLIP), as dorotspr_handle_bit2: pixels per
// unit across and down. Units are taller than wide (1.2 on wide screens, yxaspect on square ones).
static void rotatespriteUnitPixels(float &across, float &down)
{
    bool const wide=4*ydim<=3*xdim;
    float const width=wide ? ydim*4.f/3.f : float(xdim);
    float const aspect=(wide || rotatesprite_letterbox ? 1.2f : yxaspect/65536.f)*(rotatesprite_yxaspect/65536.f);
    across=width/320.f; down=width*aspect/320.f;
}

static void drawAmmoRing(float cx, float cy, float radius, float fraction, int amount, float frac)
{
    float across, down;
    rotatespriteUnitPixels(across,down);
    float const stretch=down/across;   // keeps the ring round on screen
    float const sweep=amount>0 ? std::max(std::min(fraction,1.f),.03f) : 0.f;
    int const fill=fraction<1.f/3 ? RingRed : fraction<2.f/3 ? RingYellow : RingGreen;
    int const scale=int(.45f*frac*65536.f);
    for (int k=0;k<RingSegments;++k)
    {
        float const turn=(k+.5f)/RingSegments, angle=2*Pi*turn;
        bool const filled=turn<=sweep;
        rotatesprite_fs(int(std::lround((cx+stretch*radius*std::sin(angle))*65536.f)),int(std::lround((cy-radius*std::cos(angle))*65536.f)),
                        scale,int(std::lround(turn*2048.f))&2047,RingTileBase+(filled ? fill : RingTrack),0,0,2+8+(filled ? 0 : 1));
    }
}

// Rasterize the backing into the same UI surface as the pickup and ammo rim.
// Compensate for the non-square units used by rotatesprite.
static void drawWheelDisc(float x, float y, float radius, float stretch, bool lit, bool enabled)
{
    constexpr int tile=XRTile(30450), side=96;
    static float lastStretch=0.f;
    if (!waloff[tile] || lastStretch!=stretch)
    {
        auto pixels=(uint8_t *)tileCreate(tile,side,side);
        if (!pixels) return;
        auto const colour=paletteGetClosestColorUpToIndex(52,62,78,254);
        for (int u=0;u<side;++u)
            for (int v=0;v<side;++v)
            {
                float const dx=(u+.5f-side*.5f)/stretch, dy=v+.5f-side*.5f;
                pixels[u*side+v]=dx*dx+dy*dy<=32.f*32.f ? colour : 255;
            }
        picanm[tile].xofs=picanm[tile].yofs=0;
        tileInvalidate(tile,-1,-1);
        lastStretch=stretch;
    }
    rotatesprite_fs(int(std::lround(x*65536.f)),int(std::lround(y*65536.f)),int(radius*2048.f),0,tile,
                    lit ? -16 : enabled ? 0 : 20,0,RS_AUTO|RS_NOCLIP);
}

// 2D icons of a wheel on a panel at the ring itself (never on the HUD): the gadget wheel's
// inventory items with their charge, and the weapon wheel's pickup sprites when VR models are off
// or a slot has none. Drawn as its own overlay segment, cropped and placed facing the head.
void G_XRDrawWheelPanels()
{
    auto const p=g_player[myconnectindex].ps;
    for (Wheel *w:{&wheel,&gadgetWheel})
    {
        if (!w->open || !w->count) continue;
        // With weapon models the ring itself is 3D; this panel then only carries the ammo rings.
        bool const models=!w->gadgets && wheelUses3D();
        bool const rings=makeRingTiles();
        if (!menuRuntime || menuRuntime->generation()!=menuGeneration || !menuRuntime->menuOverlayTargetBound()) return;
        if (!flushHeadPanel()) return;
        // Match the bubble pass, including its opening animation. CON HUD
        // translations belong to the game, never to this independent layer.
        struct RestoreOffset { int y=rotatesprite_y_offset; ~RestoreOffset(){ rotatesprite_y_offset=y; } } restore;
        rotatesprite_y_offset=0;
        float const frac=w->displayFraction>0 ? w->displayFraction : wheelOpenFraction(*w);
        float const ringUnits=62.f*frac;
        wheelPanelBounds=SpriteBounds{};
        polymost_xrSpriteBounds=wheelPanelSprite;
        for (unsigned slot=0;slot<w->count;++slot)
        {
            int const item=w->slots[slot];
            int const tile=w->gadgets ? gadgetTile(item) : wheelIconTile(p,item);
            bool const selectable=slotSelectable(*w,p,int(slot)), hovered=int(slot)==w->hovered;
            float const angle=2*Pi*slot/w->count;
            // 320x200 units are taller than wide on screen: stretch x so the ring stays round.
            float unitAcross, unitDown;
            rotatespriteUnitPixels(unitAcross,unitDown);
            float const cx=160.f+unitDown/unitAcross*ringUnits*std::sin(angle), cy=100.f-ringUnits*std::cos(angle);
            float const baseRadius=(w->gadgets ? .055f : .046f)*frac*ringUnits/std::max(1e-4f,wheelRadius(*w,frac));
            float const crowd=models || w->count<3 ? 1.f : std::min(1.f,.88f*ringUnits*std::sin(Pi/w->count)/std::max(.001f,baseRadius));
            float const radius=baseRadius*crowd*(hovered ? 1.2f : 1.f);
            float const ringRadius=.92f*radius;
            if (!models) drawWheelDisc(cx,cy,radius,unitDown/unitAcross,hovered,selectable);
            int const scale=int((hovered ? 62000.f : selectable ? 50000.f : 38000.f)*frac*crowd);
            if (!models && (unsigned)tile<MAXTILES)
            {
                // Centre the picture itself: pickup sprites carry ground-anchored tile offsets. Another
                // game's icons are fitted to the same 40-unit bubble whatever their art size.
                float const fit=profileWheel() ? 40.f/std::max<float>(1,std::max(tilesiz[tile].x,tilesiz[tile].y)) : 1.f;
                int const drawScale=int(scale*std::min(fit,2.5f));
                float const k=drawScale/65536.f;
                float const ox=picanm[tile].xofs*k, oy=picanm[tile].yofs*k;
                rotatesprite_fs(int(std::lround((cx+ox)*65536.f)),int(std::lround((cy+oy)*65536.f)),drawScale,0,tile,
                                hovered ? -16 : selectable ? 0 : 28,0,2+8);
            }
            else if (!models && w->gadgets)
            {
                // An action slice without an icon: its label, one word per line.
                std::vector<std::string> words;
                for (char const *c=gadgetAction(item);c && *c;)
                {
                    while (*c==' ') ++c;
                    char const *start=c;
                    while (*c && *c!=' ') ++c;
                    if (c>start) words.emplace_back(start,c);
                }
                for (size_t line=0;line<words.size();++line)
                    minitext(int(cx)-int(words[line].size())*2,int(cy)-int(words.size())*4+int(line)*8+1,words[line].c_str(),
                             hovered ? 7 : 0,2+8+16);
            }
            else if (!models)
            {
                // No icon known: the slot's weapon key number.
                char number[4];
                Bsnprintf(number,sizeof(number),"%d",(wheelKey(item)-gamefunc_Weapon_1+1)%10);
                gametext_(int(std::lround(cx*65536.f)),int(std::lround((cy-4.f)*65536.f)),number,hovered ? -16 : selectable ? 0 : 28,
                          0,0,0,TEXT_XCENTER);
            }
            if (w->gadgets && gadgetAction(item))
            {
                // An action slice: no charge, a plain bubble rim; its label under an icon.
                if (rings) drawAmmoRing(cx,cy,ringRadius,0.f,0,crowd*frac*(hovered ? 1.15f : 1.f));
                if ((unsigned)tile<MAXTILES) { char const *label=gadgetAction(item);
                    minitext(int(cx)-int(std::strlen(label))*2,int(cy+ringRadius)+3,label,hovered ? 7 : 0,2+8+16); }
                continue;
            }
            int amount=0;
            float const fraction=slotFraction(*w,p,item,amount);
            if (rings) drawAmmoRing(cx,cy,ringRadius,fraction,amount,crowd*frac*(hovered ? 1.15f : 1.f));
            // The count under the ring: rounds, or a gadget's charge in percent.
            char text[12];
            if (w->gadgets) Bsnprintf(text,sizeof(text),"%d%%",int(std::lround(std::min(fraction,1.f)*100.f)));
            else Bsnprintf(text,sizeof(text),"%d",amount);
            minitext(int(cx)-int(std::strlen(text))*2,int(cy+ringRadius)+3,text,hovered ? 7 : selectable ? 0 : 13,2+8+16);
        }
        // The hovered slot's count large in the centre (else the weapon in hand).
        int const centreSlot=w->hovered>=0 && unsigned(w->hovered)<w->count ? w->hovered : -1;
        int centreItem=centreSlot>=0 ? w->slots[centreSlot] : -1;
        if (centreItem<0 && !w->gadgets)
            for (unsigned slot=0;slot<w->count;++slot)
                if (itemIsCurrent(p,w->slots[slot])) centreItem=w->slots[slot];
        if (centreItem>=0 && w->gadgets && gadgetAction(centreItem)) gametext_center(96,gadgetAction(centreItem));
        else if (centreItem>=0)
        {
            int amount=0;
            float const fraction=slotFraction(*w,p,centreItem,amount);
            char text[12];
            if (w->gadgets) Bsnprintf(text,sizeof(text),"%d%%",int(std::lround(std::min(fraction,1.f)*100.f)));
            else Bsnprintf(text,sizeof(text),"%d",amount);
            // Variants can share a key and ammo count. Identify the actual wheel choice.
            auto const entry=w->gadgets ? nullptr : itemEntry(centreItem);
            bool const labeled=entry && entry->label[0];
            if (labeled) gametext_center(86,entry->label);
            gametext_center(labeled ? 102 : 96,text);
        }
        // Teammates to teleport to, right of the ring: their name tags on dark rows, the hovered
        // one lit.
        if (!w->gadgets && w->playerCount && makeRingTiles())
        {
            float unitAcross, unitDown;
            rotatespriteUnitPixels(unitAcross,unitDown);
            float const stretch=unitDown/unitAcross;
            float const colX=160.f+stretch*ringUnits*WheelListCentre;
            minitext(int(colX)-16,int(100.f-ringUnits*(wheelListRowY(*w,0)+WheelListRow*.85f)),"TELEPORT",0,2+8+16);
            for (unsigned row=0;row<w->playerCount;++row)
            {
                bool const lit=int(row)==w->hoveredPlayer;
                float const y=100.f-ringUnits*wheelListRowY(*w,row);
                float const rowWidth=stretch*ringUnits*(WheelListCentre-WheelListLeft)*2.f, rowHeight=ringUnits*WheelListRow*.85f;
                // The row's backing: the small solid ring tile (6x7) in overlapping row-high squares.
                int const tile=RingTileBase+(lit ? RingYellow : RingTrack);
                for (float x=colX-rowWidth*.5f+rowHeight*.45f;x<=colX+rowWidth*.5f-rowHeight*.4f;x+=rowHeight*.8f)
                    rotatesprite_fs(int(std::lround(x*65536.f)),int(std::lround(y*65536.f)),int(rowHeight/7.f*65536.f),0,tile,
                                    lit ? 8 : 40,0,2+8+(lit ? 1 : 1|32));
                int const tag=G_NametagTile(w->players[row],false);
                if (tag>=0 && tilesiz[tag].y>0)
                {
                    float const scale=std::min(rowHeight*.75f/tilesiz[tag].y,rowWidth*.9f/std::max<int>(1,tilesiz[tag].x));
                    rotatesprite_fs(int(std::lround(colX*65536.f)),int(std::lround(y*65536.f)),int(scale*65536.f),0,tag,lit ? -16 : 0,0,2+8);
                }
            }
        }
        polymost_xrSpriteBounds=nullptr;
        float rect[4]={0,0,1,1};
        bool const visible=!wheelPanelBounds.empty() && rawInput.headValid;
        float halfWidth=.01f, halfHeight=.01f;
        XrPosef pose{}; pose.orientation.w=1;
        if (visible)
        {
            auto &b=wheelPanelBounds;
            b.x0-=2; b.y0-=2; b.x1+=2; b.y1+=2;
            b.uv(rect);
            // The ring radius is ringUnits 320x200 units down (the headset's UI surface is square).
            float unitAcross, unitDown;
            rotatespriteUnitPixels(unitAcross,unitDown);
            float const metresPerPixel=wheelRadius(*w,frac)/std::max(1.f,ringUnits*unitDown);
            float const x0=rect[0]*xdim, x1=rect[2]*xdim, y0=(1.f-rect[3])*ydim, y1=(1.f-rect[1])*ydim;
            halfWidth=(x1-x0)*.5f*metresPerPixel; halfHeight=(y1-y0)*.5f*metresPerPixel;
            float const dx=((x0+x1)*.5f-xdim*.5f)*metresPerPixel, dy=-((y0+y1)*.5f-ydim*.5f)*metresPerPixel;
            auto const c=wheelCentre(*w,frac);
            // On the bubbles' face (they sit 3.5 cm behind the slots), so the rings lie on their rims.
            float const depth=models ? -.033f : 0.f;
            pose.position={c.x+w->faceRight.x*dx+w->faceUp.x*dy+w->faceBack.x*depth,
                           c.y+w->faceRight.y*dx+w->faceUp.y*dy+w->faceBack.y*depth,
                           c.z+w->faceRight.z*dx+w->faceUp.z*dy+w->faceBack.z*depth};
            pose.orientation=quatFromAxes(w->faceRight,w->faceUp,w->faceBack);
        }
        // Placed in the world like the crosshair: depth-tested against the weapon models and bubbles
        // (never floating over them), and part of the eye picture the desktop mirrors.
        float matrices[2][16]={};
        bool const world=visible && crosshairViews.valid;
        if (world)
        {
            auto const &body=crosshairViews.body;
            auto const tracking=multiply(pitchRoll(nativePitch(body.horizon),body.roll),inverseYaw);
            float const yaw=fix16_to_float(body.angle)*Pi/1024.f, co=std::cos(yaw), si=std::sin(yaw);
            auto const toBuild=[&](XrVector3f v) {
                v=rotate(tracking,v);
                return XrVector3f{(-v.z*co-v.x*si)*UnitsPerMetre,(-v.z*si+v.x*co)*UnitsPerMetre,-v.y*ZUnitsPerMetre};
            };
            auto const d=toBuild({pose.position.x-origin.x,pose.position.y-origin.y,pose.position.z-origin.z});
            XrVector3f const point={body.pos.x+d.x,body.pos.y+d.y,body.pos.z+d.z};
            auto right=toBuild(w->faceRight), up=toBuild(w->faceUp);
            right={right.x*halfWidth,right.y*halfWidth,right.z*halfWidth};
            up={up.x*halfHeight,up.y*halfHeight,up.z*halfHeight};
            for (int eye=0;eye<2;++eye)
            {
                auto const &m=crosshairViews.matrix[eye]; auto const e=crosshairViews.eye[eye];
                float const columns[4][4]={{right.x,right.y,right.z,0},{up.x,up.y,up.z,0},{0,0,0,0},
                                          {point.x-e.x,point.y-e.y,point.z-e.z,1}};
                for (int column=0;column<4;++column)
                    for (int row=0;row<4;++row)
                        for (int k=0;k<4;++k) matrices[eye][column*4+row]+=m[k*4+row]*columns[column][k];
            }
        }
        std::string error;
        if (!menuRuntime->flushMenuOverlay(pose,halfWidth,halfHeight,visible,error,nullptr,world ? &matrices[0][0] : nullptr,rect,false,!world))
        { G_XRCancelMenuPresentation(); sdlayer_xr_disableWorld(error.c_str()); return; }
    }
}

namespace
{
// Test-only target ownership, not a renderer/state recorder. Native reference
// emission copies the actual eye into another RGBA8/D24 array layer; frozen
// model or world MASK inputs are compared with replay on the untouched XR target.
struct NativeOracleTarget
{
    GLuint fbo=0, color=0, depth=0;
    GLint read=0, draw=0;
    NativeOracleTarget()
    {
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read); glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);
        GLint active, array; glGetIntegerv(GL_ACTIVE_TEXTURE,&active); glActiveTexture(GL_TEXTURE0);
        glGetIntegerv(GL_TEXTURE_BINDING_2D_ARRAY,&array);
        glGenFramebuffers(1,&fbo); glGenTextures(1,&color); glGenTextures(1,&depth);
        glBindTexture(GL_TEXTURE_2D_ARRAY,color);
        glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,xdim,ydim,2,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        glBindTexture(GL_TEXTURE_2D_ARRAY,depth);
        glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_DEPTH24_STENCIL8,xdim,ydim,2,0,GL_DEPTH_STENCIL,GL_UNSIGNED_INT_24_8,nullptr);
        glBindTexture(GL_TEXTURE_2D_ARRAY,array); glActiveTexture(active);
    }
    bool copyEye(unsigned eye,std::string &error)
    {
        GLint source; glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&source);
        glBindFramebuffer(GL_READ_FRAMEBUFFER,source); glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);
        glFramebufferTextureLayer(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,color,0,eye);
        glFramebufferTextureLayer(GL_DRAW_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,depth,0,eye);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        if (glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
        { error="native reference framebuffer incomplete"; return false; }
        glBlitFramebuffer(0,0,xdim,ydim,0,0,xdim,ydim,GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT,GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        if (glGetError()!=GL_NO_ERROR) { error="native reference target copy failed"; return false; }
        return true;
    }
    ~NativeOracleTarget()
    {
        glBindFramebuffer(GL_READ_FRAMEBUFFER,read); glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);
        if (fbo) glDeleteFramebuffers(1,&fbo);
        if (color) glDeleteTextures(1,&color);
        if (depth) glDeleteTextures(1,&depth);
    }
};

bool prepareHandModel(HandModelSample &sample, WeaponVisual const &visual=crosshairViews.weapon)
{
    bool const offHand=&visual==&crosshairViews.offWeapon;
    if (offHand && (!visual.selected || !visual.valid)) return false;   // akimbo: only on the off hand's resolved muzzle
    if (fistMode()) return false;   // the bare hand is the weapon
    auto weapon=sdlayer_xr_option("EDUKE32_XR_WEAPON");
    if (!G_XRModelsEnabled() || !weapon || Bstrcmp(weapon,"1") || !overlayEnabled()
        || !usemodels || aimHand()<0 || !localAimCamera() || !aimPoseUsable() || !handShotsRequested()
        || !G_VRShotValid(myconnectindex))
    {
        char why[96];
        Bsnprintf(why,sizeof(why),"prepareHandModel#1 local=%d pose=%d shots=%d ready=%d enabled=%d",
                  localAimCamera(),aimPoseUsable(),handShotsRequested(),G_VRShotValid(myconnectindex),
                  G_VRShotEnabled(myconnectindex));
        heldReject(why);
        return false;
    }
    if (effectiveWeaponFamily()==XRWeaponFamily::HudMapped ? !P_XRMappedPresentation(sample.presentation)
                                                          : !P_XRWeaponPresentation(sample.presentation)) { heldReject("prepareHandModel#2"); return false; }

    sample.context.palette=sample.presentation.palette;
    sample.context.shade=sample.presentation.shade;

    bool clamped;
    sample.shot=G_VRGetShotInput(myconnectindex);
    if (visual.selected)
    {
        if (!visual.valid || visual.hand!=(offHand ? akimboOffHand() : aimHand()) || visual.family!=sample.presentation.family) { heldReject("prepareHandModel#3"); return false; }
        sample.shot=visual.ray; sample.root=visual.root; sample.fraction=visual.fraction; sample.sector=visual.sector;
    }
    else if (!G_VRResolveShot(myconnectindex,sample.root,sample.sector,clamped)) { heldReject("prepareHandModel#4"); return false; }
    // Reuse the current native pickup DEF routing, loader and skin cache.
    // This opt-in contract uses the supplied 64-model-units/metre MD3 assets.
    int const modelTile=weaponModelTile(sample.presentation.family);
    int const tile=Ptile2tile(modelTile,sample.context.palette);
    sample.context.modelid=md_tilehasmodel(modelTile,sample.context.palette);
    sample.context.skinnum=tile2model[tile].skinnum;
    char name[16];
    auto const &shotFlash=handFlashes[offHand];
    int const counter=sample.presentation.counter;
    if (counter) Bsnprintf(name,sizeof(name),sample.presentation.family==XRWeaponFamily::AARpg
        || counter<(sample.presentation.family==XRWeaponFamily::AAPistol ? 6 : 5) ? "fire_%02d" : "reload_%02d",counter);
    else Bstrcpy(name,"rest");
    int frame=md3_getframeindex(sample.context.modelid,name);
    // A HUD-mapped model whose map names frames follows the HUD sprite frame on screen.
    if (sample.presentation.family==XRWeaponFamily::HudMapped && (unsigned)hudPredictedFrame<hudFrameNames.size())
    {
        int const mapped=md3_getframeindex(sample.context.modelid,hudFrameNames[hudPredictedFrame].c_str());
        if (mapped>=0) frame=mapped;
    }
    // Temporary AMC pickups share a HUD state. Animate from the game counter
    // when no named HUD pose was observed, including swings without shots.
    if (sample.presentation.family==XRWeaponFamily::HudMapped && hudPredictedFrame==PickupCounterFrame)
    {
        int const step=counter>0 && counter<=3 ? counter : shotFlashFresh(offHand) ? 1 : 0;
        static char const *const frames[]={"rest","fire_01","fire_02","fire_03"};
        frame=md3_getframeindex(sample.context.modelid,frames[step]);
        if (frame<0) frame=md3_getframeindex(sample.context.modelid,"rest");
    }
    // A solid pickup has no moving parts: at rest, its flash on the shot.
    if (sample.presentation.family==XRWeaponFamily::HudMapped && isFatTile(hudMappedModelTile()))
    {
        int const flash=shotFlashFresh(offHand) ? md3_getframeindex(sample.context.modelid,"fire_01") : -1;
        frame=flash>=0 ? flash : std::max(0,md3_getframeindex(sample.context.modelid,"rest"));
    }
    // A game that draws a shot on its idle HUD tile (A.W.O.L.'s SPAS-12, M4, AK-47, RPG-7): the shot itself shows
    // the model's first shot frame (its muzzle flash) for two game tics.
    if (sample.presentation.family==XRWeaponFamily::HudMapped && shotFlashFresh(offHand)
        && (unsigned)hudPredictedFrame<hudFrameNames.size() && hudFrameNames[hudPredictedFrame]=="rest")
    {
        int const flash=md3_getframeindex(sample.context.modelid,"fire_01");
        if (flash>=0)
        {
            frame=flash;
            if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
            {
                static uint32_t lastShot;
                if (lastShot!=shotFlash.count) LOG_F(INFO,"OpenXR shot flash: fire_01 on the shot (HUD frame %s).",
                                                     (unsigned)hudPredictedFrame<hudFrameNames.size() ? hudFrameNames[hudPredictedFrame].c_str() : "-");
                lastShot=shotFlash.count;
            }
        }
    }
    // Both Penetrators draw the same HUD tiles. A shared weapon counter
    // must not flash the idle hand when the other hand fires.
    if (FURY && g_player[myconnectindex].ps->curr_weapon==3 && akimboActive() &&
        sample.presentation.family==XRWeaponFamily::HudMapped &&
        (unsigned(hudPredictedFrame)>=hudFrameNames.size() || hudFrameNames[hudPredictedFrame]=="rest"))
    {
        int const own=md3_getframeindex(sample.context.modelid,shotFlashFresh(offHand) ? "fire_01" : "rest");
        if (own>=0) frame=own;
    }
    // Counter-keyed stock sets name the whole native cycle fire_NN and may
    // author only key counters: hold the nearest earlier authored frame.
    if (frame<0 && (sample.presentation.family==XRWeaponFamily::StockHeld
                    || sample.presentation.family==XRWeaponFamily::HudMapped
                    || (sample.presentation.family==XRWeaponFamily::StockPistol && md3_gettagposition(sample.context.modelid,"tag_support",&sample.grip))))
    {
        for (int c=counter;c>0 && frame<0;--c)
        {
            Bsprintf(name,"fire_%02d",c);
            frame=md3_getframeindex(sample.context.modelid,name);
        }
        if (frame<0) frame=std::max(0,md3_getframeindex(sample.context.modelid,"rest"));
    }
    // The devastator fires its pods in turn on the same counters: the second pod's cycle is the model's alt_NN
    // frames (the nearest earlier authored one), when it has them.
    if (counter>0 && g_player[myconnectindex].ps->curr_weapon==DEVISTATOR_WEAPON && g_player[myconnectindex].ps->hbomb_hold_delay)
        for (int c=counter;c>0;--c)
        {
            Bsnprintf(name,sizeof(name),"alt_%02d",c);
            int const alt=md3_getframeindex(sample.context.modelid,name);
            if (alt>=0) { frame=alt; break; }
        }
    // Tracking supplies the swing. Keep the mesh fixed in the palm and
    // sample only the electric effect, even while the CON plays its strike.
    if (!offHand && meleeSwingWeapon() && g_player[myconnectindex].ps->curr_weapon==xrMelee.weapon)
    {
        int const rest=md3_getframeindex(sample.context.modelid,"rest");
        if (rest>=0) frame=rest;
        auto const p=g_player[myconnectindex].ps;
        if (FURY && p->curr_weapon==0 && (counter>0 || xrMelee.swinging ||
            Gv_GetVarByLabel("press_alt",0,p->i,myconnectindex)>0))
        {
            Bsnprintf(name,sizeof(name),"fire_%02d",25+int((unsigned(totalclock)/4)%3));
            int const spark=md3_getframeindex(sample.context.modelid,name);
            if (spark>=0) frame=spark;
        }
    }
    if (frame<0 && counter==0 && sample.presentation.family==XRWeaponFamily::StockPistol) frame=0; // Legacy stock idle only.
    if (frame<0) { heldReject("prepareHandModel#5"); return false; } // Positive counters never silently substitute rest.
    sample.context.cframe=sample.context.nframe=frame;
    if (!offHand && archery())
    {
        // The string follows the hand: between the model's nocked and full-draw frames (its arrow is in both).
        auto const index=[&](char const *n) { return md3_getframeindex(sample.context.modelid,n); };
        int const rest=index("rest"), nocked=index("draw_00"), full=index("draw_full");
        frame=rest>=0 ? rest : 0;
        sample.context.interpol=0.f;
        sample.context.cframe=sample.context.nframe=frame;
        if ((xrBow.held || xrBow.hover) && nocked>=0 && full>=0)
        {
            sample.context.cframe=nocked; sample.context.nframe=full;
            sample.context.interpol=std::max(0.f,std::min(1.f,xrBow.draw/xrBow.full));
        }
        else if (xrBow.held && xrBow.draw>.05f)
        {
            int const own=index(xrBow.draw>.15f ? "fire_07" : xrBow.draw>.1f ? "fire_06" : "fire_05");
            if (own>=0) sample.context.cframe=sample.context.nframe=own;
        }
    }
    if (offHand) sample.context.instance=123;   // its own interpolation state
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD") && !offHand)
    {
        static int lastWeapon=-1, lastFrame=-1, lastModel=-1, lastHudFrame=-2;
        int const weapon=g_player[myconnectindex].ps->curr_weapon;
        // Also when only the HUD-tile map's frame changes (an overlay flash over a shot frame the model already
        // shows: the same model frame, a different HUD frame).
        int const hudFrame=sample.presentation.family==XRWeaponFamily::HudMapped ? hudPredictedFrame : -1;
        if (weapon!=lastWeapon || frame!=lastFrame || sample.context.modelid!=lastModel || hudFrame!=lastHudFrame)
            LOG_F(INFO,"OpenXR held model: weapon=%d family=%d model=%d frame=%d counter=%d hudframe=%s.",weapon,
                  int(sample.presentation.family),sample.context.modelid,frame,counter,
                  sample.presentation.family==XRWeaponFamily::HudMapped && (unsigned)hudPredictedFrame<hudFrameNames.size()
                      ? hudFrameNames[hudPredictedFrame].c_str() : "-");
        lastWeapon=weapon; lastFrame=frame; lastModel=sample.context.modelid; lastHudFrame=hudFrame;
    }
    if (!md3_gettagposition(sample.context.modelid,"tag_muzzle",&sample.pivot)
        || (!md3_gettagposition(sample.context.modelid,"tag_grip",&sample.grip)
            && sample.presentation.family!=XRWeaponFamily::StockHeld
            && sample.presentation.family!=XRWeaponFamily::HudMapped)) { heldReject("prepareHandModel#6"); return false; }
    sample.context.modelToEye[0]=sample.context.modelToEye[5]=sample.context.modelToEye[10]=sample.context.modelToEye[15]=1.f;
    if (!md3_preflightcontext(&sample.context))
    {
        static int reportedModel=-2;
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD") && reportedModel!=sample.context.modelid)
            LOG_F(INFO,"OpenXR held model rejected: model=%d frame=%d skin=%d (preflight).",
                  sample.context.modelid,frame,sample.context.skinnum);
        reportedModel=sample.context.modelid;
        { heldReject("prepareHandModel#7"); return false; }
    }
    if (visual.selected)
    {
        if (visual.model!=sample.context.modelid) { heldReject("prepareHandModel#8"); return false; }
        for (unsigned axis=0;axis<3;++axis) sample.basis[axis]=visual.basis[axis];
        return true;
    }

    XrVector3f forward={float(sample.shot.direction[0]),float(sample.shot.direction[1]),-float(sample.shot.direction[2])};
    float length=std::sqrt(dot(forward,forward));
    if (!(length>0.f)) { heldReject("prepareHandModel#9"); return false; }
    forward={forward.x/length,forward.y/length,forward.z/length};
    // Legacy aim-point presentation retains its existing orientation policy.
    auto const p=g_player[myconnectindex].ps;
    float const yaw=fix16_to_float(p->q16ang)*Pi/1024.f-aimYawOffset, co=std::cos(yaw), si=std::sin(yaw);
    auto const tracking=multiply(pitchRoll(nativePitch(p->q16horiz)-aimPitchOffset,gtang),inverseYaw);
    auto const r=rotate(multiply(tracking,rawInput.hands[aimHand()].aimPose.orientation),{1,0,0});
    XrVector3f right={-r.z*co-r.x*si,-r.z*si+r.x*co,r.y};
    float const along=dot(right,forward);
    right={right.x-forward.x*along,right.y-forward.y*along,right.z-forward.z*along};
    length=std::sqrt(dot(right,right));
    if (!(length>1e-4f)) { heldReject("prepareHandModel#10"); return false; }
    right={right.x/length,right.y/length,right.z/length};
    auto const up=cross(forward,right);
    XrVector3f const axes[3]={forward,right,up};
    for (int i=0;i<3;++i)
        sample.basis[i]={axes[i].x*UnitsPerMetre/64.f,axes[i].y*UnitsPerMetre/64.f,-axes[i].z*ZUnitsPerMetre/64.f};
    return true;
}

// A weapon that has a 3D model keeps it: when the exact shot-resolved presentation declines a
// frame (muzzle inside a wall, an unvalidated shot sample, an animation counter the adapter does
// not cover, shrunk or tinted HUD states...), the same model sits on the controller's grip/aim
// pose in its rest frame instead of falling back to the 2D sprite. Shots are unaffected (they
// keep their own validated path). Only states where Duke shows no weapon at all draw none.
bool prepareHandModelFallback(HandModelSample &sample, Camera const &body, eduke_xr::Runtime *runtime)
{
    auto const p=g_player[myconnectindex].ps;
    auto const option=sdlayer_xr_option("EDUKE32_XR_WEAPON");
    if (!G_XRModelsEnabled() || !usemodels || !option || Bstrcmp(option,"1") || aimHand()<0 || !overlayEnabled()
        || !recentered || !inputValid() || inputRuntime!=runtime || inputGeneration!=runtime->generation()
        || screenpeek!=myconnectindex || ud.overhead_on || ud.camerasprite>=0 || ud.drawweapon!=1
        || !(p->gm & MODE_GAME) || (p->gm & MODE_MENU) || p->newowner>=0 || p->over_shoulder_on || p->dead_flag
        || unsigned(p->i)>=MAXSPRITES || sprite[p->i].extra<=0 || p->holster_weapon || footWeapon(p->curr_weapon) || fistMode()
        // Duke puts the weapon away to tip, use an access card or punch a button.
        || p->tipincs || p->access_incs || p->fist_incs || p->knuckle_incs
        || unsigned(body.sector)>=unsigned(numsectors)) return false;
    auto const family=effectiveWeaponFamily();
    if (family==XRWeaponFamily::Unsupported) return false;
    int const modelTile=weaponModelTile(family);
    if (md_tilehasmodel(modelTile,0)<0) return false;
    if (!(family==XRWeaponFamily::HudMapped ? P_XRMappedPresentation(sample.presentation) : P_XRWeaponPresentation(sample.presentation)))
        sample.presentation={0,min<int32_t>(sprite[p->i].shade,24),0,0,family};
    sample.presentation.family=family;
    sample.presentation.counter=0;   // rest frame
    int const hand=aimHand();
    vec3f_t muzzle{}, palm{}; XrVector3f position; int model;
    if (!weaponMuzzle(family,hand,model,muzzle,palm,position) || model<0) return false;
    sample.context.palette=sample.presentation.palette;
    sample.context.shade=sample.presentation.shade;
    sample.context.modelid=md_tilehasmodel(modelTile,sample.context.palette);
    if (sample.context.modelid<0) { sample.context.palette=0; sample.context.modelid=model; }
    sample.context.skinnum=tile2model[Ptile2tile(modelTile,sample.context.palette)].skinnum;
    int const frame=std::max(0,md3_getframeindex(sample.context.modelid,"rest"));
    sample.context.cframe=sample.context.nframe=frame;
    sample.context.interpol=0.f;
    sample.pivot=muzzle;
    if (!md3_gettagposition(sample.context.modelid,"tag_grip",&sample.grip)) sample.grip=palm;
    heldModelTransform(body,position,rawInput.hands[hand].aimPose.orientation,sample.root,sample.basis);
    sample.sector=body.sector;
    updatesector(sample.root.x,sample.root.y,&sample.sector);
    if (sample.sector<0) sample.sector=body.sector;
    sample.context.modelToEye[0]=sample.context.modelToEye[5]=sample.context.modelToEye[10]=sample.context.modelToEye[15]=1.f;
    if (!md3_preflightcontext(&sample.context)) return false;
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
    {
        static int lastWeapon=-1;
        if (p->curr_weapon!=lastWeapon) LOG_F(INFO,"OpenXR held model fallback: weapon=%d family=%d model=%d.",p->curr_weapon,int(family),sample.context.modelid);
        lastWeapon=p->curr_weapon;
    }
    return true;
}

void worldModelMatrix(WorldModelSample &sample, vec3_t const &camera)
{
    float toEye[16]; polymost_xrRelativeWorldToEye(toEye);
    float local[16]={};
    for (int column=0;column<3;++column)
    {
        local[column*4]=sample.basis[column].x;
        local[column*4+1]=sample.basis[column].y;
        local[column*4+2]=sample.basis[column].z;
    }
    local[12]=float(int64_t(sample.root.x)-camera.x)+sample.fraction.x;
    local[13]=float(int64_t(sample.root.y)-camera.y)+sample.fraction.y;
    local[14]=float(int64_t(sample.root.z)-camera.z)+sample.fraction.z;
    float const pivot[3]={sample.pivot.x,sample.pivot.y,sample.pivot.z};
    for (int column=0;column<3;++column)
        for (int row=0;row<3;++row) local[12+row]-=local[column*4+row]*pivot[column];
    local[15]=1.f;
    for (int column=0;column<4;++column)
        for (int row=0;row<4;++row)
        {
            sample.context.modelToEye[column*4+row]=0;
            for (int k=0;k<4;++k) sample.context.modelToEye[column*4+row]+=toEye[k*4+row]*local[column*4+k];
        }
}
void worldModelMatrix(WorldModelSample &sample, Eye const &eye) { worldModelMatrix(sample,eye.camera.pos); }

// ---- Model viewer (-vrmodelview SPEC; tools/vr/modelview.py) ----
// Draws held weapon models and the hands holding them with the game's own VR model path
// (heldMuzzlePosition / heldModelTransform, the rig's hold and support poses through
// heldModelFrame / placeHandJoints / skinHandShell, makeEye / eyeState, worldModelMatrix and
// polymost_md3drawcontext) for synthetic head and controller poses, without an OpenXR session,
// a level or game logic. A one-sector board loaded with engineLoadBoard gives the camera and the
// model fog a sector. Each view is written as a PPM over a key colour, with a text report.
struct MvView
{
    std::string name;
    bool orbit=false, hands=true;
    int sights=0;          // 1: down the iron sights, 2: through the scope's eyepiece (the eye on the line, relief behind it)
    float relief=.25f, sightsFov=30.f;
    float head[6]{};
    float fov[4]{-.74f,.74f,.78f,-.78f};   // OpenXR angles (radians): left, right, up, down
    float orbitYaw=0.f, orbitPitch=0.f, orbitFov=12.f;
};
struct MvWeapon
{
    std::string label, frame="rest", what;   // what: a tile number, hold:NAME (the rig's hold_NAME) or hud:N (HUD tile N's model)
    int sprite=-1;
    bool support=true, offhand=false;
    float trigger=0.f;
    float grip[6]{.15f,1.30f,-.40f,0,0,0};
    float off[6]{-.45f,.9f,.1f,0,0,0};
    std::vector<MvView> views;
};
struct MvSpec
{
    int width=1280, height=800, shade=0, hand=1, eye=-1;   // eye: -1 left, 1 right, 0 centre
    float ipd=.063f;
    uint8_t key[3]={255,0,255};
    std::string out=".", map="modelview.map", list, hands;   // hands: a character's own hands (the rig's charname)
    std::vector<MvWeapon> weapons;
};

// tools/vr/smoke_xr_scene.py quat(): yaw about +Y, then pitch about +X, then roll about +Z (degrees).
static XrPosef mvPose(float const v[6])
{
    float const y=v[3]*Pi/360.f, p=v[4]*Pi/360.f, r=v[5]*Pi/360.f;
    XrPosef pose{};
    pose.orientation=multiply(multiply({0,std::sin(y),0,std::cos(y)},{std::sin(p),0,0,std::cos(p)}),{0,0,std::sin(r),std::cos(r)});
    pose.position={v[0],v[1],v[2]};
    return pose;
}

static bool mvReadSpec(char const *path, MvSpec &spec, std::string &error)
{
    FILE *file=std::fopen(path,"r");
    if (!file) { error=std::string("cannot open ")+path; return false; }
    char line[1024];
    unsigned number=0;
    bool good=true;
    while (good && std::fgets(line,sizeof(line),file))
    {
        ++number;
        char word[64]={}, name[256]={};
        if (std::sscanf(line,"%63s",word)!=1 || word[0]=='#') continue;
        MvWeapon *const w=spec.weapons.empty() ? nullptr : &spec.weapons.back();
        auto six=[&](char const *rest,float *v) { return std::sscanf(rest,"%*s %f %f %f %f %f %f",v,v+1,v+2,v+3,v+4,v+5)==6; };
        if (!Bstrcmp(word,"size")) good=std::sscanf(line,"%*s %d %d",&spec.width,&spec.height)==2 && spec.width>=64 && spec.height>=64;
        else if (!Bstrcmp(word,"out")) { good=std::sscanf(line,"%*s %255s",name)==1; spec.out=name; }
        else if (!Bstrcmp(word,"list")) { good=std::sscanf(line,"%*s %255s",name)==1; spec.list=name; }
        else if (!Bstrcmp(word,"hands")) { good=std::sscanf(line,"%*s %255s",name)==1; spec.hands=name; }
        else if (!Bstrcmp(word,"map")) { good=std::sscanf(line,"%*s %255s",name)==1; spec.map=name; }
        else if (!Bstrcmp(word,"shade")) good=std::sscanf(line,"%*s %d",&spec.shade)==1;
        else if (!Bstrcmp(word,"hand")) good=std::sscanf(line,"%*s %d",&spec.hand)==1 && unsigned(spec.hand)<2;
        else if (!Bstrcmp(word,"ipd")) good=std::sscanf(line,"%*s %f",&spec.ipd)==1;
        else if (!Bstrcmp(word,"eye")) { good=std::sscanf(line,"%*s %255s",name)==1; spec.eye=!Bstrcmp(name,"left") ? -1 : !Bstrcmp(name,"right") ? 1 : 0; }
        else if (!Bstrcmp(word,"key"))
        {
            int r,g,b; good=std::sscanf(line,"%*s %d %d %d",&r,&g,&b)==3;
            spec.key[0]=uint8_t(r); spec.key[1]=uint8_t(g); spec.key[2]=uint8_t(b);
        }
        else if (!Bstrcmp(word,"weapon"))
        {
            MvWeapon weapon;
            char frame[64]="rest", what[96]="";
            good=std::sscanf(line,"%*s %255s %95s %63s",name,what,frame)>=2;
            weapon.label=name; weapon.frame=frame; weapon.what=what;
            spec.weapons.push_back(weapon);
        }
        else if (!w) good=false;
        else if (!Bstrcmp(word,"grip")) good=six(line,w->grip);
        else if (!Bstrcmp(word,"offhand")) w->offhand=six(line,w->off);
        else if (!Bstrcmp(word,"support")) { int v; good=std::sscanf(line,"%*s %d",&v)==1; w->support=v!=0; }
        else if (!Bstrcmp(word,"trigger")) good=std::sscanf(line,"%*s %f",&w->trigger)==1;
        else if (!Bstrcmp(word,"sprite")) good=std::sscanf(line,"%*s %d",&w->sprite)==1;
        else if (!Bstrcmp(word,"view"))
        {
            // view NAME head X Y Z YAW PITCH ROLL LEFT RIGHT UP DOWN HANDS
            // view NAME orbit YAW PITCH FOV_DEGREES HANDS
            MvView v; char kind[16]={}; int hands=1;
            float *h=v.head, *f=v.fov;
            if (std::sscanf(line,"%*s %255s %15s",name,kind)!=2) { good=false; break; }
            v.name=name;
            if (!Bstrcmp(kind,"head"))
                good=std::sscanf(line,"%*s %*s %*s %f %f %f %f %f %f %f %f %f %f %d",h,h+1,h+2,h+3,h+4,h+5,f,f+1,f+2,f+3,&hands)==11;
            else if (!Bstrcmp(kind,"sights") || !Bstrcmp(kind,"scope"))
            {
                // view NAME sights|scope RELIEF FOV_DEGREES HANDS: the eye on the sight line (scope: its axis), RELIEF
                // metres behind the rear sight (the eyepiece), looking along it.
                v.sights=kind[1]=='i' ? 1 : 2;
                good=std::sscanf(line,"%*s %*s %*s %f %f %d",&v.relief,&v.sightsFov,&hands)==3;
            }
            else if (!Bstrcmp(kind,"orbit"))
            {
                v.orbit=true;
                good=std::sscanf(line,"%*s %*s %*s %f %f %f %d",&v.orbitYaw,&v.orbitPitch,&v.orbitFov,&hands)==4;
            }
            else good=false;
            v.hands=hands!=0;
            w->views.push_back(v);
        }
        else good=false;
    }
    std::fclose(file);
    if (!good) error="bad line "+std::to_string(number)+": "+line;
    return good;
}

// A Build vector as metres in a right-handed physical frame (east, south, down).
static XrVector3f mvMetres(float x, float y, float z) { return {x/UnitsPerMetre,y/UnitsPerMetre,z/ZUnitsPerMetre}; }
static XrVector3f mvUnit(XrVector3f v) { float const l=std::sqrt(dot(v,v)); return l>0.f ? XrVector3f{v.x/l,v.y/l,v.z/l} : v; }
static float mvDegrees(float radians) { return radians*180.f/Pi; }
static double mvNow() { return double(timerGetNanoTicks())*1000.0/double(timerGetNanoTickRate()); }

struct MvHands
{
    HandSegmentSample shell[2];
    std::vector<vec3f_t> deformed[2];
    std::vector<HandSegmentSample> segments;
    bool drawn[2]{}, shellUsed[2]{};
    HandRoots roots[2];
    HandBases bases[2];
    std::string source[2];
};

// One hand from a rig pose: the skinned shell, else the rig's segments (as prepareHandSegments).
static bool mvHand(MvHands &hands, unsigned side, HandRig const &rig, HandJoints const &joints, bool weaponFrame,
                   HandFrame const &frame, int shade, int16_t sector)
{
    placeHandJoints(joints,weaponFrame,frame,hands.roots[side],hands.bases[side]);
    if (skinHandShell(hands.shell[side],hands.deformed[side],rig.shell[side],rig.shellTile[side],hands.roots[side],hands.bases[side],
                      shade,16+side*32,sector))
        return hands.drawn[side]=hands.shellUsed[side]=true;
    unsigned count=0;
    for (auto const &segment:rig.segments[side])
    {
        int const modelid=md_tilehasmodel(segment.tile,0);
        if (modelid<0) continue;
        HandSegmentSample sample;
        sample.context.instance=16+side*32+count;
        sample.context.modelid=modelid;
        sample.context.skinnum=tile2model[Ptile2tile(segment.tile,0)].skinnum;
        sample.context.shade=shade;
        sample.context.modelToEye[0]=sample.context.modelToEye[5]=sample.context.modelToEye[10]=sample.context.modelToEye[15]=1.f;
        if (!md3_preflightcontext(&sample.context)) continue;
        sample.root=hands.roots[side][segment.joint];
        for (unsigned axis=0;axis<3;++axis) sample.basis[axis]=hands.bases[side][segment.joint][axis];
        sample.sector=sector;
        hands.segments.push_back(sample);
        ++count;
    }
    return hands.drawn[side]=count>0;
}

static bool mvRender(MvSpec const &spec, std::vector<WorldModelSample *> const &models, Camera const &body,
                     XrPosef const &head, float const fov[4], float eyeOffset, std::string const &path, std::string &error)
{
    XrView view{};
    view.type=XR_TYPE_VIEW;
    auto const side=rotate(head.orientation,{eyeOffset,0,0});
    view.pose.orientation=head.orientation;
    view.pose.position={head.position.x+side.x,head.position.y+side.y,head.position.z+side.z};
    view.fov.angleLeft=fov[0]; view.fov.angleRight=fov[1]; view.fov.angleUp=fov[2]; view.fov.angleDown=fov[3];
    Eye eye;
    char const *rejection=nullptr;
    headShift={0,0};
    if (!makeEye(view,body,float(xdim)/float(ydim),eye,rejection)) { error=std::string("eye rejected: ")+(rejection ? rejection : "?"); return false; }
    videoSetViewableArea(0,0,xdim-1,ydim-1);
    eyeState(eye);
    // Rooms once (native GL state for the masks phase), then only the models on the key colour.
    renderDrawRoomsQ16(eye.camera.pos.x,eye.camera.pos.y,eye.camera.pos.z,eye.camera.angle,eye.camera.horizon,eye.camera.sector);
    glClearColor(spec.key[0]/255.f,spec.key[1]/255.f,spec.key[2]/255.f,1.f);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    eyeState(eye);
    renderPrepareMasksQ16(eye.camera.pos.x,eye.camera.pos.y,eye.camera.pos.z,eye.camera.angle,eye.camera.horizon,eye.camera.sector);
    bool good=true;
    for (auto model:models)
    {
        worldModelMatrix(*model,eye);
        if (!polymost_xrBeginModelDraw(model->context.shade,model->context.palette,model->sector))
        { good=false; error="polymost_xrBeginModelDraw refused"; break; }
        good=polymost_md3drawcontext(&model->context)!=0;
        polymost_xrEndModelDraw();
        if (!good) { error="model "+std::to_string(model->context.modelid)+" was not drawn"; break; }
    }
    polymost_xrProjectionReset();
    glFinish();
    return good && eduke_xr::captureFramebuffer(path.c_str(),xdim,ydim,error);
}

// The ART tile as the pickup sprite shows it (game palette, transparent texels in the key colour).
static bool mvWriteTile(MvSpec const &spec, int tile, std::string const &path)
{
    if (unsigned(tile)>=MAXTILES || tilesiz[tile].x<=0 || tilesiz[tile].y<=0 || !tileLoad(tile) || !waloff[tile]) return false;
    int const w=tilesiz[tile].x, h=tilesiz[tile].y;
    FILE *file=std::fopen(path.c_str(),"wb");
    if (!file) return false;
    std::fprintf(file,"P6\n%d %d\n255\n",w,h);
    auto const pixels=(uint8_t const *)waloff[tile];
    for (int y=0;y<h;++y)
        for (int x=0;x<w;++x)
        {
            uint8_t const index=pixels[x*h+y];
            uint8_t const rgb[3]={uint8_t(index==255 ? spec.key[0] : curpalette[index].r),uint8_t(index==255 ? spec.key[1] : curpalette[index].g),
                                  uint8_t(index==255 ? spec.key[2] : curpalette[index].b)};
            std::fwrite(rgb,1,3,file);
        }
    std::fclose(file);
    return true;
}

static int mvRun(char const *specPath)
{
    double const start=mvNow();
    MvSpec spec;
    std::string error;
    if (!mvReadSpec(specPath,spec,error)) { LOG_F(ERROR,"Model view: %s",error.c_str()); return 2; }
    if (videoGetRenderMode()!=REND_POLYMOST) { LOG_F(ERROR,"Model view: needs the GL renderer."); return 3; }
    if ((xdim!=spec.width || ydim!=spec.height) && videoSetGameMode(0,spec.width,spec.height,32,1)<0)
    { LOG_F(ERROR,"Model view: cannot set %dx%d.",spec.width,spec.height); return 3; }
    vec3_t start3{}; int16_t angle=0, sector=-1;
    if (engineLoadBoard(spec.map.c_str(),0,&start3,&angle,&sector)<0 || numsectors<1)
    { LOG_F(ERROR,"Model view: cannot load the board %s.",spec.map.c_str()); return 3; }
    // Body camera at the tracking origin, level, facing Build angle 0; tracking yaw identity.
    origin={0,0,0}; inverseYaw={0,0,0,1};
    UnitsPerMetre=DukeUnitsPerMetre; ZUnitsPerMetre=DukeZUnitsPerMetre;
    Camera const body{{0,0,0},0,F16(100),0,0.f};
    if (updatesector(0,0,&sector), sector!=0) { LOG_F(ERROR,"Model view: the board's sector 0 must hold the origin."); return 3; }
    auto const *rig=handRig();
    // --hands NAME: that character's own hands (the rig's charshell / charname lines) in place of the shared ones.
    static HandRig characterRig;
    std::string handsUsed=rig ? "shared" : "none";
    if (rig && !spec.hands.empty() && Bstrcasecmp(spec.hands.c_str(),"default"))
    {
        int character=-1;
        for (auto const &c:rig->charNames) if (!Bstrcasecmp(c.second.c_str(),spec.hands.c_str())) character=c.first;
        // A look by its folder name (james_bionic): that look's hands, whatever its game condition.
        for (auto const &look:rig->looks)
            if (!Bstrcasecmp(look.name.c_str(),spec.hands.c_str()) && look.tile[0]>=0 && look.tile[1]>=0)
            {
                characterRig=*rig;
                for (unsigned side=0;side<2;++side) { characterRig.shellTile[side]=look.tile[side]; characterRig.shell[side]=look.shell[side]; }
                rig=&characterRig;
                handsUsed=spec.hands+" (look of "+rig->charVar+" "+std::to_string(look.character)+")";
                character=-2;
                break;
            }
        if (character!=-2)
        {
            if (character<0 && spec.hands[0]>='0' && spec.hands[0]<='9') character=std::atoi(spec.hands.c_str());
            if (character<0 || characterShellTile(*rig,character,0)<0 || characterShellTile(*rig,character,1)<0)
            {
                std::string known;
                for (auto const &c:rig->charNames)
                    if (characterShellTile(*rig,c.first,0)>=0) known+=" "+c.second+"("+std::to_string(c.first)+")";
                LOG_F(ERROR,"Model view: no hands \"%s\" in this set's hand rig (%s: %s).",spec.hands.c_str(),rig->charVar.c_str(),
                      known.empty() ? "no character hands" : known.c_str());
                return 2;
            }
            characterRig=*rig;
            for (unsigned side=0;side<2;++side)
            {
                characterRig.shellTile[side]=rig->charShellTile[character][side];
                characterRig.shell[side]=rig->charShell[character][side];
            }
            rig=&characterRig;
            handsUsed=spec.hands+" ("+rig->charVar+" "+std::to_string(character)+")";
        }
    }
    bool const hudMap=loadHudModelMap();
    // A HUD tile's model and the model frame it shows (the game's HUD-frame-driven animation).
    auto const hudFrame=[&](int hud) -> std::string {
        if (!hudMap || unsigned(hud)>=MAXTILES || hudModelFrame[hud]<0) return "";
        return hudFrameNames[hudModelFrame[hud]];
    };
    if (!spec.list.empty())
        if (FILE *list=std::fopen(spec.list.c_str(),"w"))
        {
            // What this game set loaded: held models by hold name, and the HUD-tile map.
            std::fprintf(list,"rig %s\n",rig ? "yes" : "no");
            if (rig)
            {
                std::fprintf(list,"charvar %s%s\n",rig->charVar.c_str(),rig->charOnly ? " charonly" : "");
                for (int c=0;c<HandRig::MaxCharacters;++c)
                    if (characterShellTile(*rig,c,0)>=0 || characterShellTile(*rig,c,1)>=0)
                    {
                        char const *label="-";
                        for (auto const &n:rig->charNames) if (n.first==c) label=n.second.c_str();
                        std::fprintf(list,"hands %d %s tiles=%d,%d\n",c,label,rig->charShellTile[c][0],rig->charShellTile[c][1]);
                    }
                for (auto const &look:rig->looks)
                    std::fprintf(list,"look %s character %d tiles=%d,%d\n",look.name.c_str(),look.character,look.tile[0],look.tile[1]);
            }
            if (rig)
                for (auto const &h:rig->holds)
                    std::fprintf(list,"hold %d %s model=%d\n",h.first,h.second.c_str(),md_tilehasmodel(h.first,0));
            if (hudMap)
                for (int hud=0;hud<MAXTILES;++hud)
                    if (hudModelMap[hud]>=0)
                        std::fprintf(list,"hud %d %d %s\n",hud,hudModelMap[hud],hudFrame(hud).empty() ? "-" : hudFrame(hud).c_str());
            std::fclose(list);
        }
    double const setup=mvNow();
    LOG_F(INFO,"Model view: setup %.0f ms (startup before it is not counted), %zu weapons.",setup-start,spec.weapons.size());
    int failures=0;
    for (auto const &w:spec.weapons)
    {
        double const weaponStart=mvNow();
        std::string const prefix=spec.out+"/"+w.label;
        FILE *report=std::fopen((prefix+".txt").c_str(),"w");
        if (!report) { LOG_F(ERROR,"Model view: cannot write %s.txt",prefix.c_str()); ++failures; continue; }
        auto fail=[&](std::string const &why) { std::fprintf(report,"error %s\n",why.c_str()); std::fclose(report);
                                                 LOG_F(ERROR,"Model view %s: %s",w.label.c_str(),why.c_str()); ++failures; };
        if (!w.what.compare(0,5,"gear:"))
        {
            // gear:shield / gear:shield-guard (the worn shield on the off hand: the grip line's pose mirrored to the left,
            // or raised across the face), gear:boot / gear:boot=CHARACTER (the kick boot, ankle 1 m up, toe forward):
            // placed as prepareShieldModel / prepareKickBoot place them, the shield hand closed in the rig's fist.
            std::string const item=w.what.substr(5);
            bool const shield=!item.compare(0,6,"shield");
            int gearTile=-1;
            if (shield) gearTile=rig ? rig->shieldTile : -1;
            else if (item=="boot") gearTile=XRBootModelTile;
            else if (!item.compare(0,5,"boot="))
            {
                int const c=std::atoi(item.c_str()+5);
                gearTile=rig && c>=0 && c<HandRig::MaxCharacters ? rig->charBootTile[c] : -1;
            }
            HandSegmentSample gear;
            gear.context.modelid=unsigned(gearTile)<MAXTILES ? md_tilehasmodel(gearTile,0) : -1;
            if (gear.context.modelid<0) { fail("gear "+item+" has no model in this set (rig shieldmodel / charboot)"); continue; }
            gear.context.instance=126;
            gear.context.skinnum=tile2model[Ptile2tile(gearTile,0)].skinnum;
            gear.context.shade=spec.shade;
            gear.context.cframe=gear.context.nframe=0;
            gear.context.modelToEye[0]=gear.context.modelToEye[5]=gear.context.modelToEye[10]=gear.context.modelToEye[15]=1.f;
            if (!md3_preflightcontext(&gear.context)) { fail("md3_preflightcontext refused the model"); continue; }
            unsigned const side=shield ? 1-unsigned(spec.hand) : unsigned(spec.hand);
            // shield: the left hand at the grip line's spot mirrored, held as a controller is (the fist's tube up and a
            // little forward: pitch 65); shield-guard: the forearm across the face, fist to the right, face to the front.
            float pose6[6]={-w.grip[0],w.grip[1],w.grip[2],-w.grip[3],w.grip[4]+65.f,-w.grip[5]};
            if (!shield) { float const g[6]={0.f,1.0f,-.6f,0.f,0.f,0.f}; Bmemcpy(pose6,g,sizeof(g)); }
            XrPosef g=mvPose(pose6);
            if (item=="shield-guard")
            {
                g.position={.08f,1.5f,-.34f};
                g.orientation=quatFromAxes({0,0,1},{-1,0,0},{0,-1,0});   // grip X back, Y (the forearm) left, Z down
            }
            TrackingToBuild const build(body);
            auto const d=build.offset({g.position.x-origin.x,g.position.y-origin.y,g.position.z-origin.z});
            gear.root={int32_t(std::lround(d.x)),int32_t(std::lround(d.y)),int32_t(std::lround(d.z))};
            gear.sector=0; gear.pivot={0,0,0};
            XrVector3f const axes[3]={shield ? rotate(g.orientation,{0,-1,0}) : rotate(g.orientation,{0,0,-1}),
                                      shield ? rotate(g.orientation,{side==0 ? -1.f : 1.f,0,0}) : rotate(g.orientation,{-1,0,0}),
                                      shield ? rotate(g.orientation,{0.f,0.f,side==0 ? -1.f : 1.f}) : rotate(g.orientation,{0,1,0})};
            for (unsigned axis=0;axis<3;++axis)
            {
                auto const b=build.offset(axes[axis]);
                gear.basis[axis]={b.x/64.f,b.y/64.f,b.z/64.f};
            }
            MvHands hands;
            if (shield && rig)
                if (auto const *fist=rig->pose(side,"shield") ? rig->pose(side,"shield") : rig->pose(side,"fist"))
                {
                    HandFrame frame;
                    frame.root[0]=float(body.pos.x)+d.x; frame.root[1]=float(body.pos.y)+d.y; frame.root[2]=float(body.pos.z)+d.z;
                    XrVector3f const units[3]={{1,0,0},{0,1,0},{0,0,1}};
                    for (unsigned axis=0;axis<3;++axis) frame.axes[axis]=build.offset(rotate(g.orientation,units[axis]));
                    if (!fist->weaponFrame && mvHand(hands,side,*rig,fist->joints,false,frame,spec.shade,0)) hands.source[side]="fist";
                }
            vec3f_t lo{}, hi{};
            if (md3_getframebounds(gear.context.modelid,0,&lo,&hi))
            {
                float const k=(hi.x-lo.x)>256.f ? 1.f/4096.f : 1.f/64.f;
                std::fprintf(report,"gear %s tile %d model %d bounds %.3f %.3f %.3f %.3f %.3f %.3f hand %u %s\n",item.c_str(),gearTile,
                             gear.context.modelid,lo.x*k,lo.y*k,lo.z*k,hi.x*k,hi.y*k,hi.z*k,side,hands.drawn[side] ? "fist" : "-");
            }
            for (auto const &v:w.views)
            {
                std::vector<WorldModelSample *> drawList{&gear};
                if (v.hands)
                {
                    for (unsigned h=0;h<2;++h) if (hands.shellUsed[h]) drawList.push_back(&hands.shell[h]);
                    for (auto &seg:hands.segments) drawList.push_back(&seg);
                }
                XrPosef head;
                float fov[4];
                if (v.orbit)
                {
                    float const pose[6]={0,0,0,v.orbitYaw,v.orbitPitch,0};
                    head=mvPose(pose);
                    float const tanV=std::tan(v.orbitFov*Pi/360.f), tanH=tanV*float(xdim)/float(ydim);
                    float const radius=shield ? .36f : .2f;
                    float const distance=radius/std::sin(std::atan(std::min(tanV,tanH)))*1.04f;
                    auto const forward=rotate(head.orientation,{0,0,-1});
                    XrVector3f const target=shield ? XrVector3f{g.position.x-axes[0].x*.085f,g.position.y-axes[0].y*.085f,g.position.z-axes[0].z*.085f}
                                                   : XrVector3f{g.position.x+axes[0].x*.07f,g.position.y+.06f,g.position.z+axes[0].z*.07f};
                    head.position={target.x-forward.x*distance,target.y-forward.y*distance,target.z-forward.z*distance};
                    fov[0]=-std::atan(tanH); fov[1]=std::atan(tanH); fov[2]=std::atan(tanV); fov[3]=-std::atan(tanV);
                }
                else { head=mvPose(v.head); Bmemcpy(fov,v.fov,sizeof(fov)); }
                std::string const path=prefix+"-"+v.name+".ppm";
                if (!mvRender(spec,drawList,body,head,fov,float(spec.eye)*spec.ipd*.5f,path,error))
                { std::fprintf(report,"view %s error %s\n",v.name.c_str(),error.c_str()); ++failures; continue; }
                std::fprintf(report,"view %s %s\n",v.name.c_str(),path.c_str());
            }
            std::fclose(report);
            continue;
        }
        int tile=-1;
        std::string frameName=w.frame;
        if (!w.what.compare(0,5,"hold:"))
        {
            std::string const pose="hold_"+w.what.substr(5);
            if (rig) for (auto const &h:rig->holds) if (h.second==pose) { tile=h.first; break; }
            // A game's holds carry its prefix (hold_fury_loverboy): a unique "_NAME" ending also names one.
            std::string const ending="_"+w.what.substr(5);
            int matches=0, found=-1;
            if (tile<0 && rig)
                for (auto const &h:rig->holds)
                    if (h.second.size()>ending.size() && !h.second.compare(h.second.size()-ending.size(),ending.size(),ending))
                    { ++matches; found=h.first; }
            if (tile<0 && matches==1) tile=found;
            if (tile<0) { fail("no "+pose+" in this set's hand rig (see the list file)"); continue; }
        }
        else if (!w.what.compare(0,4,"hud:"))
        {
            int const hud=std::atoi(w.what.c_str()+4);
            if (!hudMap || unsigned(hud)>=MAXTILES || hudModelMap[hud]<0) { fail("HUD tile "+w.what.substr(4)+" has no model in this set's HUD-tile map"); continue; }
            tile=hudModelMap[hud];
            if (frameName=="rest" && !hudFrame(hud).empty()) frameName=hudFrame(hud);
        }
        else if (!w.what.compare(0,4,"fat:"))
        {
            // fat:N: tile N's solid pickup (vr_fatsprites), held with the rig's pistol hold.
            int const pickup=std::atoi(w.what.c_str()+4);
            auto const pose=rig ? fatHoldPose(*rig,1) : nullptr;
            float const palm[3]={pose ? pose->joints[0].position.x : 0.f,pose ? pose->joints[0].position.y : .04f,pose ? pose->joints[0].position.z : 0.f};
            XRFatInfo info;
            int const model=G_XRFatModel(pickup,palm,&info);
            if (model<0) { fail("tile "+w.what.substr(4)+" cannot be made into a solid pickup"); continue; }
            tile=XRTile(FatTileFirst);
            md_defineframe(model,"rest",tile,0,0.f,0);
            std::fprintf(report,"solid_pickup tile %d length %.3f thickness %.3f vertices %d hold %s\n",pickup,info.length,info.thickness,
                         info.vertices,pose ? "rig pistol hold" : "-");
        }
        else tile=XRTileFromFile(std::atoi(w.what.c_str()));
        if (!frameName.compare(0,4,"hud:"))
        {
            int const hud=std::atoi(frameName.c_str()+4);
            if (!hudMap || unsigned(hud)>=MAXTILES || hudModelMap[hud]<0) { fail("HUD tile "+frameName.substr(4)+" is not in this set's HUD-tile map"); continue; }
            if (hudModelMap[hud]!=tile)   // another weapon's HUD tile: nothing to show for this one (not a failure)
            {
                std::fprintf(report,"skipped HUD tile %d shows model tile %d, not %d\n",hud,hudModelMap[hud],tile);
                std::fclose(report);
                continue;
            }
            frameName=hudFrame(hud).empty() ? "rest" : hudFrame(hud);
        }
        HandModelSample held;
        held.context.modelid=unsigned(tile)<MAXTILES ? md_tilehasmodel(tile,0) : -1;
        if (held.context.modelid<0) { fail("tile "+std::to_string(tile)+" has no model"); continue; }
        auto const m=(md3model_t *)models[held.context.modelid];
        if (m->mdnum!=3) { fail("the model is not an MD3"); continue; }
        std::fprintf(report,"tile %d\nmodel %d\nhands %s\nframes",tile,held.context.modelid,handsUsed.c_str());
        for (int i=0;i<m->numframes;++i) std::fprintf(report," %.16s",m->head.frames[i].nam);
        std::fprintf(report,"\n");
        int frame=md3_getframeindex(held.context.modelid,frameName.c_str());
        std::string used=frameName;
        if (frame<0 && frameName=="rest") frame=0;   // the legacy stock idle (prepareHandModel)
        // As prepareHandModel: a counter-keyed set may author only key counters, and the game holds
        // the nearest earlier authored fire_NN.
        int counter=0;
        if (frame<0 && std::sscanf(frameName.c_str(),"fire_%d",&counter)==1)
            for (int c=counter-1;c>0 && frame<0;--c)
            {
                char name[16]; Bsnprintf(name,sizeof(name),"fire_%02d",c);
                if ((frame=md3_getframeindex(held.context.modelid,name))>=0) used=name;
            }
        if (frame<0) { fail("no frame "+frameName); continue; }
        std::fprintf(report,"frame %s %d%s%s%s%s\n",used.c_str(),frame,used!=frameName ? " held for " : "",used!=frameName ? frameName.c_str() : "",
                     frameName!=w.frame ? " from " : "",frameName!=w.frame ? w.frame.c_str() : "");
        held.context.skinnum=tile2model[Ptile2tile(tile,0)].skinnum;
        held.context.cframe=held.context.nframe=frame;
        held.context.shade=spec.shade;
        held.context.modelToEye[0]=held.context.modelToEye[5]=held.context.modelToEye[10]=held.context.modelToEye[15]=1.f;
        unsigned const hand=unsigned(spec.hand);
        vec3f_t muzzle{}, palm{}, tagGrip{};
        bool const gripTag=md3_gettagposition(held.context.modelid,"tag_grip",&tagGrip)!=0;
        if (!md3_gettagposition(held.context.modelid,"tag_muzzle",&muzzle)) { fail("no tag_muzzle"); continue; }
        char const *palmTag=hand ? "tag_palm_right" : "tag_palm_left";
        if (!md3_gettagposition(held.context.modelid,palmTag,&palm))
        {
            if (!gripTag) { fail(std::string("no ")+palmTag+" or tag_grip"); continue; }
            palm=tagGrip; palmTag="tag_grip";
        }
        if (!md3_preflightcontext(&held.context)) { fail("md3_preflightcontext refused the model"); continue; }
        // The game: the palm tag on the controller grip, turned with the aim pose (the lab's remote
        // controller reports one pose for both).
        XrPosef const grip=mvPose(w.grip);
        auto const position=heldMuzzlePosition(grip.position,grip.orientation,muzzle,palm);
        heldModelTransform(body,position,grip.orientation,held.root,held.basis);
        held.pivot=muzzle; held.sector=0;
        std::fprintf(report,"palm_tag %s\n",palmTag);
        static char const *const tagNames[]={"tag_muzzle","tag_grip","tag_palm_right","tag_palm_left","tag_support",
                                             "tag_sight_rear","tag_sight_front","tag_scope","tag_scope_eye","tag_casing"};
        for (auto name:tagNames)
        {
            vec3f_t t;
            if (md3_gettagposition(held.context.modelid,name,&t))
                std::fprintf(report,"%s %.4f %.4f %.4f\n",name,t.x/64.f,t.y/64.f,t.z/64.f);   // metres, model axes
        }
        vec3f_t lo{}, hi{};
        bool const bounded=md3_getframebounds(held.context.modelid,frame,&lo,&hi)!=0;
        // Raw MD3 vertex units (64 per model unit) -> model units, like the tags.
        lo={lo.x/64.f,lo.y/64.f,lo.z/64.f}; hi={hi.x/64.f,hi.y/64.f,hi.z/64.f};
        if (bounded) std::fprintf(report,"bounds %.4f %.4f %.4f %.4f %.4f %.4f\n",lo.x/64.f,lo.y/64.f,lo.z/64.f,hi.x/64.f,hi.y/64.f,hi.z/64.f);

        // Hands: the trigger hand's hold and the off hand's support on this model (two-handed), as
        // prepareHandSegments places them; else the off hand's relaxed pose at its controller.
        MvHands hands;
        HandFrame const weaponFrame=heldModelFrame(held);
        char const *holdName=nullptr, *supportName=nullptr;
        if (rig)
        {
            for (auto const &h:rig->holds) if (h.first==tile) { holdName=h.second.c_str(); break; }
            if (!holdName && isFatTile(tile)) holdName=fatHoldName(*rig,hand);
            if (w.support) for (auto const &h:rig->supports) if (h.first==tile) { supportName=h.second.c_str(); break; }
            if (auto const *pose=holdName ? rig->pose(hand,holdName) : nullptr)
                if (pose->weaponFrame)
                {
                    auto joints=pose->joints;
                    curlIndexFinger(joints,w.trigger);
                    if (mvHand(hands,hand,*rig,joints,true,weaponFrame,spec.shade,0)) hands.source[hand]=holdName;
                }
            if (auto const *pose=supportName ? rig->pose(1-hand,supportName) : nullptr)
                if (pose->weaponFrame && mvHand(hands,1-hand,*rig,pose->joints,true,weaponFrame,spec.shade,0))
                    hands.source[1-hand]=supportName;
            if (!hands.drawn[1-hand] && w.offhand)
                if (auto const *pose=rig->pose(1-hand,"relaxed"))
                {
                    TrackingToBuild const build(body);
                    XrPosef const g=mvPose(w.off);
                    HandFrame frame;
                    auto const d=build.offset({g.position.x-origin.x,g.position.y-origin.y,g.position.z-origin.z});
                    frame.root[0]=float(body.pos.x)+d.x; frame.root[1]=float(body.pos.y)+d.y; frame.root[2]=float(body.pos.z)+d.z;
                    XrVector3f const units[3]={{1,0,0},{0,1,0},{0,0,1}};
                    for (unsigned axis=0;axis<3;++axis) frame.axes[axis]=build.offset(rotate(g.orientation,units[axis]));
                    if (!pose->weaponFrame && mvHand(hands,1-hand,*rig,pose->joints,false,frame,spec.shade,0)) hands.source[1-hand]="relaxed";
                }
        }
        std::fprintf(report,"rig %s\nhold %s %s\nsupport %s %s\noffhand %s\n",rig ? "yes" : "no",holdName ? holdName : "-",
                     hands.drawn[hand] ? "drawn" : "missing",supportName ? supportName : "-",
                     supportName && hands.drawn[1-hand] && hands.source[1-hand]==supportName ? "drawn" : "missing",
                     hands.drawn[1-hand] ? hands.source[1-hand].c_str() : "-");

        // Measured: the trigger hand against the bore, from the placed joints (holdaxis.py's terms).
        // Physical frame: F the bore (model +X), U the model's up (+Z), L = U x F its left.
        auto const metresOf=[&](vec3_t const &a, vec3_t const &b) { return mvMetres(float(int64_t(a.x)-b.x),float(int64_t(a.y)-b.y),float(int64_t(a.z)-b.z)); };
        XrVector3f const F=mvUnit(mvMetres(held.basis[0].x,held.basis[0].y,held.basis[0].z));
        XrVector3f const U=mvUnit(mvMetres(held.basis[2].x,held.basis[2].y,held.basis[2].z));
        XrVector3f const L=mvUnit(cross(U,F));
        auto const tagPoint=[&](vec3f_t const &t) {   // a model point as Build, exactly as the model is drawn
            float const d[3]={t.x-held.pivot.x,t.y-held.pivot.y,t.z-held.pivot.z};
            vec3_t r=held.root;
            float x=0,y=0,z=0;
            for (unsigned k=0;k<3;++k) { x+=held.basis[k].x*d[k]; y+=held.basis[k].y*d[k]; z+=held.basis[k].z*d[k]; }
            r.x+=int32_t(std::lround(x)); r.y+=int32_t(std::lround(y)); r.z+=int32_t(std::lround(z));
            return r;
        };
        if (hands.drawn[hand])
        {
            auto const &b=hands.bases[hand][1];   // wrist
            XrVector3f const toElbow=mvUnit(mvMetres(b[2].x,b[2].y,b[2].z)), dorsal=mvUnit(mvMetres(b[1].x,b[1].y,b[1].z));
            XrVector3f const f{-toElbow.x,-toElbow.y,-toElbow.z};
            float const ff=dot(f,F), fl=dot(f,L), fu=dot(f,U);
            auto const wrist=metresOf(hands.roots[hand][1],held.root);
            std::fprintf(report,"measure yaw %.1f pitch %.1f roll %.1f dy %.3f dz %.3f\n",mvDegrees(std::atan2(fl,ff)),
                         mvDegrees(std::atan2(fu,std::hypot(ff,fl))),mvDegrees(std::atan2(dot(dorsal,U),-dot(dorsal,L))),
                         dot(wrist,L),dot(wrist,U));
            for (int tagIndex=0;tagIndex<2;++tagIndex)
            {
                vec3f_t t;
                char const *name=tagIndex ? "tag_grip" : palmTag;
                if (tagIndex && !gripTag) continue;
                if (!md3_gettagposition(held.context.modelid,name,&t)) continue;
                auto const d=metresOf(hands.roots[hand][0],tagPoint(t));   // palm joint from the tag
                std::fprintf(report,"palm_from %s %.1f mm (forward %.1f left %.1f up %.1f)\n",name,std::sqrt(dot(d,d))*1000.f,
                             dot(d,F)*1000.f,dot(d,L)*1000.f,dot(d,U)*1000.f);
            }
        }
        if (hands.drawn[1-hand] && supportName)
        {
            vec3f_t t;
            if (md3_gettagposition(held.context.modelid,"tag_support",&t))
            {
                auto const d=metresOf(hands.roots[1-hand][0],tagPoint(t));
                std::fprintf(report,"support_palm_from tag_support %.1f mm (forward %.1f left %.1f up %.1f)\n",std::sqrt(dot(d,d))*1000.f,
                             dot(d,F)*1000.f,dot(d,L)*1000.f,dot(d,U)*1000.f);
            }
        }

        // Framing for orbit views: the weapon's bounds (and the drawn hands' joints, the forearm
        // reaching 25 cm past the wrist), as physical points around the muzzle root.
        std::vector<XrVector3f> points;
        if (bounded)
            for (int c=0;c<8;++c)
                points.push_back(metresOf(tagPoint({(c&1) ? hi.x : lo.x,(c&2) ? hi.y : lo.y,(c&4) ? hi.z : lo.z}),held.root));
        else points.push_back({0,0,0});
        size_t const weaponPoints=points.size();
        for (unsigned side=0;side<2;++side)
            if (hands.drawn[side])
            {
                for (auto const &r:hands.roots[side]) points.push_back(metresOf(r,held.root));
                auto const &b=hands.bases[side][1];
                auto const e=mvUnit(mvMetres(b[2].x,b[2].y,b[2].z));
                auto const wrist=metresOf(hands.roots[side][1],held.root);
                points.push_back({wrist.x+e.x*.25f,wrist.y+e.y*.25f,wrist.z+e.z*.25f});
            }

        for (auto const &v:w.views)
        {
            double const viewStart=mvNow();
            std::vector<WorldModelSample *> drawList{&held};
            if (v.hands)
            {
                for (unsigned side=0;side<2;++side) if (hands.shellUsed[side]) drawList.push_back(&hands.shell[side]);
                for (auto &s:hands.segments) drawList.push_back(&s);
            }
            XrPosef head;
            float fov[4];
            float eyeOffset=0.f;
            if (v.sights)
            {
                vec3f_t a, b;
                bool const scope=v.sights==2;
                if (!md3_gettagposition(held.context.modelid,scope ? "tag_scope_eye" : "tag_sight_rear",&a)
                    || !md3_gettagposition(held.context.modelid,scope ? "tag_scope" : "tag_sight_front",&b))
                {
                    std::fprintf(report,"view %s no %s tags\n",v.name.c_str(),scope ? "tag_scope_eye / tag_scope" : "tag_sight_rear / tag_sight_front");
                    continue;
                }
                XrVector3f const s0=heldMuzzlePosition(grip.position,grip.orientation,a,palm), s1=heldMuzzlePosition(grip.position,grip.orientation,b,palm);
                XrVector3f const d=mvUnit({s1.x-s0.x,s1.y-s0.y,s1.z-s0.z});
                float const pose[6]={s0.x-d.x*v.relief,s0.y-d.y*v.relief,s0.z-d.z*v.relief,
                                     mvDegrees(std::atan2(-d.x,-d.z)),mvDegrees(std::asin(std::max(-1.f,std::min(1.f,d.y)))),0};
                head=mvPose(pose);
                float const t=std::tan(v.sightsFov*Pi/360.f), tH=t*float(xdim)/float(ydim);
                fov[0]=-std::atan(tH); fov[1]=std::atan(tH); fov[2]=std::atan(t); fov[3]=-std::atan(t);
            }
            else if (v.orbit)
            {
                // Physical (east, south, down) -> tracking (right, up, back) for this body camera (angle 0: east forward).
                auto const toTracking=[](XrVector3f p) { return XrVector3f{p.y,-p.z,-p.x}; };
                size_t const count=v.hands ? points.size() : weaponPoints;
                XrVector3f lo3{1e9f,1e9f,1e9f}, hi3{-1e9f,-1e9f,-1e9f};
                for (size_t i=0;i<count;++i)
                {
                    lo3={std::min(lo3.x,points[i].x),std::min(lo3.y,points[i].y),std::min(lo3.z,points[i].z)};
                    hi3={std::max(hi3.x,points[i].x),std::max(hi3.y,points[i].y),std::max(hi3.z,points[i].z)};
                }
                XrVector3f const centre{(lo3.x+hi3.x)*.5f,(lo3.y+hi3.y)*.5f,(lo3.z+hi3.z)*.5f};
                float radius=.02f;
                for (size_t i=0;i<count;++i)
                {
                    XrVector3f const d{points[i].x-centre.x,points[i].y-centre.y,points[i].z-centre.z};
                    radius=std::max(radius,std::sqrt(dot(d,d)));
                }
                auto const c=toTracking(centre);
                XrVector3f const target{position.x+c.x,position.y+c.y,position.z+c.z};
                float const pose[6]={0,0,0,v.orbitYaw,v.orbitPitch,0};
                head=mvPose(pose);
                float const tanV=std::tan(v.orbitFov*Pi/360.f), tanH=tanV*float(xdim)/float(ydim);
                float const distance=radius/std::sin(std::atan(std::min(tanV,tanH)))*1.04f;
                auto const forward=rotate(head.orientation,{0,0,-1});
                head.position={target.x-forward.x*distance,target.y-forward.y*distance,target.z-forward.z*distance};
                fov[0]=-std::atan(tanH); fov[1]=std::atan(tanH); fov[2]=std::atan(tanV); fov[3]=-std::atan(tanV);
            }
            else
            {
                head=mvPose(v.head);
                Bmemcpy(fov,v.fov,sizeof(fov));
                eyeOffset=float(spec.eye)*spec.ipd*.5f;
            }
            std::string const path=prefix+"-"+v.name+".ppm";
            if (!mvRender(spec,drawList,body,head,fov,eyeOffset,path,error))
            { std::fprintf(report,"view %s error %s\n",v.name.c_str(),error.c_str()); ++failures; continue; }
            std::fprintf(report,"view %s %s %.0f ms head %.3f %.3f %.3f\n",v.name.c_str(),path.c_str(),mvNow()-viewStart,
                         head.position.x,head.position.y,head.position.z);
        }
        if (w.sprite>=0)
        {
            std::string const path=prefix+"-sprite.ppm";
            if (mvWriteTile(spec,w.sprite,path)) std::fprintf(report,"sprite %d %s\n",w.sprite,path.c_str());
            else std::fprintf(report,"sprite %d missing\n",w.sprite);
        }
        std::fprintf(report,"time %.0f ms\n",mvNow()-weaponStart);
        std::fclose(report);
        LOG_F(INFO,"Model view %s: %zu views in %.0f ms.",w.label.c_str(),w.views.size(),mvNow()-weaponStart);
    }
    LOG_F(INFO,"Model view: done in %.0f ms, %d failures.",mvNow()-start,failures);
    return failures ? 1 : 0;
}
} // namespace

char g_vrModelViewSpec[260];
int G_XRModelView(char const *specPath) { return mvRun(specPath); }

// ---- Desktop play (no headset) in multiplayer: other players' VR bodies in the flat view, from
// the same solve as a headset's (prepareRemoteBodies) and the native camera. Their own player
// sprites leave the sprite list before the masks are drawn; the bodies are drawn after them.
static std::vector<HandSegmentSample> desktopBodies;
void G_XRPrepareDesktopBodies(int32_t smoothRatio)
{
    desktopBodies.clear();
    if (videoGetRenderMode()!=REND_POLYMOST || sdlayer_xr_worldActive()) return;
    prepareRemoteBodies(desktopBodies,smoothRatio,true);
}
void G_XRDrawDesktopBodies()
{
    if (desktopBodies.empty()) return;
    // The masks pass may leave its own rotation installed: rebuild the native camera first.
    renderPrepareMasksQ16(CAMERA(pos.x),CAMERA(pos.y),CAMERA(pos.z),CAMERA(q16ang),CAMERA(q16horiz),CAMERA(sect));
    vec3_t const camera=CAMERA(pos);
    unsigned drawn=0;
    for (auto &sample:desktopBodies)
    {
        worldModelMatrix(sample,camera);
        if (polymost_xrBeginModelDraw(sample.context.shade,sample.context.palette,sample.sector))
        {
            drawn+=polymost_md3drawcontext(&sample.context)!=0;
            polymost_xrEndModelDraw();
        }
    }
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_BODY_POSES"))
    {
        static uint32_t logged;
        if (logged++%60==0) LOG_F(INFO,"VR desktop bodies: models=%zu drawn=%u.",desktopBodies.size(),drawn);
    }
    desktopBodies.clear();
}

static bool weaponReceiptOwned()
{
    return handModelReceipt.runtime && handModelReceipt.runtime==menuRuntime && menuRuntime
        && handModelReceipt.generation==menuGeneration && menuRuntime->generation()==menuGeneration
        && handModelReceipt.serial==pendingFrame.serial && handModelReceipt.player==screenpeek
        && menuRuntime->menuOverlayTargetBound();
}

static bool weaponReceiptMatches()
{
    XRWeaponPresentation fresh;
    auto const &saved=handModelReceipt.presentation;
    return weaponReceiptOwned() && P_XRWeaponPresentation(fresh) && fresh.family==saved.family
        && fresh.palette==saved.palette && fresh.shade==saved.shade
        && fresh.counter==saved.counter && fresh.reloading==saved.reloading;
}

static bool suppressWeaponTile(int32_t tile, int32_t uniqueID);
bool G_XRSuppressWeaponTile(int32_t tile, int32_t uniqueID)
{
    // Receipts first (they validate the held model), then the blanket rule.
    bool const handled=suppressWeaponTile(tile,uniqueID);
    return handled || (handModelReceipt.weaponSegment && handModelReceipt.hideNative);
}
static bool suppressWeaponTile(int32_t tile, int32_t uniqueID)
{
    // The weapon wheel hides the held weapon (3D model and native weapon ART) while it is open.
    if (wheel.open && handModelReceipt.weaponSegment) return true;
    // A generic held model replaces the whole native weapon display segment,
    // including its hands; native animation and CON state still run.
    if (handModelReceipt.presentation.family==XRWeaponFamily::StockHeld)
    {
        if (!handModelReceipt.runtime || !handModelReceipt.weaponSegment) return false;
        if (!weaponReceiptOwned()) { handModelReceipt.mismatch=true; return false; }
        handModelReceipt.seen|=1;
        return true;
    }
    if (handModelReceipt.presentation.family!=XRWeaponFamily::StockPistol) return false;
    int const role=uniqueID==W_PISTOL ? 1 : uniqueID==W_PISTOL_CLIP ? 2 : uniqueID==W_PISTOL_HAND ? 4 : 0;
    if (!handModelReceipt.runtime || !role) return false;
    // Classify claimed roles first: a wrong auxiliary tile must latch failure,
    // even when the body draw has already consumed its part of the receipt.
    bool const validTile=role==1 ? (tile==FIRSTGUN || tile==FIRSTGUN+1 || tile==FIRSTGUN+2
                                         || tile==FIRSTGUN+4 || tile==FIRSTGUN+5 || tile==FIRSTGUNRELOADWIDE)
                                 : tile==FIRSTGUN+(role==2 ? 6 : 8);
    if (!validTile || (handModelReceipt.seen&role) || !weaponReceiptMatches())
    { handModelReceipt.mismatch=true; return false; }
    handModelReceipt.seen|=role;
    return true;
}

static bool consumeAAWeaponTile(int32_t tile,int32_t uniqueID,int32_t shade,int32_t palette,
                                int32_t flags,int32_t angle,int32_t alpha,int32_t blend);
// Every rotatesprite during the native weapon display segment: remember the
// mapped HUD tile, and hide the segment while its HUD-mapped model is shown.
static bool weaponSegmentTileReceipt(int32_t tile,int32_t uniqueID,int32_t shade,int32_t palette,
                                     int32_t flags,int32_t angle,int32_t alpha,int32_t blend);
// The game's own 2D art of something the headset shows in 3D (profile `shield ... hide`, `kicktiles`, `melee ...
// fist hide`): not drawn while the 3D shield / boot was drawn in the last frames, or while the bare hand is the weapon.
static uint32_t shieldDrawnFrame=~0u, bootDrawnFrame=~0u;
static bool replacedHudTile(int32_t tile)
{
    if (ride.shown && tile>=17300 && tile<=17342) return true;
    auto const &profile=gameProfile();
    auto const listed=[tile](std::vector<int> const &tiles) { return std::find(tiles.begin(),tiles.end(),tile)!=tiles.end(); };
    auto const recent=[](uint32_t frame) { return frame!=~0u && g_frameCounter-frame<=2; };
    if (recent(shieldDrawnFrame) && listed(profile.shield.hideTiles)) return true;
    if (recent(bootDrawnFrame) && listed(profile.kickTiles)) return true;
    return fistMode() && recent(fistHandFrame) && !characterHandsMissing() && listed(xrMelee.geometry.entry->hideTiles);
}
static bool profileHidesHudTiles()
{
    if (ride.shown) return true;
    auto const &profile=gameProfile();
    if (!profile.shield.hideTiles.empty() || !profile.kickTiles.empty()) return true;
    for (auto const &entry:profile.melee) if (!entry.hideTiles.empty()) return true;
    return false;
}
static bool hideOnlyTile(int32_t tile,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t)
{
    return handModelReceipt.weaponSegment && (replacedHudTile(tile) || handModelReceipt.hideNative);
}
static bool weaponSegmentTile(int32_t tile,int32_t uniqueID,int32_t shade,int32_t palette,
                              int32_t flags,int32_t angle,int32_t alpha,int32_t blend)
{
    if (handModelReceipt.weaponSegment && replacedHudTile(tile)) return true;
    bool const handled=weaponSegmentTileReceipt(tile,uniqueID,shade,palette,flags,angle,alpha,blend);
    if (!wheel.open && handModelReceipt.weaponSegment && hudPrimaryFlip>=0 && (flags & RS_YFLIP)!=hudPrimaryFlip
        && handModelReceipt.presentation.family==XRWeaponFamily::HudMapped && !offModelShown)
        return false;   // the mirrored second gun: drawn as the game draws it (a card), not hidden with the model
                        // (unless akimbo puts its model in the off hand: then the HUD copy would be a third gun)
    return handled || (handModelReceipt.weaponSegment && handModelReceipt.hideNative);
}
static bool weaponSegmentTileReceipt(int32_t tile,int32_t uniqueID,int32_t shade,int32_t palette,
                                     int32_t flags,int32_t angle,int32_t alpha,int32_t blend)
{
    auto &receipt=handModelReceipt;
    if (wheel.open && receipt.weaponSegment) return true;   // weapon wheel open: no held weapon
    if (aaWeaponFamily(receipt.presentation.family) && receipt.runtime)
        return consumeAAWeaponTile(tile,uniqueID,shade,palette,flags,angle,alpha,blend);
    if (receipt.weaponSegment && sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
    {
        static std::vector<int32_t> reported;
        if (reported.size()<64 && std::find(reported.begin(),reported.end(),tile)==reported.end())
        {
            reported.push_back(tile);
            LOG_F(INFO,"OpenXR HUD tile: tile=%d segment=%d mapped=%d frame=%s weapon=%d.",tile,int(receipt.weaponSegment),
                  (unsigned)tile<hudModelMap.size() ? hudModelMap[tile] : -1,
                  (unsigned)tile<hudModelFrame.size() && (unsigned)hudModelFrame[tile]<hudFrameNames.size()
                      ? hudFrameNames[hudModelFrame[tile]].c_str() : "-",g_player[myconnectindex].ps->curr_weapon);
        }
    }
    if (!receipt.weaponSegment) return false;
    hudSegmentObserved=true;
    if ((unsigned)tile<hudModelMap.size() && hudModelMap[tile]>=0 && hudObservedModel<0)
    {
        hudObservedModel=hudModelMap[tile];
        hudObservedFrame=hudModelFrame[tile];
        hudPrimaryFlip=flags & RS_YFLIP;
    }
    else if ((unsigned)tile<hudModelMap.size() && hudModelMap[tile]==hudObservedModel && (flags & RS_YFLIP)==hudPrimaryFlip)
    {
        // Overlays: a game may draw a weapon as a base tile plus overlay tiles over it (Ion Fury's Chaingun: base
        // 6034 with a barrel overlay 6035-6040 and belt overlays 6042-6048). Another tile of the same model and
        // the same side takes the frame when it says more: no frame name < "rest" < a moving-part frame; among
        // moving-part frames the first drawn stays. A single-tile weapon (every other game) is unaffected.
        auto const rank=[](int frame) {
            return (unsigned)frame>=hudFrameNames.size() ? 0 : hudFrameNames[frame]=="rest" ? 1 : 2;
        };
        if (rank(hudModelFrame[tile])>rank(hudObservedFrame)) hudObservedFrame=hudModelFrame[tile];
    }
    if (receipt.presentation.family==XRWeaponFamily::HudMapped && receipt.runtime && weaponReceiptOwned())
    {
        receipt.seen|=1;
        return true;
    }
    return false;
}

static bool consumeAAWeaponTile(int32_t tile,int32_t uniqueID,int32_t shade,int32_t palette,
                                int32_t flags,int32_t angle,int32_t alpha,int32_t blend)
{
    auto &receipt=handModelReceipt;
    auto const &saved=receipt.presentation;
    if (!receipt.runtime || !aaWeaponFamily(saved.family)) return false;
    bool const rpg=saved.family==XRWeaponFamily::AARpg;
    // Classify claimed roles before validation, including a wrong tile carrying
    // the RPG's unique ID after its valid body already consumed the receipt.
    int const role=rpg ? ((tile>=10228 && tile<=10230) || uniqueID==24 ? 1 : 0)
        : tile==FIRSTGUN+6 ? 2 :
          (tile==FIRSTGUN || tile==FIRSTGUN+1 || tile==FIRSTGUN+2 || tile==FIRSTGUN+4
           || tile==FIRSTGUN+5 || tile==FIRSTGUNRELOADWIDE) ? 1 : 0;
    if (!role) return false;
    XRWeaponPresentation fresh;
    int const counter=saved.counter;
    int const bodyTile=rpg ? 10228 : FIRSTGUN+(counter<6 ? 0 : counter<10 ? 4 : 5);
    bool const validRole=role==1 ? tile==bodyTile && uniqueID==(rpg ? 24 : PISTOL_WEAPON)
        : counter>=10 && counter<20 && uniqueID==0;
    int const expectedFlags=rpg ? (2|4096) : (2|2048|4096|(counter>=6 ? 512 : 0));
    bool const valid=receipt.weaponSegment && weaponReceiptOwned() && !(receipt.seen&role)
        && validRole && palette==saved.palette && shade==saved.shade
        && flags==expectedFlags && !angle && !alpha && !blend
        && P_XRWeaponPresentation(fresh) && fresh.family==saved.family
        && fresh.palette==saved.palette && fresh.shade==saved.shade
        && fresh.counter==saved.counter && fresh.reloading==saved.reloading;
    if (!valid)
    {
        receipt.mismatch=true;
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MODELS"))
            LOG_F(INFO,"OpenXR AA hand model draw mismatch: tile=%d id=%d shade=%d palette=%d flags=%d angle=%d alpha=%d blend=%d segment=%d roles=%u.",
                  tile,uniqueID,shade,palette,flags,angle,alpha,blend,receipt.weaponSegment,unsigned(receipt.seen));
        return false;
    }
    receipt.seen|=role;
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MODELS"))
    {
        static unsigned reported;
        if (reported++<3 || !modelAnimationCapture.empty())
            LOG_F(INFO,"OpenXR AA hand model receipt: serial=%llu tile=%d shade=%d palette=%d roles=%u valid=1.",
                  (unsigned long long)receipt.serial,tile,shade,palette,unsigned(receipt.seen));
    }
    return true;
}

static bool weaponReceiptComplete()
{
    auto const &saved=handModelReceipt.presentation;
    if (saved.family==XRWeaponFamily::StockHeld || saved.family==XRWeaponFamily::HudMapped)
        return true; // Some counters draw no ART at all.
    // Neither does the pistol while it is being raised (just switched to): no native pistol art in
    // the frame means nothing to contradict the 3D pistol. Without this every frame of the raise was
    // dropped and the flat fallback screen showed meanwhile ("HUD mode" on switching to the pistol).
    if (!handModelReceipt.seen) return true;
    unsigned const required=saved.family==XRWeaponFamily::AAPistol && saved.counter>=10 && saved.counter<20 ? 3 : 1;
    return (handModelReceipt.seen&required)==required;
}

// The game clock starts again at 0 (a new level, a loaded save, a restored map state): deadlines kept in it would lie
// minutes ahead.
void G_XRClockReset() { xrFan={}; xrMelee={}; xrMeleeOff={}; xrThrow={}; }

void G_XRResetAim(int playerNum)
{
    if (playerNum==myconnectindex) { crosshairViews.weapon.valid=false; liveCameraValid=false; }
    if (playerNum!=myconnectindex || aimHand()==-2) return;
    xrFan={}; xrMelee={}; xrMeleeOff={}; twoHand={};
    leftToggleHeld=false; akimboKeys=0;
    for (auto &flash:handFlashes) flash={};
    aimYawOffset=aimPitchOffset=0;
    aimPoseWasValid=false;
    recentered=trackingRebase=lastHeadValid=false;
}

bool G_XRTrackedPitchOwner() { return localAimCamera() && !stickPitchAllowed(); }

int G_XRListenerAngle(int fallback)
{
    // The native body angle follows the aim source; recover the head's yaw in
    // the same frame G_XRApplyAim uses (body reference = q16ang - aim offset).
    if (!localAimCamera() || !recentered || !inputValid() || !rawInput.headValid || !validPose(rawInput.headPose)) return fallback;
    auto const p=g_player[myconnectindex].ps;
    auto const forward=rotate(multiply(inverseYaw,rawInput.headPose.orientation),{0,0,-1});
    if (std::hypot(forward.x,forward.z)<1e-4f) return fallback;
    float const yaw=fix16_to_float(p->q16ang)*Pi/1024.f-aimYawOffset+std::atan2(forward.x,-forward.z);
    return int(std::lround(yaw*1024.f/Pi))&2047;
}

void G_XRApplyAim(input_t &input, bool yawAllowed, bool pitchAllowed)
{
    if (!localAimCamera()) return;
    // The game's own cursor is up (the script adds q16avel/q16horz to it): no turn, no look, whatever the source
    // (head, stick, snap turn); head tracking is caught up when it closes.
    struct CursorLook { input_t &input; bool on; ~CursorLook() { if (on) input.q16avel=input.q16horz=0; } }
        cursorLook{input,G_VRCursorActive()};
    if (cursorLook.on) { yawAllowed=pitchAllowed=false; pendingSnapTurn=0.f; }
    shotLookAllowed=yawAllowed && pitchAllowed;
    // Native centering must not reactivate merely because a tracked source is
    // temporarily unavailable. The XR context retains look-mode ownership.
    input.bits|=uint32_t(1)<<SK_AIMMODE;
    input.extbits &= ~(BIT(EK_GAMEPAD_CENTERING)|BIT(EK_GAMEPAD_AIM_ASSIST));
    if (pendingSnapTurn!=0.f && yawAllowed)
        input.q16avel=fix16_sadd(input.q16avel,fix16_from_float(pendingSnapTurn*1024.f/Pi));
    pendingSnapTurn=0.f;
    if (!aimPoseUsable()) return;
    if (!recentered) setTrackingReference(rawInput.headPose);
    auto const p=g_player[myconnectindex].ps;
    // Recover the independent body from native authority, retaining native
    // joystick/mouse turning. Tracking deltas are displacements, not rates.
    float const bodyYaw=fix16_to_float(p->q16ang)*Pi/1024.f-aimYawOffset+fix16_to_float(input.q16avel)*Pi/1024.f;
    float const oldPitch=nativePitch(p->q16horiz);
    float const nativePitchDelta=fix16_to_float(input.q16horz)*Pi/512.f;
    // Without stick pitch the head owns pitch entirely: keep the body level,
    // so a native horizon excursion before tracking starts cannot tilt the
    // world permanently.
    float const bodyPitch=stickPitchAllowed()
        ? clampNativePitch(oldPitch-aimPitchOffset+(pitchAllowed ? nativePitchDelta : 0.f)) : 0.f;
    int const hand=aimHand();
    auto const pose=hand<0 ? rawInput.headPose : rawInput.hands[hand].aimPose;
    auto const q=multiply(multiply(pitchRoll(bodyPitch,gtang),inverseYaw),pose.orientation);
    auto const forward=rotate(q,{0,0,-1});
    float const horizontal=std::hypot(forward.x,forward.z);
    // Yaw is undefined at the pole; retain its last value while native pitch
    // still reaches its supported limit. Never leave a vertical pose stale.
    float const yaw=horizontal<1e-4f ? aimYawOffset : std::atan2(forward.x,-forward.z);
    float const pitch=std::atan2(forward.y,horizontal);
    if (yawAllowed)
    {
        input.q16avel=fix16_sadd(input.q16avel,fix16_from_float(wrapRadians(yaw-aimYawOffset)*1024.f/Pi));
        aimYawOffset=yaw;
    }
    if (pitchAllowed)
    {
        float const target=clampNativePitch(pitch);
        input.q16horz=fix16_from_float((target-oldPitch)*512.f/Pi);
        aimPitchOffset=target-bodyPitch;
    }
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_AIM"))
        LOG_F(INFO,"OpenXR aim: yawOffset=%.6f pitchOffset=%.6f bodyYaw=%.6f bodyPitch=%.6f inputYaw=%d inputPitch=%d hand=%d.",
              aimYawOffset,aimPitchOffset,bodyYaw,bodyPitch,
              input.q16avel,input.q16horz,hand);
}

void G_XRUpdateShotInput()
{
    VRShotInput input;
    crosshairViews.weapon.valid=false;
    // A live session with temporarily lost tracking remains fail-closed.
    // Terminal initialization/presentation failure returns to native flat
    // controls, so an invalid hand pose must not suppress keyboard fire there.
    if (handShotsRequested() && videoGetRenderMode()==REND_POLYMOST && sdlayer_xr_worldActive())
    {
        input.flags=VRShotEnabled;
        int const hand=aimHand();
        if (hand>=0 && localAimCamera() && aimPoseUsable() && recentered && shotLookAllowed
            && !shotReferenceInvalidated && !(blockedInputButtons[1]&(eduke_xr::ButtonSelect|eduke_xr::ButtonStickClick)))
        {
            auto const p=g_player[myconnectindex].ps;
            float const bodyYaw=fix16_to_float(p->q16ang)*Pi/1024.f-aimYawOffset;
            float const co=std::cos(bodyYaw), si=std::sin(bodyYaw);
            auto const tracking=multiply(pitchRoll(nativePitch(p->q16horiz)-aimPitchOffset,gtang),inverseYaw);
            auto const &pose=rawInput.hands[hand].aimPose;
            XrVector3f position=pose.position;
            auto const family=mountedWeaponFamily();
            int model=-1;
            bool calibrated=true;
            if (family!=XRWeaponFamily::Unsupported)
            {
                vec3f_t muzzle{}, palm{};
                calibrated=weaponMuzzle(family,hand,model,muzzle,palm,position);
            }
            auto const local=rotate(tracking,{position.x-origin.x,position.y-origin.y,position.z-origin.z});
            auto const forward=rotate(multiply(tracking,pose.orientation),{0,0,-1});
            auto const look=rotate(multiply(tracking,rawInput.headPose.orientation),{0,0,-1});
            float const head[3]={-look.z*co-look.x*si,-look.z*si+look.x*co,-look.y};
            float const offsets[3]={(-local.z*co-local.x*si)*UnitsPerMetre,(-local.z*si+local.x*co)*UnitsPerMetre,-local.y*ZUnitsPerMetre};
            float direction[3]={-forward.z*co-forward.x*si,-forward.z*si+forward.x*co,-forward.y};
            // An eye on the sights (or the weapon brought to it): the shot goes from the muzzle to what the sights
            // are on (sightAim).
            if (family!=XRWeaponFamily::Unsupported && model>=0 && sights.model==model && sights.hand==hand
                && (sights.onLine || sights.blend>.5f) && sights.pick.valid)
            {
                auto const toBuild=[&](XrVector3f v) {   // tracking position -> Build offset from the player (z in z units)
                    auto const l=rotate(tracking,{v.x-origin.x,v.y-origin.y,v.z-origin.z});
                    return XrVector3f{(-l.z*co-l.x*si)*UnitsPerMetre,(-l.z*si+l.x*co)*UnitsPerMetre,-l.y*ZUnitsPerMetre};
                };
                float const k=sights.blend*sights.blend*(3.f-2.f*sights.blend);
                XrVector3f const move={sights.target.x*k,sights.target.y*k,sights.target.z*k};
                auto const &pick=sights.pick;
                // Iron sights: from the eye over the front post. A scope: along its axis from the eyepiece.
                XrVector3f const from=pick.scope ? XrVector3f{pick.start.x+move.x,pick.start.y+move.y,pick.start.z+move.z} : pick.eye;
                XrVector3f const over=pick.scope ? XrVector3f{pick.through.x+move.x,pick.through.y+move.y,pick.through.z+move.z}
                                                 : XrVector3f{pick.through.x+move.x,pick.through.y+move.y,pick.through.z+move.z};
                auto const a=toBuild(from), b=toBuild(over);
                float const ray[3]={b.x-a.x,b.y-a.y,(b.z-a.z)/16.f};   // z back to Build xy units for the length
                float const len=std::sqrt(ray[0]*ray[0]+ray[1]*ray[1]+ray[2]*ray[2]);
                vec3_t const anchor={p->pos.x,p->pos.y,p->pos.z+p->pyoff};
                vec3_t start={anchor.x+int32_t(std::lround(a.x)),anchor.y+int32_t(std::lround(a.y)),anchor.z+int32_t(std::lround(a.z))};
                int16_t sect=p->cursectnum;
                if (len>1.f && (unsigned)sect<(unsigned)numsectors)
                {
                    updatesectorz(start.x,start.y,start.z,&sect);
                    float const scale=16384.f/len;
                    vec3f_t hitAt;
                    float const farScale=100.f*UnitsPerMetre/len;   // nothing hit within reach: 100 m along the line
                    hitAt={float(start.x)+ray[0]*farScale,float(start.y)+ray[1]*farScale,float(start.z)+ray[2]*16.f*farScale};
                    if (sect>=0)
                    {
                        hitdata_t hit{};
                        auto &self=sprite[p->i];
                        auto const cstat=self.cstat;
                        self.cstat&=~257;   // the player's own sprite is not a target (as Proj_DoHitscan)
                        hitscan(&start,sect,int32_t(std::lround(ray[0]*scale)),int32_t(std::lround(ray[1]*scale)),
                                int32_t(std::lround(ray[2]*16.f*scale)),&hit,CLIPMASK1);
                        self.cstat=cstat;
                        if (hit.sect>=0) hitAt={float(hit.x),float(hit.y),float(hit.z)};
                    }
                    float const muzzleAt[3]={float(anchor.x)+offsets[0],float(anchor.y)+offsets[1],float(anchor.z)+offsets[2]};
                    float const d[3]={(hitAt.x-muzzleAt[0])/UnitsPerMetre,(hitAt.y-muzzleAt[1])/UnitsPerMetre,(hitAt.z-muzzleAt[2])/ZUnitsPerMetre};
                    float const dl=std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);
                    // Only a correction toward the sights (a few degrees), never a shot turned somewhere else.
                    if (dl>.05f && d[0]/dl*direction[0]+d[1]/dl*direction[1]+d[2]/dl*direction[2]>std::cos(5.f*Pi/180.f))
                    {
                        for (int i=0;i<3;++i) direction[i]=d[i]/dl;
                        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_ADS"))
                        {
                            static unsigned logged;
                            if (p->kickback_pic==1 || !(logged++%60))
                                LOG_F(INFO,"OpenXR sight aim: %s, target %.2f m away at %d,%d,%d, shot turned %.3f degrees.",
                                      pick.scope ? "scope axis" : "eye over the front post",dl,int(hitAt.x),int(hitAt.y),int(hitAt.z),
                                      std::acos(std::min(1.f,d[0]/dl*(-forward.z*co-forward.x*si)+d[1]/dl*(-forward.z*si+forward.x*co)-d[2]/dl*forward.y))*180.f/Pi);
                        }
                    }
                }
            }
            // A held model without its muzzle tags aims from the hand (position is then the
            // controller's) rather than refusing every shot with that weapon.
            static_cast<void>(calibrated);
            float reachScale=1.f;
            {
                // Walking around the play space moves the hand away from the body: keep the shot
                // origin within the native reach (2 m) instead of refusing the shot.
                double const h=double(offsets[0])*offsets[0]+double(offsets[1])*offsets[1], z=double(offsets[2])/16.;
                double const length=std::sqrt(h+z*z), limit=VRShotMaxReach*.98;
                if (std::isfinite(length) && length>limit) reachScale=float(limit/length);
            }
            bool bounded=true;
            for (int i=0;i<3;++i)
            {
                float const offset=offsets[i]*reachScale;
                bounded=bounded && std::isfinite(offset) && std::fabs(offset)<32767.f;
                if (bounded) input.offset[i]=int16_t(std::lround(offset));
                input.direction[i]=int16_t(std::lround(std::max(-1.f,std::min(1.f,direction[i]))*32767.f));
                input.head[i]=int16_t(std::lround(std::max(-1.f,std::min(1.f,head[i]))*32767.f));
            }
            input.flags|=VRShotValid;
            // Akimbo: the off hand's gun aims and shoots from that hand; the game's rule picks the gun per shot.
            // Revolver fanning with the game's own fan: the game aims its lock and volley along the gun, never the view.
            if (xrFan.entry && fanMode(*xrFan.entry)==1 && (unsigned)xrFan.entry->stateVar<(unsigned)g_gameVarCount)
            {
                input.fan.flags=VRFanBuiltin; input.fan.var=int16_t(xrFan.entry->stateVar);
                input.fan.lock=int16_t(std::max(-32768,std::min(32767,xrFan.entry->lock)));
            }
            if (auto const akimbo=akimboActive(true))
            {
                auto &a=input.akimbo;
                a.rules=akimbo->rules;
                if (akimbo->rules & VRAkimboVar) { a.var=int16_t(akimbo->var); a.value=int16_t(akimbo->value); }
                int const off=akimboOffHand();
                if (off==0) a.flags|=VRAkimboOffLeft;
                if (akimboOffPoseValid())
                {
                    auto const &offPose=rawInput.hands[off].aimPose;
                    XrVector3f offPosition=offPose.position;
                    if (family!=XRWeaponFamily::Unsupported && rawInput.hands[off].gripValid && validPose(rawInput.hands[off].gripPose))
                    {
                        vec3f_t muzzle{}, palm{}; int offModel=-1;
                        if (!weaponMuzzle(family,off,offModel,muzzle,palm,offPosition)) offPosition=offPose.position;
                    }
                    auto const l=rotate(tracking,{offPosition.x-origin.x,offPosition.y-origin.y,offPosition.z-origin.z});
                    auto const f=rotate(multiply(tracking,offPose.orientation),{0,0,-1});
                    float o[3]={(-l.z*co-l.x*si)*UnitsPerMetre,(-l.z*si+l.x*co)*UnitsPerMetre,-l.y*ZUnitsPerMetre};
                    float const d[3]={-f.z*co-f.x*si,-f.z*si+f.x*co,-f.y};
                    double const length=std::sqrt(double(o[0])*o[0]+double(o[1])*o[1]+double(o[2])/16.*o[2]/16.), limit=VRShotMaxReach*.98;
                    float const k=std::isfinite(length) && length>limit ? float(limit/length) : 1.f;
                    bool finite=std::isfinite(length);
                    for (int i=0;i<3;++i)
                    {
                        finite=finite && std::isfinite(d[i]);
                        a.offset[i]=finite ? int16_t(std::lround(std::max(-32000.f,std::min(32000.f,o[i]*k)))) : 0;
                        a.direction[i]=finite ? int16_t(std::lround(std::max(-1.f,std::min(1.f,d[i]))*32767.f)) : 0;
                    }
                    if (finite) a.flags|=VRAkimboOffValid | akimboKeys;
                    else for (int i=0;i<3;++i) a.offset[i]=a.direction[i]=0;
                }
            }
            // Open/use (left grip) searches where the left hand points.
            if (rawInput.hands[vr_lefthanded!=0].aimValid && validPose(rawInput.hands[vr_lefthanded!=0].aimPose))
            {
                auto const use=rotate(multiply(tracking,rawInput.hands[vr_lefthanded!=0].aimPose.orientation),{0,0,-1});
                float const ux=-use.z*co-use.x*si, uy=-use.z*si+use.x*co;
                if (ux*ux+uy*uy>.01f)
                    input.use=uint16_t(1+(int(std::lround(std::atan2(uy,ux)*1024.f/Pi))&2047));
            }
            if (vr_melee || fanLatched(meleeNow()))
            {
                // Immersive melee (updateMelee): the latched swing or throw, the guard, the held model's volume.
                // A revolver's fan (updateFanning) rides the same block, also in Button mode (no Mode flag then).
                auto &m=input.melee;
                m.flags=vr_melee ? VRMeleeMode : 0;
                double const now=meleeNow();
                auto const toAxis=[&](XrVector3f v, int16_t out[3]) {
                    auto const r=rotate(tracking,v);
                    float d[3]={-r.z*co-r.x*si,-r.z*si+r.x*co,-r.y};
                    float const l=std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);
                    for (int i=0;i<3;++i) out[i]=int16_t(std::lround((l>1e-6f ? d[i]/l : i==0 ? 1.f : 0.f)*32767.f));
                };
                auto const toOffset=[&](XrVector3f at, int16_t out[3]) {
                    auto const l=rotate(tracking,{at.x-origin.x,at.y-origin.y,at.z-origin.z});
                    float o[3]={(-l.z*co-l.x*si)*UnitsPerMetre,(-l.z*si+l.x*co)*UnitsPerMetre,-l.y*ZUnitsPerMetre};
                    double const length=std::sqrt(double(o[0])*o[0]+double(o[1])*o[1]+double(o[2])/16.*o[2]/16.), limit=VRShotMaxReach*.98;
                    float const k=std::isfinite(length) && length>limit ? float(limit/length) : 1.f;
                    for (int i=0;i<3;++i) out[i]=int16_t(std::lround(std::max(-32000.f,std::min(32000.f,o[i]*k))));
                };
                auto const steps=[&](float metres) { return uint8_t(std::max(0L,std::min(255L,std::lround(metres*UnitsPerMetre/VRMeleeVolumeStep)))); };
                // The swing sent: the weapon hand's or the off hand's (its own geometry), whichever started last.
                MeleeState *const active=meleeActive(now);
                auto const &g=(active ? *active : xrMelee).geometry;
                m.front=steps(g.front); m.back=steps(g.back); m.radius=steps(g.radius);
                m.sequence=active ? active->swingSequence : xrMelee.throwSequence;
                if (active)
                {
                    m.flags|=VRMeleeSwing;
                    m.speed=uint8_t(std::min(255L,std::lround(active->peak*10.f)));
                    m.scale=meleeScale(g,active->peak);
                    m.input=active->input>=0 && active->input<NUMGAMEFUNCTIONS ? uint8_t(active->input) : 255;
                    m.latch=uint8_t(std::min(255,g.hitTics+10));
                    toAxis(active->fromAxis,m.from); toAxis(active->peakAxis,m.to);
                    toOffset(active->grip,m.origin);
                }
                else if (fanLatched(now))
                {
                    m.flags|=VRMeleeFan;
                    m.sequence=xrFan.sequence;
                    m.input=xrFan.input>=0 && xrFan.input<NUMGAMEFUNCTIONS && G_VRMeleeGamePress(xrFan.input) ? uint8_t(xrFan.input) : 255;
                }
                else if (xrMelee.throwLatched && xrMelee.throwSpeed>0.f)
                {
                    m.flags|=VRMeleeThrow;
                    m.speed=uint8_t(std::min(255L,std::lround(xrMelee.throwSpeed*10.f)));
                    m.actor=int16_t(xrMelee.throwActor);
                    toAxis(xrMelee.throwVelocity,m.to);
                    toOffset(xrMelee.throwGrip,m.origin);
                }
                if (xrMelee.guard) m.flags|=VRMeleeBlock;
                for (MeleeState *st:{&xrMelee,&xrMeleeOff})
                {
                    if (!st->bonkPending) continue;
                    // The bonk: point the weapon at what it hit for a moment (the spring then brings it back).
                    st->bonkPending=false;
                    double const ax=p->pos.x, ay=p->pos.y, az=double(p->pos.z)+p->pyoff;
                    float const bx=float((st->bonkAt.x-ax)/UnitsPerMetre), by=float((st->bonkAt.y-ay)/UnitsPerMetre),
                                bz=float((st->bonkAt.z-az)/ZUnitsPerMetre);
                    XrVector3f const l={-bx*si+by*co,-bz,-(bx*co+by*si)};
                    auto const local=rotate({-tracking.x,-tracking.y,-tracking.z,tracking.w},l);
                    XrVector3f const at={origin.x+local.x,origin.y+local.y,origin.z+local.z};
                    st->bonkAxis=vnormal(vsub(at,st->grip),st->simAxis);
                    // EDUKE32_XR_TEST_BONK_HOLD=SECONDS: hold it longer, for a capture of a slow lab frame.
                    auto const hold=sdlayer_getenv_cached("EDUKE32_XR_TEST_BONK_HOLD");
                    st->bonkUntil=now+(hold ? std::max(.15,std::atof(hold)) : .15);
                    st->simVel=vscale(st->simVel,-.3f);   // a little bounce
                    if (inputRuntime) inputRuntime->vibrate(unsigned(st->hand),1.f,.08f);
                    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE"))
                        LOG_F(INFO,"VR melee bonk: hand=%d at=%d,%d,%d axis=%.2f,%.2f,%.2f distance=%.2f m.",st->hand,st->bonkAt.x,st->bonkAt.y,
                              st->bonkAt.z,st->bonkAxis.x,st->bonkAxis.y,st->bonkAxis.z,vlength(vsub(at,st->grip)));
                }
            }
            if (xrThrow.pending && vr_melee && physicalThrowEnabled())
            {
                // Throw direction and speed come from the hand's motion, not its aim.
                auto const v=rotate(tracking,xrThrow.velocity);
                float const d[3]={-v.z*co-v.x*si,-v.z*si+v.x*co,-v.y};
                float const length=std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]);
                if (length>1e-3f)
                {
                    for (int i=0;i<3;++i) input.direction[i]=int16_t(std::lround(d[i]/length*32767.f));
                    int const units=std::max(1,std::min(15,int(std::lround(xrThrow.speed/VRShotThrowStep))));
                    input.flags|=uint8_t(units<<VRShotThrowShift);
                }
                xrThrow.pending=false;
            }
            // An off-hand sample the checks refuse never costs the weapon hand its shot.
            if ((input.akimbo.rules || input.akimbo.flags) && !G_VRValidateShot(input)) input.akimbo={};
            if (!bounded || !G_VRValidateShot(input))
            {
                char why[96];
                Bsnprintf(why,sizeof(why),"shotInput calibrated=%d bounded=%d family=%d",calibrated,bounded,int(family));
                heldReject(why);
                input={}; input.flags=VRShotEnabled;
            }
            else
            {
                bool const weaponDiagnostic=sdlayer_getenv_cached("EDUKE32_XR_TEST_WEAPON_MOUNT")!=nullptr;
                if ((weaponDiagnostic || (family!=XRWeaponFamily::Unsupported
                    && sdlayer_getenv_cached("EDUKE32_XR_TEST_PISTOL_MOUNT"))) && p->kickback_pic>0 && p->kickback_pic<=26)
                {
                    static unsigned samples;
                    if (samples++<128)
                    {
                        auto const &g=rawInput.hands[hand].gripPose.position;
                        auto const &q=pose.orientation; auto const &a=pose.position;
                        LOG_F(INFO,"OpenXR %s mount input: clock=%u counter=%d hand=%d grip=%.9g,%.9g,%.9g aim=%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g origin=%.9g,%.9g,%.9g tracking=%.9g,%.9g,%.9g,%.9g yaw=%.9g offset=%d,%d,%d.",
                              weaponDiagnostic ? "weapon" : "pistol",unsigned(totalclock),p->kickback_pic,hand,g.x,g.y,g.z,q.x,q.y,q.z,q.w,a.x,a.y,a.z,
                              origin.x,origin.y,origin.z,tracking.x,tracking.y,tracking.z,tracking.w,bodyYaw,
                              input.offset[0],input.offset[1],input.offset[2]);
                    }
                }
            }
        }
        else if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
        {
            char why[128];
            Bsnprintf(why,sizeof(why),"shotInput hand=%d local=%d pose=%d recentered=%d look=%d invalidated=%d blocked=%u",
                      hand,localAimCamera(),aimPoseUsable(),recentered,shotLookAllowed,shotReferenceInvalidated,
                      blockedInputButtons[1]);
            heldReject(why);
        }
    }
    if ((input.flags & VRShotEnabled) && vr_melee && physicalThrowEnabled())
    {
        input.flags|=VRShotPhysical;
        if (xrThrow.detonatePending) { input.flags|=VRShotDetonate; xrThrow.detonatePending=false; }
    }
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_SHOTS") && (input.flags & (VRShotThrowMask|VRShotDetonate)))
        LOG_F(INFO,"VR physical throw sample: speedUnits=%d detonate=%d direction=%d,%d,%d.",(input.flags&VRShotThrowMask)>>VRShotThrowShift,
              int(!!(input.flags&VRShotDetonate)),input.direction[0],input.direction[1],input.direction[2]);
    G_VRSetShotInput(myconnectindex,input);
    shotReferenceInvalidated=false; // One native sample conveys the unknown reference reset.
}

// Yaw of a tracked pose relative to the recentered body reference, radians.
static bool trackedYaw(XrPosef const &pose, float &yaw)
{
    if (!validPose(pose) || !recentered) return false;
    auto const forward=rotate(multiply(inverseYaw,pose.orientation),{0,0,-1});
    if (std::hypot(forward.x,forward.z)<1e-3f) return false;
    yaw=std::atan2(forward.x,-forward.z);
    return true;
}

fix16_t G_XRMovementAngle(fix16_t nativeAngle)
{
    if (!localAimCamera()) return nativeAngle;
    float offset=-aimYawOffset; // body yaw
    // Stick movement follows the head (default in play mode) or the left
    // controller, like RazeXR; "body" keeps the recentered body direction.
    auto const mode=sdlayer_xr_option("EDUKE32_XR_MOVE");
    float yaw;
    if (mode && !Bstrcmp(mode,"head") && inputValid() && rawInput.headValid && trackedYaw(rawInput.headPose,yaw))
        offset+=yaw;
    else if (mode && !Bstrcmp(mode,"hand") && inputValid() && rawInput.hands[0].aimValid && trackedYaw(rawInput.hands[0].aimPose,yaw))
        offset+=yaw;
    fix16_t const angle=(nativeAngle+fix16_from_float(offset*1024.f/Pi)) & 0x7FFFFFF;
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MOVE"))
    {
        static unsigned ticks;
        auto const p=g_player[myconnectindex].ps;
        if (ticks++%2==0)
            LOG_F(INFO,"OpenXR move: native=%.3f move=%.3f pos=%d,%d,%d.",fix16_to_float(nativeAngle),
                  fix16_to_float(angle),p->pos.x,p->pos.y,p->pos.z);
    }
    return angle;
}

bool G_XRCrosshairPosition(vec2_t &position)
{
    if (!localAimCamera() || !inputRuntime) return true;
    if (!aimPoseUsable() || !recentered) return false;
    auto const logical=camera(), body=aimBodyCamera(logical);
    auto const p=g_player[myconnectindex].ps;
    float const pitch=nativePitch(p->q16horiz+p->q16horizoff);
    auto const ray=[&](Camera const &base, XrQuaternionf view) {
        float const yaw=fix16_to_float(p->q16ang-base.angle)*Pi/1024.f;
        XrVector3f const direction{std::sin(yaw)*std::cos(pitch),std::sin(pitch),-std::cos(yaw)*std::cos(pitch)};
        return rotate({-view.x,-view.y,-view.z,view.w},direction);
    };
    auto const flat=ray(logical,pitchRoll(nativePitch(logical.horizon),logical.roll));
    auto const head=multiply(multiply(pitchRoll(nativePitch(body.horizon),body.roll),inverseYaw),rawInput.headPose.orientation);
    auto tracked=ray(body,head);
    if (handShotsRequested() && (G_VRHandShotFeature(myconnectindex) || G_VRCustomHandShots(myconnectindex)))
    {
        if (!G_VRShotValid(myconnectindex)) return false;
        auto const shot=G_VRGetShotInput(myconnectindex);
        float const yaw=fix16_to_float(body.angle)*Pi/1024.f, co=std::cos(yaw), si=std::sin(yaw);
        XrVector3f const direction={(-shot.direction[0]*si+shot.direction[1]*co)/32767.f,-shot.direction[2]/32767.f,
                                   (-shot.direction[0]*co-shot.direction[1]*si)/32767.f};
        tracked=rotate({-head.x,-head.y,-head.z,head.w},direction);
    }
    if (flat.z>=-.001f || tracked.z>=-.001f) return false;
    float const x=-eduke_xr::PanelDistance*tracked.x/tracked.z;
    float const y=-eduke_xr::PanelDistance*tracked.y/tracked.z;
    if (std::fabs(x)>eduke_xr::PanelHalfWidth || std::fabs(y)>eduke_xr::PanelHalfWidth*ydim/xdim) return false;
    float const flatX=-eduke_xr::PanelDistance*flat.x/flat.z, flatY=-eduke_xr::PanelDistance*flat.y/flat.z;
    // Native 320x200 ART coordinates use a 4:3 subregion of a wide window, or the full width of a
    // narrower one (a centred 4:3 band, rotatesprite_letterbox).
    float const aspect=float(xdim)/ydim;
    float const unitsX=aspect>=4.f/3.f ? 120.f*aspect : 160.f, unitsY=aspect>=4.f/3.f ? 100.f*aspect : 400.f/3.f;
    position.x+=fix16_from_float((x-flatX)*unitsX/eduke_xr::PanelHalfWidth);
    position.y-=fix16_from_float((y-flatY)*unitsY/eduke_xr::PanelHalfWidth);
    if (worldFrames==59 && sdlayer_getenv_cached("EDUKE32_XR_TEST_AIM"))
        LOG_F(INFO,"OpenXR aim crosshair: nativeX=%.6f nativeY=%.6f panelX=%.6f panelY=%.6f.",
              fix16_to_float(position.x),fix16_to_float(position.y),x,y);
    return true;
}

void G_XRClearInput()
{
    crosshairViews.weapon.valid=false;
    VRShotInput shot; if (handShotsRequested()) shot.flags=VRShotEnabled;
    G_VRSetShotInput(myconnectindex,shot);
    G_VRSetCursorActive(false);
    for (unsigned hand=0;hand<2;++hand)
        blockedInputButtons[hand] |= rawInput.hands[hand].buttons;
    CONTROL_SetExternalInput(nullptr,0,nullptr);
}

void G_XRArmWorldDraw() { worldDrawArmed=true; }

bool G_XRConsumeWorldDraw()
{
    bool const armed=worldDrawArmed;
    worldDrawArmed=false;
    return armed;
}

void G_XRCancelMenuPresentation()
{
    crosshairViews.valid=false;
    polymost_xrWeaponTileConsumer=nullptr;
    handModelReceipt={};
    // A world may have finished before its outer display-end callback. Nested
    // room draws must cancel that retained image too, before native callbacks.
    auto *waiting=presentationRuntime;
    presentationRuntime=nullptr;
    if (waiting && waiting->generation()==presentationGeneration)
    {
        std::string error;
        if (!waiting->finishFrame(false,error)) sdlayer_xr_disableWorld(error.c_str());
    }
    auto *runtime=menuRuntime;
    menuRuntime=nullptr;
    if (!runtime || runtime->generation()!=menuGeneration || !runtime->menuPresentationActive()) return;
    std::string error;
    if (!runtime->cancelMenuPresentation(error,true))
    {
        G_XRClearInput();
        sdlayer_xr_disableWorld(error.c_str());
    }
}

// The off hand's Use dot (vr_usedot): where its ray meets the world, green when Use (the off hand's grip,
// which searches where that hand points) would find a door, switch or other usable thing in reach.
static void updateUseDot(eduke_xr::Runtime *runtime)
{
    if (!runtime) return;
    auto const p=g_player[myconnectindex].ps;
    auto const &h=rawInput.hands[vr_lefthanded!=0];   // Use follows the support grip
    bool on=vr_usedot && !xrFan.holding && inputValid() && recentered && localAimCamera() && p && (unsigned)p->i<MAXSPRITES
        && (p->gm & MODE_GAME) && !(p->gm & (MODE_MENU|MODE_TYPE)) && screenpeek==myconnectindex && p->newowner<0
        && sprite[p->i].extra>0 && !ud.overhead_on && !wheel.open && !gadgetWheel.open && !G_VRCursorActive()
        && h.aimValid && validPose(h.aimPose) && unsigned(p->cursectnum)<unsigned(numsectors);
    XrVector3f point{};
    bool usable=false;
    if (on)
    {
        float const bodyYaw=fix16_to_float(p->q16ang)*Pi/1024.f-aimYawOffset;
        float const co=std::cos(bodyYaw), si=std::sin(bodyYaw);
        auto const tracking=multiply(pitchRoll(nativePitch(p->q16horiz)-aimPitchOffset,gtang),inverseYaw);
        auto const local=rotate(tracking,{h.aimPose.position.x-origin.x,h.aimPose.position.y-origin.y,h.aimPose.position.z-origin.z});
        auto const forward=rotate(multiply(tracking,h.aimPose.orientation),{0,0,-1});
        float offsets[3]={(-local.z*co-local.x*si)*UnitsPerMetre,(-local.z*si+local.x*co)*UnitsPerMetre,-local.y*ZUnitsPerMetre};
        float const reach=std::sqrt(offsets[0]*offsets[0]+offsets[1]*offsets[1]+offsets[2]*offsets[2]/256.f);
        if (reach>VRShotMaxReach) for (float &o : offsets) o*=VRShotMaxReach/reach;
        float const direction[3]={-forward.z*co-forward.x*si,-forward.z*si+forward.x*co,-forward.y};
        vec3_t start={p->pos.x+int32_t(offsets[0]),p->pos.y+int32_t(offsets[1]),p->pos.z+p->pyoff+int32_t(offsets[2])};
        int16_t sector=p->cursectnum;
        updatesectorz(start.x,start.y,start.z,&sector);
        bool const fromBody=sector<0 || !cansee(p->pos.x,p->pos.y,p->pos.z,p->cursectnum,start.x,start.y,start.z,sector);
        if (fromBody) { start={p->pos.x,p->pos.y,p->pos.z+p->pyoff}; sector=p->cursectnum; }
        hitdata_t hit{}; hit.sect=-1;
        auto &owner=sprite[p->i]; auto const cstat=owner.cstat;
        owner.cstat &= ~(CSTAT_SPRITE_BLOCK|CSTAT_SPRITE_BLOCK_HITSCAN);
        hitscan(&start,sector,int32_t(direction[0]*32767.f),int32_t(direction[1]*32767.f),int32_t(direction[2]*32767.f)*16,&hit,CLIPMASK1);
        owner.cstat=cstat;
        float const dx=float(hit.x-start.x), dy=float(hit.y-start.y), dz=float(hit.z-start.z)/16.f;
        float const metres=std::sqrt(dx*dx+dy*dy+dz*dz)/UnitsPerMetre;
        on=hit.sect>=0 && metres<16.f;
        if (on)
        {
            auto const ray=rotate(h.aimPose.orientation,{0,0,-1});
            auto const &rayStart=fromBody ? origin : h.aimPose.position;
            point={rayStart.x+ray.x*metres,rayStart.y+ray.y*metres,rayStart.z+ray.z*metres};
            // As Use does it (P_HandleSharedKeys -> neartag from the body, yaw only, 1280 units).
            if (direction[0]*direction[0]+direction[1]*direction[1]>1e-4f)
            {
                int const angle=int(std::lround(std::atan2(direction[1],direction[0])*1024.f/Pi))&2047;
                int16_t nearSector=-1, nearWall=-1, nearSprite=-1; int32_t nearDist=0;
                for (int32_t const z : {0,ZOFFSET3,ZOFFSET2})
                {
                    neartag(p->pos.x,p->pos.y,p->pos.z+z,sprite[p->i].sectnum,angle,&nearSector,&nearWall,&nearSprite,&nearDist,1280,1,nullptr);
                    if (nearSector>=0 || nearWall>=0 || nearSprite>=0) { usable=true; break; }
                }
                if (!usable) usable=G_VRCloseUse(myconnectindex,angle,nearSector,nearWall,nearSprite,nearDist);
            }
        }
    }
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_USEDOT"))
    {
        static int last=-1;
        int const state=int(on)|int(usable)<<1;
        if (state!=last) { last=state; LOG_F(INFO,"VR use dot: on=%d usable=%d point=%.2f,%.2f,%.2f.",int(on),int(usable),point.x,point.y,point.z); }
    }
    if (usable) runtime->setHandDot(on,point,.3f,1.f,.4f);
    else runtime->setHandDot(on,point,.95f,.95f,.95f);
}

static void beginMenuPresentation(bool nativeScreen)
{
    char const *enabled=sdlayer_xr_option("EDUKE32_XR_UI");
    bool const overlay=!nativeScreen && overlayEnabled() && presentationRuntime;
    if (!enabled || (Bstrcmp(enabled,"1") && Bstrcmp(enabled,"2"))
        || (!nativeScreen && !overlay && (g_player[myconnectindex].ps->gm & MODE_GAME))
        || videoGetRenderMode()!=REND_POLYMOST) return;
    auto *runtime=overlay ? presentationRuntime : pendingRuntime;
    if (!runtime || runtime->generation()!=(overlay ? presentationGeneration : pendingGeneration)) return;
    std::string error;
    uint64_t owner=0;
    if (auto test=sdlayer_getenv_cached("EDUKE32_XR_TEST_MENU_VIEWPORT"))
        if (!Bstrcmp(test,"1")) buildgl_setViewport(13,17,xdim/2,ydim/2);
    if (!runtime->beginMenuPresentation(xdim,ydim,owner,error,overlay))
    {
        G_XREndFrame();
        G_XRClearInput();
        sdlayer_xr_disableWorld(error.c_str());
        return;
    }
    if (overlay) presentationRuntime=nullptr;
    else pendingRuntime=nullptr; // Runtime now owns capture through the armed final swap.
    if (overlay) { updateUseDot(runtime); }
    else runtime->setHandDot(false,{},0,0,0);
    menuRuntime=runtime; menuGeneration=runtime->generation(); menuOwner=owner;
    static bool injectedNestedSwap;
    if (auto test=sdlayer_getenv_cached("EDUKE32_XR_TEST_MENU_NESTED"))
        if (!injectedNestedSwap && !Bstrcmp(test,"1"))
        {
            injectedNestedSwap=true;
            LOG_F(INFO,"OpenXR menu test: injected unarmed native presentation.");
            videoNextPage();
        }
}

void G_XRBeginMenuPresentation() { beginMenuPresentation(false); }
// CON startscreen owns a flat screen even during MODE_GAME/level entry.
// Reuse the acquired frame and native UI target without arming a world draw.
void G_XRBeginScreenPresentation() { beginMenuPresentation(true); }

static SpriteBounds weaponCardBounds;
static void weaponCardSprite(float x0,float y0,float x1,float y1) { weaponCardBounds.add(x0,y0,x1,y1); }
// The game drew its own 2D weapon this frame (the weapon segment drew sprites): when it last did.
static uint32_t weaponSpriteFrame=0;
static bool lastSpriteArms;
static uint32_t weaponCardFrame=~0u;   // when the 2D weapon card was last shown in the hand
static bool weaponSpriteSeen;

static bool akimboCardsBegin();
static void akimboCardsEnd(bool captured);
static bool akimboCardsCaptured();
static bool akimboCardsArmed;
bool G_XRBeginWeapon()
{
    auto const enabled=sdlayer_xr_option("EDUKE32_XR_WEAPON");
    if (!enabled || Bstrcmp(enabled,"1") || aimHand()<0 || !localAimCamera()
        || !menuRuntime || menuRuntime->generation()!=menuGeneration || !menuRuntime->menuOverlayTargetBound()) return false;
    auto const panel=menuRuntime->anchoredScreen(rawInput.headPose);
    std::string error;
    if (!menuRuntime->flushMenuOverlay(panel,eduke_xr::PanelHalfWidth,eduke_xr::PanelHalfWidth*float(ydim)/xdim,
                                       rawInput.headValid && validPose(rawInput.headPose),error))
    {
        G_XRCancelMenuPresentation(); sdlayer_xr_disableWorld(error.c_str()); return false;
    }
    if (auto prefix=!weaponAnimationCapture.empty() ? weaponAnimationCapture.c_str()
                    : worldFrames==59 ? sdlayer_getenv_cached("EDUKE32_XR_WEAPON_OUTPUT") : nullptr)
        {
            std::string before=std::string(prefix)+"-before";
            if (!menuRuntime->captureFrame(before.c_str(),false,error,true))
            { G_XRCancelMenuPresentation(); sdlayer_xr_disableWorld(error.c_str()); return false; }
        }
    handModelReceipt.weaponSegment=true;
    handModelReceipt.hideNative=nativeWeaponHidden();
    weaponCardBounds=SpriteBounds{};
    polymost_xrSpriteBounds=weaponCardSprite;
    // `weaponcard opaque`: the card holds the weapon's opaque pixels only, centred over the hand.
    polymost_xrSpriteBoundsOpaque=gameProfile().cardOpaque;
    akimboCardsBegin();
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
    {
        static int reported=-1;
        int const state=loadHudModelMap() ? int(hudModelMap.size()) : 0;
        if (reported!=state) LOG_F(INFO,"OpenXR weapon segment: hud map tiles=%d.",state);
        reported=state;
    }
    if (loadHudModelMap())
    {
        hudObservedModel=-1; hudObservedFrame=-1; hudSegmentObserved=false; hudPrimaryFlip=-1;
        polymost_xrWeaponTileConsumer=weaponSegmentTile;
    }
    else if (profileHidesHudTiles()) polymost_xrWeaponTileConsumer=hideOnlyTile;
    return true;
}

bool G_XRHideHudWeapon()
{
    auto const enabled=sdlayer_xr_option("EDUKE32_XR_WEAPON");
    return enabled && !Bstrcmp(enabled,"1") && sdlayer_xr_worldActive();
}

void G_XREndWeapon(bool captured)
{
    // The game drew its own 2D weapon this frame (akimbo: the sprites it captured for the per-hand cards).
    if (!weaponCardBounds.empty() || (akimboCardsArmed && akimboCardsCaptured())) { weaponSpriteSeen=true; weaponSpriteFrame=g_frameCounter; }
    else weaponSpriteSeen=false;
    polymost_xrSpriteBounds=nullptr;
    polymost_xrSpriteBoundsOpaque=false;
    // Akimbo without a model: a card in each hand. Its replay is what the HUD-tile model map sees this frame (still
    // inside the weapon segment), so it runs before the map's prediction is updated below (a mapped tile turns the
    // cards back into models).
    bool const akimboCards=akimboCardsArmed;
    if (akimboCards) akimboCardsEnd(captured);
    handModelReceipt.weaponSegment=false;
    if (!hudModelMap.empty() && hudSegmentObserved)
    {
        // A newly seen mapped tile (or a weapon change) updates the prediction.
        int const weapon=g_player[myconnectindex].ps->curr_weapon;
        double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
        // A missing animation tile must not evict the weapon's own model. But a game may change its weapon number
        // while the old gun is still being lowered, so the old gun's model is first seen under the new number: until
        // another model is seen, or the same one after 24 game tics (the old gun is down by then, at any
        // frame rate), it is only carried over. Unmapped tiles alone
        // then mean that this weapon has no model (Demon Throne's gauntlets), and the old gun must not stay in hand.
        static int slotWeapon=-1, slotCarried=-1;
        static uint32_t slotSince=0; static double unmappedSince=-1.;
        static bool slotOwnModel=false;
        if (weapon!=slotWeapon)
        { slotWeapon=weapon; slotCarried=hudPredictedModel; slotSince=g_moveThingsCount; unmappedSince=-1.; slotOwnModel=false; mappedSeenWeapon=-1; }
        // Resolve the loadout once per complete HUD segment. Preserve the
        // script's pose when two variants draw the same weapon tile. A
        // pickup-only variant follows the game counter and shot events.
        if (!pickupModelMap.empty() && weapon>=0 && weapon!=HANDREMOTE_WEAPON)
        {
            int const pickup=currentPickupTile();
            if (unsigned(pickup)<pickupModelMap.size() && pickupModelMap[pickup]>=0)
            {
                bool const sharedFrame=FURY && (pickup==224 || pickup==231) &&
                    (hudObservedModel==pickupModelMap[224] || hudObservedModel==pickupModelMap[231]);
                if (hudObservedModel<0 || (hudObservedModel!=pickupModelMap[pickup] && !sharedFrame))
                    hudObservedFrame=PickupCounterFrame;
                hudObservedModel=pickupModelMap[pickup];
            }
        }
        if (hudObservedModel>=0)
        {
            unmappedSince=-1.;
            if (hudObservedModel!=slotCarried || uint32_t(g_moveThingsCount)-slotSince>=24u) slotOwnModel=true;
            if (slotOwnModel) mappedSeenWeapon=weapon;
        }
        else if (unmappedSince<0.) unmappedSince=now;
        bool const carriedOver=otherGame() && !slotOwnModel && unmappedSince>=0. && now-unmappedSince>.5;
        if (hudObservedModel>=0) { hudPredictedModel=hudObservedModel; hudPredictedFrame=hudObservedFrame; hudPredictedWeapon=weapon; }
        else if (weapon!=hudPredictedWeapon || carriedOver)
        {
            if (carriedOver && hudPredictedModel>=0 && sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
                LOG_F(INFO,"OpenXR held model: weapon %d has none of its own, the last gun's (tile %d) is put away.",weapon,hudPredictedModel);
            hudPredictedModel=-1; hudPredictedFrame=-1;
        }
        else hudPredictedFrame=-1;
        hudSegmentObserved=false;
    }
    if (captured)
        if (auto test=sdlayer_getenv_cached("EDUKE32_XR_TEST_WEAPON_NESTED"))
        {
            static bool injected;
            if (!injected && (!Bstrcmp(test,"1") || (!Bstrcmp(test,"2") && worldFrames==59)))
            {
                injected=true;
                LOG_F(INFO,"OpenXR weapon test: injected unarmed native presentation.");
                videoNextPage();
            }
        }
    if (akimboCards) return;
    // Native callbacks may cancel the owner (auxiliary rendering/custom blend).
    if (!captured || !menuRuntime || menuRuntime->generation()!=menuGeneration || !menuRuntime->menuOverlayTargetBound()) return;
    auto const hand=aimHand();
    if (hand<0) return;
    XrPosef pose=rawInput.hands[hand].aimPose;
    bool visible=aimPoseUsable();
    if (crosshairViews.weapon.selected)
    {
        visible=visible && weaponVisualOwned();
        if (visible) pose=crosshairViews.weapon.pose;
    }
    else if (handShotsRequested() && (G_VRHandShotFeature(myconnectindex) || G_VRCustomHandShots(myconnectindex)))
    {
        vec3_t position; int16_t sector; bool clamped;
        visible=visible && G_VRResolveShot(myconnectindex,position,sector,clamped);
        if (visible)
        {
            auto const body=aimBodyCamera(camera());
            float const yaw=fix16_to_float(body.angle)*Pi/1024.f, co=std::cos(yaw), si=std::sin(yaw);
            float const dx=float(position.x-body.pos.x)/UnitsPerMetre, dy=float(position.y-body.pos.y)/UnitsPerMetre;
            XrVector3f const relative={-dx*si+dy*co,-float(position.z-body.pos.z)/ZUnitsPerMetre,-dx*co-dy*si};
            auto const tracking=multiply(pitchRoll(nativePitch(body.horizon),body.roll),inverseYaw);
            auto const local=rotate({-tracking.x,-tracking.y,-tracking.z,tracking.w},relative);
            pose.position={origin.x+local.x,origin.y+local.y,origin.z+local.z};
            if (worldFrames==59 && sdlayer_getenv_cached("EDUKE32_XR_TEST_SHOTS"))
                LOG_F(INFO,"OpenXR resolved hand: pos=%d,%d,%d sector=%d clamped=%d.",position.x,position.y,position.z,sector,clamped);
        }
    }
    // RazeXR-style 2D fallback: only the drawn native sprites (cropped to their bounds) form a
    // card held in the hand, its bottom edge at the controller and facing back along the aim;
    // at 0.6 m per screen height, as large as the native weapon reads on a flat screen.
    float rect[4]={0,0,1,1};
    visible=visible && !weaponCardBounds.empty() && !nativeWeaponHidden();
    float halfWidth=.01f, halfHeight=.01f;
    if (visible)
    {
        weaponCardBounds.uv(rect);
        float const metresPerPixel=.6f/ydim;
        halfWidth=std::max(.01f,(rect[2]-rect[0])*xdim*metresPerPixel*.5f);
        halfHeight=std::max(.01f,(rect[3]-rect[1])*ydim*metresPerPixel*.5f);
        // The sprite's horizontal centre sits over the hand; ART is drawn right of centre
        // for a right-handed weapon, so this also keeps a left-handed card in its own hand.
        auto const offset=rotate(pose.orientation,{0.f,halfHeight-.03f,-.04f});
        pose.position.x+=offset.x; pose.position.y+=offset.y; pose.position.z+=offset.z;
    }
    char const *prefix=!weaponAnimationCapture.empty() ? weaponAnimationCapture.c_str()
        : worldFrames==59 ? sdlayer_getenv_cached("EDUKE32_XR_WEAPON_OUTPUT") : nullptr;
    if (prefix)
    {
        auto const &p=pose.position; auto const &q=pose.orientation;
        LOG_F(INFO,"OpenXR weapon card: visible=%d pos=%.9f,%.9f,%.9f quat=%.9f,%.9f,%.9f,%.9f.",visible,p.x,p.y,p.z,q.x,q.y,q.z,q.w);
        for (int eye=0;eye<2;++eye)
        {
            auto const &v=pendingFrame.views[eye]; auto const &p=v.pose.position; auto const &q=v.pose.orientation;
            LOG_F(INFO,"OpenXR weapon view: eye=%d pos=%.9f,%.9f,%.9f quat=%.9f,%.9f,%.9f,%.9f fov=%.9f,%.9f,%.9f,%.9f.",
                  eye,p.x,p.y,p.z,q.x,q.y,q.z,q.w,v.fov.angleLeft,v.fov.angleRight,v.fov.angleUp,v.fov.angleDown);
        }
    }
    if (visible) weaponCardFrame=g_frameCounter;
    std::string error;
    if (!menuRuntime->flushMenuOverlay(pose,halfWidth,halfHeight,visible,error,prefix,nullptr,rect))
    { G_XRCancelMenuPresentation(); sdlayer_xr_disableWorld(error.c_str()); }
}

// Wrist HUD: the native mini status bar is drawn as one overlay segment and split by screen
// half; the left half (health, armour) becomes a watch face on the left wrist, the right half
// (ammo, inventory) one on the right wrist. Quotes, voice and menus stay on the head panel.
static bool wristHudRequested()
{
    // VR Setup > HUD: "In front" (vr_hudmode 1) keeps everything on the head panel, for players
    // who prefer it and for mods whose HUD does not split onto the wrists.
    auto const value=sdlayer_xr_option("EDUKE32_XR_WRIST_HUD");
    return value && !Bstrcmp(value,"1") && vr_hudmode==0;
}
static SpriteBounds wristBounds[2];
static float watchExtent[2];
static bool wristSegment;
static void wristSprite(float x0,float y0,float x1,float y1)
{
    wristBounds[(x0+x1)*.5f<xdim*.5f ? 0 : 1].add(x0,y0,x1,y1);
}
bool G_XRWristHudActive() { return wristSegment; }
static void flushWristWatches(float metresPerPixel, bool keepAll, bool upper=false);

bool G_XRBeginWristHud()
{
    auto const p=g_player[myconnectindex].ps;
    watchExtent[0]=watchExtent[1]=0.f;
    if (!wristHudRequested() || fullScreenUiUp() || !menuRuntime || menuRuntime->generation()!=menuGeneration || !menuRuntime->menuOverlayTargetBound()
        || !inputValid() || screenpeek!=myconnectindex || ud.overhead_on || !(p->gm & MODE_GAME))
    {
        static bool reported;
        if (!reported && sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD") && wristHudRequested())
            LOG_F(INFO,"OpenXR wrist HUD skipped: runtime=%d bound=%d input=%d.",menuRuntime!=nullptr,
                  menuRuntime && menuRuntime->menuOverlayTargetBound(),int(inputValid()));
        reported=true;
        return false;
    }
    if (!flushHeadPanel()) return false;   // HUD drawn so far stays on the head panel
    wristBounds[0]=wristBounds[1]=SpriteBounds{};
    polymost_xrSpriteBounds=wristSprite;
    wristSegment=true;
    return true;
}

void G_XREndWristHud(bool captured)
{
    polymost_xrSpriteBounds=nullptr;
    wristSegment=false;
    if (!captured || !menuRuntime || menuRuntime->generation()!=menuGeneration || !menuRuntime->menuOverlayTargetBound()) return;
    // Same scale on both wrists: the wider half spans 13 cm.
    float const widest=std::max({wristBounds[0].empty() ? 0.f : wristBounds[0].x1-wristBounds[0].x0,
                                 wristBounds[1].empty() ? 0.f : wristBounds[1].x1-wristBounds[1].x0,1.f});
    float const metresPerPixel=std::min(.10f/widest,.3f/ydim);
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
    {
        static int logged;
        if (logged++%300==0)
            LOG_F(INFO,"OpenXR wrist HUD: left=%.0f,%.0f-%.0f,%.0f right=%.0f,%.0f-%.0f,%.0f hands=%d,%d.",
                  wristBounds[0].x0,wristBounds[0].y0,wristBounds[0].x1,wristBounds[0].y1,
                  wristBounds[1].x0,wristBounds[1].y0,wristBounds[1].x1,wristBounds[1].y1,
                  int(rawInput.hands[0].aimValid),int(rawInput.hands[1].aimValid));
    }
    flushWristWatches(metresPerPixel,false);
}

// Wrist map (vr_wristmap): the game's automap, centred on the player and drawn into its own UI
// segment, cropped to a square and shown on the left forearm, nearer the elbow than the watch.
static bool wristMapSegment;
static void wristMapRect(float *rect)
{
    float const half=.3f*std::min(xdim,ydim);
    rect[0]=.5f-half/xdim; rect[1]=.5f-half/ydim;
    rect[2]=.5f+half/xdim; rect[3]=.5f+half/ydim;
}
// The left watch (health, armour, ...) as last placed: the wrist map sits above it.
static struct { XrPosef pose{}; float halfHeight=0.f; bool visible=false; } leftWatch;
bool G_XRBeginWristMap()
{
    auto const p=g_player[myconnectindex].ps;
    auto const &hand=rawInput.hands[0];
    if (!vr_wristmap || !menuRuntime || menuRuntime->generation()!=menuGeneration || !menuRuntime->menuOverlayTargetBound()
        || !inputValid() || !hand.aimValid || !validPose(hand.aimPose) || !rawInput.headValid || wheel.open || gadgetWheel.open
        || screenpeek!=myconnectindex || ud.overhead_on || !(p->gm & MODE_GAME) || (p->gm & MODE_MENU) || ud.camerasprite>=0 || p->newowner>=0)
        return false;
    if (!flushHeadPanel()) return false;   // what was drawn so far stays on the head panel
    // Fill the actual cropped texture region, independent of tile offsets, palette and HUD scaling.
    float rect[4];
    wristMapRect(rect);
    constexpr float background[4]={.045f,.055f,.08f,1.f};
    if (!menuRuntime->clearMenuOverlayRect(rect,background)) return false;
    wristMapSegment=true;
    return true;
}

void G_XREndWristMap()
{
    if (!wristMapSegment) return;
    wristMapSegment=false;
    if (!menuRuntime || menuRuntime->generation()!=menuGeneration || !menuRuntime->menuOverlayTargetBound()) return;
    // The square around the player (the map's centre), 60% of the screen height.
    float rect[4];
    wristMapRect(rect);
    XrPosef pose=rawInput.hands[0].aimPose;
    // On the watch's plane (see flushWristWatches), above the watch as you read it, 13 cm square.
    float const mapHalf=.065f;
    auto const offset=rotate(pose.orientation,{0.f,.035f,.11f});
    pose.position.x+=offset.x; pose.position.y+=offset.y; pose.position.z+=offset.z;
    float const tilt=Pi*35.f/360.f;
    pose.orientation=multiply(multiply(pose.orientation,XrQuaternionf{-.5f,.5f,.5f,.5f}),XrQuaternionf{std::sin(tilt),0,0,std::cos(tilt)});
    float const above=(leftWatch.visible ? leftWatch.halfHeight : .02f)+.008f+mapHalf;
    auto const up=rotate(pose.orientation,{0.f,above,0.f});
    pose.position.x+=up.x; pose.position.y+=up.y; pose.position.z+=up.z;
    std::string error;
    if (!menuRuntime->flushMenuOverlay(pose,mapHalf,mapHalf,true,error,nullptr,nullptr,rect,false))
    { G_XRCancelMenuPresentation(); sdlayer_xr_disableWorld(error.c_str()); }
}

// Shows each wrist's crop of the bound UI segment as a watch on that wrist. keepAll leaves the
// segment in place afterwards (its remainder still goes to the head panel); otherwise the last
// flush clears it.
static void flushWristWatches(float metresPerPixel, bool keepAll, bool upper)
{
    std::string error;
    for (unsigned hand=0;hand<2;++hand)
    {
        auto const &input=rawInput.hands[hand];
        float rect[4]={0,0,1,1};
        bool visible=!wristBounds[hand].empty() && input.aimValid && validPose(input.aimPose)
            && rawInput.headValid && !wheel.open && !gadgetWheel.open;
        float halfWidth=.01f, halfHeight=.01f;
        XrPosef pose=input.aimPose;
        if (visible)
        {
            wristBounds[hand].uv(rect);
            halfWidth=(rect[2]-rect[0])*xdim*metresPerPixel*.5f;
            halfHeight=(rect[3]-rect[1])*ydim*metresPerPixel*.5f;
            // On top of the wrist behind the controller, read like a watch with the arm across the
            // chest: text along the forearm (left to right as seen), its top edge away from you,
            // the face tilted 35 degrees toward the eyes. Panel axes in the aim frame:
            // left X=-Z Y=-X, right X=+Z Y=+X, normal +Y.
            auto const offset=rotate(pose.orientation,{0.f,.035f,.11f});
            pose.position.x+=offset.x; pose.position.y+=offset.y; pose.position.z+=offset.z;
            XrQuaternionf const face=hand==0 ? XrQuaternionf{-.5f,.5f,.5f,.5f} : XrQuaternionf{-.5f,-.5f,-.5f,.5f};
            float const half=Pi*35.f/360.f;
            pose.orientation=multiply(multiply(pose.orientation,face),XrQuaternionf{std::sin(half),0,0,std::cos(half)});
        }
        // Every pass shares the same arm. Reserve the full measured width of
        // previous status bars and script counters, plus a 7 mm gutter.
        bool const first=watchExtent[hand]==0.f;
        if (visible)
        {
            float const shift=first ? 0.f : watchExtent[hand]+halfWidth+.007f;
            pose.position=vadd(pose.position,rotate(input.aimPose.orientation,{0.f,0.f,shift}));
            watchExtent[hand]=shift+halfWidth;
        }
        if (!upper && hand==0 && first) { leftWatch.pose=pose; leftWatch.halfHeight=halfHeight; leftWatch.visible=visible; }
        if (!menuRuntime->flushMenuOverlay(pose,halfWidth,halfHeight,visible,error,nullptr,nullptr,rect,keepAll || hand==0))
        { G_XRCancelMenuPresentation(); sdlayer_xr_disableWorld(error.c_str()); return; }
    }
}

// A total conversion's HUD drawn in EVENT_DISPLAYREST (Demon Throne): the profile's bottom band
// is split onto the wrists like the native status bar; everything else it draws (messages, full
// screen pictures, its own menus) stays on the panel in front.
static bool restSegment;
static SpriteBounds upperWrist[2];
static void restSprite(float x0,float y0,float x1,float y1)
{
    float const u=(x0+x1)*.5f/xdim, v=(y0+y1)*.5f/ydim;
    // Keep centre notifications, subtitles and full-screen art together.
    if (x1-x0>.38f*xdim || y1-y0>.32f*ydim) return;
    if (v<.39f && (u<.405f || u>.595f))
    {
        upperWrist[u<.5f ? 0 : 1].add(x0,y0,x1,y1);
        return;
    }
    if (v<(gameProfile().restWristBand>0.f ? gameProfile().restWristBand : .80f)) return;
    wristBounds[(x0+x1)*.5f<xdim*.5f ? 0 : 1].add(x0,y0,x1,y1);
}

bool G_XRBeginRestHud()
{
    rotatesprite_scriptpanel=menuRuntime && fullScreenUiUp() && !(g_player[myconnectindex].ps->gm & MODE_MENU);
    auto const p=g_player[myconnectindex].ps;
    if (!wristHudRequested() || !p || fullScreenUiUp())
        return false;
    // The game shows a full-screen screen (terminal, menu): leave it whole in front.
    if (!gameProfile().restGates.empty() && (unsigned)p->i<MAXSPRITES)
        for (auto const &gate:gameProfile().restGates)
        {
            if (gateHolds(gate,p->i,myconnectindex)) return false;
        }
    if (!menuRuntime
        || menuRuntime->generation()!=menuGeneration || !menuRuntime->menuOverlayTargetBound()
        || !inputValid() || screenpeek!=myconnectindex || ud.overhead_on || !(p->gm & MODE_GAME) || (p->gm & MODE_MENU))
    {
        static int logged;
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD") && logged++%300==0)
            LOG_F(INFO,"OpenXR rest HUD skipped: runtime=%d bound=%d input=%d gm=%d.",menuRuntime!=nullptr,
                  menuRuntime && menuRuntime->menuOverlayTargetBound(),int(inputValid()),p ? p->gm : -1);
        return false;
    }
    if (!flushHeadPanel()) return false;
    wristBounds[0]=wristBounds[1]=SpriteBounds{};
    upperWrist[0]=upperWrist[1]=SpriteBounds{};
    polymost_xrSpriteBounds=restSprite;
    restSegment=true;
    return true;
}

void G_XREndRestHud(bool captured)
{
    rotatesprite_scriptpanel=0;
    if (!restSegment) return;
    restSegment=false;
    polymost_xrSpriteBounds=nullptr;
    if (!captured || !menuRuntime || menuRuntime->generation()!=menuGeneration || !menuRuntime->menuOverlayTargetBound()) return;
    float const widest=std::max({wristBounds[0].empty() ? 0.f : wristBounds[0].x1-wristBounds[0].x0,
                                 wristBounds[1].empty() ? 0.f : wristBounds[1].x1-wristBounds[1].x0,1.f});
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
    {
        static int logged;
        if (logged++%300==0)
            LOG_F(INFO,"OpenXR rest HUD: band=%.2f left=%s right=%s.",gameProfile().restWristBand,
                  wristBounds[0].empty() ? "empty" : "drawn",wristBounds[1].empty() ? "empty" : "drawn");
    }
    flushWristWatches(std::min(.10f/widest,.3f/ydim),true);
    if (!menuRuntime) return;
    for (auto const &bounds:wristBounds)
        if (!bounds.empty()) { float rect[4]; bounds.uv(rect); menuRuntime->clearMenuOverlayRect(rect); }
    if (upperWrist[0].empty() && upperWrist[1].empty()) return;
    float const width=std::max(1.f,std::max(upperWrist[0].x1-upperWrist[0].x0,upperWrist[1].x1-upperWrist[1].x0));
    float const height=std::max(1.f,std::max(upperWrist[0].y1-upperWrist[0].y0,upperWrist[1].y1-upperWrist[1].y0));
    for (int h=0;h<2;++h) wristBounds[h]=upperWrist[h];
    flushWristWatches(std::min(.112f/width,.076f/height),true,true);
    if (!menuRuntime) return;
    // The watches' pixels must not show again on the head panel.
    for (auto const &bounds:wristBounds)
        if (!bounds.empty())
        {
            float rect[4];
            bounds.uv(rect);
            menuRuntime->clearMenuOverlayRect(rect);
        }
}

static char const *crosshairCapturePrefix()
{
    // Explicit diagnostic frame selection lets native mod entry finish before
    // readback. It never changes simulation or crosshair presentation timing.
    auto const requested=sdlayer_getenv_cached("EDUKE32_XR_CROSSHAIR_FRAME");
    if (!crosshairViews.diagnosticCrosshairPrefix.empty()) return crosshairViews.diagnosticCrosshairPrefix.c_str();
    return worldFrames+1==(requested ? std::strtoull(requested,nullptr,10) : 60)
        ? sdlayer_getenv_cached("EDUKE32_XR_CROSSHAIR_OUTPUT") : nullptr;
}

// What the crosshair segment drew (a mod's own reticle is placed by its real centre).
static SpriteBounds crosshairBounds;
static void crosshairSprite(float x0,float y0,float x1,float y1) { crosshairBounds.add(x0,y0,x1,y1); }

// Profile `crosshair TILE...`: the game's own reticle ART (A.W.O.L. draws it in EVENT_DISPLAYWEAPON). While the
// frame's HUD is built, each rotatesprite of a listed tile is recorded with the aspect state it was issued
// under (and not drawn), then replayed inside the crosshair segment, which G_XREndCrosshair places at the
// aim point anchored at the logical screen centre. A frame that never opens the segment drops the records.
struct ProfileCrosshairSprite
{
    int32_t sx,sy,z; int16_t a; int32_t picnum; int8_t shade; char pal; int32_t stat; uint8_t alpha,blend;
    int32_t cx1,cy1,cx2,cy2,uniqid;
    int32_t viewingRange,yxAspect,rsYxAspect,rsYOffset,rsLetterbox,noWidescreen;
};
static std::vector<ProfileCrosshairSprite> profileCrosshairPending;
static bool profileCrosshairArmed, profileCrosshairReplaying;

// ---- Akimbo cards (docs/vr/AKIMBO.md): a weapon with a gun in each hand and no 3D model shows its own HUD
// sprites as two cards, one per hand. Every sprite of the weapon segment is held back, measured (where it would
// land on the screen), and drawn again into the card of its side: left of the screen centre the left hand's,
// else the right's. A sprite that shows both guns in one image (profile `pair`, or one straddling the centre
// whose tile has an empty column band between two halves) is cut between them and each part goes to its side.
struct AkimboCardSprite { ProfileCrosshairSprite s; float x0, x1; int side; int32_t split; };   // side 0 left, 1 right, 2 cut at split
static std::vector<AkimboCardSprite> akimboCardSprites;
static bool akimboCardsReplaying;
static bool (*akimboCardsChained)(int32_t,int32_t,int32_t,int16_t,int32_t,int8_t,char,int32_t,uint8_t,uint8_t,int32_t,int32_t,int32_t,int32_t,int32_t);
static bool akimboCardFilter(int32_t sx,int32_t sy,int32_t z,int16_t a,int32_t picnum,int8_t shade,char pal,int32_t stat,
                             uint8_t alpha,uint8_t blend,int32_t cx1,int32_t cy1,int32_t cx2,int32_t cy2,int32_t uniqid)
{
    if (akimboCardsChained && akimboCardsChained(sx,sy,z,a,picnum,shade,pal,stat,alpha,blend,cx1,cy1,cx2,cy2,uniqid)) return true;
    if (!akimboCardsArmed || akimboCardsReplaying || akimboCardSprites.size()>=128) return false;
    akimboCardSprites.push_back({{sx,sy,z,a,picnum,shade,pal,stat,alpha,blend,cx1,cy1,cx2,cy2,uniqid,
                                  viewingrange,yxaspect,rotatesprite_yxaspect,rotatesprite_y_offset,rotatesprite_letterbox,
                                  g_rotatespriteNoWidescreen},0.f,0.f,1,0});
    return true;
}
// Where between its two guns a tile showing both is cut: the middle of the widest run of empty columns in its
// middle 60%, else the emptiest column there; as a fraction of its width. -1: no usable cut (one gun).
static float akimboPairCut(int tile, bool force)
{
    static std::unordered_map<int,float> cache;
    auto const found=cache.find(tile*2+force);
    if (found!=cache.end()) return found->second;
    float cut=-1.f;
    int const w=tilesiz[tile].x, h=tilesiz[tile].y;
    if (w>8 && h>0)
    {
        if (!waloff[tile]) tileLoad(tile);
        auto const *pixels=reinterpret_cast<uint8_t const *>(waloff[tile]);
        if (pixels)
        {
            std::vector<int> count(w);
            int total=0;
            for (int x=0;x<w;++x) { for (int y=0;y<h;++y) count[x]+=pixels[x*h+y]!=255; total+=count[x]; }
            int const lo=w/5, hi=w-w/5;
            int bestStart=-1, bestLength=0;
            for (int x=lo;x<hi;)
            {
                if (count[x]) { ++x; continue; }
                int e=x; while (e<hi && !count[e]) ++e;
                if (e-x>bestLength) { bestLength=e-x; bestStart=x; }
                x=e;
            }
            // Both sides must hold a gun's worth of pixels.
            auto const sideOk=[&](int at) { int left=0; for (int x=0;x<at;++x) left+=count[x]; return left>total/5 && total-left>total/5; };
            if (bestLength>=2 && sideOk(bestStart+bestLength/2)) cut=(bestStart+bestLength*.5f)/w;
            else if (force)
            {
                int best=lo; for (int x=lo;x<hi;++x) if (count[x]<count[best]) best=x;
                if (sideOk(best)) cut=(best+.5f)/w;
            }
        }
    }
    cache[tile*2+force]=cut;
    return cut;
}
static void akimboCardReplay(AkimboCardSprite const &c, int32_t cx1, int32_t cx2)
{
    auto const &s=c.s;
    renderSetAspect(s.viewingRange,s.yxAspect);
    rotatesprite_yxaspect=s.rsYxAspect; rotatesprite_y_offset=s.rsYOffset; rotatesprite_letterbox=s.rsLetterbox;
    g_rotatespriteNoWidescreen=s.noWidescreen;
    polymost_dorotatesprite(s.sx,s.sy,s.z,s.a,s.picnum,s.shade,s.pal,s.stat,s.alpha,s.blend,cx1,s.cy1,cx2,s.cy2,s.uniqid);
}
static SpriteBounds akimboMeasured;
static void akimboMeasure(float x0,float y0,float x1,float y1) { akimboMeasured.add(x0,y0,x1,y1); }
static bool akimboCardsCaptured() { return !akimboCardSprites.empty(); }
static bool akimboCardsBegin()
{
    akimboCardSprites.clear();
    akimboCardsArmed=akimboActive() && !heldModelShown && !nativeWeaponHidden();
    if (!akimboCardsArmed) return false;
    akimboCardsChained=polymost_xrRotateSpriteFilter==akimboCardFilter ? nullptr : polymost_xrRotateSpriteFilter;
    polymost_xrRotateSpriteFilter=akimboCardFilter;
    return true;
}
static void akimboCardsEnd(bool captured)
{
    akimboCardsArmed=false;
    polymost_xrRotateSpriteFilter=akimboCardsChained; akimboCardsChained=nullptr;
    auto sprites=std::move(akimboCardSprites);
    akimboCardSprites.clear();
    if (!captured || !menuRuntime || menuRuntime->generation()!=menuGeneration || !menuRuntime->menuOverlayTargetBound()) return;
    int const vr=viewingrange, asp=yxaspect, rsAsp=rotatesprite_yxaspect, rsOff=rotatesprite_y_offset,
              rsLetter=rotatesprite_letterbox, noWide=g_rotatespriteNoWidescreen;
    akimboCardsReplaying=true;
    auto const entry=akimboActive();
    float const centre=xdim*.5f;
    bool const log=sdlayer_getenv_cached("EDUKE32_XR_TEST_AKIMBO")!=nullptr;
    static int logged;
    // Where each sprite lands, and its side.
    for (auto &c:sprites)
    {
        akimboMeasured=SpriteBounds{};
        polymost_xrSpriteBounds=akimboMeasure; polymost_xrBoundsOnly=true;
        akimboCardReplay(c,c.s.cx1,c.s.cx2);
        polymost_xrBoundsOnly=false; polymost_xrSpriteBounds=nullptr;
        if (akimboMeasured.empty()) { c.side=-1; continue; }
        c.x0=akimboMeasured.x0; c.x1=akimboMeasured.x1;
        // EDUKE32_XR_TEST_AKIMBO_PAIR=TILE: treat that tile as a pair (to exercise the cut on any weapon).
        static int const testPair=sdlayer_getenv_cached("EDUKE32_XR_TEST_AKIMBO_PAIR") ? std::atoi(sdlayer_getenv_cached("EDUKE32_XR_TEST_AKIMBO_PAIR")) : -1;
        bool const listed=(entry && std::find(entry->pairTiles.begin(),entry->pairTiles.end(),c.s.picnum)!=entry->pairTiles.end())
            || c.s.picnum==testPair;
        bool const straddles=c.x0<centre-xdim*.08f && c.x1>centre+xdim*.08f;
        float cut=(unsigned)c.s.picnum<MAXTILES && (listed || straddles) ? akimboPairCut(c.s.picnum,listed) : -1.f;
        if (cut<0.f && c.s.picnum==testPair) cut=.5f;   // the test hook cuts any tile in half
        if (cut>=0.f)
        {
            // Drawn mirrored: an x-flip, or a y-flip turned half way round.
            bool const turned=std::abs(((c.s.a&2047)+1024)%2048-1024)>512;
            bool const mirrored=bool(c.s.stat & 4)!=turned;
            float const f=mirrored ? 1.f-cut : cut;
            c.split=int32_t(std::lround(c.x0+f*(c.x1-c.x0)));
            c.side=2;
        }
        else c.side=(c.x0+c.x1)*.5f<centre ? 0 : 1;
        if (log && logged<600 && worldFrames%30==0)
        {
            ++logged;
            LOG_F(INFO,"VR akimbo card sprite: tile=%d x=%.0f..%.0f side=%d split=%d.",int(c.s.picnum),c.x0,c.x1,c.side,c.side==2 ? c.split : -1);
        }
    }
    for (int side=0;side<2;++side)
    {
        weaponCardBounds=SpriteBounds{};
        polymost_xrSpriteBounds=weaponCardSprite;
        for (auto const &c:sprites)
        {
            if (c.side==side) akimboCardReplay(c,c.s.cx1,c.s.cx2);
            else if (c.side==2)
            {
                int32_t const cx1=side ? std::max(c.s.cx1,c.split) : c.s.cx1, cx2=side ? c.s.cx2 : std::min(c.s.cx2,c.split-1);
                if (cx1<=cx2) akimboCardReplay(c,cx1,cx2);
            }
        }
        polymost_xrSpriteBounds=nullptr;
        // The card of this side in that hand, like the one-gun card (its bottom edge at the controller).
        auto const &input=rawInput.hands[side];
        XrPosef pose=input.aimPose;
        bool visible=input.aimValid && validPose(pose) && !weaponCardBounds.empty() && !nativeWeaponHidden();
        float rect[4]={0,0,1,1};
        float halfWidth=.01f, halfHeight=.01f;
        if (visible)
        {
            weaponCardBounds.uv(rect);
            float const metresPerPixel=.6f/ydim;
            halfWidth=std::max(.01f,(rect[2]-rect[0])*xdim*metresPerPixel*.5f);
            halfHeight=std::max(.01f,(rect[3]-rect[1])*ydim*metresPerPixel*.5f);
            auto const offset=rotate(pose.orientation,{0.f,halfHeight-.03f,-.04f});
            pose.position.x+=offset.x; pose.position.y+=offset.y; pose.position.z+=offset.z;
        }
        if (log && worldFrames%30==0)
            LOG_F(INFO,"VR akimbo card: side=%d visible=%d rect=%.3f,%.3f,%.3f,%.3f pos=%.3f,%.3f,%.3f.",side,int(visible),rect[0],rect[1],rect[2],rect[3],
                  pose.position.x,pose.position.y,pose.position.z);
        std::string error;
        if (!menuRuntime->flushMenuOverlay(pose,halfWidth,halfHeight,visible,error,nullptr,nullptr,rect))
        { G_XRCancelMenuPresentation(); sdlayer_xr_disableWorld(error.c_str()); break; }
    }
    akimboCardsReplaying=false;
    renderSetAspect(vr,asp);
    rotatesprite_yxaspect=rsAsp; rotatesprite_y_offset=rsOff; rotatesprite_letterbox=rsLetter; g_rotatespriteNoWidescreen=noWide;
}
static bool profileCrosshairAnchorValid;
static vec2f_t profileCrosshairAnchor;
static uint64_t profileCrosshairRecorded, profileCrosshairReplayed, profileCrosshairLost;

bool G_XRProfileCrosshairFilter(int32_t sx,int32_t sy,int32_t z,int16_t a,int32_t picnum,int8_t shade,char pal,int32_t stat,
                                   uint8_t alpha,uint8_t blend,int32_t cx1,int32_t cy1,int32_t cx2,int32_t cy2,int32_t uniqid)
{
    if (!profileCrosshairArmed || profileCrosshairReplaying || profileCrosshairPending.size()>=64) return false;
    bool listed=false;
    for (int const tile:gameProfile().crosshairTiles) listed|=tile==picnum;
    if (!listed) return false;
    profileCrosshairPending.push_back({sx,sy,z,a,picnum,shade,pal,stat,alpha,blend,cx1,cy1,cx2,cy2,uniqid,
                                       viewingrange,yxaspect,rotatesprite_yxaspect,rotatesprite_y_offset,rotatesprite_letterbox,
                                       g_rotatespriteNoWidescreen});
    ++profileCrosshairRecorded;
    return true;
}

// Start of the frame's 2D drawing (G_DisplayRest): decide whether this frame's reticle sprites can be replayed.
void G_XRCrosshairFrame()
{
    profileCrosshairPending.clear();
    profileCrosshairArmed=false;
    if (!crosshairViews.valid || gameProfile().crosshairTiles.empty() || !menuRuntime
        || menuRuntime->generation()!=menuGeneration || !menuRuntime->menuOverlayTargetBound()
        || screenpeek!=myconnectindex || !ud.crosshair || ud.camerasprite!=-1 || ud.overhead_on
        || g_player[myconnectindex].ps->newowner>=0)
        return;
    profileCrosshairArmed=true;
}

// Inside the open crosshair segment: draw what was held back. Offsets from (160,100) are kept because the
// sprites are issued again with the arguments they had; only the segment's placement moves them.
void G_XRCrosshairReplay()
{
    if (profileCrosshairPending.empty()) return;
    int const vr=viewingrange, asp=yxaspect, rsAsp=rotatesprite_yxaspect, rsOff=rotatesprite_y_offset,
              rsLetter=rotatesprite_letterbox, noWide=g_rotatespriteNoWidescreen;
    profileCrosshairReplaying=true;
    for (auto const &s:profileCrosshairPending)
    {
        renderSetAspect(s.viewingRange,s.yxAspect);
        rotatesprite_yxaspect=s.rsYxAspect; rotatesprite_y_offset=s.rsYOffset; rotatesprite_letterbox=s.rsLetterbox;
        g_rotatespriteNoWidescreen=s.noWidescreen;
        if (!profileCrosshairAnchorValid)
        {
            profileCrosshairAnchor=polymost_xrRotateSpriteAnchor({160<<16,100<<16},s.z,s.stat,{s.cx1+s.cx2,s.cy1+s.cy2});
            profileCrosshairAnchorValid=true;
        }
        float const k=gameProfile().crosshairScale;
        int32_t const sx=k==1.f ? s.sx : int32_t((160<<16)+(s.sx-(160<<16))*k), sy=k==1.f ? s.sy : int32_t((100<<16)+(s.sy-(100<<16))*k);
        polymost_dorotatesprite(sx,sy,k==1.f ? s.z : int32_t(s.z*k),s.a,s.picnum,s.shade,s.pal,s.stat,s.alpha,s.blend,s.cx1,s.cy1,s.cx2,s.cy2,s.uniqid);
        ++profileCrosshairReplayed;
    }
    profileCrosshairReplaying=false;
    renderSetAspect(vr,asp);
    rotatesprite_yxaspect=rsAsp; rotatesprite_y_offset=rsOff; rotatesprite_letterbox=rsLetter; g_rotatespriteNoWidescreen=noWide;
    profileCrosshairPending.clear();
}

// After the rest of the HUD (EVENT_DISPLAYREST): reticle sprites it drew get a segment of their own.
void G_XRCrosshairLate()
{
    bool const armed=profileCrosshairArmed;
    profileCrosshairArmed=false;
    if (!armed) { profileCrosshairPending.clear(); return; }
    if (!profileCrosshairPending.empty())
    {
        bool const captured=G_XRBeginCrosshair();
        if (captured) G_XRCrosshairReplay();
        else { profileCrosshairLost+=profileCrosshairPending.size(); profileCrosshairPending.clear(); }
        G_XREndCrosshair(captured,{160<<16,100<<16},65536,RS_AUTO,true);
    }
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_CROSSHAIR"))
    {
        static uint64_t frames, lastReplayed;
        if (frames++%120==0)
        {
            LOG_F(INFO,"OpenXR profile crosshair: recorded=%llu replayed=%llu (+%llu since last) lost=%llu anchor=%.1f,%.1f.",
                  (unsigned long long)profileCrosshairRecorded,(unsigned long long)profileCrosshairReplayed,
                  (unsigned long long)(profileCrosshairReplayed-lastReplayed),(unsigned long long)profileCrosshairLost,
                  profileCrosshairAnchorValid ? profileCrosshairAnchor.x : -1.f,profileCrosshairAnchorValid ? profileCrosshairAnchor.y : -1.f);
            lastReplayed=profileCrosshairReplayed;
        }
    }
}

static bool quoteLayer;
bool G_XRQuoteLayer() { return quoteLayer; }
void G_XRBeginQuotes()
{
    quoteLayer=menuRuntime && menuRuntime->generation()==menuGeneration && menuRuntime->menuOverlayTargetBound()
        && rawInput.headValid && validPose(rawInput.headPose) && !fullScreenUiUp() && flushHeadPanel();
}
void G_XREndQuotes()
{
    if (!quoteLayer) return;
    quoteLayer=false;
    std::string error;
    auto panel=menuRuntime->anchoredScreen(rawInput.headPose);
    if (!menuRuntime->flushMenuOverlay(panel,eduke_xr::PanelHalfWidth,eduke_xr::PanelHalfWidth*float(ydim)/xdim,true,error))
    { G_XRCancelMenuPresentation(); sdlayer_xr_disableWorld(error.c_str()); }
}

// Ion Fury drains the native quotes into display_quote and draws them from
// EVENT_DISPLAYREST. Copy each string now: the script reuses quote 256 for counts.
struct ScriptQuote { std::string text; int shade, pal, alpha; };
static std::vector<ScriptQuote> scriptQuotes;
bool G_XRQueueScriptQuote(int quote, int shade, int pal, int alpha)
{
    if (!menuRuntime || menuRuntime->generation()!=menuGeneration || !menuRuntime->menuOverlayTargetBound()
        || !rawInput.headValid || !validPose(rawInput.headPose) || fullScreenUiUp()) return false;
    int const id=hash_find(&h_arrays,"display_quote");
    if (id<0 || !aGameArrays[id].pValues || aGameArrays[id].size<90) return false;
    for (int i=0;i<30;++i)
    {
        int const item=Gv_GetArrayValue(id,i);
        if (!item || Gv_GetArrayValue(id,i+30)<=10) continue;
        if (quote!=(Gv_GetArrayValue(id,i+60)>1 ? 256 : item)) continue;
        scriptQuotes.push_back({apStrings[quote],shade,pal,alpha});
        return true;
    }
    return false;
}
void G_XRFlushScriptQuotes()
{
    if (scriptQuotes.empty()) return;
    G_XRBeginQuotes();
    int y=52<<16;
    for (auto const &q:scriptQuotes)
    {
        auto const size=gametext_(160<<16,y,q.text.c_str(),q.shade,q.pal,0,q.alpha,TEXT_XCENTER);
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_PANEL"))
            LOG_F(INFO,"VR pickup log: anchored=%d x=160 y=%d text=%s",int(quoteLayer),y>>16,q.text.c_str());
        y+=std::max(7<<16,size.y+(1<<16));
    }
    scriptQuotes.clear();
    G_XREndQuotes();
}

bool G_XRBeginCrosshair()
{
    profileCrosshairAnchorValid=false;
    if (!crosshairViews.valid || !menuRuntime || menuRuntime->generation()!=menuGeneration || !menuRuntime->menuOverlayTargetBound()) return false;
    // Flush the preceding HUD at its original depth/order. Only the native
    // crosshair event and its optional returned tile enter this spatial segment.
    auto const panel=menuRuntime->anchoredScreen(rawInput.headPose);
    std::string error;
    if (!menuRuntime->flushMenuOverlay(panel,eduke_xr::PanelHalfWidth,eduke_xr::PanelHalfWidth*float(ydim)/xdim,
                                       rawInput.headValid && validPose(rawInput.headPose),error))
    { G_XRCancelMenuPresentation(); sdlayer_xr_disableWorld(error.c_str()); return false; }
    if (auto prefix=crosshairCapturePrefix())
        {
            std::string before=std::string(prefix)+"-before";
            if (!menuRuntime->captureFrame(before.c_str(),false,error,true))
            { G_XRCancelMenuPresentation(); sdlayer_xr_disableWorld(error.c_str()); return false; }
        }
    crosshairBounds=SpriteBounds{};
    polymost_xrSpriteBounds=crosshairSprite;
    return true;
}

void G_XREndCrosshair(bool captured, vec2_t position, int32_t scale, int32_t flags, bool eventOnly)
{
    if (captured) polymost_xrSpriteBounds=nullptr;
    if (!captured || !crosshairViews.valid || !menuRuntime || menuRuntime->generation()!=menuGeneration || !menuRuntime->menuOverlayTargetBound()) return;
    auto const p=g_player[myconnectindex].ps;
    auto const body=crosshairViews.weapon.selected ? crosshairViews.body : aimBodyCamera(camera());
    bool visible=screenpeek==myconnectindex && !ud.recstat && p->newowner<0 && !p->over_shoulder_on
        && !(p->gm & MODE_MENU) && rawInput.headValid && validPose(rawInput.headPose)
        && (aimHand()==-2 || aimPoseUsable())
        && unsigned(p->i)<MAXSPRITES && sprite[p->i].extra>0;
    bool const baseVisible=visible;
    int64_t const anchorZ=int64_t(p->pos.z)+p->pyoff;
    visible=visible && anchorZ>=INT32_MIN && anchorZ<=INT32_MAX;
    vec3_t start={p->pos.x,p->pos.y,int32_t(std::max<int64_t>(INT32_MIN,std::min<int64_t>(INT32_MAX,anchorZ)))};
    int16_t sector=p->cursectnum; bool clamped=false;
    float const pitch=nativePitch(p->q16horiz+p->q16horizoff), angle=fix16_to_float(p->q16ang)*Pi/1024.f;
    vec3_t ray={int32_t(std::lround(std::cos(angle)*std::cos(pitch)*32767.f)),
                int32_t(std::lround(std::sin(angle)*std::cos(pitch)*32767.f)),int32_t(std::lround(-std::sin(pitch)*32767.f))*16};
    // The held weapon's muzzle ray when its visual is current; otherwise (the visual was dropped this frame,
    // e.g. a stale shot sample on a slow frame) the hand's own shot ray, so the crosshair never just vanishes.
    bool const fromWeapon=crosshairViews.weapon.selected && weaponVisualOwned();
    if (fromWeapon)
    {
        auto const &visual=crosshairViews.weapon;
        start=visual.root; sector=visual.sector; clamped=visual.clamped;
        ray={visual.ray.direction[0],visual.ray.direction[1],visual.ray.direction[2]*16};
    }
    else if (handShotsRequested() && (crosshairViews.weapon.selected || G_VRHandShotFeature(myconnectindex) || G_VRCustomHandShots(myconnectindex)))
    {
        visible=visible && aimPoseUsable() && G_VRResolveShot(myconnectindex,start,sector,clamped);
        auto const shot=G_VRGetShotInput(myconnectindex);
        ray={shot.direction[0],shot.direction[1],shot.direction[2]*16};
    }
    hitdata_t hit{}; hit.sect=-1;
    if (visible && unsigned(sector)<unsigned(numsectors))
    {
        auto &owner=sprite[p->i]; auto const cstat=owner.cstat;
        owner.cstat &= ~(CSTAT_SPRITE_BLOCK|CSTAT_SPRITE_BLOCK_HITSCAN);
        hitscan(&start,sector,ray.x,ray.y,ray.z,&hit,CLIPMASK1);
        owner.cstat=cstat;
    }
    if (crosshairCapturePrefix())
        LOG_F(INFO,"OpenXR crosshair visibility: visible=%d hitSector=%d selectedWeapon=%d owned=%d handShots=%d aimUsable=%d head=%d menu=%d.",
              int(visible),int(hit.sect),int(crosshairViews.weapon.selected),int(crosshairViews.weapon.selected && weaponVisualOwned()),
              int(handShotsRequested()),int(aimPoseUsable()),int(rawInput.headValid),int(!!(p->gm & MODE_MENU)));
    {
        // Always on, rarely: a crosshair hidden for over 1.5 s with a gun out says why, so a report
        // of "no crosshair, can't fire" comes with its cause in the log.
        static double hiddenSince=-1.;
        static int reports;
        double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
        bool const gunOut=!footWeapon(p->curr_weapon) && !(p->gm & MODE_MENU) && sprite[p->i].extra>0 && !wheel.open && !gadgetWheel.open;
        if ((visible && hit.sect>=0) || !gunOut) hiddenSince=-1.;
        else if (hiddenSince<0.) hiddenSince=now;
        else if (now-hiddenSince>1.5 && reports<40)
        {
            ++reports; hiddenSince=now+30.;   // at most every 30 s
            auto const shot=G_VRGetShotInput(myconnectindex);
            LOG_F(WARNING,"VR crosshair hidden: weapon=%d visible=%d hit=%d fromWeapon=%d selected=%d visualValid=%d shotEnabled=%d shotValid=%d "
                  "canFire=%d pose=%d recentered=%d look=%d invalidated=%d blocked=%u offset=%d,%d,%d family=%d sector=%d.",
                  p->curr_weapon,int(visible),int(hit.sect>=0),int(fromWeapon),int(crosshairViews.weapon.selected),int(crosshairViews.weapon.valid),
                  int(G_VRShotEnabled(myconnectindex)),int(G_VRShotValid(myconnectindex)),int(G_VRShotCanFire(myconnectindex)),int(aimPoseUsable()),
                  int(recentered),int(shotLookAllowed),int(shotReferenceInvalidated),blockedInputButtons[1],shot.offset[0],shot.offset[1],shot.offset[2],
                  int(crosshairViews.weapon.family),int(p->cursectnum));
        }
    }
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_CROSSHAIR"))
    {
        static int last=-1;
        int const state=int(visible)|int(hit.sect>=0)<<1|int(fromWeapon)<<2|int(crosshairViews.weapon.selected)<<3
            |int(crosshairViews.weapon.valid)<<4|int(G_VRShotValid(myconnectindex))<<5|int(aimPoseUsable())<<6|(p->curr_weapon<<8);
        if (state!=last)
        {
            last=state;
            LOG_F(INFO,"VR crosshair: visible=%d hit=%d fromWeapon=%d selected=%d visualValid=%d shotValid=%d pose=%d weapon=%d clamped=%d.",
                  int(visible),int(hit.sect>=0),int(fromWeapon),int(crosshairViews.weapon.selected),int(crosshairViews.weapon.valid),
                  int(G_VRShotValid(myconnectindex)),int(aimPoseUsable()),p->curr_weapon,int(clamped));
        }
    }
    visible=visible && hit.sect>=0;
    float matrices[2][16]={};
    XrPosef unused{}; unused.orientation.w=1;
    // The crosshair's two eye matrices on the surface the ray hit.
    auto const place=[&](hitdata_t const &hit, vec3_t const &start, vec3_t const &ray, float (&matrices)[2][16], bool log)
    {
        // Pull four native XY-equivalent units toward the ray origin to avoid
        // z fighting at the actual surface. The centre is shared by both eyes.
        float const dx=float(hit.x)-start.x, dy=float(hit.y)-start.y, dz=float(hit.z)-start.z;
        float const distance=std::sqrt(dx*dx+dy*dy+dz*dz/256.f);
        float const back=distance>4.f ? 4.f/distance : 0.f;
        XrVector3f const point={hit.x-dx*back,hit.y-dy*back,hit.z-dz*back};
        auto const tracking=multiply(pitchRoll(nativePitch(body.horizon),body.roll),inverseYaw);
        float const yaw=fix16_to_float(body.angle)*Pi/1024.f, co=std::cos(yaw), si=std::sin(yaw);
        auto const toBuild=[&](XrVector3f v) {
            v=rotate(tracking,v);
            return XrVector3f{(-v.z*co-v.x*si)*UnitsPerMetre,(-v.z*si+v.x*co)*UnitsPerMetre,-v.y*ZUnitsPerMetre};
        };
        auto const head=toBuild({rawInput.headPose.position.x-origin.x,rawInput.headPose.position.y-origin.y,rawInput.headPose.position.z-origin.z});
        float const hx=point.x-body.pos.x-head.x, hy=point.y-body.pos.y-head.y, hz=(point.z-body.pos.z-head.z)/16.f;
        float const halfHeight=.6f*std::sqrt(hx*hx+hy*hy+hz*hz)/UnitsPerMetre;
        auto right=toBuild(rotate(rawInput.headPose.orientation,{1,0,0}));
        auto up=toBuild(rotate(rawInput.headPose.orientation,{0,1,0}));
        // Project onto the hit wall/sector plane. A head-facing billboard can
        // otherwise bury half its ART behind the very surface it marks.
        XrVector3f normal{};
        if (hit.wall>=0)
        {
            auto const &a=wall[hit.wall], &b=wall[a.point2];
            normal={float(b.y)-a.y,float(a.x)-b.x,0};
        }
        else if (hit.sprite<0)
        {
            bool const ceiling=std::abs(int64_t(hit.z)-getceilzofslope(hit.sect,hit.x,hit.y))
                              <std::abs(int64_t(hit.z)-getflorzofslope(hit.sect,hit.x,hit.y));
            auto const slope=ceiling ? getceilzofslope : getflorzofslope;
            int const z=slope(hit.sect,hit.x,hit.y);
            normal={-(slope(hit.sect,hit.x+256,hit.y)-z)/4096.f,
                    -(slope(hit.sect,hit.x,hit.y+256)-z)/4096.f,1};
        }
        float const normalLength=std::sqrt(dot(normal,normal));
        if (normalLength>0)
        {
            normal={normal.x/normalLength,normal.y/normalLength,normal.z/normalLength};
            if (normal.x*ray.x+normal.y*ray.y+normal.z*ray.z/16.f>0)
                normal={-normal.x,-normal.y,-normal.z};
            XrVector3f r={right.x/UnitsPerMetre,right.y/UnitsPerMetre,right.z/ZUnitsPerMetre};
            float const along=dot(r,normal);
            r={r.x-normal.x*along,r.y-normal.y*along,r.z-normal.z*along};
            float const length=std::sqrt(dot(r,r));
            if (length>1e-5f)
            {
                r={r.x/length,r.y/length,r.z/length}; auto const u=cross(normal,r);
                right={r.x*UnitsPerMetre,r.y*UnitsPerMetre,r.z*ZUnitsPerMetre};
                up={u.x*UnitsPerMetre,u.y*UnitsPerMetre,u.z*ZUnitsPerMetre};
            }
        }
        right={right.x*halfHeight*float(xdim)/ydim,right.y*halfHeight*float(xdim)/ydim,right.z*halfHeight*float(xdim)/ydim};
        up={up.x*halfHeight,up.y*halfHeight,up.z*halfHeight};
        // CON-only reticles use the logical full-screen centre with native
        // rotatesprite bounds (0,0,xdim,ydim). Their authored relative offsets
        // stay intact. Stock returned tiles retain look/returnvar/viewport and
        // FURY conventions; those do not describe independently drawn CON ART.
        // A mod's own reticle (Ion Fury draws one in 640x480 HUD units) is anchored by the centre of
        // what it actually drew; with nothing measured, the logical full-screen centre.
        auto anchor=eventOnly
            ? polymost_xrRotateSpriteAnchor({160<<16,100<<16},65536,RS_AUTO,{xdim,ydim})
            : polymost_xrRotateSpriteAnchor(position,scale,flags,{windowxy1.x+windowxy2.x,windowxy1.y+windowxy2.y});
        if (profileCrosshairAnchorValid)
            anchor=profileCrosshairAnchor;   // the game's own reticle sprites: their logical centre, whatever else was drawn
        else if (eventOnly && !crosshairBounds.empty())
        {
            anchor.x=(crosshairBounds.x0+crosshairBounds.x1)*.5f;
            anchor.y=(crosshairBounds.y0+crosshairBounds.y1)*.5f;
        }
        float const ax=2.f*anchor.x/xdim-1.f, ay=1.f-2.f*anchor.y/ydim;
        for (int eye=0;eye<2;++eye)
        {
            auto const &m=crosshairViews.matrix[eye]; auto const e=crosshairViews.eye[eye];
            float const columns[4][4]={{right.x,right.y,right.z,0},{up.x,up.y,up.z,0},{0,0,0,0},
                                      {point.x-e.x-right.x*ax-up.x*ay,point.y-e.y-right.y*ax-up.y*ay,point.z-e.z-right.z*ax-up.z*ay,1}};
            for (int column=0;column<4;++column)
                for (int row=0;row<4;++row)
                    for (int k=0;k<4;++k) matrices[eye][column*4+row]+=m[k*4+row]*columns[column][k];
        }
        if (log && crosshairCapturePrefix())
        {
            LOG_F(INFO,"OpenXR world crosshair: start=%d,%d,%d hit=%d,%d,%d sector=%d wall=%d sprite=%d point=%.6f,%.6f,%.6f.",
                  start.x,start.y,start.z,hit.x,hit.y,hit.z,hit.sect,hit.wall,hit.sprite,point.x,point.y,point.z);
            LOG_F(INFO,"OpenXR crosshair anchor: pixel=%.6f,%.6f.",anchor.x,anchor.y);
            for (int eye=0;eye<2;++eye)
                LOG_F(INFO,"OpenXR crosshair matrix: eye=%d values=%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g.",eye,
                      matrices[eye][0],matrices[eye][1],matrices[eye][2],matrices[eye][3],matrices[eye][4],matrices[eye][5],matrices[eye][6],matrices[eye][7],
                      matrices[eye][8],matrices[eye][9],matrices[eye][10],matrices[eye][11],matrices[eye][12],matrices[eye][13],matrices[eye][14],matrices[eye][15]);
        }
        };
    if (visible) place(hit,start,ray,matrices,true);
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_AKIMBO") && worldFrames%10==0)
        LOG_F(INFO,"VR akimbo crosshair main: visible=%d start=%d,%d,%d hit=%d,%d,%d player=%d,%d ang=%d.",int(visible),start.x,start.y,start.z,
              hit.x,hit.y,hit.z,p->pos.x,p->pos.y,fix16_to_int(p->q16ang));
    // Akimbo: the off hand's gun has its own crosshair where it points (docs/vr/AKIMBO.md).
    bool offVisible=false;
    float offMatrices[2][16]={};
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_AKIMBO") && worldFrames%10==0)
    {
        auto const shot=G_VRGetShotSample(myconnectindex);
        LOG_F(INFO,"VR akimbo crosshair state: base=%d active=%d offSelected=%d offValid=%d rules=%d flags=%d.",int(baseVisible),akimboActive()!=nullptr,
              int(crosshairViews.offWeapon.selected),int(crosshairViews.offWeapon.valid),int(shot.akimbo.rules),int(shot.akimbo.flags));
    }
    if (baseVisible && akimboActive())
    {
        vec3_t offStart; int16_t offSector=-1; bool offClamped=false; vec3_t offRay;
        if (akimboOffRay(offStart,offSector,offClamped,offRay) && unsigned(offSector)<unsigned(numsectors))
        {
            hitdata_t offHit{}; offHit.sect=-1;
            auto &owner=sprite[p->i]; auto const cstat=owner.cstat;
            owner.cstat &= ~(CSTAT_SPRITE_BLOCK|CSTAT_SPRITE_BLOCK_HITSCAN);
            hitscan(&offStart,offSector,offRay.x,offRay.y,offRay.z,&offHit,CLIPMASK1);
            owner.cstat=cstat;
            if (offHit.sect>=0) { place(offHit,offStart,offRay,offMatrices,false); offVisible=true; }
            if (crosshairCapturePrefix() || (sdlayer_getenv_cached("EDUKE32_XR_TEST_AKIMBO") && worldFrames%10==0))
                LOG_F(INFO,"OpenXR akimbo crosshair: start=%d,%d,%d hit=%d,%d,%d sector=%d.",offStart.x,offStart.y,offStart.z,offHit.x,offHit.y,offHit.z,offHit.sect);
        }
    }
    char const *prefix=crosshairCapturePrefix();
    std::string error;
    if (offVisible && !menuRuntime->flushMenuOverlay(unused,1,1,true,error,nullptr,&offMatrices[0][0],nullptr,true))
    { G_XRCancelMenuPresentation(); sdlayer_xr_disableWorld(error.c_str()); return; }
    if (!menuRuntime->flushMenuOverlay(unused,1,1,visible,error,prefix,&matrices[0][0]))
    { G_XRCancelMenuPresentation(); sdlayer_xr_disableWorld(error.c_str()); }
    else if (prefix)
        LOG_F(INFO,"OpenXR crosshair capture: world=%llu serial=%llu.",
              (unsigned long long)(worldFrames+1),(unsigned long long)pendingFrame.serial);
}

void G_XRArmMenuPresentation()
{
    if (handModelReceipt.runtime && worldFrames==59)
        if (auto test=sdlayer_getenv_cached("EDUKE32_XR_TEST_RECEIPT"))
        {
            if (!Bstrcmp(test,"invalid-aux")) G_XRSuppressWeaponTile(FIRSTGUN+7,W_PISTOL_CLIP);
            else if (!Bstrcmp(test,"duplicate")) G_XRSuppressWeaponTile(FIRSTGUN,W_PISTOL);
        }
    if (handModelReceipt.runtime && !modelAnimationCapture.empty())
        LOG_F(INFO,"OpenXR hand model receipt: serial=%llu counter=%d reloading=%d roles=%u valid=%d.",
              (unsigned long long)handModelReceipt.serial,handModelReceipt.presentation.counter,
              handModelReceipt.presentation.reloading,unsigned(handModelReceipt.seen),
              weaponReceiptComplete() && !handModelReceipt.mismatch && weaponReceiptOwned());
    // Native menus poll authoritative packets after the weapon pixels, even
    // when no menu is open. Late field changes belong to subsequent draws;
    // the completed image requires its receipt and target ownership to survive.
    if (handModelReceipt.runtime && (!weaponReceiptComplete() || handModelReceipt.mismatch || !weaponReceiptOwned()))
    {
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MODELS"))
            LOG_F(INFO,"OpenXR hand model frame canceled: serial=%llu submitted=%llu.",
                  (unsigned long long)handModelReceipt.serial,
                  (unsigned long long)handModelReceipt.runtime->lastSubmittedSerial());
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MODEL_ANIMATION"))
        {
            XRWeaponPresentation fresh;
            auto const &saved=handModelReceipt.presentation;
            bool const qualified=P_XRWeaponPresentation(fresh) && fresh.family==saved.family;
            LOG_F(INFO,"OpenXR hand model rejected: qualified=%d saved=%d,%d,%d,%d fresh=%d,%d,%d,%d bound=%d roles=%u mismatch=%d serial=%llu,%llu.",
                  qualified,saved.palette,saved.shade,saved.counter,saved.reloading,
                  fresh.palette,fresh.shade,fresh.counter,fresh.reloading,
                  menuRuntime && menuRuntime->menuOverlayTargetBound(),unsigned(handModelReceipt.seen),handModelReceipt.mismatch,
                  (unsigned long long)handModelReceipt.serial,(unsigned long long)pendingFrame.serial);
        }
        // The submitted image would disagree with native weapon state: drop
        // this one frame. Test runs (EDUKE32_XR=1) keep the strict stop.
        G_XRCancelMenuPresentation();
        auto const retry=sdlayer_xr_option("EDUKE32_XR_RETRY");
        if (retry && !Bstrcmp(retry,"1"))
        {
            static unsigned dropped;
            if (dropped++<4) LOG_F(WARNING,"OpenXR held-model receipt mismatch; frame dropped.");
            return;
        }
        sdlayer_xr_disableWorld("held-model/native weapon receipt mismatch");
        return;
    }
    if (auto test=sdlayer_getenv_cached("EDUKE32_XR_TEST_HUD_MENU"))
    {
        static unsigned testFrames;
        if (++testFrames==10 && (!Bstrcmp(test,"1") || !Bstrcmp(test,"2")))
        {
            Menu_Open(myconnectindex);
            Menu_Change(!Bstrcmp(test,"2") ? MENU_SAVE : MENU_MAIN_INGAME);
            LOG_F(INFO,"OpenXR HUD test: opened native %s menu.",!Bstrcmp(test,"2") ? "save" : "in-game");
        }
    }
    if (auto test=sdlayer_getenv_cached("EDUKE32_XR_TEST_HUD_TINT"))
        if (!Bstrcmp(test,"1") || !Bstrcmp(test,"2") || !Bstrcmp(test,"3"))
        {
            if (worldFrames==59 && sdlayer_xr_overlayTargetBound())
                if (auto prefix=sdlayer_getenv_cached("EDUKE32_XR_HUD_OUTPUT"))
                {
                    std::string error, path=std::string(prefix)+"-untinted-ui.ppm";
                    if (!eduke_xr::captureFramebuffer(path.c_str(),xdim,ydim,error))
                        LOG_F(ERROR,"XR HUD test capture: %s",error.c_str());
                }
            vec4f_t const correction = !Bstrcmp(test,"3") ? vec4f_t{1.15f,1.4f,1.3f,0.f}
                : !Bstrcmp(test,"2") ? vec4f_t{.9f,1.1f,.8f,0.f} : vec4f_t{1.f,1.f,1.f,0.f};
            polymost_setColorCorrection(correction);
            fullscreen_tint_gl(80,120,200,96);
        }
    if (!menuRuntime || menuRuntime->generation()!=menuGeneration) return;
    if (videoGetRenderMode()!=REND_POLYMOST || !menuRuntime->armMenuPresentation(menuOwner,xdim,ydim))
        G_XRCancelMenuPresentation();
}

void G_XREndFrame()
{
    if (presentationRuntime) G_XRCancelMenuPresentation();
    auto *runtime=pendingRuntime;
    pendingRuntime=nullptr;
    if (!runtime || runtime->generation() != pendingGeneration) return;
    std::string error;
    if (!runtime->finishFrame(false,error))
    {
        G_XRClearInput();
        sdlayer_xr_disableWorld(error.c_str());
    }
}

// Controller feedback from native player state, sampled once per display
// frame: a pulse in the weapon hand when ammo is spent or a melee/zero-ammo
// weapon starts its native firing counter, and in both hands on damage.
static void updateHaptics(eduke_xr::Runtime *runtime)
{
    static int lastWeapon=-1, lastAmmo=-1, lastHealth=-1, lastCounter=0;
    auto const option=sdlayer_xr_option("EDUKE32_XR_HAPTICS");
    auto const p=g_player[myconnectindex].ps;
    if (!option || Bstrcmp(option,"1") || !runtime || !inputValid() || !(p->gm & MODE_GAME) || ud.recstat
        || (unsigned)p->i>=MAXSPRITES || (unsigned)p->curr_weapon>=MAX_WEAPONS)
    {
        lastWeapon=lastAmmo=lastHealth=-1; lastCounter=0;
        return;
    }
    int const weapon=p->curr_weapon, ammo=p->ammo_amount[weapon], health=sprite[p->i].extra;
    unsigned const hand=aimHand()==0 ? 0 : 1;
    if (wheel.hapticPending)
    {
        wheel.hapticPending=false;
        runtime->vibrate(unsigned(wheel.hand),.6f,.05f);
    }
    if (gadgetWheel.hapticPending)
    {
        gadgetWheel.hapticPending=false;
        runtime->vibrate(unsigned(gadgetWheel.hand),.6f,.05f);
    }
    if (xrShield.hapticPending)
    {
        // A hit the shield blocked (the game's blocked-hit sound): a strong pulse on the shield hand.
        xrShield.hapticPending=false;
        bool const applied=runtime->vibrate(unsigned(shieldHand())&1,1.f,.08f);
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HAPTICS") || sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE"))
            LOG_F(INFO,"OpenXR haptic: shield block hand=%d sound=%d applied=%d.",shieldHand(),xrShield.hapticSound,int(applied));
    }
    bool const spent=weapon==lastWeapon && ammo<lastAmmo;
    // (a swung melee weapon pulses when it hits instead: the bonk)
    bool const swing=weapon==KNEE_WEAPON && lastWeapon==KNEE_WEAPON && lastCounter==0 && p->kickback_pic>0 && !meleeSwingWeapon();
    static uint32_t seen[2]={};
    bool fired[2]={};
    for (int i=0;i<2;++i)
    {
        auto const &flash=handFlashes[i];
        fired[i]=flash.count!=seen[i] && flash.weapon==weapon && meleeNow()-flash.at<.12;
        seen[i]=flash.count;
    }
    if (fired[1])
    {
        bool const applied=runtime->vibrate(1-hand,.6f,.04f);
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HAPTICS"))
            LOG_F(INFO,"OpenXR haptic: off hand=%u weapon=%d applied=%d.",1-hand,weapon,int(applied));
    }
    bool const recent=handFlashes[0].weapon==weapon && meleeNow()-handFlashes[0].at<.09;
    if ((fired[0] && !meleeSwingWeapon()) || (spent && !recent && !fired[1] && !G_VRAkimboActive(myconnectindex)) || swing)
    {
        if (twoHand.engaged) runtime->vibrate(1-hand,.42f,.045f);
        bool const applied=runtime->vibrate(hand,weapon==RPG_WEAPON || weapon==DEVISTATOR_WEAPON ? 1.f : .6f,
                                            weapon==CHAINGUN_WEAPON ? .03f : .07f);
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HAPTICS"))
            LOG_F(INFO,"OpenXR haptic: fire hand=%u weapon=%d ammo=%d applied=%d.",hand,weapon,ammo,int(applied));
    }
    if (lastHealth>=0 && health<lastHealth && health>=0)
    {
        float const strength=std::min(1.f,.3f+float(lastHealth-health)/40.f);
        runtime->vibrate(0,strength,.12f);
        runtime->vibrate(1,strength,.12f);
    }
    lastWeapon=weapon; lastAmmo=ammo; lastHealth=health; lastCounter=p->kickback_pic;
}

// Test-only CPU profiler (EDUKE32_XR_PROFILE=1): samples the main thread's call stack every 1 ms
// of its own CPU time; the console request "xr_profile <path>" writes inclusive/self counts per
// function (symbols via dladdr; build with -rdynamic or symbolize addresses offline).
#ifdef _WIN32
namespace xrprofile   // the sampling profiler uses Linux signals and timers
{
static void start() {}
static void dump(char const *) {}
}
#else
namespace xrprofile
{
constexpr unsigned Depth=24, Capacity=1<<16;
static void *samples[Capacity][Depth];
static uint8_t depths[Capacity];
static std::atomic<unsigned> count{0};
static void onSample(int, siginfo_t *, void *)
{
    unsigned const at=count.fetch_add(1);
    if (at<Capacity) depths[at]=uint8_t(backtrace(samples[at],Depth));
}
static void start()
{
    static bool started;
    if (started || !sdlayer_getenv_cached("EDUKE32_XR_PROFILE")) return;
    started=true;
    struct sigaction action{};
    action.sa_sigaction=onSample; action.sa_flags=SA_SIGINFO|SA_RESTART;
    sigaction(SIGPROF,&action,nullptr);
    void *warm[4]; backtrace(warm,4);   // load the unwinder before the first signal
    sigevent event{};
    event.sigev_notify=SIGEV_THREAD_ID; event._sigev_un._tid=int(syscall(SYS_gettid)); event.sigev_signo=SIGPROF;
    timer_t timer;
    if (timer_create(CLOCK_THREAD_CPUTIME_ID,&event,&timer)) return;
    itimerspec spec{}; spec.it_interval.tv_nsec=spec.it_value.tv_nsec=1000000;
    timer_settime(timer,0,&spec,nullptr);
    LOG_F(INFO,"OpenXR profiler: sampling the main thread every 1 ms of CPU.");
}
static void dump(char const *path)
{
    // One stack per line, innermost first: library symbol, else module+offset (symbolize the
    // game's own frames offline, e.g. tools/vr/profile_report.py with addr2line).
    unsigned const n=std::min<unsigned>(count.load(),Capacity);
    FILE *f=std::fopen(path,"w");
    if (!f) return;
    for (unsigned i=0;i<n;++i)
    {
        for (unsigned d=1;d<depths[i];++d)   // frame 0 is the signal handler
        {
            Dl_info info{};
            if (dladdr(samples[i][d],&info) && info.dli_sname) std::fprintf(f,"%s ",info.dli_sname);
            else std::fprintf(f,"%s+%#lx ",info.dli_fname ? info.dli_fname : "?",
                              (unsigned long)((char *)samples[i][d]-(char *)info.dli_fbase));
        }
        std::fputc('\n',f);
    }
    std::fclose(f);
    count=0;
}
}
#endif

// Test hook: run native console commands written into the request file
// (one per line), then remove it. Used by harnesses to give/switch weapons.
static std::string pendingCrosshairCapture;   // xr_crosshair test hook
static std::vector<int> testSpawned;         // xr_spawn / xr_unspawn test hooks
static void runConsoleRequest()
{
    xrprofile::start();
    auto const request=sdlayer_getenv_cached("EDUKE32_XR_CONSOLE_REQUEST");
    if (!request) return;
    FILE *file=std::fopen(request,"r");
    if (!file) return;
    std::vector<std::string> commands;
    char line[512];
    while (std::fgets(line,sizeof(line),file))
    {
        line[strcspn(line,"\r\n")]=0;
        if (line[0]) commands.emplace_back(line);
    }
    std::fclose(file);
    std::remove(request);
    for (auto const &command:commands)
    {
        LOG_F(INFO,"OpenXR console request: %s",command.c_str());
        if (command=="xr_weapons")
        {
            // Deterministic test inventory (the deferred native cheat slot
            // is shared with other console cheats).
            auto const p=g_player[myconnectindex].ps;
            for (int weapon=PISTOL_WEAPON;weapon<MAX_WEAPONS;++weapon)
            {
                p->gotweapon|=1<<weapon;
                P_AddAmmo(p,weapon,p->max_ammo_amount[weapon]);
            }
            continue;
        }
        if (!command.compare(0,13,"xr_wheelpick "))
        {
            // Test hook: what committing weapon wheel slice ITEM does (a profile line's item is 1000 + its index):
            // the wheel presses its key until that weapon / variant is in hand.
            int const item=std::atoi(command.c_str()+13);
            double const now=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
            wheel.target=item; wheel.deadline=now+(itemEntry(item) ? 4.0 : 1.5); wheel.pressUntil=wheel.waitUntil=0; wheel.lastCurrent=-2;
            LOG_F(INFO,"OpenXR weapon wheel: commit weapon=%d current=%d (test).",item,g_player[myconnectindex].ps->curr_weapon);
            continue;
        }
        if (!command.compare(0,9,"xr_cheat "))
        {
            // Test hook: a cheat by its number (cheats.h CHEAT_*) through the game's EVENT_ACTIVATECHEAT only, for a
            // game whose scripts implement its cheats there (Serious Sam TC: 21 gives every weapon and sets its own
            // weapon gamevars, which xr_weapons does not).
            int const cheat=std::atoi(command.c_str()+9);
            auto const p=g_player[myconnectindex].ps;
            if (p && (unsigned)p->i<MAXSPRITES && VM_HaveEvent(EVENT_ACTIVATECHEAT))
                LOG_F(INFO,"OpenXR test cheat %d: the game returned %d.",cheat,
                      VM_OnEventWithReturn(EVENT_ACTIVATECHEAT,p->i,myconnectindex,cheat));
            continue;
        }
        if (!command.compare(0,11,"xr_profile "))
        {
            xrprofile::dump(command.c_str()+11);
            continue;
        }
        if (command=="xr_unspawn")
        {
            // Test hook: remove what xr_spawn made.
            for (int const j : testSpawned)
                if ((unsigned)j<MAXSPRITES && sprite[j].statnum<MAXSTATUS) A_DeleteSprite(j);
            testSpawned.clear();
            continue;
        }
        if (command=="xr_freeze")
        {
            // Test hook: every actor stops where it is, in the frame it shows (off the actor list), for
            // side-by-side looks at how the same scene is drawn.
            int frozen=0;
            for (int j=headspritestat[STAT_ACTOR], next;j>=0;j=next)
            {
                next=nextspritestat[j];
                changespritestat(j,STAT_DEFAULT); ++frozen;
            }
            LOG_F(INFO,"OpenXR test freeze: %d actors.",frozen);
            continue;
        }
        if (!command.compare(0,9,"xr_spawn "))
        {
            // Test hook: an actor (tile number) in front of the player, facing them; an optional
            // second number is the distance in Build units (default 2048, ~5 m).
            auto const p=g_player[myconnectindex].ps;
            char *rest=nullptr;
            int const tile=int(std::strtol(command.c_str()+9,&rest,10));
            // Optional third and fourth numbers: a sideways offset (Build units, + = to the player's right) and a
            // turn of the actor away from facing the player (Build angle units), to line actors up for a look
            // from every side.
            int distance=2048, side=0, turn=0;
            if (rest && *rest) std::sscanf(rest,"%d %d %d",&distance,&side,&turn);
            distance=std::max(64,std::min(16384,distance));
            if ((unsigned)p->i<MAXSPRITES && (unsigned)tile<MAXTILES)
            {
                int const spawned=A_Spawn(p->i,tile);
                if (spawned>=0)
                {
                    int const ang=fix16_to_int(p->q16ang);
                    auto &spr=sprite[spawned];
                    spr.x=p->pos.x+mulscale14(sintable[(ang+512)&2047],distance);
                    spr.y=p->pos.y+mulscale14(sintable[ang&2047],distance);
                    spr.x+=mulscale14(sintable[(ang+1024)&2047],side);
                    spr.y+=mulscale14(sintable[(ang+512)&2047],side);
                    spr.ang=(ang+1024+turn)&2047;
                    if (!spr.xrepeat || !spr.yrepeat) spr.xrepeat=spr.yrepeat=40;   // map actors carry their size
                    changespritesect(spawned,p->cursectnum);
                    spr.z=sector[p->cursectnum].floorz;
                    LOG_F(INFO,"OpenXR test spawn: tile=%d sprite=%d.",tile,spawned);
                    testSpawned.push_back(spawned);
                }
            }
            continue;
        }
        if (!command.compare(0,9,"xr_press "))
        {
            // Test hook: hold game function NAME (stock name) for SECONDS through the VR input (synced in multiplayer).
            char name[64]={}; float seconds=.2f;
            if (std::sscanf(command.c_str()+9,"%63s %f",name,&seconds)>=1)
            {
                int const function=stockGameFunction(name);
                if (function>=0) { testPressFunction=function; testPressUntil=meleeNow()+std::max(.05f,std::min(10.f,seconds)); }
            }
            continue;
        }
        if (!command.compare(0,12,"xr_armthrow "))
        {
            // Test hook: arm a hand throw of game function NAME (stock name), as picking a `gadget ... throw` does.
            int const function=stockGameFunction(command.c_str()+12);
            if (function>=0) armMeleeThrow(function);
            continue;
        }
        if (command=="xr_kill")
        {
            // Test hook: the local player dies (as from damage).
            auto const p=g_player[myconnectindex].ps;
            if ((unsigned)p->i<MAXSPRITES) { sprite[p->i].extra=0; p->dead_flag=0; }
            continue;
        }
        if (command=="xr_endlevel")
        {
            // Test hook: finish the level like the exit switch (intermission follows).
            for (int TRAVERSE_CONNECT(i)) g_player[i].ps->gm=MODE_EOL;
            continue;
        }
        if (command=="xr_items")
        {
            // Test hook: a full inventory (native maxima).
            auto const p=g_player[myconnectindex].ps;
            p->inv_amount[GET_FIRSTAID]=100; p->inv_amount[GET_STEROIDS]=400; p->inv_amount[GET_HOLODUKE]=2400;
            p->inv_amount[GET_JETPACK]=1600; p->inv_amount[GET_HEATS]=1200; p->inv_amount[GET_SCUBA]=6400;
            p->inv_amount[GET_BOOTS]=200;
            continue;
        }
        if (!command.compare(0,10,"xr_select "))
        {
            // Test hook: switch the local player's weapon directly.
            int const weapon=std::atoi(command.c_str()+10);
            if (unsigned(weapon)<MAX_WEAPONS) P_AddWeapon(g_player[myconnectindex].ps,weapon,1);
            continue;
        }
        if (!command.compare(0,13,"xr_shotprobe "))
        {
            // Test hook: a muzzle straight ahead at <forward> Build units and <down> Z units below
            // the eye, aimed ahead: where does the shot resolver start that shot?
            auto const p=g_player[myconnectindex].ps;
            int forward=0, down=0;
            if (std::sscanf(command.c_str()+13,"%d %d",&forward,&down)==2)
            {
                float const a=fix16_to_float(p->q16ang)*Pi/1024.f;
                VRShotInput probe=G_VRGetShotInput(myconnectindex);
                probe.flags=VRShotEnabled|VRShotValid; probe.use=0;
                probe.offset[0]=int16_t(std::lround(std::cos(a)*forward)); probe.offset[1]=int16_t(std::lround(std::sin(a)*forward));
                probe.offset[2]=int16_t(down);
                probe.direction[0]=int16_t(std::lround(std::cos(a)*32767.f)); probe.direction[1]=int16_t(std::lround(std::sin(a)*32767.f));
                probe.direction[2]=0; probe.head[0]=probe.head[1]=probe.head[2]=0;
                auto const saved=G_VRGetShotInput(myconnectindex);
                G_VRSetShotInput(myconnectindex,probe);
                vec3_t at; int16_t sect=-1; bool clamped=false;
                bool const ok=G_VRResolveShot(myconnectindex,at,sect,clamped);
                G_VRSetShotInput(myconnectindex,saved);
                double const along=ok ? (std::cos(a)*(at.x-p->pos.x)+std::sin(a)*(at.y-p->pos.y)) : 0.;
                LOG_F(INFO,"VR shot probe: forward=%d down=%d -> %s start %.0f ahead (z %d below the eye) clamped=%d sector=%d.",forward,down,
                      ok ? "ok" : "refused",along,ok ? at.z-(p->pos.z+p->pyoff) : 0,int(clamped),int(sect));
            }
            continue;
        }
        if (!command.compare(0,8,"xr_goto "))
        {
            // Test hook: put the local player at x y (standing on the floor there), optionally facing ang;
            // an optional z picks the sector at that height where sectors overlap.
            auto const p=g_player[myconnectindex].ps;
            int x=0, y=0, ang=-1, z=INT32_MIN;
            if (std::sscanf(command.c_str()+8,"%d %d %d %d",&x,&y,&ang,&z)>=2 && (unsigned)p->i<MAXSPRITES)
            {
                int16_t sect=p->cursectnum;
                if (z!=INT32_MIN) { sect=0; updatesectorz(x,y,z,&sect); if (sect<0) for (int s=0;s<numsectors && sect<0;++s) if (inside(x,y,s)==1 && z>=sector[s].ceilingz && z<=sector[s].floorz) sect=s; }
                else
                {
                    updatesector(x,y,&sect);
                    if (sect<0) for (int s=0;s<numsectors && sect<0;++s) if (inside(x,y,s)==1) sect=s;   // from nowhere
                }
                if (sect>=0)
                {
                    p->pos={x,y,getflorzofslope(sect,x,y)-PHEIGHT}; p->opos=p->pos;
                    p->cursectnum=sect;
                    if (ang>=0) { p->q16ang=p->oq16ang=fix16_from_int(ang&2047); }
                    sprite[p->i].xyz={x,y,p->pos.z+PHEIGHT};
                    changespritesect(p->i,sect);
                }
                LOG_F(INFO,"VR goto: %d,%d sector=%d.",x,y,sect);
            }
            continue;
        }
        if (!command.compare(0,9,"xr_array "))
        {
            // Test hook: print a gamearray's first 16 elements.
            int const id=hash_find(&h_arrays,command.c_str()+9);
            if (id<0) { LOG_F(INFO,"VR array %s: unknown.",command.c_str()+9); continue; }
            std::string values;
            for (int i=0;i<std::min<int>(16,aGameArrays[id].size);++i) values+=std::to_string(Gv_GetArrayValue(id,i))+" ";
            LOG_F(INFO,"VR array %s[%d]: %s",command.c_str()+9,int(aGameArrays[id].size),values.c_str());
            continue;
        }
        if (!command.compare(0,12,"xr_setarray "))
        {
            // Test hook: xr_setarray NAME INDEX VALUE (e.g. give an Alien Armageddon upgrade).
            char name[64]; int index=0, value=0;
            int const id=std::sscanf(command.c_str()+12,"%63s %d %d",name,&index,&value)==3 ? hash_find(&h_arrays,name) : -1;
            if (id>=0 && (unsigned)index<(unsigned)aGameArrays[id].size && !(aGameArrays[id].flags & GAMEARRAY_READONLY))
            {
                auto &array=aGameArrays[id];
                int const at=(array.flags & GAMEARRAY_STRIDE2) ? index<<1 : index;
                switch (array.flags & GAMEARRAY_TYPE_MASK)
                {
                    case GAMEARRAY_INT16: case GAMEARRAY_UINT16: ((int16_t *)array.pValues)[at]=int16_t(value); break;
                    case GAMEARRAY_INT8: case GAMEARRAY_UINT8: ((int8_t *)array.pValues)[at]=int8_t(value); break;
                    case GAMEARRAY_BITMAP: if (value) bitmap_set((uint8_t *)array.pValues,at); else bitmap_clear((uint8_t *)array.pValues,at); break;
                    default: array.pValues[at]=value; break;
                }
            }
            LOG_F(INFO,"VR setarray: %s[%d]=%d (%s).",name,index,value,id>=0 ? "set" : "unknown");
            continue;
        }
        if (!command.compare(0,12,"xr_activate "))
        {
            // Test hook: operate activators with this lotag, as a switch the local player pressed.
            int const lotag=std::atoi(command.c_str()+12);
            G_OperateActivators(lotag,myconnectindex);
            LOG_F(INFO,"VR activate: %d.",lotag);
            continue;
        }
        if (!command.compare(0,13,"xr_crosshair "))
        {
            // Test hook: capture the next frame's crosshair segment (PREFIX-before-*, PREFIX-*) and log its anchor.
            pendingCrosshairCapture=command.substr(13);
            continue;
        }
        if (!command.compare(0,8,"xr_menu "))
        {
            // Test hook: open the menu with this MenuID_t (scripted menu checks without key timing).
            int const id=std::atoi(command.c_str()+8);
            Menu_Open(myconnectindex);
            LOG_F(INFO,"VR menu: %d -> %d.",id,Menu_Change(MenuID_t(id)));
            continue;
        }
        if (!command.compare(0,8,"xr_anim "))
        {
            // Test hook: play a cutscene file (ANM/IVF) the way CON startcutscene does.
            LOG_F(INFO,"VR anim: %s -> %d.",command.c_str()+8,int(Anim_Play(command.c_str()+8)));
            continue;
        }
        if (!command.compare(0,8,"xr_load "))
        {
            // Test hook: load a saved game (a path the game's file search can open).
            savebrief_t save("xr_load");
            Bstrncpyz(save.path,command.c_str()+8,sizeof(save.path));
            LOG_F(INFO,"VR load: %s -> %d.",save.path,G_LoadPlayerMaybeMulti(save));
            continue;
        }
        if (!command.compare(0,10,"xr_setvar "))
        {
            // Test hook: set a CON gamevar for the local player (e.g. skip a mod's own menus).
            char name[64]; int value=0;
            auto const p=g_player[myconnectindex].ps;
            if (std::sscanf(command.c_str()+10,"%63s %d",name,&value)==2 && p && (unsigned)p->i<MAXSPRITES)
            {
                int const id=hash_find(&h_gamevars,name);
                if (id>=0) Gv_SetVar(id,value,p->i,myconnectindex);
                LOG_F(INFO,"VR setvar: %s=%d (%s).",name,value,id>=0 ? "set" : "unknown");
            }
            continue;
        }
        if (!command.compare(0,7,"xr_var "))
        {
            // Test hook: log CON gamevars (space separated) for the local player.
            auto const p=g_player[myconnectindex].ps;
            std::string out;
            size_t at=7;
            while (at<command.size())
            {
                size_t const end=std::min(command.find(' ',at),command.size());
                std::string const name=command.substr(at,end-at);
                at=end+1;
                if (name.empty()) continue;
                int const id=hash_find(&h_gamevars,name.c_str());
                out+=name+"="+(id>=0 && p && (unsigned)p->i<MAXSPRITES ? std::to_string(Gv_GetVar(id,p->i,myconnectindex)) : std::string("?"))+" ";
            }
            LOG_F(INFO,"VR var: %s pause=%d gm=%d ang=%d oang=%d horiz=%d pals=%d,%d,%d,%d palette=%d newowner=%d.",out.c_str(),ud.pause_on,p ? p->gm : -1,p ? fix16_to_int(p->q16ang) : -1,
                  p ? fix16_to_int(p->oq16ang) : -1,p ? fix16_to_int(p->q16horiz) : -1,p ? p->pals.r : -1,p ? p->pals.g : -1,p ? p->pals.b : -1,
                  p ? p->pals.f : -1,p ? p->palette : -1,p ? p->newowner : -1);
            continue;
        }
        if (command=="xr_where")
        {
            // Read-only position report for multiplayer harnesses (players, then corpses).
            for (int j=0;j<MAXSPRITES;++j)
                if (sprite[j].statnum<MAXSTATUS && sprite[j].picnum==DUKELYINGDEAD && (unsigned)sprite[j].sectnum<(unsigned)numsectors)
                    LOG_F(INFO,"VR where corpse: index=%d z=%d cstat=%d floorz=%d model=%d.",j,int(sprite[j].z),int(sprite[j].cstat),
                          getflorzofslope(sprite[j].sectnum,int(sprite[j].x),int(sprite[j].y)),md_tilehasmodel(sprite[j].picnum,int(sprite[j].pal)));
            for (int TRAVERSE_CONNECT(i))
            {
                auto const q=g_player[i].ps;
                if ((unsigned)q->i>=MAXSPRITES) continue;
                auto const &body=sprite[q->i];
                LOG_F(INFO,"VR where: player=%d local=%d pos=%d,%d,%d ang=%d weapon=%d sprite=%d,%d,%d,%d.",i,int(i==myconnectindex),
                      q->pos.x,q->pos.y,q->pos.z,fix16_to_int(q->q16ang),q->curr_weapon,int(body.x),int(body.y),int(body.z),int(body.ang));
                LOG_F(INFO,"VR where gear: player=%d ammo=%d weapons=%#x yrepeat=%d.",i,
                      (unsigned)q->curr_weapon<MAX_WEAPONS ? q->ammo_amount[q->curr_weapon] : -1,unsigned(q->gotweapon),int(body.yrepeat));
                LOG_F(INFO,"VR where sprite: player=%d index=%d picnum=%d cstat=%d xrepeat=%d extra=%d dead=%d floorz=%d access=%d.",i,q->i,
                      int(body.picnum),int(body.cstat),int(body.xrepeat),int(body.extra),int(q->dead_flag),
                      (unsigned)int(body.sectnum)<(unsigned)numsectors ? getflorzofslope(body.sectnum,int(body.x),int(body.y)) : 0,q->got_access);
            }
            continue;
        }
        int weapon, amount;
        if (std::sscanf(command.c_str(),"xr_ammo %d %d",&weapon,&amount)==2 && (unsigned)weapon<MAX_WEAPONS)
        {
            // Test hook: set one weapon's ammo (e.g. to show partly used ammo rings on the wheel).
            auto const p=g_player[myconnectindex].ps;
            p->ammo_amount[weapon]=clamp(amount,0,int(p->max_ammo_amount[weapon]));
            continue;
        }
        if (std::sscanf(command.c_str(),"xr_weapon %d",&weapon)==1 && (unsigned)weapon<MAX_WEAPONS)
        {
            auto const p=g_player[myconnectindex].ps;
            if (p->gotweapon & (1<<weapon)) P_AddWeapon(p,weapon,1);
            continue;
        }
        OSD_Dispatch(command.c_str());
    }
}

// Load every VR model skin once per level, while the level loads, instead of the first time a
// weapon, the wheel or a hand pose shows it (a visible hitch in the headset).
static void precacheVRModels()
{
    static int precachedLevel=-1;
    auto const p=g_player[myconnectindex].ps;
    if (!sdlayer_xr_worldActive() || !G_XRModelsEnabled() || !p || !(p->gm & MODE_GAME)) return;
    int const level=ud.volume_number*MAXLEVELS+ud.level_number;
    if (level==precachedLevel) return;
    precachedLevel=level;
    double const start=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
    unsigned count=0;
    auto const precache=[&](int tile) { if (md_tilehasmodel(tile,0)>=0) { polymost_precache(tile,0,1); ++count; } };
    precache(21);
    for (int tile=XRHeldModelTileBase-10;tile<XRHeldModelTileBase+300 && tile<MAXTILES;++tile) precache(tile);
    LOG_F(INFO,"OpenXR precached %u VR models in %.0f ms.",count,(double(timerGetNanoTicks())/double(timerGetNanoTickRate())-start)*1000.);
}

// Opt-in CPU phase timing (EDUKE32_XR_TEST_TIMING=1): averages every 120 frames.
static struct
{
    double opaque=0, animate=0, models=0, masks=0, total=0;
    unsigned frames=0;
} xrTiming;
static double xrNowMs() { return double(timerGetNanoTicks())*1000.0/double(timerGetNanoTickRate()); }

// EDUKE32_XR_PERF=1: one line every ~2 s with where the frame time goes (CPU per phase, time
// blocked in xrWaitFrame, overlay flushes, GPU time from timer queries).
static void logPerf(eduke_xr::Runtime *runtime)
{
    static bool const enabled=sdlayer_getenv_cached("EDUKE32_XR_PERF")!=nullptr;
    if (!enabled || !runtime) return;
    runtime->enablePerf(true);
    static double windowStart=-1., lastFrame=-1., frameSum=0., frameMax=0.;
    static unsigned frameCount=0;
    double const now=xrNowMs();
    if (lastFrame>=0.) { double const dt=now-lastFrame; frameSum+=dt; frameMax=std::max(frameMax,dt); ++frameCount; }
    lastFrame=now;
    if (windowStart<0.) windowStart=now;
    if (now-windowStart<2000.) return;
    auto const p=runtime->takePerf();
    double const n=std::max(1u,frameCount), world=std::max(1u,xrTiming.frames);
    double const gpu=p.gpuFrames ? p.gpuMs/p.gpuFrames : -1.;
    LOG_F(INFO,"OpenXR perf: fps=%.1f frame=%.2f (max %.2f) ms; wait=%.2f render-cpu=%.2f [world=%.2f: opaque=%.2f anim=%.2f models=%.2f masks=%.2f; flushes=%.2f x%.1f] gpu=%.2f ms; single-pass rooms=%u/%u sprites=%u/%u.",
          frameCount*1000./(now-windowStart),frameSum/n,frameMax,p.waitMs/std::max(1u,p.frames),p.renderMs/std::max(1u,p.frames),
          xrTiming.total/world,xrTiming.opaque/world,xrTiming.animate/world,xrTiming.models/world,xrTiming.masks/world,
          p.flushMs/std::max(1u,p.frames),double(p.flushes)/std::max(1u,p.frames),gpu,
          perfOpaqueSingle,perfWorldFrames,perfMasksSingle,perfWorldFrames);
    perfWorldFrames=perfOpaqueSingle=perfMasksSingle=0;
    xrTiming={};
    windowStart=now; frameSum=frameMax=0.; frameCount=0;
}
namespace
{
// ---- Archery. The off hand holds the bow. Squeezing the main hand's trigger or grip at the string takes it; pulling
// back draws the string and arrow with the hand and holds the game's Fire, and the arrow lies on the line from that hand
// over the bow hand, so both hands aim (the aim pose itself is turned, as for two-handed guns). Letting go looses.
static bool updateBow()
{
    using namespace eduke_xr;
    auto &b=xrBow;
    auto const p=g_player[myconnectindex].ps;
    int const hand=aimHand();
    if (!archery() || hand<0 || !p || p->curr_weapon!=xrMelee.weapon) { b=Bow{}; return false; }
    int const main=1-hand;
    bool const log=sdlayer_getenv_cached("EDUKE32_XR_TEST_MELEE")!=nullptr;
    double const now=meleeNow();
    if (!recentered || !inputValid() || !(p->gm & MODE_GAME) || uiOverGame() || G_VRCursorActive() || p->dead_flag
        || (unsigned)p->i>=MAXSPRITES || sprite[p->i].extra<=0 || p->holster_weapon
        || !rawInput.hands[hand].aimValid || !rawInput.hands[hand].gripValid
        || !validPose(rawInput.hands[hand].aimPose) || !validPose(rawInput.hands[hand].gripPose)) { b=Bow{}; return true; }
    auto const &pull=rawInput.hands[main];
    bool const pressed=pull.buttons & pull.activeButtons & (ButtonSelect|ButtonGrip);
    if (!pull.gripValid || !validPose(pull.gripPose))
    {
        // A moment without tracking (the hand beside the head at full draw) keeps the string where it was.
        if (b.held && now-b.seenAt<.5) return true;
        b=Bow{}; b.lastButtons=pressed; return true;
    }
    // The nock and the palm in the model (MD3 x forward, y right, z up), from tags; without a model, a plain bow.
    vec3f_t palm{}, nock{-.11f*64.f,0.f,.07f*64.f}, nockFull{}, support{};
    int const tile=weaponModelTile(effectiveWeaponFamily()), model=tile>=0 ? md_tilehasmodel(tile,0) : -1;
    if (model>=0 && (md3_gettagposition(model,hand ? "tag_palm_right" : "tag_palm_left",&palm) || md3_gettagposition(model,"tag_grip",&palm)))
    {
        bool const own=md3_gettagposition(model,"tag_nock",&nock);
        if (!md3_gettagposition(model,"tag_support",&support)) support=own ? nock : palm;
        if (!own) nock=support;
        if (md3_gettagposition(model,"tag_nock_full",&nockFull) && nock.x-nockFull.x>.1f*64.f) b.full=(nock.x-nockFull.x)/64.f;
        b.shift[0]=(nock.x-support.x)/64.f; b.shift[1]=(nock.y-support.y)/64.f; b.shift[2]=(nock.z-support.z)/64.f;
    }
    constexpr float Fingers=.07f;   // the grip pose is in the palm, the fingertips on the string are this far ahead
    XrVector3f const rest={(nock.y-palm.y)/64.f,(nock.z-palm.z)/64.f,-(nock.x-palm.x)/64.f+Fingers};
    auto &aim=rawInput.hands[hand].aimPose;
    XrVector3f const G=rawInput.hands[hand].gripPose.position, O=pull.gripPose.position, V=vsub(O,G);
    float const gap=vlength(vsub(V,rotate(aim.orientation,rest)));
    bool const fresh=pressed && !b.lastButtons;
    b.lastButtons=pressed; b.seenAt=now;
    bool const loaded=p->ammo_amount[p->curr_weapon]>0;
    bool const hoverWas=b.hover;
    b.hover=!b.held && loaded && !p->kickback_pic && gap<.3f && !wheel.open;
    if (b.hover && !hoverWas) inputRuntime->vibrate(main,.12f,.02f);
    if (fresh && !b.held && gap<.22f && loaded && !wheel.open)
    {
        b.held=true; b.fire=false; b.draw=0.f; b.notch=0; b.looseAt=-1.;
        inputRuntime->vibrate(main,.35f,.03f);
        if (log) LOG_F(INFO,"VR bow: string taken hand=%d gap=%.3f.",main,gap);
    }
    if (b.held && pressed)
    {
        b.hover=false;
        float const side=rest.x*rest.x+rest.y*rest.y, dist=vlength(V);
        float const back=std::sqrt(std::max(.0025f,dist*dist-side));
        b.draw=std::max(0.f,std::min(b.full,back-rest.z));
        // Turn the bow so that the nock, on its line through the bow, lies in the pulling hand; eased in over the first
        // centimetres, where two hands side by side say little about a direction.
        if (dist>.08f)
        {
            auto const from=vnormal(rotate(aim.orientation,{rest.x,rest.y,back}),{0,0,1});
            auto turn=quatBetween(from,vnormal(V,{0,0,1}));
            float k=std::max(0.f,std::min(1.f,(b.draw-.02f)/.13f));
            k=k*k*(3.f-2.f*k);
            turn={turn.x*k,turn.y*k,turn.z*k,turn.w*k+1.f-k};
            float const n=std::sqrt(turn.x*turn.x+turn.y*turn.y+turn.z*turn.z+turn.w*turn.w);
            if (n>1e-3f) aim.orientation=multiply({turn.x/n,turn.y/n,turn.z/n,turn.w/n},aim.orientation);
        }
        b.looseAim=aim.orientation;
        if (!b.fire && b.draw>.12f)
        {
            b.fire=true; b.pressClock=int32_t(lockclock)+3*TICSPERFRAME;
            if (log) LOG_F(INFO,"VR bow: drawing, Fire held (weapon frame %d).",p->kickback_pic);
        }
        int const notch=int(b.draw/.06f);
        if (notch>b.notch) inputRuntime->vibrate(main,.1f+.35f*b.draw/b.full,.012f);
        b.notch=notch;
    }
    else if (b.held)
    {
        if (b.fire)
        {
            b.looseAt=now; b.looseShots=handFlashes[0].count;
            inputRuntime->vibrate(main,.4f,.03f); inputRuntime->vibrate(hand,.8f,.06f);
        }
        if (log) LOG_F(INFO,"VR bow: %s draw=%.3f (weapon frame %d).",b.fire ? "loosed" : "string let go undrawn",b.draw,p->kickback_pic);
        b.held=b.fire=false; b.draw=0.f;
    }
    if (b.looseAt>=0.)
    {
        // The game shoots a few tics after the string is let go (its own draw must finish first).
        if (now-b.looseAt<.8 && handFlashes[0].count==b.looseShots && (now-b.looseAt<.15 || p->kickback_pic)) aim.orientation=b.looseAim;
        else
        {
            if (log) LOG_F(INFO,"VR bow: %s %.0f ms after the release, ammo=%d.",handFlashes[0].count!=b.looseShots ? "arrow shot" : "no arrow",
                           (now-b.looseAt)*1000.,p->ammo_amount[p->curr_weapon]);
            b.looseAt=-1.;
        }
    }
    return true;
}

static void updateTwoHand()
{
    if (updateBow()) { twoHand.engaged=twoHand.aims=twoHand.lastGrip=false; twoHand.tile=-1; return; }
    int const hand=aimHand();
    int const off=1-hand;
    vec3f_t palm{}, support{};
    int tile=-1;
    bool const ready=hand>=0 && recentered && inputValid() && rawInput.hands[hand].aimValid && rawInput.hands[hand].gripValid
        && validPose(rawInput.hands[hand].aimPose) && validPose(rawInput.hands[hand].gripPose)
        && rawInput.hands[off].gripValid && validPose(rawInput.hands[off].gripPose) && twoHandWeapon(hand,tile,palm,support);
    auto const &offInput=rawInput.hands[off < 0 ? 0 : off];
    bool const grip=ready && (offInput.buttons & offInput.activeButtons & eduke_xr::ButtonGrip);
    if (!ready || !grip || tile!=twoHand.tile) twoHand.engaged=false;
    if (!ready) { twoHand.lastGrip=false; twoHand.tile=-1; return; }
    auto &aim=rawInput.hands[hand].aimPose;
    XrVector3f const G=rawInput.hands[hand].gripPose.position, O=offInput.gripPose.position;
    // The support point under the one-handed placement (weapon axes: MD3 x forward, y right, z up).
    XrVector3f const local={(support.y-palm.y)/64.f,(support.z-palm.z)/64.f,-(support.x-palm.x)/64.f};
    auto const rel=rotate(aim.orientation,local);
    XrVector3f const S={G.x+rel.x,G.y+rel.y,G.z+rel.z};
    XrVector3f const toOff={O.x-G.x,O.y-G.y,O.z-G.z};
    float const reach=std::sqrt(dot(local,local)), offDist=std::sqrt(dot(toOff,toOff));
    float const gap=std::sqrt((O.x-S.x)*(O.x-S.x)+(O.y-S.y)*(O.y-S.y)+(O.z-S.z)*(O.z-S.z));
    // Take hold on a fresh squeeze within 15 cm of the support; keep it while squeezed and the
    // hands stay within arm's length of each other.
    if (grip && !twoHand.lastGrip && gap<.15f) twoHand.engaged=true;
    if (twoHand.engaged && offDist>1.f) twoHand.engaged=false;
    twoHand.lastGrip=grip;
    twoHand.tile=tile;
    // Short supports (a pistol's cupping hand) steady the grip without steering it.
    twoHand.aims=twoHand.engaged && reach>=.08f && offDist>.05f;
    if (twoHand.aims)
    {
        // Minimal turn taking the support direction onto the off hand: pitch and yaw follow both
        // hands, the roll stays the main hand's.
        XrVector3f const a={rel.x/reach,rel.y/reach,rel.z/reach}, b={toOff.x/offDist,toOff.y/offDist,toOff.z/offDist};
        XrVector3f const c=cross(a,b);
        float const w=1.f+dot(a,b);
        if (w>1e-4f)
        {
            float const n=std::sqrt(c.x*c.x+c.y*c.y+c.z*c.z+w*w);
            XrQuaternionf const turn={c.x/n,c.y/n,c.z/n,w/n};
            aim.orientation=multiply(turn,aim.orientation);
        }
    }
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_TWOHAND"))
    {
        static bool lastEngaged, lastAims;
        if (twoHand.engaged!=lastEngaged || twoHand.aims!=lastAims)
            LOG_F(INFO,"OpenXR two-hand: engaged=%d aims=%d tile=%d gap=%.3f reach=%.3f.",int(twoHand.engaged),int(twoHand.aims),
                  tile,gap,reach);
        lastEngaged=twoHand.engaged; lastAims=twoHand.aims;
    }
}
} // namespace


// Foveated rendering for the stereo world: the periphery at `scale` resolution per axis and a
// full-detail inset of the same size (as a fraction of the view) around the lens centre or the gaze.
static float const FoveationScales[3]={.6f,.5f,.4f};

static eduke_xr::Foveation chosenFoveation(eduke_xr::FoveationStatus const &status)
{
    using eduke_xr::Foveation;
    if (auto const forced=sdlayer_getenv_cached("EDUKE32_XR_FOVEATION"))
        return !Bstrcmp(forced,"eye") ? Foveation::EyeTracked : !Bstrcmp(forced,"fixed") ? Foveation::Fixed : Foveation::Off;
    switch (vr_foveation)
    {
        case 1: return Foveation::Off;
        case 2: return Foveation::Fixed;
        case 3: return Foveation::EyeTracked;
        default: return status.steamFrame ? Foveation::EyeTracked : Foveation::Off;
    }
}

static void applyFoveation(eduke_xr::Runtime *runtime)
{
    auto const before=runtime->foveation();
    float scale=FoveationScales[clamp(vr_foveation_level,0,2)];
    if (auto const forced=sdlayer_getenv_cached("EDUKE32_XR_FOVEATION_SCALE")) scale=float(Batof(forced));
    bool masked=vr_foveation_method==1;
    if (auto const forced=sdlayer_getenv_cached("EDUKE32_XR_FOVEATION_METHOD")) masked=!Bstrcmp(forced,"mask");
    runtime->setFoveation(chosenFoveation(before),scale,masked);
    auto const after=runtime->foveation();
    static int reported=-1; static float reportedScale; static bool reportedMasked;
    if (int(after.mode)!=reported || after.scale!=reportedScale || after.masked!=reportedMasked)
    {
        static char const *const names[]={"off","fixed","eye-tracked"};
        LOG_F(INFO,"OpenXR foveation: %s %s (vr_foveation=%d level=%d scale=%.2f target=%ux%u per view; %s, eye tracker %s, Steam Frame %s).",
              names[int(after.mode)],after.masked ? "masked" : "inset",vr_foveation,vr_foveation_level,after.scale,after.width,after.height,
              after.available ? "available" : "unavailable",after.eyeTracking ? "yes" : "no",after.steamFrame ? "yes" : "no");
        reported=int(after.mode); reportedScale=after.scale; reportedMasked=after.masked;
    }
}

char const *G_XRFoveationAutoName()
{
    auto *runtime=sdlayer_xr_worldRuntime();
    if (!runtime) return "Auto";
    return runtime->foveation().steamFrame ? "Auto (eye-tracked)" : "Auto (off)";
}

// Some Mesa builds (SteamOS on the Steam Frame) write a kernel trace marker for almost every GL
// call while kernel tracing is on, which is the default: a formatted string and a write() system
// call per call, about a sixth of the CPU time in big maps (~700,000 writes a second). The
// driver writes only if it can open trace_marker, so this executable exports its own open()
// (package/vr/linux-exports.list; the dynamic linker binds the drivers' open() calls here) that
// refuses kernel trace_marker files and passes everything else straight to the kernel.
// EDUKE32_KEEP_TRACE_MARKERS=1 lets them through (GPU traces with gpuvis).
#ifdef __linux__
static bool traceMarkerPath(char const *path)
{
    if (!path) return false;
    static int const keep=sdlayer_getenv_cached("EDUKE32_KEEP_TRACE_MARKERS") ? 1 : 0;
    size_t const n=std::strlen(path);
    static char const tail[]="tracing/trace_marker";
    return !keep && n>=sizeof(tail)-1 && !std::strcmp(path+n-(sizeof(tail)-1),tail);
}
static int openThrough(int dir, char const *path, int flags, mode_t mode)
{
    if (traceMarkerPath(path)) { errno=EACCES; return -1; }
    return int(syscall(SYS_openat,dir,path,flags,mode));
}
static mode_t openMode(int flags, va_list args)
{
    return (flags & O_CREAT) || (flags & __O_TMPFILE)==__O_TMPFILE ? mode_t(va_arg(args,int)) : 0;
}
extern "C"
{
int open(char const *path, int flags, ...) { va_list a; va_start(a,flags); mode_t const m=openMode(flags,a); va_end(a); return openThrough(AT_FDCWD,path,flags,m); }
int open64(char const *path, int flags, ...) { va_list a; va_start(a,flags); mode_t const m=openMode(flags,a); va_end(a); return openThrough(AT_FDCWD,path,flags,m); }
int openat(int dir, char const *path, int flags, ...) { va_list a; va_start(a,flags); mode_t const m=openMode(flags,a); va_end(a); return openThrough(dir,path,flags,m); }
int openat64(int dir, char const *path, int flags, ...) { va_list a; va_start(a,flags); mode_t const m=openMode(flags,a); va_end(a); return openThrough(dir,path,flags,m); }
int __open_2(char const *path, int flags) { return openThrough(AT_FDCWD,path,flags,0); }
int __open64_2(char const *path, int flags) { return openThrough(AT_FDCWD,path,flags,0); }
}
#endif

void G_XRBeginFrame()
{
    // Square or tall eye images: 2D art (menus, crosshair, HUD) keeps its proportions.
    rotatesprite_letterbox=sdlayer_xr_worldRuntime()!=nullptr;
    // Voxel detail distance (vr_voxeldistance): far voxels cost a lot on standalone headsets and
    // look like their sprites at that range.
    r_voxeldistance=rotatesprite_letterbox ? int32_t(vr_voxeldistance*DukeUnitsPerMetre) : 0;
    // Floor decals: lift 1/128 z unit per Build unit away (0.5 mm at 1 m, 15 mm at 30 m).
    r_floorspritelift=rotatesprite_letterbox ? 128 : 0;
    // VR mix, once: voice chat over the game. Effects and music still at their stock defaults
    // come down (a volume the player set is left alone).
    if (rotatesprite_letterbox && !vr_audiomix)
    {
        vr_audiomix=1;
        if (ud.config.FXVolume==255) ud.config.FXVolume=170;
        if (ud.config.MusicVolume==195) S_MusicVolume(ud.config.MusicVolume=130);
        LOG_F(INFO,"OpenXR audio mix: effects %d, music %d, voice chat %.2f.",ud.config.FXVolume,ud.config.MusicVolume,voice_volume);
    }
    runConsoleRequest();
    precacheVRModels();
    crosshairViews={};
    // Test hook xr_crosshair: this frame's crosshair segment writes its diagnostic captures.
    if (!pendingCrosshairCapture.empty()) { crosshairViews.diagnosticCrosshairPrefix=pendingCrosshairCapture; pendingCrosshairCapture.clear(); }
    modelAnimationCapture.clear(); weaponAnimationCapture.clear();
    // Credit only the exact completed projection, never a rendered image that
    // was later canceled by a nested native draw, resize, or early swap.
    if (worldReceipt.runtime && worldReceipt.runtime->generation()==worldReceipt.generation
        && worldReceipt.runtime->lastSubmittedSerial()==worldReceipt.serial)
    {
        if (worldFrames<512 && (sdlayer_getenv_cached("EDUKE32_XR_TEST_MODEL_SWITCH")
            || (worldFrames>=60 && sdlayer_getenv_cached("EDUKE32_XR_TEST_MOUNT_STREAM"))))
            LOG_F(INFO,"OpenXR mount submitted: serial=%llu.",(unsigned long long)worldReceipt.serial);
        accountWorldFrame(worldReceipt.opaque,worldReceipt.masks,false,worldReceipt.models,worldReceipt.handModels);
    }
    worldReceipt={};
    // Only the ordinary game/demo frame owners may acquire/synchronize input.
    G_XRCancelMenuPresentation();
    G_XREndFrame();
    worldDrawArmed=false;
    auto const neutral=[] {
        rawInput={}; inputRuntime=nullptr;
        activeInputButtons={}; blockedInputButtons={};
        G_VRSetCursorActive(false);
        CONTROL_SetExternalInput(nullptr,0,nullptr);
    };
    if (g_networkMode == NET_DEDICATED_SERVER || videoGetRenderMode() != REND_POLYMOST)
    { neutral(); return; }
    auto *runtime=sdlayer_xr_worldRuntime();
    if (!runtime) { neutral(); return; }
    logPerf(runtime);
    applyFoveation(runtime);
    std::string error;
    auto const status=runtime->beginFrame(pendingFrame,error);
    if (status == eduke_xr::Runtime::FrameResult::Error || status == eduke_xr::Runtime::FrameResult::Exit)
    {
        std::string ignored;
        runtime->finishFrame(false,ignored);
        neutral();
        // The user ended VR from the headset: stay on the desktop. A lost session or runtime is tried again.
        bool const ended=status==eduke_xr::Runtime::FrameResult::Exit && runtime->exitRequested();
        sdlayer_xr_disableWorld(error.empty() ? "session exit requested" : error.c_str(),!ended);
        return;
    }
    pendingGeneration=runtime->generation();
    if (status == eduke_xr::Runtime::FrameResult::Ready) pendingRuntime=runtime;
    eduke_xr::ActionInput sample;
    if (!runtime->readInput(sample,pendingFrame.predictedDisplayTime,error))
    {
        G_XREndFrame(); neutral(); sdlayer_xr_disableWorld(error.c_str()); return;
    }
    if (inputRuntime != runtime || inputGeneration != pendingGeneration)
    {
        crosshairViews.weapon.valid=false;
        activeInputButtons={}; blockedInputButtons={};
        if (aimHand()!=-2)
        {
            trackingRebase=trackingRebase || (recentered && lastHeadValid);
            if (!trackingRebase) aimYawOffset=aimPitchOffset=0;
            aimPoseWasValid=false; recentered=false;
        }
    }
    else for (auto const &change:pendingFrame.referenceChanges)
    {
        crosshairViews.weapon.valid=false;
        if (change.poseValid && validPose(change.poseInPreviousSpace))
        {
            // new->previous is supplied by OpenXR. Move the existing tracking
            // reference into the new coordinates; native world pose is stable.
            auto const &pose=change.poseInPreviousSpace;
            XrQuaternionf const inverse={-pose.orientation.x,-pose.orientation.y,-pose.orientation.z,pose.orientation.w};
            auto const point=[&](XrVector3f p) {
                return rotate(inverse,{p.x-pose.position.x,p.y-pose.position.y,p.z-pose.position.z});
            };
            if (recentered)
            {
                origin=point(origin);
                inverseYaw=multiply(inverseYaw,pose.orientation);
            }
            if (lastHeadValid)
            {
                lastHeadPose.position=point(lastHeadPose.position);
                lastHeadPose.orientation=multiply(inverse,lastHeadPose.orientation);
            }
        }
        else
        {
            // An unknown transform cannot carry old calibration into a new
            // coordinate frame. Reuse recovery and the existing release gate.
            trackingRebase=trackingRebase || (recentered && lastHeadValid);
            recentered=false; aimPoseWasValid=false;
            shotReferenceInvalidated=true;
            unsigned const triggerHand=vr_lefthanded ? 0u : 1u;
            blockedInputButtons[triggerHand]|=sample.hands[triggerHand].buttons&(eduke_xr::ButtonSelect|eduke_xr::ButtonStickClick);
            G_VRBlockShot(myconnectindex);
        }
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_INPUT"))
            LOG_F(INFO,"OpenXR LOCAL reference changed: at=%lld predicted=%lld known=%d.",
                  (long long)change.changeTime,(long long)pendingFrame.predictedDisplayTime,int(change.poseValid));
    }
    inputRuntime=runtime; inputGeneration=pendingGeneration; rawInput=sample;
    updateWorldScale();
    if (rawInput.headValid && validPose(rawInput.headPose))
    {
        if (trackingRebase) setTrackingReference(rawInput.headPose);
        if (recentered) { lastHeadPose=rawInput.headPose; lastHeadValid=true; }
    }
    updateTwoHand();
    publishInput();
    updateHaptics(runtime);
}

// Flat screens drawn outside the game's display loop (intermission/bonus screens, logos,
// cutscenes, loading) never reach the headset on their own. After two swaps without an XR
// submission, show each swapped frame on the world-locked virtual screen (and keep controller
// input flowing so "press any button" works).
static uint64_t flatSerial;   // the XR submission of the last flat screen shown (0: none)

static void presentFlatFrame(bool held);

static void G_XRFlatFrame()
{
    auto *runtime=sdlayer_xr_worldRuntime();
    if (!runtime || g_networkMode==NET_DEDICATED_SERVER || videoGetRenderMode()!=REND_POLYMOST) return;
    // Synthetic stereo fixtures end their XR frames empty on purpose.
    static bool const fixture=sdlayer_getenv_cached("EDUKE32_XR_TEST_ZERO_IPD") || sdlayer_getenv_cached("EDUKE32_XR_TEST_STEREO_POSE");
    if (fixture) return;
    static uint64_t lastSerial;
    static unsigned idleSwaps;
    uint64_t const serial=runtime->lastSubmittedSerial();
    if (serial!=lastSerial) { lastSerial=serial; idleSwaps=0; if (serial!=flatSerial) flatSerial=0; return; }
    if (++idleSwaps<2 || runtime->menuPresentationActive()) return;
    presentFlatFrame(false);
    lastSerial=runtime->lastSubmittedSerial();
}

// Screens that wait for a button without drawing ("press any key" after an episode's ending)
// never swap, so neither the headset image nor controller input would update: keep showing the
// last flat screen, which also polls the controllers.
char const *G_XRGameFuncButton(int gameFunc)
{
    using Controllers=eduke_xr::Runtime::Controllers;
    if (!inputRuntime || !inputValid() || unsigned(gameFunc)>=NUMGAMEFUNCTIONS) return nullptr;
    Controllers const kind=inputRuntime->controllers();
    bool const index=kind==Controllers::Index, pads=kind==Controllers::Vive || kind==Controllers::WindowsMR;
    // The bindable controls in VRGameProfile::Bind order, their names on these controllers and their default functions.
    char const *const names[VRGameProfile::BindCount]={vr_lefthanded ? "LEFT GRIP" : "RIGHT GRIP",
        vr_lefthanded ? "RIGHT TRIGGER" : "LEFT TRIGGER","RIGHT STICK CLICK",vr_lefthanded ? "RIGHT GRIP" : "LEFT GRIP",
        pads ? "RIGHT TRACKPAD" : "A", pads ? "RIGHT MENU" : "B",
        index ? "LEFT A" : pads ? "LEFT TRACKPAD" : "X", index ? "LEFT B" : pads ? nullptr : "Y", pads ? nullptr : "RIGHT STICK UP"};
    int const defaults[VRGameProfile::BindCount]={gamefunc_Run,triggerBinding(),stickClickBinding(),gamefunc_Open,gamefunc_Jump,gamefunc_Crouch,
        gamefunc_Previous_Weapon,gamefunc_Next_Weapon,-1};
    if (gameFunc==gamefunc_Fire) return "TRIGGER";
    auto const &binds=gameProfile().binds;
    for (int control=0;control<VRGameProfile::BindCount;++control)
        if (names[control] && (control!=VRGameProfile::BindLeftTrigger && control!=VRGameProfile::BindRightStickClick && binds[control]>=0 ? binds[control] : defaults[control])==gameFunc) return names[control];
    if (gameFunc>=gamefunc_Weapon_1 && gameFunc<=gamefunc_Weapon_10) return "WEAPON WHEEL";
    for (unsigned gadget=0;gadget<gadgetCount();++gadget)
        if (gadgetKey(int(gadget))==gameFunc) return "GADGET WHEEL";
    return nullptr;
}
void G_XRLogPrompt(int gameFunc, char const *text)
{
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_PROMPTS")) LOG_F(INFO,"VR prompt: function %d -> \"%s\".",gameFunc,text);
}

bool G_XRSkipPressed()
{
    using namespace eduke_xr;
#ifdef AMC_BUILD
    uint32_t const skip=ButtonPrimary|ButtonSecondary|ButtonGrip|ButtonMenu;   // AMC skips on Escape/Use only, never Fire
#else
    uint32_t const skip=ButtonSelect|ButtonPrimary|ButtonSecondary|ButtonGrip|ButtonMenu;
#endif
    static uint32_t previous[2];
    static uint64_t lastCall;
    uint64_t const now=timerGetNanoTicks();
    // After a pause (a new movie) the buttons already held are the baseline, not new presses.
    bool const fresh=lastCall && now-lastCall<timerGetNanoTickRate()/2;
    lastCall=now;
    bool pressed=false;
    for (unsigned hand=0;hand<2;++hand)
    {
        uint32_t const held=inputValid() ? rawInput.hands[hand].buttons & rawInput.hands[hand].activeButtons & skip : 0;
        pressed=pressed || (fresh && (held & ~previous[hand]));
        previous[hand]=held;
    }
    if (pressed) LOG_F(INFO,"VR skip: a controller button skips the movie.");
    return pressed;
}

void G_XRHoldFlatFrame()
{
    auto *runtime=sdlayer_xr_worldRuntime();
    if (!runtime || !flatSerial || runtime->lastSubmittedSerial()!=flatSerial || runtime->menuPresentationActive()) return;
    presentFlatFrame(true);
}

static void presentFlatFrame(bool held)
{
    G_XRBeginFrame();
    auto *ready=pendingRuntime;
    pendingRuntime=nullptr;
    if (!ready || ready->generation()!=pendingGeneration) return;
    // Test hook shared with the world path: capture this frame to the requested prefix.
    std::string requested;
    if (char const *request=sdlayer_getenv_cached("EDUKE32_XR_CAPTURE_REQUEST"))
        if (FILE *file=std::fopen(request,"r"))
        {
            char prefix[1024]={};
            if (std::fgets(prefix,sizeof(prefix),file)) requested=prefix;
            std::fclose(file); std::remove(request);
            requested.erase(requested.find_last_not_of("\r\n")+1);
            if (!requested.empty()) LOG_F(INFO,"OpenXR capture request: flat screen prefix=%s.",requested.c_str());
        }
    std::string error;
    if (!ready->presentNativeFrame(xdim,ydim,error,requested.empty() ? nullptr : requested.c_str(),held))
    {
        static bool reported;
        if (!reported) LOG_F(WARNING,"OpenXR flat screen: %s",error.c_str());
        reported=true;
        flatSerial=0;
        return;
    }
    flatSerial=ready->lastSubmittedSerial();
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
    {
        static unsigned shown;
        if (shown++%90==0) LOG_F(INFO,"OpenXR flat screen: presented %u frames.",shown);
    }
    static bool heldLogged;
    if (held && !heldLogged) { LOG_F(INFO,"OpenXR flat screen: holding a waiting screen."); heldLogged=true; }
}

static bool testArtClock()
{
    char const *value=sdlayer_getenv_cached("EDUKE32_XR_TEST_ART_CLOCK");
    return value && !Bstrcmp(value,"1") && sdlayer_getenv_cached("EDUKE32_XR_TEST_CAPTURE");
}

// Opt-in input provenance for failure tests, before intentional native children.
void G_XRTestAnimationInputs()
{
    // Fixture input only: animated ART must see the same deterministic tick
    // in the native reference and each synthetic XR traversal. totalclock
    // and the simulation are untouched.
    if (testArtClock()) totalclocklock=1;
    static bool const enabled = sdlayer_getenv_cached("EDUKE32_XR_TEST_FAIL") != nullptr;
    static unsigned samples;
    if (!enabled || samples++ >= 10)
        return;
    std::vector<uint8_t> seen(MAXSPRITES,0);
    unsigned duplicates=0;
    for (int i=0;i<spritesortcnt;++i)
        if ((unsigned)tsprite[i].owner < seen.size() && seen[tsprite[i].owner]++)
            ++duplicates;
    LOG_F(INFO,"XR failure test animation: frame=%u input=%d duplicateOwners=%u",
          unsigned(g_frameCounter),spritesortcnt,duplicates);
}

// A matched attachment isolates renderer differences from window-system versus
// texture-target rasterization. This fixture still executes the native room,
// animation and mask path below without the stereo transaction or XR runtime.
static GLuint nativeTestFbo, nativeTestColor, nativeTestDepth;
static GLint nativeTestDrawFbo, nativeTestReadFbo;
void G_XRTestBeginNative()
{
    if (nativeTestFbo || !sdlayer_getenv_cached("EDUKE32_XR_TEST_NATIVE_TARGET") || !sdlayer_getenv_cached("EDUKE32_XR_TEST_CAPTURE")
        || g_frameCounter != 12 || videoGetRenderMode() != REND_POLYMOST)
        return;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&nativeTestDrawFbo);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&nativeTestReadFbo);
    GLint texture;
    glGetIntegerv(GL_TEXTURE_BINDING_2D_ARRAY,&texture);
    glGenFramebuffers(1,&nativeTestFbo);
    glGenTextures(1,&nativeTestColor);
    glGenTextures(1,&nativeTestDepth);
    glBindTexture(GL_TEXTURE_2D_ARRAY,nativeTestColor);
    glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_SRGB8_ALPHA8,xdim,ydim,2,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    glBindTexture(GL_TEXTURE_2D_ARRAY,nativeTestDepth);
    glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_DEPTH_COMPONENT24,xdim,ydim,2,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
    glBindTexture(GL_TEXTURE_2D_ARRAY,texture);
    glBindFramebuffer(GL_FRAMEBUFFER,nativeTestFbo);
    glFramebufferTextureLayer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,nativeTestColor,0,0);
    glFramebufferTextureLayer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,nativeTestDepth,0,0);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        LOG_F(ERROR,"XR native reference attachment incomplete.");
    glClearColor(0,0,0,1);
    glClear(GL_COLOR_BUFFER_BIT);
}

void G_XRTestCaptureNative()
{
    static bool captured;
    char const *prefix=sdlayer_getenv_cached("EDUKE32_XR_TEST_CAPTURE");
    if (captured || !prefix || g_frameCounter != 12 || videoGetRenderMode() != REND_POLYMOST)
        return;
    captured=true;
    std::string error;
    std::string path=std::string(prefix)+"-native.ppm";
    std::string depthPath=std::string(prefix)+"-native-depth.bin";
    if (!eduke_xr::captureFramebuffer(path.c_str(),xdim,ydim,error)
        || !eduke_xr::captureFramebufferDepth(depthPath.c_str(),xdim,ydim,error))
        LOG_F(ERROR,"XR native reference capture failed: %s",error.c_str());
    else
        LOG_F(INFO,"XR native reference captured at logical frame 12 (%s attachment).",nativeTestFbo ? "matched texture" : "window");
    if (nativeTestFbo)
    {
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,nativeTestDrawFbo);
        glBindFramebuffer(GL_READ_FRAMEBUFFER,nativeTestReadFbo);
        glDeleteFramebuffers(1,&nativeTestFbo);
        glDeleteTextures(1,&nativeTestColor);
        glDeleteTextures(1,&nativeTestDepth);
        nativeTestFbo=nativeTestColor=nativeTestDepth=0;
    }
}

// A sprite list filled up (one view: r_maxspritesonscreen, at most 4096; the
// stereo union: twice that): the remaining sprites are dropped for this frame,
// as the flat renderer does. Logged once per kind, then every 600th frame.
enum SpriteSaturation { SaturatedEye, SaturatedUnion, SaturatedGenerated };
static void noteSpriteSaturation(SpriteSaturation kind, int count)
{
    static char const *const names[]={"eye view","stereo union","generated sprites"};
    static unsigned seen[3];
    char const *const where=names[kind];
    unsigned const n=seen[kind]++;
    if (n == 0 || n % 600 == 0)
        LOG_F(WARNING,"OpenXR world: %s filled the sprite list (%d of %d); the rest are not drawn this frame (seen %u times).",
              where,count,int(maxspritesonscreen),n+1);
}

bool G_XRCanAppendSprite(int32_t limit)
{
    bool const fits = spritesortcnt < limit;
    if (animating && !fits)
        generationSaturated = true;
    return fits;
}

void G_XRInheritSprite(int32_t destination, int32_t parent)
{
    if (animating && (unsigned)destination < membership.size() && (unsigned)parent < membership.size())
        membership[destination] = membership[parent];
}

// A mirror was drawn by the previous XR frame (native gotpic is cleared by
// G_ClearGotMirror before our pass, after the flat G_HandleMirror used it).
int g_xrMirrorHeading=-1, g_xrMirrorView=-1;
static bool mirrorSeen;

// G_HandleMirror's mirror choice and draw order from one eye's camera, into
// that eye's target (stencil marks the mirror region). Script DISPLAYROOMS /
// RESETGOTPICS events stay with the native once-per-frame call.
// Last frame's VR models (body, hands, held weapon, ...), drawn reflected inside mirrors: you see your
// own full body in a mirror. One frame old, which a reflection never shows.
static std::vector<WorldModelSample> mirrorModels;
static std::vector<int16_t> mirrorRemoteSprites;   // remote players drawn as VR bodies in mirrorModels
static bool mirrorHasBody;

static void drawMirrorModels(Eye const &eye, int mirrorWall)
{
    // Only with the full body: otherwise the native third-person Duke stays in the reflection and
    // floating hands next to it would be doubles.
    if (mirrorModels.empty() || !mirrorHasBody) return;
    auto const &a=wall[mirrorWall], &b=wall[a.point2];
    float dx=float(b.x-a.x), dy=float(b.y-a.y);
    float const l=std::sqrt(dx*dx+dy*dy);
    if (!(l>0.f)) return;
    dx/=l; dy/=l;
    float const nx=-dy, ny=dx;   // unit normal of the mirror line
    // Real-eye camera for the model matrices (the mirror pass left the reflected camera installed).
    eyeState(eye);
    renderPrepareMasksQ16(eye.camera.pos.x,eye.camera.pos.y,eye.camera.pos.z,eye.camera.angle,eye.camera.horizon,eye.camera.sector);
    for (auto model:mirrorModels)
    {
        float const d=(float(model.root.x-a.x)*nx+float(model.root.y-a.y)*ny)*2.f;
        model.root.x=int32_t(std::lround(model.root.x-d*nx));
        model.root.y=int32_t(std::lround(model.root.y-d*ny));
        for (auto &v:model.basis)
        {
            float const k=(v.x*nx+v.y*ny)*2.f;
            v.x-=k*nx; v.y-=k*ny;
        }
        worldModelMatrix(model,eye);
        bool drawn=false;
        if (polymost_xrBeginModelDraw(model.context.shade,model.context.palette,model.sector))
        {
            drawn=polymost_md3drawcontext(&model.context)!=0;
            polymost_xrEndModelDraw();
        }
        if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HANDS"))
        {
            static int logged;
            if (logged++<12) LOG_F(INFO,"OpenXR mirror model: instance=%d drawn=%d root=%d,%d,%d eye=%.3f,%.3f,%.3f.",model.context.instance,int(drawn),
                                   model.root.x,model.root.y,model.root.z,model.context.modelToEye[12],model.context.modelToEye[13],model.context.modelToEye[14]);
        }
    }
}

static void drawEyeMirror(Camera const &cam, int32_t smoothRatio, Eye const *eye, int headAngle)
{
    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_HANDS"))
    {
        static int logged;
        if (logged++<4) LOG_F(INFO,"OpenXR mirror pass: seen=%d count=%d models=%zu eye=%d.",int(mirrorSeen),g_mirrorCount,mirrorModels.size(),eye!=nullptr);
    }
    if (!mirrorSeen || g_mirrorCount<=0) return;
    int best=-1;
    double distance=1e30;
    for (int k=g_mirrorCount-1;k>=0;--k)
    {
        if (!wallvisible(cam.pos.x,cam.pos.y,g_mirrorWall[k])) continue;
        auto const &a=wall[g_mirrorWall[k]], &b=wall[a.point2];
        if (a.overpicnum!=MIRROR) continue;
        double const x=double(cam.pos.x)-a.x, y=double(cam.pos.y)-a.y, dx=double(b.x)-a.x, dy=double(b.y)-a.y;
        double const t=std::max(0.,std::min(1.,(x*dx+y*dy)/std::max(1.,dx*dx+dy*dy)));
        double const d=(x-dx*t)*(x-dx*t)+(y-dy*t)*(y-dy*t);
        if (d<distance) { distance=d; best=k; }
    }
    if (best<0 || wall[g_mirrorWall[best]].overpicnum!=MIRROR) return;
    int32_t tposx, tposy;
    fix16_t tang;
    renderPrepareMirror(cam.pos.x,cam.pos.y,cam.pos.z,cam.angle,cam.horizon,g_mirrorWall[best],&tposx,&tposy,&tang);
    int32_t const visibility=g_visibility;
    g_visibility=(visibility>>1)+(visibility>>2);
    spritesortcnt=0;
    yax_preparedrawrooms();
    int32_t const didmirror=renderDrawRoomsQ16(tposx,tposy,cam.pos.z,tang,cam.horizon,g_mirrorSector[best]+MAXSECTORS);
    // Sprite-only player reflections must use the same head-relative body
    // heading as the tracked avatar, never the controller's gameplay yaw.
    auto const player=g_player[myconnectindex].ps;
    if (player && screenpeek==myconnectindex && player->newowner<0 && !player->over_shoulder_on)
    {
        // Both eyes use the same predicted head and the mirror plane normal.
        // Reconstructing yaw from the last simulation tick lets a fast wrist
        // turn leak into the reflection between input and rendering.
        auto const &a=wall[g_mirrorWall[best]], &b=wall[a.point2];
        int normal=(getangle(b.x-a.x,b.y-a.y)+512)&2047;
        if (int64_t(cam.pos.x-a.x)*sintable[(normal+512)&2047]+int64_t(cam.pos.y-a.y)*sintable[normal]<0)
            normal=(normal+1024)&2047;
        g_xrMirrorView=normal;
        int const forward=(normal+1024)&2047;
        int const delta=((headAngle-forward+1024)&2047)-1024;
        // Use one stable octant for both the native sprite and script
        // animation passes. Keep facing the mirror through small head turns.
        int const octant=klabs(delta)<192 ? 0 : (delta<0 ? -1 : 1)*((klabs(delta)+128)/256);
        g_xrMirrorHeading=(forward+octant*256)&2047;
    }
    // Scripted reflections can read the player's native angle as well.
    bool const overrideYaw=g_xrMirrorHeading>=0 && unsigned(player->i)<MAXSPRITES;
    int const slot=overrideYaw ? player->i : 0;
    auto const oldSprite=sprite[slot].ang;
    auto const oldYaw=overrideYaw ? player->q16ang : 0, oldPrev=overrideYaw ? player->oq16ang : 0;
    if (overrideYaw)
    {
        sprite[slot].ang=g_xrMirrorHeading;
        player->q16ang=player->oq16ang=fix16_from_int(g_xrMirrorHeading);
    }
    display_mirror=1;
    if (numyaxbunches) yax_drawrooms(G_DoSpriteAnimations,g_mirrorSector[best],didmirror,smoothRatio);
    G_DoSpriteAnimations(tposx,tposy,cam.pos.z,fix16_to_int(tang),smoothRatio);
    if (overrideYaw) { sprite[slot].ang=oldSprite; player->q16ang=oldYaw; player->oq16ang=oldPrev; }
    display_mirror=0;
    g_xrMirrorHeading=g_xrMirrorView=-1;
    // Your VR body, and other VR players' bodies, replace those players' native sprites in the
    // reflection (the reflected models are drawn below; keeping the native sprites showed every VR
    // player twice: a stiff Duke beside the moving body). Invisible sprites stay out too (the
    // dedicated server's own player). Removed from the list: drawmasks does not look at
    // CSTAT_SPRITE_INVISIBLE.
    for (int k=spritesortcnt-1;k>=0;--k)
    {
        int const owner=tsprite[k].owner;
        bool const body=eye && mirrorHasBody && !G_XRKeptWithRemoteBody(tsprite[k]) && (owner==g_player[myconnectindex].ps->i
                        || std::find(mirrorRemoteSprites.begin(),mirrorRemoteSprites.end(),owner)!=mirrorRemoteSprites.end());
        if (body || ((unsigned)owner<MAXSPRITES && (sprite[owner].cstat & CSTAT_SPRITE_INVISIBLE)))
            tsprite[k]=tsprite[--spritesortcnt];
    }
    renderDrawMasks();
    if (eye) drawMirrorModels(*eye,g_mirrorWall[best]);
    renderCompleteMirror();
    g_visibility=visibility;
    spritesortcnt=0;
    maskwallcnt=0;
}


// Bind the stereo replay target: the swapchain's two views, or the foveated four (each eye whole
// at reduced resolution, then its full-detail inset) while this frame is foveated.
static bool bindStereo(eduke_xr::Runtime *runtime, std::string &error)
{
    if (!runtime->bindMultiview(error)) return false;
    float inset[8];
    runtime->foveationInset(inset);
    polymost_xrSetStereoViews(int(runtime->boundViews()),inset);
    return true;
}

bool G_XRDrawRooms(int32_t smoothRatio)
{
    double const timingStart=xrNowMs();
    double timingMark=timingStart;
    static bool const timing=sdlayer_getenv_cached("EDUKE32_XR_TEST_TIMING")!=nullptr || sdlayer_getenv_cached("EDUKE32_XR_PERF")!=nullptr;
    auto const lap=[&](double &slot) { if (!timing) return; double const now=xrNowMs(); slot+=now-timingMark; timingMark=now; };
    // Initial renderer oracle deliberately excludes multi-view sector effects.
    // Further camera/draw families and tracked weapon origins remain required.
    if (videoGetRenderMode() != REND_POLYMOST || g_screenCapture)
        return false;
    auto *runtime=pendingRuntime;
    if (!runtime || runtime->generation() != pendingGeneration) return false;
    pendingRuntime=nullptr; // Transfer this acquired frame; auxiliary draws cannot take another.
    auto frame=pendingFrame;
    std::string error;
    if (runtime != previousRuntime || worldGeneration != runtime->generation())
    {
        previousRuntime=runtime; worldGeneration=runtime->generation();
        if (aimHand()==-2) recentered=false;
        worldFrames=0;
        worldMultiviewFrames=worldOracleFrames=0;
        worldMaskMultiviewFrames=worldMaskOracleFrames=worldFullMultiviewFrames=0;
        worldModelOracleFrames=worldModelMultiviewFrames=0;
        gripCaptures.fill(false); lastGripState=-1; gripDiagnostics=0;
    }
    if (!recentered && aimHand()!=-2)
    {
        // A hand may connect after the first world frame. Never initialize
        // tracked authority from a possibly canted eye in that interval.
        if (!rawInput.headValid || !validPose(rawInput.headPose))
        {
            if (!runtime->finishFrame(false,error)) sdlayer_xr_disableWorld(error.c_str());
            return false;
        }
        setTrackingReference(rawInput.headPose);
    }
    if (!recentered)
    {
        auto const &a=frame.views[0].pose.position, &b=frame.views[1].pose.position;
        origin = {(a.x+b.x)*.5f,(a.y+b.y)*.5f,(a.z+b.z)*.5f};
        auto f = rotate(frame.views[0].pose.orientation,{0,0,-1});
        float const yaw = std::atan2(-f.x,-f.z);
        inverseYaw = {0,-std::sin(yaw*.5f),0,std::cos(yaw*.5f)};
        recentered = true;
    }
    Camera logical = camera();
    Camera const body=aimBodyCamera(logical);
    prepareWeaponVisual(body,runtime);
    // Reused every frame: fresh eyes, but the passes' sprite and wall lists keep their capacity
    // (they were reallocated twice per eye each frame).
    static std::array<Eye,2> eyeStore;
    for (auto &eye:eyeStore)
    {
        std::array<std::vector<tspritetype>,2> sprites;
        std::array<std::vector<int16_t>,2> walls;
        for (unsigned k=0;k<2;++k)
        {
            sprites[k]=std::move(eye.passes[k].sprites); sprites[k].clear();
            walls[k]=std::move(eye.passes[k].walls); walls[k].clear();
        }
        eye=Eye{};
        for (unsigned k=0;k<2;++k)
        {
            eye.passes[k].sprites=std::move(sprites[k]);
            eye.passes[k].walls=std::move(walls[k]);
        }
    }
    auto &eyes=eyeStore;
    static char const *const zeroValue=sdlayer_getenv_cached("EDUKE32_XR_TEST_ZERO_IPD");
    bool const zeroTest=zeroValue && !Bstrcmp(zeroValue,"1");
    static char const *const stereoValue=sdlayer_getenv_cached("EDUKE32_XR_TEST_STEREO_POSE");
    bool const unequalTest=stereoValue && !Bstrcmp(stereoValue,"2");
    bool const stereoTest=stereoValue && (!Bstrcmp(stereoValue,"1") || unequalTest);
    bool const fixtureTest=zeroTest || stereoTest;
    if (stereoTest)
    {
        origin={0,1.6f,0};
        inverseYaw={0,0,0,1};
        XrQuaternionf const yaw{0,std::sin(.035f),0,std::cos(.035f)};
        XrQuaternionf const pitch{std::sin(.025f),0,0,std::cos(.025f)};
        XrQuaternionf const roll{0,0,std::sin(-.015f),std::cos(-.015f)};
        for (unsigned i=0;i<2;++i)
        {
            frame.views[i].pose.position={i ? .032f : -.032f,1.6f,0};
            frame.views[i].pose.orientation=multiply(multiply(yaw,pitch),roll);
            frame.views[i].fov={i ? -.8f : -.75f,i ? .75f : .8f,.7f,-.72f};
            if (unequalTest && i == 1)
                frame.views[i].fov={-.68f,.65f,.6f,-.62f};
        }
    }
    if (zeroTest)
    {
        // Offscreen differential fixture only. No projection layer is submitted
        // for these synthetic poses/FOVs, so runtime-located eyes stay truthful.
        if (windowxy1.x || windowxy1.y || windowxy2.x != xdim-1 || windowxy2.y != ydim-1 || yxaspect != 81920)
        {
            runtime->finishFrame(false,error);
            sdlayer_xr_disableWorld("zero-IPD fixture requires full viewport and square Build pixel aspect");
            return false;
        }
        for (auto &eye : eyes)
        {
            eye.camera=logical;
            eye.cover=float(viewingrange)/65536.f;
            eye.left=-eye.cover; eye.right=eye.cover;
            eye.down=-eye.cover/(float(xdim)/ydim); eye.up=-eye.down;
        }
    }
    else
    {
        auto const &a=frame.views[0].pose.position, &b=frame.views[1].pose.position;
        if (!stereoTest) clipHead(body,{(a.x+b.x)*.5f,(a.y+b.y)*.5f,(a.z+b.z)*.5f});
        else headShift={0,0};
        for (unsigned i=0;i<2;++i)
        {
            char const *rejection=nullptr;
            if (!makeEye(frame.views[i],body,float(frame.width)/frame.height,eyes[i],rejection))
            {
                static bool warned;
                if (!warned)
                {
                    LOG_F(WARNING,"XR oracle frame outside native camera coverage/collision domain; full-pitch/room-scale support remains pending.");
                    if (sdlayer_getenv_cached("EDUKE32_XR_TEST_AIM"))
                        LOG_F(INFO,"OpenXR rejected eye: eye=%u reason=%s bodyPitch=%.6f pos=%d,%d,%d sector=%d fov=%.6f,%.6f,%.6f,%.6f.",
                              i,rejection ? rejection : "unknown",nativePitch(body.horizon),
                              eyes[i].camera.pos.x,eyes[i].camera.pos.y,eyes[i].camera.pos.z,eyes[i].camera.sector,
                              frame.views[i].fov.angleLeft,frame.views[i].fov.angleRight,
                              frame.views[i].fov.angleUp,frame.views[i].fov.angleDown);
                }
                warned = true;
                runtime->finishFrame(false,error);
                return false;
            }
        }
    }
    if (!fixtureTest && sdlayer_getenv_cached("EDUKE32_XR_TEST_AIM")
        && (worldFrames==59 || sdlayer_getenv_cached("EDUKE32_TEST_REFERENCE_MARKER")))
    {
        LOG_F(INFO,"OpenXR aim camera: authorityYaw=%.6f bodyYaw=%.6f leftYaw=%.6f leftPitch=%.6f rightYaw=%.6f rightPitch=%.6f.",
              fix16_to_float(logical.angle)*Pi/1024.f,fix16_to_float(body.angle)*Pi/1024.f,
              fix16_to_float(eyes[0].camera.angle)*Pi/1024.f,nativePitch(eyes[0].camera.horizon),
              fix16_to_float(eyes[1].camera.angle)*Pi/1024.f,nativePitch(eyes[1].camera.horizon));
        auto const &left=eyes[0].camera.pos, &right=eyes[1].camera.pos;
        LOG_F(INFO,"OpenXR aim eye positions: left=%d,%d,%d right=%d,%d,%d.",left.x,left.y,left.z,right.x,right.y,right.z);
        LOG_F(INFO,"OpenXR aim eye roll: left=%.9f right=%.9f.",eyes[0].camera.roll,eyes[1].camera.roll);
    }
    // Face sprites become head-facing cards for this stereo frame (see polymost_drawsprite).
    struct BillboardScope
    {
        BillboardScope(vec3_t a, vec3_t b)
        {
            auto const option=sdlayer_xr_option("EDUKE32_XR_FACE_BILLBOARD");
            polymost_xrBillboard={(a.x+b.x)/2,(a.y+b.y)/2,!option || Bstrcmp(option,"0")};
        }
        ~BillboardScope() { polymost_xrBillboard.active=false; }
    } const billboards(eyes[0].camera.pos,eyes[1].camera.pos);
    vec2_t const oldStart=windowxy1, oldEnd=windowxy2;
    int const oldRange=viewingrange, oldAspect=yxaspect;
    int const frozenVisibility=g_visibility, frozenParallax=parallaxvisibility;
    bool animated=false, good=true, usedMultiview=false, usedMaskMultiview=false, usedHandModel=false, usedModelMultiview=false, attemptedHandModel=false;
    videoSetViewableArea(0,0,xdim-1,ydim-1);
    auto const drawOpaque = [&](bool collect) {
        // Per-eye native drawing goes to the full-resolution image: end any foveation first.
        if (!collect && !(good=runtime->resolveFoveation(error))) return false;
        for (unsigned i=0;i<2 && good;++i)
        {
            auto &eye=eyes[i];
            good=runtime->bindEye(i,error);
            if (!good) return false;
            eye.sectors.fill(0);
            for (unsigned pass=0;pass<eye.passCount();++pass)
            {
                auto &view=eye.passes[pass];
                view.sprites.clear();
                view.walls.clear();
                eyeState(eye,pass);
                if (!pass)
                {
                    glClearColor(0,0,0,1);
                    glClear(GL_COLOR_BUFFER_BIT);
                    // Mirrors use the front pass camera only.
                    if (!collect)
                    {
                        int const left=fix16_to_int(eyes[0].camera.angle), right=fix16_to_int(eyes[1].camera.angle);
                        int const middle=(left+(((right-left+1024)&2047)-1024)/2)&2047;
                        drawEyeMirror(view.camera,smoothRatio,&eye,middle);
                    }
                }
                spritesortcnt=0;
                if (collect) polymost_xrBeginCollection(POLYMOST_XR_OPAQUE,i);
                yax_preparedrawrooms();
                // The back pass covers a disjoint screen region of the same eye.
                yax_polymostclearzbuffer=!pass;
                renderDrawRoomsQ16(view.camera.pos.x,view.camera.pos.y,view.camera.pos.z,
                                  view.camera.angle,view.camera.horizon,view.camera.sector);
                // Room-over-room levels are drawn natively per view, each
                // with its own masks and sprite animation exactly as the flat
                // renderer does; the base level keeps one shared transaction.
                if (numyaxbunches)
                    yax_drawrooms(G_DoSpriteAnimations,view.camera.sector,0,smoothRatio);
                yax_polymostclearzbuffer=1;
                if (collect && polymost_xrEndCollection(i) != POLYMOST_XR_COLLECT_OK)
                    return false;
                if (maskwallcnt >= MAXWALLSB)
                {
                    error="stereo collection saturated native masked-wall capacity";
                    good=false; return false;
                }
                // A full sprite list keeps the sprites that fit, as the flat
                // renderer does (dense mod areas reach the native limit).
                if (spritesortcnt >= maxspritesonscreen)
                    noteSpriteSaturation(SaturatedEye,spritesortcnt);
                view.sprites.assign(tsprite,tsprite+min(spritesortcnt,maxspritesonscreen));
                view.walls.reserve(maskwallcnt);
                for (int j=0;j<maskwallcnt;++j) view.walls.push_back(thewall[maskwall[j]]);
                for (size_t j=0;j<sizeof(gotsector);++j) eye.sectors[j]|=gotsector[j];
            }
            if (i == 0 && testFailure("opaque"))
            {
                error="injected failure after left opaque pass";
                good=false; return false;
            }
        }
        return good;
    };
    char const *singleValue=sdlayer_xr_option("EDUKE32_XR_SINGLE_PASS");
    // Split full-pitch eyes carry two camera rotations per eye; their replay
    // uses the per-eye reference path until multiview can pair split passes.
    // Room-over-room layers are collected into the same stereo stream (each layer's sprites in the
    // masks phase, polymost_xrSwitchCollectionPhase); EDUKE32_XR_TEST_YAX_TWOPASS keeps the per-eye path.
    static bool const yaxTwoPass=sdlayer_getenv_cached("EDUKE32_XR_TEST_YAX_TWOPASS")!=nullptr;
    bool const singlePass=singleValue && !Bstrcmp(singleValue,"1") && !eyes[0].split && !eyes[1].split
        && !(numyaxbunches && yaxTwoPass) && !mirrorSeen;
    if (eyes[0].split || eyes[1].split)
    {
        static unsigned splitFrames;
        if (!splitFrames++ || sdlayer_getenv_cached("EDUKE32_XR_TEST_PITCH"))
            LOG_F(INFO,"OpenXR full-pitch split frame: serial=%llu passes=%u,%u pitch=%.1f bodyPitch=%.1f fov=%.2f,%.2f,%.2f,%.2f.",
                  (unsigned long long)frame.serial,eyes[0].passCount(),eyes[1].passCount(),
                  std::atan2(eyes[0].upSin,eyes[0].upCos)*180.f/Pi,nativePitch(body.horizon)*180.f/Pi,
                  frame.views[0].fov.angleLeft,frame.views[0].fov.angleRight,frame.views[0].fov.angleUp,frame.views[0].fov.angleDown);
    }
    // Foveate only frames that replay the world in single-pass multiview; test captures compare
    // exact full-resolution pixels and stay unfoveated.
    runtime->foveateFrame(singlePass && !fixtureTest && polymost_xrFoveationUsable() && !sdlayer_getenv_cached("EDUKE32_XR_TEST_CAPTURE")
                          && !sdlayer_getenv_cached("EDUKE32_XR_MODEL_OUTPUT") && !sdlayer_getenv_cached("EDUKE32_XR_TEST_MASK_ORACLE"));
    if (singlePass)
    {
        bool committed=drawOpaque(true);
        if (committed)
        {
            good=bindStereo(runtime,error);
            if (good)
            {
                // Collection can execute unsupported native draw families on
                // the individual eye targets. Commit only the accepted replay.
                glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                if (!runtime->maskFoveation(error)) { LOG_F(WARNING,"OpenXR foveation mask: %s",error.c_str()); error.clear(); }
                committed=polymost_xrReplayCollection() == POLYMOST_XR_COLLECT_OK;
                if (committed)
                {
                    usedMultiview=true;
                    static bool reported;
                    if (!reported || g_frameCounter == 12)
                    {
                        auto const stats=polymost_xrCollectionStats();
                        LOG_F(INFO,"OpenXR opaque single-pass: frame=%u paired=%u eyeOnly=%u pairedVertices=%u eyeOnlyVertices=%u flatSky=%u skyDepth=%u npot=%u skybox=%u skyboxPaired=%u",
                              unsigned(g_frameCounter),stats.pairedCalls,stats.eyeOnlyCalls,stats.pairedVertices,stats.eyeOnlyVertices,
                              stats.flatSkyCalls,stats.skyDepthCalls,stats.npotCalls,stats.skyboxCalls,stats.skyboxPairedCalls);
                        reported=true;
                    }
                }
            }
            else committed=false;
        }
        if (!committed && good)
        {
            static unsigned reported;
            if (reported < 3 || g_frameCounter == 12)
            {
                LOG_F(INFO,"OpenXR opaque candidate uses two-pass oracle: %s (frame=%u)",
                      polymost_xrCollectionReason(),unsigned(g_frameCounter));
                ++reported;
            }
            polymost_xrDiscardCollection();
            // Retry before animation in the same located/acquired XR frame.
            // No CON callback or simulation/input tick is repeated here.
            drawOpaque(false);
        }
        polymost_xrDiscardCollection();
    }
    else drawOpaque(false);
    mirrorSeen=bitmap_test(gotpic,MIRROR);
    lap(xrTiming.opaque);
    // Each view collected at most maxspritesonscreen sprites; their union (two eyes,
    // and a back pass each on full-pitch frames) may hold more. The stereo union,
    // its animation and its masks get the list's whole capacity, then the native
    // limit returns (unless CON changed it meanwhile).
    struct StereoSpriteLimit
    {
        int native, stereo;
        StereoSpriteLimit() : native(maxspritesonscreen), stereo(std::min<int>(MAXTSPRITES,2*maxspritesonscreen)) { maxspritesonscreen=stereo; }
        ~StereoSpriteLimit() { if (maxspritesonscreen == stereo) maxspritesonscreen=native; }
    } const stereoSpriteLimit;
    if (good)
    {
        static std::vector<int> byOwner(MAXSPRITES), byOwnerAlt(MAXSPRITES);
        bool unionFull=false;
        std::fill(byOwner.begin(),byOwner.end(),-1);
        std::fill(byOwnerAlt.begin(),byOwnerAlt.end(),-1);
        spritesortcnt=0;
        membership.fill(0);
        for (unsigned i=0;i<2 && good;++i)
            for (unsigned pass=0;pass<eyes[i].passCount() && good;++pass)
            for (auto const &sprite : eyes[i].passes[pass].sprites)
            {
                bool const owned=(unsigned)sprite.owner < byOwner.size();
                int slot=owned ? byOwner[sprite.owner] : -1;
                if (slot >= 0 && Bmemcmp(&tsprite[slot],&sprite,sizeof(sprite)))
                {
                    // The views collected differing instances of one sprite (e.g. a
                    // room-over-room layer's script animation changed it between the
                    // eyes): each view keeps its own instance instead of stopping.
                    int const alt=byOwnerAlt[sprite.owner];
                    slot=alt >= 0 && !Bmemcmp(&tsprite[alt],&sprite,sizeof(sprite)) ? alt : -1;
                    static unsigned conflicts;
                    if (!conflicts++ || conflicts % 600 == 0)
                        LOG_F(WARNING,"OpenXR world: the eye views saw differing instances of sprite %d (picnum %d); each view draws its own (seen %u times).",
                              int(sprite.owner),int(sprite.picnum),conflicts);
                    if (slot < 0)
                    {
                        if (spritesortcnt >= maxspritesonscreen)
                        {
                            unionFull=true;
                            continue;
                        }
                        slot=spritesortcnt++;
                        tsprite[slot]=sprite;
                        if (alt < 0) byOwnerAlt[sprite.owner]=slot;
                    }
                }
                else if (slot < 0)
                {
                    if (spritesortcnt >= maxspritesonscreen)
                    {
                        // Sprites past the list's capacity are not drawn, as in the flat renderer.
                        unionFull=true;
                        continue;
                    }
                    slot=spritesortcnt++;
                    tsprite[slot]=sprite;
                    if (owned) byOwner[sprite.owner]=slot;
                }
                membership[slot] |= 1u<<(i*2+pass);
            }
        if (unionFull)
            noteSpriteSaturation(SaturatedUnion,spritesortcnt);
    }
    if (good && sdlayer_getenv_cached("EDUKE32_XR_TEST_UNION"))
    {
        // Test hook: sprite counts of each view and of their stereo union, once a second.
        static unsigned frames;
        if (frames++ % 60 == 0)
        {
            size_t sizes[4]={};
            for (unsigned i=0;i<2;++i)
                for (unsigned pass=0;pass<eyes[i].passCount();++pass)
                    sizes[i*2+pass]=eyes[i].passes[pass].sprites.size();
            LOG_F(INFO,"XR union test: union=%d limit=%d views=%zu,%zu,%zu,%zu.",spritesortcnt,int(maxspritesonscreen),
                  sizes[0],sizes[1],sizes[2],sizes[3]);
        }
    }
    if (good)
    {
        install(logical);
        // CON reads the common logical camera and the native aspect values.
        // Camera preparation changes no pixels and preserves both eye depths.
        polymost_xrProjectionReset();
        videoSetViewableArea(oldStart.x,oldStart.y,oldEnd.x,oldEnd.y);
        renderSetAspect(oldRange,oldAspect);
        renderPrepareMasksQ16(logical.pos.x,logical.pos.y,logical.pos.z,
                             logical.angle,logical.horizon,logical.sector);
        for (size_t i=0;i<sizeof(gotsector);++i) gotsector[i]=eyes[0].sectors[i]|eyes[1].sectors[i];
        generationSaturated=false;
        animating=true;
        G_DoSpriteAnimations(logical.pos.x,logical.pos.y,logical.pos.z,fix16_to_int(logical.angle),smoothRatio);
        lap(xrTiming.animate);
        animating=false;
        animated=true;
        logical=camera(); // Preserve any CON changes to the common logical camera.
        // Effects CON or the game could not add once the list was full are
        // skipped, exactly as in the flat renderer.
        if (generationSaturated)
            noteSpriteSaturation(SaturatedGenerated,spritesortcnt);
        if (testFailure("masks"))
        {
            good=false;
            error="injected failure after animation, before first masks";
        }
        // Remote VR bodies replace their native sprites in every eye pass.
        static std::vector<HandSegmentSample> remoteSamples;
        remoteSamples.clear();
        remoteSamples.reserve(4*MAXPLAYERS);
        if (good && !fixtureTest) prepareRemoteBodies(remoteSamples,smoothRatio);
        static std::vector<tspritetype> pristine;
        pristine.assign(tsprite,tsprite+spritesortcnt);
        // Capture actual native fallback ART too when an optional model lacks
        // a named frame. This diagnostic observes counters without changing them.
        auto const observedPlayer=g_player[myconnectindex].ps;
        int const observedCounter=observedPlayer->kickback_pic;
        // Observe another native weapon without changing its counters or draw
        // path. Keep the original pistol diagnostic as the default.
        static int const captureWeapon=[]() {
            auto const value=sdlayer_getenv_cached("EDUKE32_XR_TEST_MODEL_WEAPON");
            if (!value) return int(PISTOL_WEAPON);
            char *end;
            long const weapon=std::strtol(value,&end,10);
            return end!=value && !*end && weapon>=0 && weapon<MAX_WEAPONS ? int(weapon) : -1;
        }();
        static bool capturedCounters[27]{};
        if (worldFrames>=60 && observedCounter>0 && observedCounter<27
            && observedPlayer->curr_weapon==captureWeapon
            && sdlayer_getenv_cached("EDUKE32_XR_TEST_MODEL_ANIMATION")
            && !capturedCounters[observedCounter])
        {
            char suffix[32]; Bsnprintf(suffix,sizeof(suffix),"-counter-%02d",observedCounter);
            if (auto prefix=sdlayer_getenv_cached("EDUKE32_XR_MODEL_OUTPUT"))
                modelAnimationCapture=std::string(prefix)+suffix;
            if (auto prefix=sdlayer_getenv_cached("EDUKE32_XR_WEAPON_OUTPUT"))
                weaponAnimationCapture=std::string(prefix)+suffix;
            capturedCounters[observedCounter]=true;
        }
        HandModelSample handModel;
        GripModelSample grips[2];
        BodyModelSample bodyModel;
        constexpr unsigned MaxWorldModels=72;
        std::vector<HandSegmentSample> segments;
        segments.reserve(MaxWorldModels);
        WorldModelSample *models[MaxWorldModels]{};
        unsigned modelCount=0, gripMask=0;
        HandSegmentSample bike[3];
        ride.shown=good && !fixtureTest && !wheel.open && prepareRide(bike,body);
        if (ride.shown)
            for (auto &part:bike) models[modelCount++]=&part;
        bool const exactWeapon=!ride.shown && good && !fixtureTest && !wheel.open && prepareHandModel(handModel);
        bool const weaponModel=exactWeapon || (!ride.shown && good && !fixtureTest && !wheel.open && prepareHandModelFallback(handModel,body,runtime));
        heldModelShown=weaponModel;
        if (weaponModel) models[modelCount++]=&handModel;
        // Akimbo: the off hand's gun (the same single-gun model), drawn while the weapon hand's is.
        HandModelSample offModel;
        bool const offWeaponModel=exactWeapon && prepareHandModel(offModel,crosshairViews.offWeapon);
        offModelShown=offWeaponModel;
        if (offWeaponModel) models[modelCount++]=&offModel;
        // RazeXR-style fallback: a weapon without a 3D model shows its native 2D sprite (which
        // carries Duke's own hand) on the controller, so that hand's 3D model stays hidden.
        auto const cardOption=sdlayer_xr_option("EDUKE32_XR_WEAPON");
        bool const cardHand=!weaponModel && !wheel.open && cardOption && !Bstrcmp(cardOption,"1")
            && !footWeapon(g_player[myconnectindex].ps->curr_weapon) && !nativeWeaponHidden() && !fistMode();
        // Another game's 2D weapon sprites draw the character's own arms (AMC Squad, Demon Throne, A.W.O.L., Ion
        // Fury): while its weapon has no model and the game draws that sprite, the hand holding it has no VR mesh
        // (no second pair of arms); with a model, VR hands and the model.
        bool const spriteArms=!ride.shown && !weaponModel && !wheel.open && otherGame() && weaponSpriteSeen
            && g_frameCounter-weaponSpriteFrame<=2 && g_frameCounter-weaponCardFrame<=2 && !nativeWeaponHidden() && !fistMode();
        if (spriteArms!=lastSpriteArms && sdlayer_getenv_cached("EDUKE32_XR_TEST_HELD"))
            LOG_F(INFO,"OpenXR 2D weapon arms: %s (weapon %d).",spriteArms ? "the game's sprite, no VR hand mesh on the weapon hand" : "VR hands",
                  g_player[myconnectindex].ps->curr_weapon);
        lastSpriteArms=spriteArms;
        // True full body this frame: the IK body draws arms/legs; hands attach as wrist-cut shells.
        fullBodyFrame=good && !fixtureTest && fullBodyAvailable();
        handJoints[0].valid=handJoints[1].valid=false;
        handWire[0]=handWire[1]=HandWire{};
        HandModelSample detonator;
        unsigned detonatorHand=2;
        // The worn shield (its hand closes on the handle) and the bare-hand weapon (that hand closes into a fist).
        HandSegmentSample shieldModel;
        bool const shieldShown=good && !fixtureTest && prepareShieldModel(shieldModel,body,runtime);
        if (shieldShown) shieldDrawnFrame=g_frameCounter;
        handFistMode[0]=handFistMode[1]=0;
        if (shieldShown) handFistMode[shieldHand()&1]=2;
        if (fistMode() && !wheel.open && aimHand()>=0 && !G_VRCursorActive() && !(g_player[myconnectindex].ps->gm & MODE_MENU))
            handFistMode[aimHand()]=1;
        // Test hook: sight pictures without the hand that holds the weapon (only while it is aimed down the sights).
        bool const holdingTestHidden=sdlayer_getenv_cached("EDUKE32_XR_TEST_HIDE_HELD_HAND") && G_XRSightsAimed();
        for (unsigned hand=0;hand<2 && good && !fixtureTest;++hand)
        {
            if (!ride.shown && (cardHand || spriteArms) && int(hand)==aimHand()) continue;
            if (cardHand && akimboActive() && int(hand)==akimboOffHand()) continue;   // akimbo: a card in each hand
            if (holdingTestHidden && weaponModel && int(hand)==aimHand()) continue;
            bool const holding=weaponModel && int(hand)==aimHand();
            bool const offHolding=offWeaponModel && int(hand)==akimboOffHand();
            // Two-handed: the off hand is drawn on the weapon's support, not at its controller.
            bool const supporting=weaponModel && (twoHand.engaged || xrBow.held) && aimHand()>=0 && int(hand)==1-aimHand();
            HandModelSample const *held=holding || supporting ? &handModel : offHolding ? &offModel : hand==detonatorHand ? &detonator : nullptr;
            int const heldTile=holding || supporting || offHolding ? weaponModelTile(handModel.presentation.family)
                : hand==detonatorHand ? XRHeldModelTileBase+HANDREMOTE_WEAPON : -1;
            size_t const before=segments.size();
            if (prepareHandSegments(segments,hand,body,runtime,held,heldTile,supporting))
                continue; // Segmented hand replaces the single-mesh floating hand.
            segments.resize(before);
            if (prepareGripModel(grips[hand],hand,body,runtime))
            { models[modelCount++]=&grips[hand]; gripMask|=1u<<hand; }
        }
        // The bare-hand weapon's 2D art is dropped only while its VR hand was really drawn (not with models off).
        for (unsigned hand=0;hand<2;++hand) if (handFistMode[hand]==1 && handJoints[hand].valid) fistHandFrame=g_frameCounter;
        if (good && !fixtureTest) { prepareWheel(wheel,segments,body,runtime); prepareWheel(gadgetWheel,segments,body,runtime); }
        HandSegmentSample tipWad;
        if (good && !fixtureTest && prepareTipWad(tipWad,body)) segments.push_back(tipWad);
        HandSegmentSample laser, boot;
        if (good && !fixtureTest && prepareLaser(laser,body,runtime)) segments.push_back(laser);
        HandSegmentSample offLaser;
        if (good && !fixtureTest && !wheel.open && prepareLaser(offLaser,body,runtime,true)) segments.push_back(offLaser);
        if (good && !fixtureTest && !fullBodyFrame && prepareKickBoot(boot,body,runtime)) { segments.push_back(boot); bootDrawnFrame=g_frameCounter; }
        if (shieldShown) segments.push_back(shieldModel);
        for (auto &segment:segments)
            if (modelCount<MaxWorldModels-1) models[modelCount++]=&segment;
        HandSegmentSample ikBody;
        if (fullBodyFrame && prepareIkBody(ikBody,body,runtime,false)) models[modelCount++]=&ikBody;
        else if (good && !fixtureTest && prepareBodyModel(bodyModel,body,runtime)) models[modelCount++]=&bodyModel;
        if (good && !fixtureTest)
        {
            updateAutoAds(body,weaponModel ? &handModel : nullptr);
            updateCasingPort(weaponModel ? &handModel : nullptr);
            updateScope(body,weaponModel ? &handModel : nullptr,pristine);
            publishBodyPose(body,runtime,weaponModel ? &handModel : nullptr,weaponModel ? weaponModelTile(handModel.presentation.family) : -1);
        }
        else { autoAdsActive=false; casingPort.valid=false; scopeView.active=false; }
        for (auto &sample:remoteSamples)
            if (modelCount<MaxWorldModels-1) models[modelCount++]=&sample;
        int const gripState=((gripMask&1) ? grips[0].state+1 : 0)+4*((gripMask&2) ? grips[1].state+1 : 0);
        std::string gripPrefix;
        bool gripLog=false;
        if (good && worldFrames>=60 && sdlayer_getenv_cached("EDUKE32_XR_TEST_HANDS") && gripDiagnostics<32
            && gripState!=lastGripState)
        {
            gripLog=true;
            lastGripState=gripState; ++gripDiagnostics;
            if (auto prefix=sdlayer_getenv_cached("EDUKE32_XR_HAND_OUTPUT"))
                if (!gripCaptures[gripState])
                {
                    char suffix[24]; Bsnprintf(suffix,sizeof(suffix),"-state-%02d",gripState);
                    gripPrefix=std::string(prefix)+suffix;
                    gripCaptures[gripState]=true;
                }
        }
        if (gripLog && !modelCount && gripPrefix.empty())
            LOG_F(INFO,"OpenXR floating hands: serial=%llu state=%d mask=%u left=%d right=%d capture=0.",
                  (unsigned long long)frame.serial,gripState,gripMask,grips[0].state,grips[1].state);
        if (good && (modelCount || !gripPrefix.empty()))
        {
            attemptedHandModel=modelCount!=0;
            // AA enters gameplay after its own controller selector, so the
            // ordinary frame60 diagnostic can precede the first eligible model.
            // Capture the first actual accepted AA model, without advancing it.
            // An explicit switch diagnostic also captures at most eight
            // accepted family changes; it never advances native weapon state.
            static bool capturedAAModel;
            static XRWeaponFamily capturedAAFamily=XRWeaponFamily::Unsupported;
            static unsigned familyCaptures;
            bool const captureFamily=sdlayer_getenv_cached("EDUKE32_XR_TEST_MODEL_SWITCH")!=nullptr;
            bool const familyChanged=captureFamily && familyCaptures<8
                && handModel.presentation.family!=capturedAAFamily;
            if (weaponModel && aaWeaponFamily(handModel.presentation.family) && (!capturedAAModel || familyChanged)
                && sdlayer_getenv_cached("EDUKE32_XR_TEST_MODELS"))
                if (auto prefix=sdlayer_getenv_cached("EDUKE32_XR_MODEL_OUTPUT"))
                {
                    char suffix[32]={};
                    if (captureFamily)
                    {
                        Bsnprintf(suffix,sizeof(suffix),"-family-%02u",familyCaptures);
                        LOG_F(INFO,"OpenXR hand model family capture: serial=%llu family=%u index=%u.",
                              (unsigned long long)frame.serial,unsigned(handModel.presentation.family),familyCaptures);
                        ++familyCaptures;
                    }
                    modelAnimationCapture=std::string(prefix)+suffix;
                    if (auto weaponPrefix=sdlayer_getenv_cached("EDUKE32_XR_WEAPON_OUTPUT"))
                        weaponAnimationCapture=std::string(weaponPrefix)+suffix;
                    capturedAAModel=true;
                    capturedAAFamily=handModel.presentation.family;
                }
            // Preserve the existing per-weapon diagnostic when both select
            // the same frame. Observe this grip state again on a later frame.
            if (!gripPrefix.empty() && !modelAnimationCapture.empty())
            {
                gripPrefix.clear(); gripCaptures[gripState]=false; lastGripState=-1;
            }
            char const *modelPrefix=!gripPrefix.empty() ? gripPrefix.c_str()
                : !modelAnimationCapture.empty() ? modelAnimationCapture.c_str()
                : worldFrames==59 ? sdlayer_getenv_cached("EDUKE32_XR_MODEL_OUTPUT") : nullptr;
            bool const modelCapture=modelPrefix!=nullptr;
            bool const gripCapture=!gripPrefix.empty();
            if (gripCapture && sdlayer_getenv_cached("EDUKE32_XR_TEST_MOUNT_WALL"))
                crosshairViews.diagnosticCrosshairPrefix=gripPrefix+"-crosshair";
            static unsigned mountStreamSamples;
            bool const mountStream=worldFrames>=60 && mountStreamSamples<240 && weaponModel
                && crosshairViews.weapon.valid && (gripMask & (1u<<crosshairViews.weapon.hand))
                && sdlayer_getenv_cached("EDUKE32_XR_TEST_MOUNT_STREAM");
            if (gripLog)
                LOG_F(INFO,"OpenXR floating hands: serial=%llu state=%d mask=%u left=%d right=%d capture=%d.",
                      (unsigned long long)frame.serial,gripState,gripMask,grips[0].state,grips[1].state,gripCapture);
            if (modelCapture && weaponModel && sdlayer_getenv_cached("EDUKE32_XR_TEST_MODEL_ANIMATION"))
                LOG_F(INFO,"OpenXR hand model sample: serial=%llu counter=%d reloading=%d frame=%d.",
                      (unsigned long long)frame.serial,handModel.presentation.counter,
                      handModel.presentation.reloading,handModel.context.cframe);
            auto const captureModels = [&](char const *suffix) {
                auto const prefix=modelPrefix;
                return !prefix
                    || runtime->captureFrame((std::string(prefix)+suffix).c_str(),false,error,true);
            };
            float modelMatrices[2][MaxWorldModels][16]{}, modelProjections[2][16]{};
            float oracleMatrices[2][MaxWorldModels][16]{}, oracleProjections[2][16]{};
            bool oracleSamples[2]{}, oracleCompared[2]{};
            auto const drawHandModel = [&](bool collect,NativeOracleTarget *oracle=nullptr) {
                bool accepted=true;
                if (!collect && !(good=runtime->resolveFoveation(error))) return false;
                for (unsigned i=0;i<2 && good;++i)
                {
                    good=runtime->bindEye(i,error);
                    if (!good) break;
                    if (oracle && !oracle->copyEye(i,error)) { good=false; break; }
                    videoSetViewableArea(0,0,xdim-1,ydim-1);
                    eyeState(eyes[i]);
                    if (collect && !polymost_xrBeginCollection(POLYMOST_XR_MODELS,i)) return false;
                    int const scriptVisibility=g_visibility, scriptParallax=parallaxvisibility;
                    g_visibility=frozenVisibility; parallaxvisibility=frozenParallax;
                    renderPrepareMasksQ16(eyes[i].camera.pos.x,eyes[i].camera.pos.y,eyes[i].camera.pos.z,
                                         eyes[i].camera.angle,eyes[i].camera.horizon,eyes[i].camera.sector);
                    g_visibility=scriptVisibility; parallaxvisibility=scriptParallax;
                    if (i==1 && testFailure("model-eye-1"))
                    { good=false; error="injected held-model failure before second eye"; break; }
                    for (unsigned index=0;index<modelCount && good;++index)
                    {
                        auto &model=*models[index];
                        worldModelMatrix(model,eyes[i]);
                        if (modelCapture || mountStream)
                        {
                            float projection[16]; glGetFloatv(GL_PROJECTION_MATRIX,projection);
                            if (oracle)
                            {
                                Bmemcpy(oracleMatrices[i][index],model.context.modelToEye,sizeof(projection));
                                Bmemcpy(oracleProjections[i],projection,sizeof(projection)); oracleSamples[i]=true;
                            }
                            else if (oracleSamples[i])
                            {
                                if (Bmemcmp(oracleMatrices[i][index],model.context.modelToEye,sizeof(projection))
                                    || Bmemcmp(oracleProjections[i],projection,sizeof(projection)))
                                { good=false; error="native model oracle transform changed"; break; }
                                oracleCompared[i]=true;
                            }
                            Bmemcpy(modelMatrices[i][index],model.context.modelToEye,sizeof(projection));
                            Bmemcpy(modelProjections[i],projection,sizeof(projection));
                        }
                        good=polymost_xrBeginModelDraw(model.context.shade,model.context.palette,model.sector);
                        if (good)
                        {
                            good=polymost_md3drawcontext(&model.context)!=0;
                            polymost_xrEndModelDraw();
                        }
                        if (!good) error="native held-model emission failed";
                        if (good && oracle && gripCapture)
                        {
                            auto const prefix=std::string(modelPrefix)+"-instance-"+std::to_string(model.context.instance)
                                +"-reference-"+(i ? "right" : "left");
                            good=eduke_xr::captureFramebuffer((prefix+".ppm").c_str(),xdim,ydim,error)
                                && eduke_xr::captureFramebufferDepth((prefix+"-depth.bin").c_str(),xdim,ydim,error);
                        }
                    }
                    if (good && oracle)
                    {
                        auto const prefix=std::string(modelPrefix)+"-reference-"+(i ? "right" : "left");
                        good=eduke_xr::captureFramebuffer((prefix+".ppm").c_str(),xdim,ydim,error)
                            && eduke_xr::captureFramebufferDepth((prefix+"-depth.bin").c_str(),xdim,ydim,error);
                    }
                    if (collect && polymost_xrEndCollection(i)!=POLYMOST_XR_COLLECT_OK) accepted=false;

                }
                return good && accepted;
            };
            good=captureModels("-before");
            auto const forceReference=sdlayer_getenv_cached("EDUKE32_XR_TEST_MODELS_TWO_PASS");
            if (good && modelCount && singlePass && !(forceReference && !Bstrcmp(forceReference,"1")))
            {
                if (modelCapture)
                {
                    NativeOracleTarget oracle;
                    drawHandModel(false,&oracle);
                }
                if (sdlayer_getenv_cached("EDUKE32_XR_TEST_FAIL"))
                    SDL_setenv("EDUKE32_XR_TEST_MODELS_ARMED",worldFrames==59 ? "1" : "0",1);
                bool committed=drawHandModel(true);
                if (good) good=captureModels("-collected");
                if (committed && good)
                {
                    good=bindStereo(runtime,error);
                    if (good)
                    {
                        committed=polymost_xrReplayCollection()==POLYMOST_XR_COLLECT_OK;
                        if (committed)
                        {
                            usedModelMultiview=true;
                            if (modelCapture && (gripCapture || sdlayer_getenv_cached("EDUKE32_XR_TEST_MODELS")))
                            {
                                auto const stats=polymost_xrCollectionStats();
                                LOG_F(INFO,"OpenXR hand model single-pass: paired=%u eyeOnly=%u shared=%u sharedVertices=%u.",
                                      stats.pairedCalls,stats.eyeOnlyCalls,stats.sharedModelCalls,stats.sharedModelVertices);
                                if (gripCapture)
                                    LOG_F(INFO,"OpenXR floating replay: serial=%llu instances=%u paired=%u eyeOnly=%u shared=%u vertices=%u.",
                                          (unsigned long long)frame.serial,modelCount,stats.pairedCalls,stats.eyeOnlyCalls,
                                          stats.sharedModelCalls,stats.sharedModelVertices);
                            }
                        }
                        else if (polymost_xrReplaySubmitted())
                        { good=false; error=std::string("model replay failed after submission: ")+polymost_xrCollectionReason(); }
                    }
                }
                if (!committed && good)
                {
                    static unsigned reported;
                    if (reported<3 || worldFrames==59)
                    { LOG_F(INFO,"OpenXR hand model uses two-pass oracle: %s.",polymost_xrCollectionReason()); ++reported; }
                    polymost_xrDiscardCollection();
                    drawHandModel(false);
                }
                polymost_xrDiscardCollection();
            }
            else if (good) drawHandModel(false);
            if (good) good=captureModels("-after");
            if (good)
            {
                usedHandModel=modelCount!=0;
                if (exactWeapon)
                {
                    handModelReceipt={runtime,runtime->generation(),frame.serial,myconnectindex,handModel.presentation,0,false};
                    if (aaWeaponFamily(handModel.presentation.family)) polymost_xrWeaponTileConsumer=consumeAAWeaponTile;
                }
                if (oracleCompared[0] && oracleCompared[1]) LOG_F(INFO,"OpenXR hand model oracle inputs: identical=1.");
                if (mountStream)
                {
                    ++mountStreamSamples;
                    int const hand=crosshairViews.weapon.hand;
                    auto const &g=rawInput.hands[hand].gripPose; auto const &a=rawInput.hands[hand].aimPose.orientation;
                    auto const &v=frame.views[1]; auto const &q=v.pose.orientation; auto const &p=v.pose.position;
                    LOG_F(INFO,"OpenXR mount stream: serial=%llu tick=%u hand=%d clamped=%d grip=%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g aim=%.9g,%.9g,%.9g,%.9g.",
                          (unsigned long long)frame.serial,g_moveThingsCount,hand,crosshairViews.weapon.clamped,
                          g.orientation.x,g.orientation.y,g.orientation.z,g.orientation.w,g.position.x,g.position.y,g.position.z,a.x,a.y,a.z,a.w);
                    LOG_F(INFO,"OpenXR mount stream view: pose=%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g fov=%.9g,%.9g,%.9g,%.9g.",
                          q.x,q.y,q.z,q.w,p.x,p.y,p.z,v.fov.angleLeft,v.fov.angleRight,v.fov.angleUp,v.fov.angleDown);
                    float const *values[]={handModel.context.modelToEye,grips[hand].context.modelToEye,modelProjections[1]};
                    char const *names[]={"weapon","hand","projection"};
                    for (unsigned n=0;n<3;++n)
                    {
                        auto const m=values[n];
                        LOG_F(INFO,"OpenXR mount stream %s: values=%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g.",names[n],
                              m[0],m[1],m[2],m[3],m[4],m[5],m[6],m[7],m[8],m[9],m[10],m[11],m[12],m[13],m[14],m[15]);
                    }
                }
                if (modelCapture && weaponModel && sdlayer_getenv_cached("EDUKE32_XR_TEST_MODELS"))
                    for (unsigned i=0;i<2;++i)
                    {
                        LOG_F(INFO,"OpenXR hand model: eye=%u model=%d root=%d,%d,%d direction=%d,%d,%d.",i,
                              handModel.context.modelid,handModel.root.x,handModel.root.y,handModel.root.z,
                              handModel.shot.direction[0],handModel.shot.direction[1],handModel.shot.direction[2]);
                        if (crosshairViews.weapon.selected)
                        {
                            auto const &visual=crosshairViews.weapon;
                            auto const &p=rawInput.hands[visual.hand].gripPose.position;
                            auto const &q=rawInput.hands[visual.hand].aimPose.orientation;
                            LOG_F(INFO,"OpenXR pistol mount pose: eye=%u hand=%d grip=%.9g,%.9g,%.9g aim=%.9g,%.9g,%.9g,%.9g.",
                                  i,visual.hand,p.x,p.y,p.z,q.x,q.y,q.z,q.w);
                            if (i==0)
                            {
                                LOG_F(INFO,"OpenXR pistol mount render: serial=%llu hand=%d body=%d,%d,%d,%d,%d,%d clamped=%d.",
                                      (unsigned long long)frame.serial,visual.hand,body.pos.x,body.pos.y,body.pos.z,
                                      body.angle,body.horizon,body.sector,visual.clamped);
                                if (sdlayer_getenv_cached("EDUKE32_XR_TEST_MOUNT_WALL"))
                                {
                                    auto const tracking=multiply(pitchRoll(nativePitch(body.horizon),body.roll),inverseYaw);
                                    LOG_F(INFO,"OpenXR mount collision: serial=%llu root=%d,%d,%d correction=%d,%d,%d origin=%.9g,%.9g,%.9g tracking=%.9g,%.9g,%.9g,%.9g yaw=%.9g local=%.9g,%.9g,%.9g.",
                                          (unsigned long long)frame.serial,visual.root.x,visual.root.y,visual.root.z,
                                          visual.correction.x,visual.correction.y,visual.correction.z,origin.x,origin.y,origin.z,
                                          tracking.x,tracking.y,tracking.z,tracking.w,fix16_to_float(body.angle)*Pi/1024.f,
                                          visual.pose.position.x,visual.pose.position.y,visual.pose.position.z);
                                }
                            }
                        }
                        float const *a=modelMatrices[i][0];
                        LOG_F(INFO,"OpenXR hand model matrix: eye=%u values=%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g.",i,
                              a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7],a[8],a[9],a[10],a[11],a[12],a[13],a[14],a[15]);
                        a=modelProjections[i];
                        LOG_F(INFO,"OpenXR hand model projection: eye=%u values=%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g.",i,
                              a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7],a[8],a[9],a[10],a[11],a[12],a[13],a[14],a[15]);
                    }
                if (gripCapture)
                {
                    for (unsigned i=0;i<2;++i)
                    {
                        auto const &p=frame.views[i].pose; auto const &f=frame.views[i].fov;
                        LOG_F(INFO,"OpenXR floating eye: serial=%llu eye=%u pose=%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g fov=%.9g,%.9g,%.9g,%.9g.",
                              (unsigned long long)frame.serial,i,p.orientation.x,p.orientation.y,p.orientation.z,p.orientation.w,
                              p.position.x,p.position.y,p.position.z,f.angleLeft,f.angleRight,f.angleUp,f.angleDown);
                        float const *a=modelProjections[i];
                        LOG_F(INFO,"OpenXR floating projection: serial=%llu eye=%u values=%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g.",
                              (unsigned long long)frame.serial,i,a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7],a[8],a[9],a[10],a[11],a[12],a[13],a[14],a[15]);
                    }
                    for (unsigned index=0;index<modelCount;++index)
                    {
                        int const hand=models[index]->context.instance-1;
                        if (hand<0 || hand>1) continue;
                        auto const &g=grips[hand]; auto const &p=g.pose;
                        LOG_F(INFO,"OpenXR floating hand: serial=%llu hand=%d model=%d frame=%d root=%d,%d,%d pivot=%.9g,%.9g,%.9g pose=%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g.",
                              (unsigned long long)frame.serial,hand,g.context.modelid,g.context.cframe,g.root.x,g.root.y,g.root.z,g.pivot.x,g.pivot.y,g.pivot.z,
                              p.orientation.x,p.orientation.y,p.orientation.z,p.orientation.w,p.position.x,p.position.y,p.position.z);
                        for (unsigned i=0;i<2;++i)
                        {
                            float const *a=modelMatrices[i][index];
                            LOG_F(INFO,"OpenXR floating matrix: serial=%llu hand=%d eye=%u values=%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g.",
                                  (unsigned long long)frame.serial,hand,i,a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7],a[8],a[9],a[10],a[11],a[12],a[13],a[14],a[15]);
                        }
                    }
                }
            }
        }
        // Keep this frame's models for next frame's mirrors (the body with its head shown).
        mirrorModels.clear(); mirrorHasBody=false;
        mirrorRemoteSprites=remoteBodySprites;
        for (unsigned index=0;index<modelCount;++index)
        {
            mirrorModels.push_back(*models[index]);
            if (models[index]==&ikBody)
            {
                mirrorModels.back().context.vertices=ikMirrorVertices();
                mirrorHasBody=true;
            }
            else if (models[index]==&bodyModel)
            {
                mirrorModels.back().context.hiddenSurfaces=0;
                mirrorHasBody=true;
            }
        }
        lap(xrTiming.models);
        auto const maskPrefix=sdlayer_getenv_cached("EDUKE32_XR_TEST_MASK_ORACLE");
        bool const maskCapture=maskPrefix && maskPrefix[0] && singlePass && !fixtureTest && worldFrames==59;
        auto const drawMasks = [&](bool collect,NativeOracleTarget *oracle=nullptr) {
            bool accepted=true;
            if (!collect && !(good=runtime->resolveFoveation(error))) return false;
            for (unsigned i=0;i<2 && good;++i)
            {
                auto const &eye=eyes[i];
                good=runtime->bindEye(i,error);
                if (!good) return false;
                if (oracle && !oracle->copyEye(i,error)) { good=false; return false; }
                for (unsigned pass=0;pass<eye.passCount() && good;++pass)
                {
                auto const &view=eye.passes[pass];
                videoSetViewableArea(0,0,xdim-1,ydim-1);
                eyeState(eye,pass);
                // Begin before camera preparation, which captures this eye's
                // projection. Native sorting/animation of tiles stays intact.
                if (collect && !polymost_xrBeginCollection(POLYMOST_XR_MASKS,i))
                    return false; // Preflight rejection must skip editor/direct paths.
                int const scriptVisibility=g_visibility, scriptParallax=parallaxvisibility;
                g_visibility=frozenVisibility; parallaxvisibility=frozenParallax;
                renderPrepareMasksQ16(view.camera.pos.x,view.camera.pos.y,view.camera.pos.z,
                                     view.camera.angle,view.camera.horizon,view.camera.sector);
                g_visibility=scriptVisibility; parallaxvisibility=scriptParallax;
                if (!pass)
                {
                    polymost_xrRelativeWorldToClip(crosshairViews.matrix[i]);
                    crosshairViews.eye[i]=eye.camera.pos;
                }
                if (testArtClock()) totalclocklock=1;
                spritesortcnt=pristine.size();
                std::copy(pristine.begin(),pristine.end(),tsprite);
                for (int j=0;j<spritesortcnt;++j)
                    if (!(membership[j] & (1u<<(i*2+pass)))) tsprite[j].xrepeat=tsprite[j].yrepeat=0;
                maskwallcnt=view.walls.size();
                for (int j=0;j<maskwallcnt;++j) { maskwall[j]=j; thewall[j]=view.walls[j]; }
                if (maskCapture) polymost_xrObserveMaskInput(i,oracle!=nullptr);
                if (!collect) polymost_xrMeasureNativeMasks(i,g_frameCounter);
                renderDrawMasks();
                if (maskCapture) polymost_xrObserveMaskInput(-1,false);
                if (!collect) polymost_xrMeasureNativeMasks(-1,g_frameCounter);
                if (oracle && good)
                {
                    auto const prefix=std::string(maskPrefix)+"-reference-"+(i ? "right" : "left");
                    good=eduke_xr::captureFramebuffer((prefix+".ppm").c_str(),xdim,ydim,error)
                        && eduke_xr::captureFramebufferDepth((prefix+"-depth.bin").c_str(),xdim,ydim,error);
                }
                // Remaining draws in a rejected traversal stay suppressed.
                // A rejected begin for the next eye skips that traversal.
                if (collect && polymost_xrEndCollection(i) != POLYMOST_XR_COLLECT_OK)
                    accepted=false;
                }
            }
            return good && accepted;
        };
        if (singlePass && good)
        {
            char const *failure=sdlayer_getenv_cached("EDUKE32_XR_TEST_FAIL");
            bool const maskFault=failure && !Bstrncmp(failure,"mask-",5);
            if (fixtureTest) SDL_setenv("EDUKE32_XR_TEST_MASK_PROBE_ARMED",g_frameCounter==12 ? "1" : "0",1);
            if (maskFault)
                SDL_setenv("EDUKE32_XR_TEST_MASK_ARMED",
                           (sdlayer_getenv_cached("EDUKE32_XR_TEST_MASK_WITH_MODEL") ? usedHandModel && worldFrames==59
                            : (!fixtureTest || g_frameCounter == 12)) ? "1" : "0",1);
            auto const captureCollection = [&](char const *suffix) {
                auto const prefix=maskCapture ? maskPrefix : sdlayer_getenv_cached("EDUKE32_XR_TEST_CAPTURE");
                return !prefix || runtime->captureFrame((std::string(prefix)+suffix).c_str(),false,error,true);
            };
            bool const snapshot=maskCapture || (fixtureTest && g_frameCounter == 12 && sdlayer_getenv_cached("EDUKE32_XR_TEST_MASK_SNAPSHOT"));
            if (snapshot) good=captureCollection("-mask-before");
            if (maskCapture && good)
            {
                NativeOracleTarget oracle;
                drawMasks(false,&oracle);
            }
            bool committed=good && drawMasks(true);
            // Read both layers before fallback/replay can hide a capture leak.
            if (snapshot && good) good=captureCollection("-mask-after");
            if (committed && good)
            {
                good=bindStereo(runtime,error);
                if (good)
                {
                    committed=polymost_xrReplayCollection() == POLYMOST_XR_COLLECT_OK;
                    if (committed)
                    {
                        usedMaskMultiview=true;
                        static bool reported;
                        if (!reported || g_frameCounter == 12 || maskCapture
                            || (fixtureTest && g_frameCounter == 13 && testFailure("mask-voxel-cold")))
                        {
                            auto const stats=polymost_xrCollectionStats();
                            LOG_F(INFO,"OpenXR masks single-pass: frame=%u paired=%u eyeOnly=%u pairedVertices=%u eyeOnlyVertices=%u masks=%u translucent=%u depthOnly=%u depthWriteOff=%u voxels=%u voxelsPaired=%u indexedVoxelIndices=%llu",
                                  unsigned(g_frameCounter),stats.pairedCalls,stats.eyeOnlyCalls,stats.pairedVertices,stats.eyeOnlyVertices,
                                  stats.maskCalls,stats.translucentCalls,stats.depthOnlyCalls,stats.depthWriteOffCalls,
                                  stats.voxelCalls,stats.voxelPairedCalls,(unsigned long long)stats.voxelIndexedIndices);
                            reported=true;
                        }
                    }
                    else if (polymost_xrReplaySubmitted())
                    {
                        error=std::string("mask replay failed after draw submission: ")+polymost_xrCollectionReason();
                        good=false;
                    }
                }
            }
            if (maskCapture && good && committed)
            {
                good=captureCollection("-replayed");
                if (good) LOG_F(INFO,"OpenXR native mask oracle replay captured: serial=%llu.",(unsigned long long)frame.serial);
            }
            if (!committed && good)
            {
                static unsigned reported;
                if (reported < 3 || (fixtureTest && g_frameCounter == 12))
                {
                    LOG_F(INFO,"OpenXR masks candidate uses two-pass oracle: %s (frame=%u)",
                          polymost_xrCollectionReason(),unsigned(g_frameCounter));
                    ++reported;
                }
                polymost_xrDiscardCollection();
                // Opaque pixels and once-animated pristine sprites are still
                // authoritative. Never regenerate rooms after arbitrary CON.
                drawMasks(false);
            }
            polymost_xrDiscardCollection();
        }
        else if (good) drawMasks(false);
        lap(xrTiming.masks);
        if (good && fixtureTest && g_frameCounter == 12)
        {
            if (auto prefix=sdlayer_getenv_cached("EDUKE32_XR_TEST_CAPTURE"))
            {
                good=runtime->captureFrame(prefix,false,error,true);
                if (good)
                    LOG_F(INFO,"XR %s eyes captured at logical frame 12 (offscreen, no projection submission).",zeroTest ? "zero-IPD" : "stereo-fixture");
            }
        }
        if (good && !fixtureTest && worldFrames == 59)
        {
            if (auto prefix=sdlayer_getenv_cached("EDUKE32_XR_WORLD_OUTPUT"))
                good=runtime->captureFrame(prefix,false,error,overlayEnabled());
        }
        // Test hook: a harness writes an output prefix into the request file;
        // the next world frame captures both eyes there and removes the file.
        // With UI overlays the final composited frame is captured at
        // presentation instead (sdlayer_xr_presentMenu).
        if (good && !fixtureTest && !overlayEnabled())
            if (auto request=sdlayer_getenv_cached("EDUKE32_XR_CAPTURE_REQUEST"))
                if (FILE *file=std::fopen(request,"r"))
                {
                    char prefix[1024]={};
                    bool const named=std::fgets(prefix,sizeof(prefix),file)!=nullptr;
                    std::fclose(file);
                    std::remove(request);
                    prefix[strcspn(prefix,"\r\n")]=0;
                    if (named && prefix[0])
                    {
                        good=runtime->captureFrame(prefix,false,error,true);
                        LOG_F(INFO,"OpenXR capture request: serial=%llu prefix=%s passes=%u,%u roll=%.4f,%.4f horizon=%.3f,%.3f ok=%d.",
                              (unsigned long long)frame.serial,prefix,eyes[0].passCount(),eyes[1].passCount(),
                              eyes[0].camera.roll,eyes[1].camera.roll,fix16_to_float(eyes[0].camera.horizon),
                              fix16_to_float(eyes[1].camera.horizon),int(good));
                    }
                }
        if (good) good=runtime->mirrorEye(0,error);
    }
    install(logical);
    polymost_xrProjectionReset();
    polymost_xrSetStereoViews(2,nullptr);
    videoSetViewableArea(oldStart.x,oldStart.y,oldEnd.x,oldEnd.y);
    renderSetAspect(oldRange,oldAspect);
    std::string endError;
    bool const deferPresentation=good && !fixtureTest && overlayEnabled();
    crosshairViews.valid=deferPresentation;
    bool const frameFinished=deferPresentation || runtime->finishFrame(good && !fixtureTest,endError);
    if (!frameFinished) { good=false; error += " "+endError; }
    if (!good && fixtureTest && testFailure("mask-voxel-replay-after"))
        LOG_F(INFO,"OpenXR voxel fault frame canceled: serial=%llu submitted=%llu emptyFinished=%d.",
              (unsigned long long)frame.serial,(unsigned long long)runtime->lastSubmittedSerial(),int(frameFinished));
    if (deferPresentation)
    {
        presentationRuntime=runtime; presentationGeneration=runtime->generation();
        worldReceipt={runtime,runtime->generation(),frame.serial,usedMultiview,usedMaskMultiview,!usedHandModel || usedModelMultiview,usedHandModel};
    }
    // Display-end callbacks must not observe the right eye's renderer globals.
    // Preserve script visibility mutations while rebuilding native derived fog.
    int const scriptVisibility=g_visibility, scriptParallax=parallaxvisibility;
    g_visibility=frozenVisibility; parallaxvisibility=frozenParallax;
    renderPrepareMasksQ16(logical.pos.x,logical.pos.y,logical.pos.z,
                         logical.angle,logical.horizon,logical.sector);
    g_visibility=scriptVisibility; parallaxvisibility=scriptParallax;
    if (!good)
    {
        polymost_xrWeaponTileConsumer=nullptr;
        handModelReceipt={};
        if (attemptedHandModel && sdlayer_getenv_cached("EDUKE32_XR_TEST_MODELS"))
            LOG_F(INFO,"OpenXR hand model frame canceled: serial=%llu submitted=%llu.",
                  (unsigned long long)frame.serial,(unsigned long long)runtime->lastSubmittedSerial());
        sdlayer_xr_disableWorld(error.c_str());
    }
    else
    {
        if (!deferPresentation) accountWorldFrame(usedMultiview,usedMaskMultiview,fixtureTest);
    }
    // Native Polymost appends to these arrays rather than resetting the sprite
    // count. Also clear on an aborted pass before fallback/next-frame rendering.
    spritesortcnt=0;
    maskwallcnt=0;
    // Before animation a native fallback is safe. After it, the logical pass
    // must be consumed even on failure so CON/persistent state cannot run twice.
    if (timing)
    {
        xrTiming.total+=xrNowMs()-timingStart;
        if (++xrTiming.frames==120 && sdlayer_getenv_cached("EDUKE32_XR_TEST_TIMING"))
        {
            double const n=xrTiming.frames;
            LOG_F(INFO,"OpenXR CPU ms/frame: opaque=%.2f animate=%.2f models=%.2f masks=%.2f world total=%.2f.",
                  xrTiming.opaque/n,xrTiming.animate/n,xrTiming.models/n,xrTiming.masks/n,xrTiming.total/n);
            xrTiming={};
        }
    }
    return good || animated;
}

void G_XRLocalShot(int projecTile, bool offHand)
{
    auto &shotFlash=handFlashes[offHand];
    auto const p=g_player[myconnectindex].ps;
    if (!p || projecTile==KNEE) return;
    auto const &casings=gameProfile().casingTiles;   // shell casings are shot from the player too
    if (std::find(casings.begin(),casings.end(),projecTile)!=casings.end()) return;
#ifndef EDUKE32_STANDALONE
    if (projecTile==SHELL || projecTile==SHOTGUNSHELL) return;
#endif
    shotFlash.at=double(timerGetNanoTicks())/double(timerGetNanoTickRate());
    shotFlash.weapon=p->curr_weapon;
    ++shotFlash.count;
}
#endif

#ifdef USE_OPENXR
float G_XRFatWidth() { return float(vr_fatwidth)/100.f; }
#endif

#ifdef USE_OPENXR
// Long menu lists (the Mods menu): a flick of the right stick up or down pages the list (-1 up, 1 down), once per
// flick, re-armed near the centre (the left stick and the laser move the selection).
int G_XRMenuPageFlick()
{
    static bool armed=true;
    auto const &h=rawInput.hands[1];
    float const y=h.stickActive ? h.stick.y : 0.f, x=h.stickActive ? h.stick.x : 0.f;
    if (armed && std::fabs(y)>.7f && std::fabs(x)<.6f) { armed=false; return y>0.f ? -1 : 1; }
    if (std::fabs(y)<.3f) armed=true;
    return 0;
}
#endif
