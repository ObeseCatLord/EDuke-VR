// SPDX-License-Identifier: GPL-2.0-only
#include "duke3d.h"
#include "vrshoot.h"
#include <algorithm>
#include <vector>
#include <cmath>

namespace
{
struct ShotState
{
    VRShotInput input; uint32_t at=0; bool blocked=true; int usedThrow=-1; int32_t usedThrowClock=0;
    // The swing as the game last saw it, kept for `latch` of the game's own tics from its arrival
    // (G_VRMeleePressInput): a client that stalls or stops sending it early still gets its hit frame.
    VRMeleeInput swing, swingStart; int swingTics=0; int swingSequence=-1;
    bool offShot=false;   // inside an akimbo shot that leaves from the off hand (G_VRAkimboScope)
    // Revolver fanning: the last valid sample's fan block and aim, kept across a slow client's placeholder samples
    // (a client sends an empty one when its own is stale): the fan is a held state, not a shot.
    VRFanInput fan; int16_t fanDirection[3] {}; uint32_t fanAt=0;
};
ShotState shots[MAXPLAYERS];
// The sample a shot of this player uses: the off hand's pose replaces the weapon hand's during an off-hand akimbo shot.
VRShotInput effectiveInput(int player)
{
    auto input=shots[player].input;
    if (shots[player].offShot)
        for (int i=0;i<3;++i) { input.offset[i]=input.akimbo.offset[i]; input.direction[i]=input.akimbo.direction[i]; }
    return input;
}
constexpr int MaxReach=VRShotMaxReach;
constexpr uint32_t MaxAge=30; // .25s on the existing120Hz native clock.
// A frame hitch delays samples without invalidating tracking; only a long gap
// (pause, reconnect) re-arms the trigger release gate.
constexpr uint32_t ReleaseGapAge=240;
}

bool G_VRValidateShot(VRShotInput const &input)
{
    if (!(input.flags & VRShotEnabled) && input.flags) return false;
    // A throw speed needs a valid hand sample to carry its direction.
    if ((input.flags & VRShotThrowMask) && !(input.flags & VRShotValid)) return false;
    if (!(input.flags & VRShotValid))
    {
        for (int i=0;i<3;++i) if (input.offset[i] || input.direction[i] || input.head[i]) return false;
        // Without a hand pose only the Swing-mode flag itself may be sent.
        return input.use==0 && !(input.melee.flags & ~VRMeleeMode) && input.melee.actor==-1 && input.melee.input==255 && !input.melee.latch
            && !input.akimbo.rules && !input.akimbo.flags && !input.fan.flags;
    }
    auto const unit=[](int16_t const *v) {
        int64_t length=0;
        for (int i=0;i<3;++i) length+=int64_t(v[i])*v[i];
        return length>=int64_t(32700)*32700 && length<=int64_t(32800)*32800;
    };
    // The head direction is optional (all zero: kicks keep the body's angle).
    if ((input.head[0] || input.head[1] || input.head[2]) && !unit(input.head)) return false;
    if (input.use>2048) return false;
    int64_t const x=input.offset[0], y=input.offset[1], z=input.offset[2];
    // Unequal Build scales, checked without integer truncation or overflow.
    if ((x*x+y*y)*256+z*z > int64_t(MaxReach)*MaxReach*256) return false;
    auto const &m=input.melee;
    if (m.flags & ~(VRMeleeMode|VRMeleeSwing|VRMeleeThrow|VRMeleeBlock|VRMeleeFan) || m.scale>VRMeleeScaleMax) return false;
    if ((m.flags & VRMeleeFan) && (m.flags & VRMeleeSwing)) return false;
    if (m.actor<-1 || m.actor>=MAXTILES || (m.input!=255 && m.input>=NUMGAMEFUNCTIONS)) return false;
    if (m.flags & (VRMeleeSwing|VRMeleeThrow))
    {
        int64_t const mx=m.origin[0], my=m.origin[1], mz=m.origin[2];
        if ((mx*mx+my*my)*256+mz*mz > int64_t(MaxReach)*MaxReach*256 || !unit(m.to)) return false;
        if ((m.flags & VRMeleeSwing) && !unit(m.from)) return false;
    }
    auto const &f=input.fan;
    if ((f.flags & ~VRFanBuiltin) || (f.flags ? (f.var<0 || f.var>=g_gameVarCount) : (f.var!=-1 || f.lock))) return false;
    auto const &a=input.akimbo;
    if ((a.rules & ~VRAkimboRules) || (a.flags & ~VRAkimboFlags)) return false;
    if ((a.rules & VRAkimboVar) ? (a.var<0 || a.var>=MAXGAMEVARS) : (a.var!=-1 || a.value)) return false;
    if ((a.flags & (VRAkimboLeft|VRAkimboRight)) && !(a.flags & VRAkimboSplit)) return false;
    if ((a.flags & VRAkimboSplit) && (!(a.flags & VRAkimboOffValid) || !a.rules)) return false;
    if (a.flags & VRAkimboOffValid)
    {
        int64_t const ax=a.offset[0], ay=a.offset[1], az=a.offset[2];
        if ((ax*ax+ay*ay)*256+az*az > int64_t(MaxReach)*MaxReach*256 || !unit(a.direction)) return false;
    }
    else for (int i=0;i<3;++i) if (a.offset[i] || a.direction[i]) return false;
    return unit(input.direction);
}

namespace
{
// Melee block after the 22-byte base sample: 7 bytes, then origin, from, to, actor (int16 little endian), input, latch.
template <typename Visit> void visitMelee(VRMeleeInput &m, Visit &&visit)
{
    visit.u8(m.flags); visit.u8(m.sequence); visit.u8(m.speed); visit.u8(m.scale);
    visit.u8(m.front); visit.u8(m.back); visit.u8(m.radius);
    for (auto &v:m.origin) visit.s16(v);
    for (auto &v:m.from) visit.s16(v);
    for (auto &v:m.to) visit.s16(v);
    visit.s16(m.actor);
    visit.u8(m.input);
    visit.u8(m.latch);
}
// Akimbo block after the melee block: rules, flags, var, value, offset, direction (int16 little endian).
template <typename Visit> void visitAkimbo(VRAkimboInput &a, Visit &&visit)
{
    visit.u8(a.rules); visit.u8(a.flags); visit.s16(a.var); visit.s16(a.value);
    for (auto &v:a.offset) visit.s16(v);
    for (auto &v:a.direction) visit.s16(v);
}
// Fan block after the akimbo block: flags, var, lock.
template <typename Visit> void visitFan(VRFanInput &f, Visit &&visit) { visit.u8(f.flags); visit.s16(f.var); visit.s16(f.lock); }
struct ShotWriter
{
    uint8_t *at;
    void u8(uint8_t v) { *at++=v; }
    void s16(int16_t v) { *at++=uint8_t(uint16_t(v)); *at++=uint8_t(uint16_t(v)>>8); }
};
struct ShotReader
{
    uint8_t const *at;
    void u8(uint8_t &v) { v=*at++; }
    void s16(int16_t &v) { v=int16_t(uint16_t(at[0]|(at[1]<<8))); at+=2; }
};
}

bool G_VRDecodeShot(uint8_t const *bytes, size_t size, VRShotInput &input)
{
    if (size!=VRShotWireSize || bytes[0]!=5) return false;
    VRShotInput decoded; decoded.flags=bytes[1];
    for (int i=0;i<9;++i)
    {
        uint16_t const word=uint16_t(bytes[2+i*2])|(uint16_t(bytes[3+i*2])<<8);
        int const value=word<32768 ? int(word) : int(word)-65536;
        (i<3 ? decoded.offset[i] : i<6 ? decoded.direction[i-3] : decoded.head[i-6])=int16_t(value);
    }
    decoded.use=uint16_t(bytes[20])|(uint16_t(bytes[21])<<8);
    visitMelee(decoded.melee,ShotReader{bytes+22});
    visitAkimbo(decoded.akimbo,ShotReader{bytes+22+29});
    visitFan(decoded.fan,ShotReader{bytes+22+29+18});
    if (!G_VRValidateShot(decoded)) return false;
    input=decoded; return true;
}

void G_VREncodeShot(VRShotInput const &input, uint8_t *bytes)
{
    bytes[0]=5; bytes[1]=input.flags;
    bytes[20]=uint8_t(input.use); bytes[21]=uint8_t(input.use>>8);
    for (int i=0;i<9;++i)
    {
        uint16_t const word=uint16_t(i<3 ? input.offset[i] : i<6 ? input.direction[i-3] : input.head[i-6]);
        bytes[2+i*2]=uint8_t(word); bytes[3+i*2]=uint8_t(word>>8);
    }
    auto melee=input.melee;
    visitMelee(melee,ShotWriter{bytes+22});
    auto akimbo=input.akimbo;
    visitAkimbo(akimbo,ShotWriter{bytes+22+29});
    auto fan=input.fan;
    visitFan(fan,ShotWriter{bytes+22+29+18});
}

void G_VRSetShotInput(int player, VRShotInput const &input)
{
    if (unsigned(player)>=MAXPLAYERS || !G_VRValidateShot(input)) return;
    auto &state=shots[player];
    if (!(state.input.flags & VRShotEnabled) || !(input.flags & VRShotValid)
        || uint32_t(uint32_t(totalclock)-state.at)>ReleaseGapAge) state.blocked=true;
    state.input=input; state.at=uint32_t(totalclock);
    if (input.flags & VRShotValid)
    {
        state.fan=input.fan; state.fanAt=state.at;
        for (int i=0;i<3;++i) state.fanDirection[i]=input.direction[i];
    }
}
int G_VRUseAngle(int player, int fallback)
{
    if (unsigned(player)>=MAXPLAYERS) return fallback;
    auto const &state=shots[player];
    if (!(state.input.flags & VRShotValid) || !state.input.use || uint32_t(uint32_t(totalclock)-state.at)>MaxAge) return fallback;
    return (state.input.use-1)&2047;
}
VRShotInput G_VRGetShotInput(int player) { return unsigned(player)<MAXPLAYERS ? effectiveInput(player) : VRShotInput{}; }
VRShotInput G_VRGetShotSample(int player) { return unsigned(player)<MAXPLAYERS ? shots[player].input : VRShotInput{}; }

int g_vrNativeBurst=-1;
bool G_VRAkimboActive(int player)
{
    if (unsigned(player)>=MAXPLAYERS || !G_VRShotValid(player)) return false;
    auto const &a=shots[player].input.akimbo;
    return a.rules && (a.flags & VRAkimboOffValid);
}
bool G_VRAkimboSingle(int player)
{
    if (!G_VRAkimboActive(player)) return false;
    int const flags=shots[player].input.akimbo.flags;
    return (flags & VRAkimboSplit) && (flags & (VRAkimboLeft|VRAkimboRight))!=(VRAkimboLeft|VRAkimboRight);
}

void G_VRAkimboAfterInput(int player)
{
#ifndef EDUKE32_STANDALONE
    if (!FURY || !G_VRAkimboActive(player)) return;
    auto const p=g_player[player].ps;
    auto const flags=shots[player].input.akimbo.flags;
    if (!(flags & VRAkimboSplit) || p->curr_weapon!=3 || unsigned(p->i)>=MAXSPRITES) return;
    int const other=hash_find(&h_gamevars,"kickback_other");
    if (other<0 || Gv_GetVarByLabel("other_smg_toggle",0,p->i,player)!=1) return;
    // The stock script queues frame 1 from the primary cycle. Replace only
    // that start request. CON still advances the burst, ammo and reload.
    int const frame=Gv_GetVar(other,p->i,player);
    if (frame!=0 && frame!=1) return;
    bool const press=(flags & VRAkimboLeft) && G_VRShotCanFire(player) && !p->weapon_pos &&
        !p->holster_weapon && !p->dead_flag && sprite[p->i].extra>0 && p->newowner<0 &&
        !(p->gm & (MODE_MENU|MODE_TYPE)) && p->kickback_pic<7 && p->ammo_amount[3]>=2 &&
        Gv_GetVarByLabel("other_smg",0,p->i,player)>0 && !Gv_GetVarByLabel("weapon3_delay",0,p->i,player);
    if (frame!=int(press)) Gv_SetVar(other,int(press),p->i,player);
#else
    UNREFERENCED_PARAMETER(player);
#endif
}
G_VRAkimboScope::G_VRAkimboScope(int playerNum, int tile)
{
#ifndef EDUKE32_STANDALONE
    if (!G_VRAkimboActive(playerNum) || !g_player[playerNum].ps) return;
    auto const p=g_player[playerNum].ps;
    if ((unsigned)p->curr_weapon>=MAX_WEAPONS || tile!=PWEAPON(playerNum,p->curr_weapon,Shoots)) return;
    auto const &a=shots[playerNum].input.akimbo;
    bool const native=g_vrNativeBurst>=0;
    bool isLeft=false;
    if ((a.rules & VRAkimboBurst) && native && (g_vrNativeBurst & 1)) isLeft=true;
    if ((a.rules & VRAkimboScript) && !native) isLeft=true;
    if ((a.rules & VRAkimboVar) && unsigned(a.var)<unsigned(g_gameVarCount) && unsigned(p->i)<MAXSPRITES
        && Gv_GetVar(a.var,p->i,playerNum)==a.value) isLeft=true;
    // Shared-fire profiles use the selected hand for a single-trigger cycle.
    // Profiles with a dedicated secondary key retain the mod's shot rules.
    if (!FURY && (a.flags & VRAkimboSplit))
    {
        int const keys=a.flags & (VRAkimboLeft|VRAkimboRight);
        if (keys==VRAkimboLeft || keys==VRAkimboRight) isLeft=keys==VRAkimboLeft;
    }
    player=playerNum; left=isLeft;
    shots[playerNum].offShot=isLeft; // Split trigger flags and script cycles are logical roles.
    if (std::getenv("EDUKE32_XR_TEST_SHOTS"))
    {
        auto const e=effectiveInput(playerNum);
        LOG_F(INFO,"VR akimbo shot: player=%d tile=%d gun=%s hand=%s burst=%d rules=%d offset=%d,%d,%d direction=%d,%d,%d.",playerNum,tile,
              isLeft ? "left" : "right",shots[playerNum].offShot ? "off" : "weapon",g_vrNativeBurst,int(a.rules),
              e.offset[0],e.offset[1],e.offset[2],e.direction[0],e.direction[1],e.direction[2]);
    }
#else
    UNREFERENCED_PARAMETER(playerNum); UNREFERENCED_PARAMETER(tile);
#endif
}
G_VRAkimboScope::~G_VRAkimboScope() { if (player>=0) shots[player].offShot=false; }

static void playerVarsForget(int player);   // co-op fan globals (below)
void G_VRResetShot(int player, bool preserveMode)
{
    if (unsigned(player)>=MAXPLAYERS) return;
    playerVarsForget(player);
    bool const enabled=preserveMode && (shots[player].input.flags & VRShotEnabled);
    shots[player]={};
    if (enabled)
    {
        // Respawn invalidates the pose, not the held-trigger release gate.
        // A native input already in flight must not escape through flat mode.
        shots[player].input.flags=VRShotEnabled;
        shots[player].blocked=true;
    }
}
void G_VRResetShots() { for (auto &state:shots) state={}; playerVarsForget(-1); }
bool G_VRShotEnabled(int player) { return unsigned(player)<MAXPLAYERS && (shots[player].input.flags & VRShotEnabled); }
int G_VRShotThrowVelocity(int player)
{
    if (unsigned(player)>=MAXPLAYERS) return 0;
    int const units=(shots[player].input.flags & VRShotThrowMask)>>VRShotThrowShift;
    // Native pipebombs lose 5 xvel per tick (ground and air), so a literal
    // conversion of hand speed only rolls a bomb a metre or two. Map hand speed
    // onto the native throw range instead: a 2 m/s lob ~ a native tap throw
    // (140), a firm 4 m/s throw ~ 8 m, a hard 8 m/s throw ~ 25 m.
    return units ? std::min(600,int(64.f+units*VRShotThrowStep*48.f)) : 0;
}
bool G_VRShotPhysicalThrow(int player) { return unsigned(player)<MAXPLAYERS && (shots[player].input.flags & VRShotPhysical); }
bool G_VRShotDetonate(int player) { return unsigned(player)<MAXPLAYERS && (shots[player].input.flags & VRShotDetonate); }
uint8_t G_VRHandShotFeature(int player, int tile)
{
#ifndef EDUKE32_STANDALONE
    if (unsigned(player)>=MAXPLAYERS || !g_player[player].ps) return false;
    int const weapon=g_player[player].ps->curr_weapon;
    if (unsigned(weapon)>=MAX_WEAPONS) return false;
    int const shoots=PWEAPON(player,weapon,Shoots);
    if (tile<0) tile=shoots;
    if (unsigned(tile)>=MAXTILES || tile!=shoots || A_CheckSpriteTileFlags(tile,SFLAG_PROJECTILE)) return false;
    int const works=PWEAPON(player,weapon,WorksLike);
    switch (tileGetMapping(tile))
    {
        case KNEE__: return works==KNEE_WEAPON ? VRShotFeatureMelee : 0;
        case SHOTSPARK1__: return works==PISTOL_WEAPON ? VRShotFeatureHitscan : 0;
        // Mods may use the native shotgun ray with pistol timing (AA's Duke
        // sidearm). The live Shoots/custom-projectile checks above still own
        // eligibility; native firing, spread, events and damage are unchanged.
        case SHOTGUN__: return (works==SHOTGUN_WEAPON || works==PISTOL_WEAPON) ? VRShotFeatureHitscan : 0;
        case CHAINGUN__: return works==CHAINGUN_WEAPON ? VRShotFeatureHitscan : 0;
        case GROWSPARK__: return works==GROW_WEAPON ? VRShotFeatureHitscan : 0;
        case RPG__: return (works==RPG_WEAPON || works==DEVISTATOR_WEAPON) ? VRShotFeatureRPG : 0;
        case FREEZEBLAST__: return works==FREEZE_WEAPON ? VRShotFeatureFreezeShrink : 0;
        case SHRINKER__: return works==SHRINKER_WEAPON ? VRShotFeatureFreezeShrink : 0;
        case HEAVYHBOMB__: return works==HANDBOMB_WEAPON ? VRShotFeatureHandBomb : 0;
        case HANDHOLDINGLASER__: return works==TRIPBOMB_WEAPON ? VRShotFeatureTripmine : 0;
        case FIREBALL__: return WORLDTOUR && works==FLAMETHROWER_WEAPON ? VRShotFeatureFireball : 0;
    }
    // Swing mode (vr_melee 1): every hand-thrown weapon (a mod's grenade, Ion Fury's bowling bomb) leaves the hand.
    if (works==HANDBOMB_WEAPON && (shots[player].input.melee.flags & VRMeleeMode)) return VRShotFeatureHandBomb;
#endif
    return false;
}
bool G_VRCustomHandShots(int player)
{
    // Duke and its mods (Alien Armageddon) keep their native custom-projectile aim; a total
    // conversion (no Duke game flag: Ion Fury, Demon Throne, AMC Squad) fires everything as its
    // own projectiles, so those follow the weapon hand; so does a total conversion on Duke's GRP (g_dukeConversion:
    // Serious Sam TC's laser, flamethrower, cannon...). Same answer on server and clients.
    return (!(g_gameType & GAMEFLAG_DUKE) || g_dukeConversion) && G_VRShotEnabled(player);
}
bool G_VRShotReady(int player)
{
    return G_VRShotEnabled(player) && (shots[player].input.flags & VRShotValid)
        && uint32_t(uint32_t(totalclock)-shots[player].at)<=MaxAge;
}
// Presentation (held model, crosshair) follows the live pose and survives a
// frame hitch; only firing requires a fresh sample.
bool G_VRShotValid(int player)
{
    return G_VRShotEnabled(player) && (shots[player].input.flags & VRShotValid);
}
static bool cursorActive;
void G_VRSetCursorActive(bool active) { cursorActive=active; }
bool G_VRCursorActive() { return cursorActive; }
bool G_VRShotCanFire(int player)
{
    // The local player's trigger clicks the game's cursor while it is up: no hand shots.
    if (cursorActive && player==myconnectindex) return false;
    return G_VRShotReady(player) && !shots[player].blocked;
}
void G_VRBlockShot(int player) { if (unsigned(player)<MAXPLAYERS) shots[player].blocked=true; }
bool G_VRQuickKickBlocked(int player)
{
    return G_VRShotEnabled(player) && (!G_VRShotCanFire(player));
}
namespace { VRFanInput const *fanBlock(int player); }
void G_VRFilterShotInput(int player, input_t &input)
{
    if (!G_VRShotEnabled(player)) return;
    auto &state=shots[player];
    bool const held=(input.bits & (BIT(SK_FIRE)|BIT(SK_QUICK_KICK))) || (input.extbits & BIT(EK_ALT_FIRE));
    if (cursorActive && player==myconnectindex)
    {
        // Fire reaches the game's script as the click; a trigger still held when the UI closes
        // stays blocked until released.
        state.blocked=held;
        return;
    }
    // Revolver fanning: alt fire held to keep the game's fan up only raises it and locks (each volley shot is still
    // gated on a fresh sample when the game fires it): a stale sample in between must not drop the fan.
    if (fanBlock(player) && !(input.bits & (BIT(SK_FIRE)|BIT(SK_QUICK_KICK))))
    {
        state.blocked=false;
        return;
    }
    if (!G_VRShotReady(player)) state.blocked=true;
    if (!held) state.blocked=false;
    if (held && (!G_VRShotReady(player) || state.blocked) && std::getenv("EDUKE32_XR_TEST_SHOTS"))
    {
        static uint32_t lastLog;
        if (uint32_t(uint32_t(totalclock)-lastLog)>=60)
        {
            lastLog=uint32_t(totalclock);
            LOG_F(INFO,"VR fire filtered: player=%d enabled=%d valid=%d age=%u blocked=%d.",player,!!(state.input.flags & VRShotEnabled),
                  !!(state.input.flags & VRShotValid),uint32_t(uint32_t(totalclock)-state.at),state.blocked);
        }
    }
    if (!G_VRShotReady(player) || state.blocked)
    { input.bits &= ~(BIT(SK_FIRE)|BIT(SK_QUICK_KICK)); input.extbits &= ~BIT(EK_ALT_FIRE); }
    if (G_VRQuickKickBlocked(player)) input.bits &= ~BIT(SK_QUICK_KICK);
}

bool G_VRResolveShot(int player, vec3_t &position, int16_t &sect, bool &clamped, vec3_t const *muzzlePosition)
{
    clamped=false;
    // Firing callers gate on G_VRShotCanFire (fresh sample); the held-weapon
    // presentation resolves its muzzle every frame and only needs validity.
    if (!G_VRShotValid(player)) return false;
    auto const p=g_player[player].ps;
    if (unsigned(p->i)>=MAXSPRITES || sprite[p->i].extra<=0 || p->newowner>=0 || p->over_shoulder_on || ud.recstat) return false;
    auto const input=effectiveInput(player);
    int64_t const anchorZ=int64_t(p->pos.z)+p->pyoff;
    if (anchorZ<INT32_MIN || anchorZ>INT32_MAX) return false;
    vec3_t const anchor={p->pos.x,p->pos.y,int32_t(anchorZ)};
    int64_t const requested[3]={muzzlePosition ? int64_t(muzzlePosition->x)-anchor.x : input.offset[0],
                                muzzlePosition ? int64_t(muzzlePosition->y)-anchor.y : input.offset[1],
                                muzzlePosition ? int64_t(muzzlePosition->z)-anchor.z : input.offset[2]};
    for (int i=0;i<3;++i)
    {
        int64_t const sum=int64_t(i==0 ? anchor.x : i==1 ? anchor.y : anchor.z)+requested[i];
        if (requested[i]<INT32_MIN || requested[i]>INT32_MAX || sum<INT32_MIN || sum>INT32_MAX) return false;
    }
    vec3_t const delta={int32_t(requested[0]),int32_t(requested[1]),int32_t(requested[2])};
    position={anchor.x+delta.x,anchor.y+delta.y,anchor.z+delta.z};
    int16_t const bodySector=p->cursectnum;
    if (unsigned(bodySector)>=unsigned(numsectors)) return false;
    sect=bodySector;
    // Where may the shot start? A point the eye sees with nothing (wall, actor, floor) in between,
    // 16 units clear of walls as a projectile needs. Tried in order: the muzzle; points back along
    // the barrel (a gun pushed into a wall shoots from where it leaves the wall); the eye's line to
    // the muzzle just before what blocks it, but only near the gun (most of the way out). Never the
    // body itself: with nothing clear the shot is refused.
    auto const clear=[&](vec3_t candidate, vec3_t &out, int16_t &outSect) {
        int32_t const dx=candidate.x-anchor.x, dy=candidate.y-anchor.y, dz=candidate.z-anchor.z;
        double const reach=std::sqrt(double(dx)*dx+double(dy)*dy+double(dz)*dz/256.);
        if (reach>0.)
        {
            auto &owner=sprite[p->i]; auto const cstat=owner.cstat;
            owner.cstat &= ~(CSTAT_SPRITE_BLOCK|CSTAT_SPRITE_BLOCK_HITSCAN);
            hitdata_t hit; hitscan(&anchor,bodySector,dx,dy,dz,&hit,CLIPMASK1);
            owner.cstat=cstat;
            if (hit.sect>=0)
            {
                double const distance=std::sqrt((double(hit.x)-anchor.x)*(double(hit.x)-anchor.x)+(double(hit.y)-anchor.y)*(double(hit.y)-anchor.y)
                                               +(double(hit.z)-anchor.z)*(double(hit.z)-anchor.z)/256.);
                if (distance<reach+32.) return false;
            }
        }
        int16_t s=bodySector;
        updatesectorz(candidate.x,candidate.y,candidate.z,&s);
        if (s<0 || pushmove(&candidate,&s,16,256,256,CLIPMASK1)<0 || s<0) return false;
        if (!cansee(anchor.x,anchor.y,anchor.z,bodySector,candidate.x,candidate.y,candidate.z,s)) return false;
        out=candidate; outSect=s; return true;
    };
    bool const log=std::getenv("EDUKE32_XR_TEST_SHOTS")!=nullptr;
    auto const muzzle=position;
    if (clear(muzzle,position,sect))
    {
        clamped=position.x!=muzzle.x || position.y!=muzzle.y || position.z!=muzzle.z;
        return true;
    }
    clamped=true;
    double const bx=input.direction[0]/32767., by=input.direction[1]/32767., bz=input.direction[2]/32767.*16.;
    for (int const back:{32,64,112,176,256})
    {
        vec3_t const candidate={muzzle.x-int32_t(std::lround(bx*back)),muzzle.y-int32_t(std::lround(by*back)),
                                muzzle.z-int32_t(std::lround(bz*back))};
        if (clear(candidate,position,sect))
        {
            if (log) LOG_F(INFO,"VR shot origin: %d units back along the barrel.",back);
            return true;
        }
    }
    double const length=std::sqrt(double(delta.x)*delta.x+double(delta.y)*delta.y+double(delta.z)*delta.z/256.);
    if (length>0.)
    {
        auto &owner=sprite[p->i]; auto const cstat=owner.cstat;
        owner.cstat &= ~(CSTAT_SPRITE_BLOCK|CSTAT_SPRITE_BLOCK_HITSCAN);
        hitdata_t hit; hitscan(&anchor,bodySector,delta.x,delta.y,delta.z,&hit,CLIPMASK1);
        owner.cstat=cstat;
        if (hit.sect>=0)
        {
            double const distance=std::sqrt((double(hit.x)-anchor.x)*(double(hit.x)-anchor.x)+(double(hit.y)-anchor.y)*(double(hit.y)-anchor.y)
                                           +(double(hit.z)-anchor.z)*(double(hit.z)-anchor.z)/256.);
            double const amount=std::max(0.,std::min(length,distance-32.))/length;
            vec3_t const candidate={anchor.x+int32_t(std::lround(delta.x*amount)),anchor.y+int32_t(std::lround(delta.y*amount)),
                                    anchor.z+int32_t(std::lround(delta.z*amount))};
            if (amount>=.6 && clear(candidate,position,sect))
            {
                if (log) LOG_F(INFO,"VR shot origin: in front of the wall, %.0f%% of the way to the muzzle.",amount*100.);
                return true;
            }
        }
    }
    if (log) LOG_F(INFO,"VR shot origin: nothing clear near the gun, shot refused.");
    return false;
}


// ---- Immersive melee (see docs/vr/MELEE.md) ----

void (*g_vrMeleeHitHook)(int player, int sprite, int wall, vec3_t const &position);
void (*g_vrSoundHook)(int soundNum, int spriteNum);
void (*g_vrWorldMovedHook)(void);
void G_VRMeleeHit(int player, int spriteNum, int wall, vec3_t const &position)
{
    if (std::getenv("EDUKE32_XR_TEST_SHOTS"))
        LOG_F(INFO,"VR melee contact: player=%d sprite=%d picnum=%d extra=%d wall=%d at=%d,%d,%d.",player,spriteNum,
              spriteNum>=0 ? int(sprite[spriteNum].picnum) : -1,spriteNum>=0 ? int(sprite[spriteNum].extra) : 0,wall,position.x,position.y,position.z);
    if (g_vrMeleeHitHook) g_vrMeleeHitHook(player,spriteNum,wall,position);
}

// The swing a melee shot uses: the sample's own while it carries it, else the game's latched copy.
static VRMeleeInput const *meleeSwingOf(int player)
{
    if ((unsigned)player>=MAXPLAYERS || !G_VRShotValid(player)) return nullptr;
    auto const &state=shots[player];
    auto const &m=state.input.melee;
    if (!(m.flags & VRMeleeMode)) return nullptr;
    if ((m.flags & VRMeleeSwing) && G_VRShotReady(player)) return &m;
    return state.swingTics>0 ? &state.swing : nullptr;
}

bool G_VRMeleeSwing(int player)
{
    return meleeSwingOf(player)!=nullptr;
}

int G_VRMeleeDamage(int player, int damage, int tile)
{
    auto const swing=meleeSwingOf(player);
    if (!swing) return damage;
    auto const &m=*swing;
    int const scaled=int((int64_t(damage)*std::min<int>(m.scale,VRMeleeScaleMax)+VRMeleeScaleOne/2)/VRMeleeScaleOne);
    if (std::getenv("EDUKE32_XR_TEST_SHOTS"))
        LOG_F(INFO,"VR melee damage: player=%d tile=%d speed=%.1f scale=%.3f damage=%d->%d sequence=%d.",player,tile,
              m.speed/10.,m.scale/double(VRMeleeScaleOne),damage,scaled,m.sequence);
    return damage>0 && m.scale>0 ? std::max(1,scaled) : scaled;
}

namespace
{
struct Vec { double x, y, z; };   // Build units, Z divided by 16 (isotropic)
Vec operator-(Vec a, Vec b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
Vec operator+(Vec a, Vec b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
Vec operator*(Vec a, double k) { return {a.x*k,a.y*k,a.z*k}; }
double dot(Vec a, Vec b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
// Closest distance between segments p0-p1 and q0-q1 (and the parameter on the first).
double segmentDistance(Vec p0, Vec p1, Vec q0, Vec q1, double &s, double &t)
{
    Vec const d1=p1-p0, d2=q1-q0, r=p0-q0;
    double const a=dot(d1,d1), e=dot(d2,d2), f=dot(d2,r);
    if (a<=1e-9 && e<=1e-9) { s=t=0; return std::sqrt(dot(r,r)); }
    if (a<=1e-9) { s=0; t=std::min(1.,std::max(0.,f/e)); }
    else
    {
        double const c=dot(d1,r);
        if (e<=1e-9) { t=0; s=std::min(1.,std::max(0.,-c/a)); }
        else
        {
            double const b=dot(d1,d2), denom=a*e-b*b;
            s=denom>1e-9 ? std::min(1.,std::max(0.,(b*f-c*e)/denom)) : 0.;
            t=(b*s+f)/e;
            if (t<0.) { t=0.; s=std::min(1.,std::max(0.,-c/a)); }
            else if (t>1.) { t=1.; s=std::min(1.,std::max(0.,(b-c)/a)); }
        }
    }
    Vec const d=(p0+d1*s)-(q0+d2*t);
    return std::sqrt(dot(d,d));
}
Vec axis(int16_t const *v)
{
    // Physical unit vector (Build X/Y, Z down) to the isotropic space.
    double const x=v[0]/32767., y=v[1]/32767., z=v[2]/32767.;
    double const l=std::sqrt(x*x+y*y+z*z);
    return l>1e-6 ? Vec{x/l,y/l,z/l} : Vec{1,0,0};
}
}

bool G_VRMeleeAim(int player, vec3_t &position, int16_t &sect, int &angle, int &zvel, int range, int *target)
{
    auto const swing=meleeSwingOf(player);
    if (!swing) return false;
    auto const p=g_player[player].ps;
    auto const &m=*swing;
    vec3_t const desired={p->pos.x+m.origin[0],p->pos.y+m.origin[1],p->pos.z+p->pyoff+m.origin[2]};
    bool clamped=false;
    if (!G_VRResolveShot(player,position,sect,clamped,&desired)) return false;
    // The swept hit volume: the whole held model (front/back of the grip, radius), at least the game's
    // own reach in front of the hand, swept from the swing's start axis to where it ended.
    double const front=std::max<double>(m.front*VRMeleeVolumeStep,range>0 ? range : 1024);
    // Cover the displacement between successive game ticks as well as the rendered volume.
    double const back=m.back*VRMeleeVolumeStep, radius=std::max(24.,double(m.radius*VRMeleeVolumeStep))
        +std::min(64.,double(m.speed)*1.6);
    Vec const origin={double(position.x),double(position.y),position.z/16.};
    Vec const from=axis(m.from), to=axis(m.to);
    // The hit frame can follow the grip crossing the target. Reconstruct
    // that motion from the same validated sequence on client and server.
    auto const &st=shots[player];
    auto const &first=st.swingStart;
    Vec travel{};
    if (!clamped && st.swingSequence==m.sequence && st.swingTics>0)
    {
        travel={double(first.origin[0]-m.origin[0]),double(first.origin[1]-m.origin[1]),(first.origin[2]-m.origin[2])/16.};
        double const len=std::sqrt(dot(travel,travel));
        if (len>384.) travel=travel*(384./len);
    }
    int best=-1; double bestT=2., bestDistance=1e18; Vec bestPoint{};
    for (int stat=0;stat<MAXSTATUS;++stat)
    {
        if (stat!=STAT_ACTOR && stat!=STAT_ZOMBIEACTOR && stat!=STAT_PLAYER && stat!=STAT_STANDABLE && stat!=STAT_DEFAULT) continue;
        for (int i=headspritestat[stat];i>=0;i=nextspritestat[i])
        {
            auto const &spr=sprite[i];
            if (i==p->i || !(spr.cstat & CSTAT_SPRITE_BLOCK_HITSCAN) || (spr.cstat & CSTAT_SPRITE_INVISIBLE) || spr.extra<=0) continue;
            if (stat==STAT_DEFAULT || stat==STAT_STANDABLE) { if (!A_CheckEnemySprite(&spr)) continue; }
            // Team mates are no target (co-op without friendly fire, team games).
            if (stat==STAT_PLAYER && (GTFLAGS(GAMETYPE_PLAYERSFRIENDLY) || (GTFLAGS(GAMETYPE_COOP) && !ud.ffire))) continue;
            int const height=tilesiz[spr.picnum].y*spr.yrepeat*4;
            double const bottom=(spr.cstat & CSTAT_SPRITE_YCENTER) ? spr.z+height/2 : spr.z;
            double const top=bottom-height;
            Vec const q0={double(spr.x),double(spr.y),top/16.}, q1={double(spr.x),double(spr.y),bottom/16.};
            double const reach=radius+std::max(32,spr.clipdist<<2);
            // Quick reject: the sprite is out of every axis's reach.
            double const dx=spr.x-origin.x, dy=spr.y-origin.y;
            if (dx*dx+dy*dy>(front+reach+384.)*(front+reach+384.)) continue;
            for (int k=0;k<=24;++k)
            {
                double const t=k/24.;
                Vec d=from*(1.-t)+to*t;
                double const l=std::sqrt(dot(d,d));
                if (l<1e-6) continue;
                d=d*(1./l);
                double sa, sb;
                Vec const grip=origin+travel*(1.-t);
                double const distance=segmentDistance(grip-d*back,grip+d*front,q0,q1,sa,sb);
                if (distance>reach) continue;
                Vec const point=q0+(q1-q0)*sb;
                if (!cansee(position.x,position.y,position.z,sect,spr.x,spr.y,int32_t(point.z*16.),spr.sectnum)) continue;
                double const along=std::sqrt(dot(point-origin,point-origin));
                if (along>front+reach) continue;
                if (t<bestT-1e-6 || (std::fabs(t-bestT)<1e-6 && along<bestDistance))
                { best=i; bestT=t; bestDistance=along; bestPoint=point; }
                break;
            }
        }
    }
    if (target) *target=best;
    Vec aim;
    if (best>=0) aim=bestPoint-origin;
    else aim=to;
    double const horizontal=std::hypot(aim.x,aim.y);
    angle=horizontal>1e-6 ? getangle(int32_t(std::lround(aim.x*1024.)),int32_t(std::lround(aim.y*1024.))) : fix16_to_int(p->q16ang);
    // Hitscan vectors are 16384 across against zvel<<6 in Z units: zvel = 256 * dz(Z units) / horizontal.
    zvel=int(std::max(-65536.,std::min(65536.,256.*aim.z*16./std::max(horizontal,1e-3))));
    if (std::getenv("EDUKE32_XR_TEST_SHOTS"))
        LOG_F(INFO,"VR melee aim: player=%d origin=%d,%d,%d target=%d picnum=%d sweep=%.2f distance=%.0f front=%.0f back=%.0f radius=%.0f angle=%d zvel=%d speed=%.1f.",
              player,position.x,position.y,position.z,best,best>=0 ? int(sprite[best].picnum) : -1,bestT,bestDistance,front,back,radius,angle,zvel,m.speed/10.);
    return true;
}

bool G_VRMeleeThrow(int player, float direction[3], float &speed)
{
    if (!G_VRShotReady(player)) return false;
    auto const &state=shots[player];
    auto const &m=state.input.melee;
    if (!(m.flags & VRMeleeMode) || !(m.flags & VRMeleeThrow) || m.actor>=0) return false;
    // Used once, but by every projectile of the same game tic (a fan of throwing stars).
    if (state.usedThrow==m.sequence && state.usedThrowClock!=int32_t(totalclock)) return false;
    Vec const d=axis(m.to);
    direction[0]=float(d.x); direction[1]=float(d.y); direction[2]=float(d.z);
    speed=m.speed/10.f;
    return true;
}
void G_VRMeleeUseThrow(int player)
{
    if (unsigned(player)<MAXPLAYERS)
    {
        auto &state=shots[player];
        if (state.usedThrow!=state.input.melee.sequence) state.usedThrowClock=int32_t(totalclock);
        state.usedThrow=state.input.melee.sequence;
    }
}

namespace
{
struct BodyPoseState { VRBodyPose pose; double at=-1.; bool valid=false; };
BodyPoseState bodyPoses[MAXPLAYERS];
VRBodyPose publishedPose;
bool posePending;
uint16_t poseSequence;
double poseNow() { return double(timerGetNanoTicks())/double(timerGetNanoTickRate()); }

// Field order on the wire after the version byte (all little endian).
template <typename Visit> void visitBodyPose(VRBodyPose &p, Visit &&visit)
{
    visit.u16(p.sequence); visit.u8(p.flags);
    for (auto &v:p.hand) visit.u8(v);
    for (auto &v:p.pull) visit.u8(v);
    visit.u8(p.kick);
    visit.s16(p.bodyAngle);
    for (auto &v:p.eye) visit.s16(v);
    for (auto &v:p.headForward) visit.s16(v);
    for (auto &v:p.headUp) visit.s16(v);
    auto frame=[&](VRBodyFrame &f) { for (auto &v:f.root) visit.s16(v); for (auto &v:f.axes) visit.s16(v); };
    frame(p.handFrame[0]); frame(p.handFrame[1]);
#ifdef AMC_BUILD
    visit.u16(p.weaponTile);
#else
    visit.s16(p.weaponTile);
#endif
    visit.s16(p.weaponFrame); visit.s16(p.weaponNextFrame); visit.u8(p.weaponLerp);
    frame(p.weapon);
}
struct PoseWriter
{
    uint8_t *at;
    void u8(uint8_t v) { *at++=v; }
    void u16(uint16_t v) { *at++=uint8_t(v); *at++=uint8_t(v>>8); }
    void s16(int16_t v) { u16(uint16_t(v)); }
};
struct PoseReader
{
    uint8_t const *at;
    void u8(uint8_t &v) { v=*at++; }
    void u16(uint16_t &v) { v=uint16_t(at[0]|(at[1]<<8)); at+=2; }
    void s16(int16_t &v) { uint16_t w; u16(w); v=int16_t(w); }
};
bool unitVector(int16_t const *v)
{
    int64_t const length=int64_t(v[0])*v[0]+int64_t(v[1])*v[1]+int64_t(v[2])*v[2];
    return length>=int64_t(31000)*31000 && length<=int64_t(34000)*34000;
}
}

bool G_VRDecodeBodyPose(uint8_t const *bytes, size_t size, VRBodyPose &pose)
{
    if (size!=VRBodyWireSize || bytes[0]!=1) return false;
    VRBodyPose decoded;
    visitBodyPose(decoded,PoseReader{bytes+1});
    if (decoded.flags & ~(VRBodyHead|VRBodyWeapon)) return false;
    if (decoded.hand[0]>=VRHandKinds || decoded.hand[1]>=VRHandKinds) return false;
    if ((decoded.flags & VRBodyHead) && (!unitVector(decoded.headForward) || !unitVector(decoded.headUp))) return false;
    if ((decoded.flags & VRBodyWeapon) && ((unsigned)decoded.weaponTile>=MAXTILES
        || decoded.weaponFrame<0 || decoded.weaponNextFrame<0)) return false;
    // Flat or missing axes cannot be drawn (a model without volume ends the receiving player's VR frame).
    if (decoded.flags & VRBodyWeapon)
    {
        auto const &a=decoded.weapon.axes;
        double const volume=double(a[0])*(double(a[4])*a[8]-double(a[5])*a[7])
                           -double(a[1])*(double(a[3])*a[8]-double(a[5])*a[6])
                           +double(a[2])*(double(a[3])*a[7]-double(a[4])*a[6]);
        if (std::fabs(volume)<1.) return false;
    }
    pose=decoded; return true;
}

void G_VREncodeBodyPose(VRBodyPose const &pose, uint8_t *bytes)
{
    bytes[0]=1;
    auto copy=pose;
    visitBodyPose(copy,PoseWriter{bytes+1});
}

void G_VRPublishBodyPose(VRBodyPose const &pose)
{
    publishedPose=pose; publishedPose.sequence=++poseSequence; posePending=true;
}

bool G_VRTakeBodyPose(uint8_t *bytes)
{
    if (!posePending) return false;
    posePending=false;
    G_VREncodeBodyPose(publishedPose,bytes);
    return true;
}

void G_VRStoreBodyPose(int player, VRBodyPose const &pose)
{
    if (unsigned(player)>=MAXPLAYERS) return;
    auto &state=bodyPoses[player];
    double const now=poseNow();
    // Unsequenced packets: drop older ones, unless the stream restarted (a second of silence).
    if (state.valid && now-state.at<1. && int16_t(uint16_t(pose.sequence-state.pose.sequence))<=0) return;
    state.pose=pose; state.at=now; state.valid=true;
}

bool G_VRGetBodyPose(int player, VRBodyPose &pose, double maxAge)
{
    if (unsigned(player)>=MAXPLAYERS || !bodyPoses[player].valid || poseNow()-bodyPoses[player].at>maxAge) return false;
    pose=bodyPoses[player].pose;
    return true;
}

void G_VRResetBodyPoses() { for (auto &state:bodyPoses) state={}; posePending=false; }

namespace
{
struct MeleeProjectile { int16_t picnum; int8_t player1; };   // zero: none (player + 1)
MeleeProjectile meleeProjectiles[MAXSPRITES];
struct ThrownActor { int16_t picnum; int16_t ang; int32_t zvel; bool pending; };   // zero-initialised (bss)
ThrownActor thrownActors[MAXSPRITES];
}

void G_VRMarkMeleeProjectile(int spriteNum, int player)
{
    if ((unsigned)spriteNum>=MAXSPRITES) return;
    meleeProjectiles[spriteNum]={int16_t(player>=0 ? sprite[spriteNum].picnum : 0),int8_t(player>=0 ? player+1 : 0)};
}

void G_VRMeleeProjectileHit(int projectile, int target)
{
    if ((unsigned)projectile>=MAXSPRITES || (unsigned)target>=MAXSPRITES) return;
    auto &mark=meleeProjectiles[projectile];
    int const player=mark.player1-1;
    if (player<0 || mark.picnum!=sprite[projectile].picnum || !g_player[player].ps || sprite[projectile].owner!=g_player[player].ps->i) return;
    mark={};
    vec3_t const at={sprite[projectile].x,sprite[projectile].y,sprite[projectile].z};
    G_VRMeleeHit(player,target,-1,at);
}

void G_VRThrownActorSpawned(int player, int spriteNum)
{
    if ((unsigned)player>=MAXPLAYERS || (unsigned)spriteNum>=MAXSPRITES || !G_VRShotReady(player)) return;
    auto &state=shots[player];
    auto const &m=state.input.melee;
    if (!(m.flags & VRMeleeMode) || !(m.flags & VRMeleeThrow) || m.actor<0 || m.actor!=sprite[spriteNum].picnum || state.usedThrow==m.sequence) return;
    state.usedThrow=m.sequence; state.usedThrowClock=int32_t(totalclock);
    auto const p=g_player[player].ps;
    auto &spr=sprite[spriteNum];
    // From the hand ...
    vec3_t const desired={p->pos.x+m.origin[0],p->pos.y+m.origin[1],p->pos.z+p->pyoff+m.origin[2]};
    vec3_t hand; int16_t sect=spr.sectnum; bool clamped=false;
    if (G_VRResolveShot(player,hand,sect,clamped,&desired)) { spr.x=hand.x; spr.y=hand.y; spr.z=hand.z; changespritesect(spriteNum,sect); }
    // ... along the release: the horizontal direction now, the vertical speed after its first script tick (the
    // script sets both from the player's view; the horizontal speed stays the script's own).
    Vec const d=axis(m.to);
    double const horizontal=std::hypot(d.x,d.y);
    if (horizontal>1e-4) spr.ang=int16_t(getangle(int32_t(d.x*16384.),int32_t(d.y*16384.)));
    // Demon Throne's hammer pitches by (100-horiz)*114 per horizon unit (128 units = 45 degrees).
    int const zvel=int(std::max(-40000.,std::min(40000.,14592.*d.z/std::max(horizontal,.05))));
    thrownActors[spriteNum]={spr.picnum,spr.ang,zvel,true};
    if (std::getenv("EDUKE32_XR_TEST_SHOTS"))
        LOG_F(INFO,"VR actor throw: player=%d sprite=%d tile=%d at=%d,%d,%d angle=%d zvel=%d hand=%.1f m/s.",player,spriteNum,int(spr.picnum),int(spr.x),int(spr.y),int(spr.z),
              int(spr.ang),zvel,m.speed/10.);
}

void G_VRThrownActorTick(int spriteNum)
{
    if ((unsigned)spriteNum>=MAXSPRITES) return;
    auto &t=thrownActors[spriteNum];
    if (!t.pending) return;
    t.pending=false;
    if (t.picnum!=sprite[spriteNum].picnum) return;
    sprite[spriteNum].ang=t.ang;
    sprite[spriteNum].zvel=t.zvel;
}

bool G_VRMeleeGamePress(int function)
{
    return function==gamefunc_Fire || function==gamefunc_Quick_Kick || function==gamefunc_Alt_Fire || function==gamefunc_Open;
}

namespace
{
struct MeleePress { int lastSequence=-1; bool active=false; uint8_t function=255; int ticks=0; int frame=0, quick=0;
                    bool fan=false; int wait=0, weapon=-1; };
MeleePress meleePresses[MAXPLAYERS];
}

void G_VRForgetPresses(int player) { if ((unsigned)player<MAXPLAYERS) meleePresses[player]={}; }

// EDUKE32_XR_TEST_FANVIEW=1: the player's view angle and horizon, weapon frame and Ion Fury's fanning state every game
// tic while the fan is up, locked or firing (evidence that the view never turns).
static void fanViewLog(int player)
{
    static int altVar=-2, pressVar=-2, targets=-2;
    if (altVar==-2) { altVar=hash_find(&h_gamevars,"weapon1_alt"); pressVar=hash_find(&h_gamevars,"press_alt"); targets=hash_find(&h_arrays,"num_targets"); }
    auto const p=g_player[player].ps;
    if (altVar<0 || (unsigned)p->i>=MAXSPRITES) return;
    int const alt=Gv_GetVar(altVar,p->i,player), press=pressVar>=0 ? Gv_GetVar(pressVar,p->i,player) : 0;
    if (!alt && !press && !p->kickback_pic) return;
    char locks[64]="";
    if (targets>=0)
        for (int i=1;i<7 && i<int(aGameArrays[targets].size);++i)
            Bsnprintf(locks+strlen(locks),sizeof(locks)-strlen(locks),"%s%d",i>1 ? "," : "",int(Gv_GetArrayValue(targets,i)));
    auto const &st=shots[player];
    LOG_F(INFO,"VR fan view: player=%d clock=%d ang=%.3f horiz=%.3f spriteang=%d frame=%d weapon1_alt=%d press_alt=%d locks=%s sample=%d,%d,%d age=%u.",
          player,int(totalclock),fix16_to_float(p->q16ang),fix16_to_float(p->q16horiz),int(sprite[p->i].ang),p->kickback_pic,alt,press,locks,
          int(st.input.flags),int(st.input.fan.flags),int(st.input.fan.var),uint32_t(uint32_t(totalclock)-st.at));
}

void G_VRMeleePressInput(int player, input_t &input)
{
    if ((unsigned)player>=MAXPLAYERS || !g_player[player].ps) return;
    if (std::getenv("EDUKE32_XR_TEST_FANVIEW")) fanViewLog(player);
    auto &press=meleePresses[player];
    auto const p=g_player[player].ps;
    auto &state=shots[player];
    auto const &m=state.input.melee;
    // The latched swing: a new one is kept for its `latch` tics from now; the same one refreshes it (its arc).
    if ((m.flags & VRMeleeMode) && (m.flags & VRMeleeSwing) && G_VRShotValid(player))
    {
        if (m.sequence!=state.swingSequence) { state.swingSequence=m.sequence; state.swingStart=m; state.swingTics=std::max<int>(m.latch,12); }
        state.swing=m;
    }
    if (state.swingTics>0) --state.swingTics;
    if (G_VRShotReady(player) && (m.flags & VRMeleeMode) && (m.flags & VRMeleeSwing) && m.sequence!=press.lastSequence
        && m.input!=255 && G_VRMeleeGamePress(m.input))
    {
        press.lastSequence=m.sequence; press.active=true; press.function=m.input; press.ticks=0; press.fan=false; press.wait=0; press.weapon=p->curr_weapon;
        press.frame=p->kickback_pic; press.quick=p->quick_kick;
        if (std::getenv("EDUKE32_XR_TEST_SHOTS"))
            LOG_F(INFO,"VR melee press: player=%d function=%d sequence=%d frame=%d.",player,int(m.input),int(m.sequence),press.frame);
    }
    else if (G_VRShotReady(player) && (m.flags & VRMeleeFan) && m.sequence!=press.lastSequence && m.input!=255 && G_VRMeleeGamePress(m.input))
    {
        // A fan of the revolver's hammer: one press, made once the weapon is ready (the game's own rate).
        press.lastSequence=m.sequence; press.active=true; press.function=m.input; press.ticks=0; press.fan=true;
        press.wait=0; press.weapon=p->curr_weapon;
        if (std::getenv("EDUKE32_XR_TEST_SHOTS"))
            LOG_F(INFO,"VR fan press: player=%d function=%d sequence=%d weapon=%d frame=%d.",player,int(m.input),int(m.sequence),
                  p->curr_weapon,p->kickback_pic);
    }
    if (!press.active) return;
    // A return stroke can land during recovery. Wait briefly for the
    // native attack to be ready instead of treating recovery as a new hit.
    if (!press.fan && press.function==gamefunc_Fire && press.ticks==0)
    {
        if (p->curr_weapon!=press.weapon || !(m.flags & VRMeleeMode) || !G_VRShotValid(player))
        { press.active=false; return; }
        if (p->kickback_pic>0 || p->weapon_pos!=0)
        {
            if (++press.wait>10) press.active=false;
            // The latch covers the time from the press to the hit frame: it does not run while the press waits, else
            // the hit lost the swing's aim, reach and damage.
            else if (state.swingSequence==press.lastSequence && state.swingTics>0) ++state.swingTics;
            return;
        }
        press.frame=p->kickback_pic; press.quick=p->quick_kick;
    }
    if (press.fan && press.ticks==0)
    {
        if (p->curr_weapon!=press.weapon) { press.active=false; return; }
        if (p->kickback_pic!=0 || p->weapon_pos!=0)
        {
            if (++press.wait>VRFanWaitTics)
            {
                press.active=false;
                if (std::getenv("EDUKE32_XR_TEST_SHOTS"))
                    LOG_F(INFO,"VR fan press: player=%d dropped (weapon busy: frame=%d pos=%d).",player,p->kickback_pic,p->weapon_pos);
            }
            return;
        }
        press.frame=p->kickback_pic; press.quick=p->quick_kick;
        if (press.wait && std::getenv("EDUKE32_XR_TEST_SHOTS")) LOG_F(INFO,"VR fan press: player=%d after %d tics.",player,press.wait);
    }
    bool const reacted=p->kickback_pic!=press.frame || p->quick_kick!=press.quick;
    if (press.ticks>=6 || (press.ticks>=(press.fan ? 1 : 2) && reacted)) { press.active=false; return; }
    ++press.ticks;
    switch (press.function)
    {
        case gamefunc_Fire: input.bits|=BIT(SK_FIRE); break;
        case gamefunc_Quick_Kick: input.bits|=BIT(SK_QUICK_KICK); break;
        case gamefunc_Open: input.bits|=BIT(SK_OPEN); break;
        case gamefunc_Alt_Fire: input.extbits|=BIT(EK_ALT_FIRE); break;
        default: break;
    }
}

// ---- Revolver fanning with the game's own fan (docs/vr/FANNING.md) ----
namespace
{
struct FanAim { bool pending=false; int ang=0, horiz=100; bool angSet=false, horizSet=false; int32_t at=0; };   // at: lockclock (game time)
FanAim fanAims[MAXPLAYERS];
// The fan block of a fresh, valid sample of a player holding the fanned weapon.
VRFanInput const *fanBlock(int player)
{
    // A state, not a shot: the last valid sample's, kept over a slow client's update gaps and placeholder samples.
    if ((unsigned)player>=MAXPLAYERS || !g_player[player].ps) return nullptr;
    auto const &state=shots[player];
    if (!(state.input.flags & VRShotEnabled) || uint32_t(uint32_t(totalclock)-state.fanAt)>ReleaseGapAge) return nullptr;
    auto const &f=state.fan;
    return (f.flags & VRFanBuiltin) && (unsigned)f.var<(unsigned)g_gameVarCount ? &f : nullptr;
}
int fanState(int player, VRFanInput const &f)
{
    auto const p=g_player[player].ps;
    return (unsigned)p->i<MAXSPRITES ? Gv_GetVar(f.var,p->i,player) : 0;
}
bool fanTest() { return std::getenv("EDUKE32_XR_TEST_FANVIEW")!=nullptr; }
// Hand direction (physical axes, unit*32767) as a Build hitscan vector: 16384 horizontally, Z in Z units.
bool fanVector(int16_t const d[3], vec3_t &out)
{
    double const x=d[0], y=d[1], z=d[2], h=std::hypot(x,y);
    if (h<327.) return false;   // straight up or down: keep the game's
    out={int32_t(std::lround(x/h*16384.)),int32_t(std::lround(y/h*16384.)),int32_t(std::lround(std::max(-8.,std::min(8.,z/h))*16384.*16.))};
    return true;
}
}

bool G_VRFanEyeHitscan(int spriteNum, int playerNum, vec3_t &origin, int32_t &sector, vec3_t &vector)
{
    auto const f=fanBlock(playerNum);
    if (!f) return false;
    auto const p=g_player[playerNum].ps;
    if (p->i!=spriteNum || origin.x!=p->pos.x || origin.y!=p->pos.y || origin.z!=p->pos.z || fanState(playerNum,*f)<=f->lock) return false;
    vec3_t ray;
    if (!fanVector(shots[playerNum].fanDirection,ray)) return false;
    vec3_t hand=origin; int16_t sect=int16_t(sector); bool clamped=false;
    if (G_VRResolveShot(playerNum,hand,sect,clamped) && (unsigned)sect<(unsigned)numsectors) { origin=hand; sector=sect; }
    vector=ray;
    return true;
}

void G_VRFanAfterInput(int playerNum)
{
    auto const f=fanBlock(playerNum);
    if (!f || !fanState(playerNum,*f)) return;
    auto const p=g_player[playerNum].ps;
    auto const &d=shots[playerNum].fanDirection;
    if ((unsigned)p->i<MAXSPRITES && (d[0] || d[1])) sprite[p->i].ang=getangle(d[0],d[1]);
}

bool G_VRFanScriptView(int playerNum, int label, int32_t value)
{
    bool const q16=label==PLAYER_Q16ANG || label==PLAYER_Q16HORIZ;
    bool const ang=label==PLAYER_ANG || label==PLAYER_Q16ANG, horiz=label==PLAYER_HORIZ || label==PLAYER_Q16HORIZ;
    if (!ang && !horiz) return false;
    auto const f=fanBlock(playerNum);
    if (!f) return false;
    auto const p=g_player[playerNum].ps;
    int const state=fanState(playerNum,*f);
    if (!state && !p->kickback_pic) return false;
    int const v=q16 ? fix16_to_int(value) : value;
    auto &aim=fanAims[playerNum];
    // The volley turns the view onto each locked target at frame 0, then starts the shot: keep that aim for the shot.
    if (state<0 && !p->kickback_pic)
    {
        if (!aim.pending || int32_t(lockclock)-aim.at>TICSPERFRAME) aim.angSet=aim.horizSet=false;
        aim.pending=true; aim.at=int32_t(lockclock);
        if (ang) { aim.ang=v&2047; aim.angSet=true; } else { aim.horiz=v; aim.horizSet=true; }
    }
    if (fanTest())
        LOG_F(INFO,"VR fan view write dropped: player=%d %s=%d state=%d frame=%d.",playerNum,ang ? "ang" : "horiz",v,state,p->kickback_pic);
    return true;
}

bool G_VRFanVolleyAim(int playerNum, vec3_t const &origin, vec3_t &direction)
{
    auto const f=fanBlock(playerNum);
    if (!f) return false;
    auto &aim=fanAims[playerNum];
    if (!aim.pending || !aim.angSet || int32_t(lockclock)<aim.at || int32_t(lockclock)-aim.at>4*TICSPERFRAME || fanState(playerNum,*f)>0) return false;
    auto const p=g_player[playerNum].ps;
    if ((unsigned)p->cursectnum>=(unsigned)numsectors) return false;
    // Where the script aimed the view: from the eye along its angle and horizon, to what that ray meets.
    vec3_t const eye=p->pos;
    int const horiz=aim.horizSet ? aim.horiz : fix16_to_int(p->q16horiz);
    int32_t const xv=sintable[(aim.ang+512)&2047], yv=sintable[aim.ang&2047], zv=(100-horiz)*2048;
    hitdata_t hit;
    hitscan(&eye,p->cursectnum,xv,yv,zv,&hit,CLIPMASK1);
    vec3_t point;
    if (hit.sect>=0 && (hit.sprite>=0 || hit.wall>=0 || hit.sect>=0)) point=hit.xyz;
    else point={eye.x+xv,eye.y+yv,eye.z+zv/16};
    if (hit.sprite>=0)
    {
        // A sprite: its middle, not the edge the eye ray grazed.
        auto const &s=sprite[hit.sprite];
        point={s.x,s.y,hit.z};
    }
    double const dx=point.x-origin.x, dy=point.y-origin.y, dz=(point.z-origin.z)/16.;
    double const l=std::sqrt(dx*dx+dy*dy+dz*dz);
    if (l<1.) return false;
    direction={int32_t(std::lround(dx/l*32767.)),int32_t(std::lround(dy/l*32767.)),int32_t(std::lround(dz/l*32767.))};
    if (fanTest())
        LOG_F(INFO,"VR fan volley shot: player=%d ang=%d horiz=%d target=%d health=%d at=%d,%d,%d from=%d,%d,%d.",playerNum,aim.ang,horiz,int(hit.sprite),
              hit.sprite>=0 ? int(sprite[hit.sprite].extra) : 0,point.x,point.y,point.z,origin.x,origin.y,origin.z);
    return true;
}

// ---- Co-op: Ion Fury's revolver fan lives in global gamevars (one player's state, clobbered by every other player's
// code: 5889-5898 of player.con zero it for anyone not holding the revolver). With more than one player, each player's
// code runs with that player's own copy of them (the live globals belong to `owner`; switching saves and loads). ----
namespace
{
char const *const fanPlayerVarNames[]={"press_alt","weapon1_alt","weapon1_alt_time","weapon1_alt_skill","w1alt","face_target","w1_sparkle"};
char const *const fanPlayerArrayNames[]={"num_targets"};
struct PlayerVars
{
    bool ready=false; int owner=-1;
    std::vector<int> vars, arrays;
    std::vector<intptr_t> values[MAXPLAYERS];
    std::vector<uint8_t> arrayBytes[MAXPLAYERS];
    bool seeded[MAXPLAYERS]{};
} playerVars;
void playerVarsSetup()
{
    auto &pv=playerVars;
    pv.ready=true;
    if (!FURY) return;
    for (auto name:fanPlayerVarNames)
    {
        int const id=hash_find(&h_gamevars,name);
        if (id>=0 && !(aGameVars[id].flags & (GAMEVAR_PERPLAYER|GAMEVAR_PERACTOR|GAMEVAR_SYSTEM|GAMEVAR_READONLY|GAMEVAR_SPECIAL|GAMEVAR_PTR_MASK))) pv.vars.push_back(id);
    }
    for (auto name:fanPlayerArrayNames)
    {
        int const id=hash_find(&h_arrays,name);
        if (id>=0 && aGameArrays[id].size>0 && aGameArrays[id].size<=64 && !(aGameArrays[id].flags & GAMEARRAY_TYPE_MASK)
            && !(aGameArrays[id].flags & GAMEARRAY_STRIDE2))
            pv.arrays.push_back(id);
    }
}
void playerVarsSave(int player)
{
    auto &v=playerVars.values[player];
    auto &b=playerVars.arrayBytes[player];
    v.clear(); b.clear();
    for (int id:playerVars.vars) v.push_back(aGameVars[id].global);
    for (int id:playerVars.arrays)
    {
        auto const *at=(uint8_t const *)aGameArrays[id].pValues;
        b.insert(b.end(),at,at+aGameArrays[id].size*sizeof(intptr_t));
    }
    playerVars.seeded[player]=true;
}
void playerVarsLoad(int player)
{
    auto const &v=playerVars.values[player];
    auto const &b=playerVars.arrayBytes[player];
    size_t k=0, o=0;
    for (int id:playerVars.vars) aGameVars[id].global=v[k++];
    for (int id:playerVars.arrays)
    {
        size_t const n=aGameArrays[id].size*sizeof(intptr_t);
        memcpy(aGameArrays[id].pValues,b.data()+o,n); o+=n;
    }
}
}

// A player who left, joined or respawned starts from the reset values; -1: everyone (a new level, a disconnect).
static void playerVarsForget(int player)
{
    if (player<0) { for (auto &aim:fanAims) aim={}; }
    else if (unsigned(player)<MAXPLAYERS) fanAims[player]={};
    auto &pv=playerVars;
    if (player<0) { pv.owner=-1; for (auto &seeded:pv.seeded) seeded=false; return; }
    if ((unsigned)player>=MAXPLAYERS) return;
    pv.seeded[player]=false;
    if (pv.owner==player) pv.owner=-1;   // the live values are that player's: never saved back for them
}

// A map transition invalidates sprite indices even in single player,
// where the per-player co-op copies are never loaded.
void G_VRResetLevelFan()
{
    if (!FURY) return;
    if (!playerVars.ready) playerVarsSetup();
    for (int id:playerVars.vars) aGameVars[id].global=aGameVars[id].defaultValue;
    for (int id:playerVars.arrays)
        for (int i=1;i<aGameArrays[id].size;++i) aGameArrays[id].pValues[i]=-1;
}

void G_VRPlayerVarsEnter(int playerNum)
{
    if ((unsigned)playerNum>=MAXPLAYERS) return;
    if (!playerVars.ready) playerVarsSetup();
    auto &pv=playerVars;
    if (pv.vars.empty() && pv.arrays.empty()) return;
    if (numplayers<2 && !g_netServer && !g_netClient) { pv.owner=-1; return; }
    if (pv.owner==playerNum) return;
    if ((unsigned)pv.owner<MAXPLAYERS) playerVarsSave(pv.owner);
    // A player seen for the first time starts from the game's reset values: the fan down, nothing locked.
    if (!pv.seeded[playerNum])
    {
        auto &v=pv.values[playerNum];
        auto &b=pv.arrayBytes[playerNum];
        v.clear(); b.clear();
        for (int id:pv.vars) v.push_back(aGameVars[id].defaultValue);
        for (int id:pv.arrays)   // Ion Fury's empty lock list is -1 in every slot
            for (int i=0;i<int(aGameArrays[id].size);++i) { intptr_t const none=-1; auto const *at=(uint8_t const *)&none; b.insert(b.end(),at,at+sizeof(none)); }
        pv.seeded[playerNum]=true;
    }
    playerVarsLoad(playerNum);
    pv.owner=playerNum;
}

int G_VRPlayerVarsPack(int playerNum, uint8_t *out, int size)
{
    if ((unsigned)playerNum>=MAXPLAYERS) return 0;
    if (!playerVars.ready) playerVarsSetup();
    auto &pv=playerVars;
    if (pv.vars.empty() && pv.arrays.empty()) return 0;
    std::vector<int32_t> values;
    if (pv.owner==playerNum || (unsigned)pv.owner>=MAXPLAYERS)
    {
        for (int id:pv.vars) values.push_back(int32_t(aGameVars[id].global));
        for (int id:pv.arrays) for (int i=0;i<int(aGameArrays[id].size);++i) values.push_back(int32_t(Gv_GetArrayValue(id,i)));
    }
    else if (pv.seeded[playerNum])
    {
        for (auto v:pv.values[playerNum]) values.push_back(int32_t(v));
        auto const &b=pv.arrayBytes[playerNum];
        for (size_t o=0;o+sizeof(intptr_t)<=b.size();o+=sizeof(intptr_t)) { intptr_t v; memcpy(&v,b.data()+o,sizeof(v)); values.push_back(int32_t(v)); }
    }
    else return 0;
    if (int(values.size()*4)>size) return 0;
    for (size_t i=0;i<values.size();++i) for (int k=0;k<4;++k) out[i*4+k]=uint8_t(uint32_t(values[i])>>(8*k));
    return int(values.size()*4);
}

static int32_t syncedState, syncedLocks; static uint32_t syncedAt; static bool syncedAny;
bool G_VRPlayerVarsSynced(int &state, int &locks)
{
    if (!syncedAny || uint32_t(uint32_t(totalclock)-syncedAt)>60) return false;
    state=syncedState; locks=syncedLocks; return true;
}
void G_VRPlayerVarsUnpack(uint8_t const *in, int size)
{
    if (!playerVars.ready) playerVarsSetup();
    auto &pv=playerVars;
    size_t count=pv.vars.size();
    for (int id:pv.arrays) count+=aGameArrays[id].size;
    if (!count || size!=int(count*4)) return;
    auto at=[&](size_t i) { return int32_t(uint32_t(in[i*4])|uint32_t(in[i*4+1])<<8|uint32_t(in[i*4+2])<<16|uint32_t(in[i*4+3])<<24); };
    syncedState=pv.vars.size()>1 ? at(1) : 0;   // weapon1_alt, the second name
    syncedLocks=0;
    for (size_t i=pv.vars.size()+1;i<count;++i) syncedLocks+=at(i)!=-1;
    syncedAt=uint32_t(totalclock); syncedAny=true;
    bool const live=pv.owner==myconnectindex || (unsigned)pv.owner>=MAXPLAYERS;
    if (!live) playerVarsSave(myconnectindex);
    auto &v=pv.values[myconnectindex];
    auto &b=pv.arrayBytes[myconnectindex];
    size_t k=0;
    if (live)
    {
        for (int id:pv.vars) aGameVars[id].global=at(k++);
        for (int id:pv.arrays) for (int i=0;i<int(aGameArrays[id].size);++i) { intptr_t const x=at(k++); ((intptr_t *)aGameArrays[id].pValues)[i]=x; }
    }
    else
    {
        v.clear(); b.clear();
        for (size_t i=0;i<pv.vars.size();++i) v.push_back(at(k++));
        for (int id:pv.arrays) for (int i=0;i<int(aGameArrays[id].size);++i) { intptr_t const x=at(k++); auto const *p=(uint8_t const *)&x; b.insert(b.end(),p,p+sizeof(x)); }
        pv.seeded[myconnectindex]=true;
    }
}

bool G_VRPlayerVarsResting(uint8_t const *in, int size)
{
    auto const &pv=playerVars;
    int const vars=int(pv.vars.size());
    for (int i=0;i*4+3<size;++i)
    {
        int32_t const v=int32_t(uint32_t(in[i*4])|uint32_t(in[i*4+1])<<8|uint32_t(in[i*4+2])<<16|uint32_t(in[i*4+3])<<24);
        // press_alt and weapon1_alt (the first two names) at 0, the lock list empty (num_targets[0] is unused by the game)
        if (i<vars ? (i<2 && v!=0) : (i>vars && v!=-1)) return false;
    }
    return true;
}
