// SPDX-License-Identifier: GPL-2.0-only
// Included once by sector.cpp. No game data or Steam SDK is required.
#include <string>
#include <vector>
#ifdef USE_OPENXR
#include "vr.h"
#endif
namespace DukeAwards
{
// Preserve a shot across pellets, projectile travel, splash and delayed CON death.
// A reused slot or a subsequent attack must never inherit another shot's kills.
struct Counter { uint32_t serial; unsigned kills; };
static Counter counts[256];
static uint32_t serial, active, projectileId[MAXSPRITES], hitId[MAXSPRITES];
static std::vector<int> nearby;
static int commentary[237], playing=-1;
static bool discovered;

Attack::Attack(bool local, int projectile) : previous(active)
{
    active=0;
    if (!local || FURY || ud.recstat || g_networkMode==NET_DEDICATED_SERVER) return;
    if (unsigned(projectile)<MAXSPRITES && projectileId[projectile])
        active=projectileId[projectile];
    else
    {
        if (!++serial) ++serial;
        active=serial;
        counts[active%ARRAY_SIZE(counts)]={active,0};
    }
}
Attack::~Attack() { active=previous; }

void created(int index, int owner)
{
    hitId[index]=0;
    projectileId[index]=active && g_player[myconnectindex].ps && owner==g_player[myconnectindex].ps->i ? active : 0;
}
void damage(int target, int source)
{
    hitId[target]=active ? active : unsigned(source)<MAXSPRITES ? projectileId[source] : 0;
}
void killed(int target)
{
    uint32_t const id=hitId[target];
    hitId[target]=0;
    auto &c=counts[id%ARRAY_SIZE(counts)];
    if (id && c.serial==id && ++c.kills==5 && !ud.recstat)
        communityapiUnlockAchievement("ACH_KILL_5_ENEMIES_ONE_SHOT");
}

void enterLevel()
{
    active=serial=0;
    Bmemset(counts,0,sizeof(counts));
    Bmemset(projectileId,0,sizeof(projectileId));
    Bmemset(hitId,0,sizeof(hitId));
    nearby.clear();
    discovered=false;
    playing=-1;
    if (!WORLDTOUR || g_networkMode==NET_DEDICATED_SERVER) return;
    for (int i=0;i<MAXSPRITES;++i)
        if (sprite[i].statnum<MAXSTATUS)
            switch (sprite[i].picnum)
            {
                case 1353: case 1354: case 5846: case 5294: case 5736: case 5737:
                    nearby.push_back(i); break;
            }
}

// Read the shipped index on first use of each track. Only accept relative
// commentary paths. The original audio stays in the player's installation.
static bool play(int tag)
{
    if (tag<=0 || unsigned(tag)>=ARRAY_SIZE(commentary) || !ud.config.SoundToggle) return false;
    int &num=commentary[tag];
    if (!num)
    {
        auto fd=kopen4load("def/developer_commentary.def",0);
        if (fd==buildvfs_kfd_invalid) return false;
        int const n=kfilelength(fd);
        std::string data(n>0 && n<=262144 ? n : 0,' ');
        bool const ok=!data.empty() && kread(fd,&data[0],n)==n;
        kclose(fd);
        if (!ok) return false;
        for (size_t at=0;(at=data.find("path:",at))!=std::string::npos;)
        {
            size_t const begin=data.find('"',at+5);
            if (begin==std::string::npos) break;
            size_t const end=data.find('"',begin+1);
            if (end==std::string::npos) break;
            at=end+1;
            size_t const key=data.find("num:",at);
            if (key==std::string::npos || key>data.find('}',at) || Batoi(data.c_str()+key+4)!=tag) continue;
            auto path=data.substr(begin+1,end-begin-1);
            if (path.find("sound/DevCommentary/")!=0 || path.find("..")!=std::string::npos ||
                path.size()>=BMAX_PATH || path.compare(path.size()-4,4,".ogg")!=0) return false;
            int const slot=g_highestSoundIdx+1;
            if (slot>=MAXSOUNDS || S_DefineSound(slot,path.c_str(),0,0,255,0,0,1.f)<0) return false;
            num=slot;
            break;
        }
    }
    if (!num) return false;
    if (playing>=0 && S_CheckSoundPlaying(playing)) S_StopEnvSound(playing,-1);
    if (S_PlaySound(num)<=0) return false;
    playing=num;
    return true;
}

static bool inView(DukePlayer_t const *p, int i, int angle, int reach, int &score)
{
    auto const &s=sprite[i];
    if (s.statnum>=MAXSTATUS || !s.xrepeat || !s.yrepeat || (s.cstat&CSTAT_SPRITE_INVISIBLE)) return false;
    int const dx=s.x-p->pos.x, dy=s.y-p->pos.y;
    if (klabs(dx)>reach || klabs(dy)>reach) return false;
    int const co=sintable[(angle+512)&2047], si=sintable[angle&2047];
    int const ahead=mulscale14(dx,co)+mulscale14(dy,si);
    int const side=klabs(mulscale14(dy,co)-mulscale14(dx,si));
    if (ahead<0 || ahead>reach || side>96+ahead/2) return false;
    int const z=s.z-((s.cstat&CSTAT_SPRITE_YCENTER) ? 0 : tilesiz[s.picnum].y*s.yrepeat*2);
    score=ahead+side*3;
    // Luke hangs well above the floor in Lunar Reactor. Allow tall sightlines for cameos only.
    int const vertical=reach==2048 ? 144 : 72;
    return klabs(z-p->pos.z)<(vertical<<8) && cansee(p->pos.x,p->pos.y,p->pos.z,p->cursectnum,s.x,s.y,z,s.sectnum);
}

void look(int player)
{
    if (discovered || nearby.empty() || ud.recstat || player!=myconnectindex) return;
    auto const p=g_player[player].ps;
    if (p->cursectnum<0 || p->newowner>=0 || p->dead_flag) return;
    int angle=fix16_to_int(p->q16ang);
#ifdef USE_OPENXR
    angle=G_XRListenerAngle(angle);
#endif
    for (int i:nearby)
    {
        int const tile=sprite[i].picnum;
        char const *key=tile==1353 && ud.volume_number==0 && ud.level_number==2 ? "ACH_FIND_DOOMED_MARINE" :
                        tile==1354 && ud.volume_number==1 && ud.level_number==6 ? "ACH_FIND_LUKE_SKYWALKER" :
                        tile==5846 && ud.volume_number==4 && ud.level_number==3 ? "ACH_FIND_SAM" : nullptr;
        int score;
        if (!key || !inView(p,i,angle,2048,score)) continue;
        discovered=true;
        communityapiUnlockAchievement(key);
        break;
    }
}

bool use(int player, int angle)
{
    if (nearby.empty() || ud.recstat || player!=myconnectindex) return false;
    auto const p=g_player[player].ps;
    if (p->cursectnum<0 || p->newowner>=0 || p->dead_flag) return false;
    int best=-1, bestScore=INT32_MAX;
    for (int i:nearby)
    {
        int const tile=sprite[i].picnum;
        if (tile!=5294 && !((tile==5736 || tile==5737) && ud.volume_number==4 && ud.level_number==0)) continue;
        int score;
        if (inView(p,i,angle,1024,score) && score<bestScore) { best=i; bestScore=score; }
    }
    if (best<0) return false;
    if (sprite[best].picnum==5294)
    {
        if (!play(sprite[best].lotag)) return false;
        communityapiUnlockAchievement("ACH_LISTEN_TO_DEVELOPER_COMMENTARY");
    }
    else
    {
#ifndef EDUKE32_STANDALONE
        A_PlaySound(DUKE_TAKEPILLS,p->i);
        P_PalFrom(p,12,0,16,0);
        communityapiUnlockAchievement("ACH_USE_HOOKAH");
#endif
    }
    return true;
}
}
