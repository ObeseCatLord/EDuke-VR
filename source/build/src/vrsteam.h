// Optional Linux Steamworks flat API. Bind the user's installed redistributable at runtime.
#pragma once
#ifdef __linux__
#include <dlfcn.h>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <string>
#include <chrono>
namespace edvrsteam {
static void *lib, *friends, *stats;
static unsigned game;
static bool pending;
static std::chrono::steady_clock::time_point flushed;
template<typename T> static T sym(const char *s) { return reinterpret_cast<T>(dlsym(lib,s)); }
static void (*stop)(), (*pump)();
static bool (*store)(void*), (*award)(void*,const char*), (*get)(void*,const char*,bool*),
    (*presence)(void*,const char*,const char*), (*stat)(void*,const char*,int32_t);
static bool (*getInt)(void*,const char*,int32_t*);
static unsigned (*count)(void*);
static const char *(*name)(void*,unsigned);
static void (*clear)(void*);
static bool flush()
{
    flushed=std::chrono::steady_clock::now();
    if (pending && store(stats)) pending=false;
    return !pending;
}
static void tick()
{
    if (!game) return;
    pump();
    if (pending && std::chrono::steady_clock::now()-flushed>std::chrono::seconds(2)) flush();
}
static void closeSession()
{
    if (game) { flush(); clear(friends); stop(); }
    game=0; pending=false; friends=stats=nullptr;
    if (lib) { dlclose(lib); lib=nullptr; }
}
static bool openSession(unsigned id,const char *path)
{
    if ((id!=562860 && id!=434050) || !path || path[0]!='/' || lib) return false;
    lib=dlopen(path,RTLD_NOW|RTLD_LOCAL);
    if (!lib) return false;
    auto init=sym<bool(*)()>("SteamAPI_Init");
    auto client=sym<void*(*)(const char*)>("SteamInternal_CreateInterface");
    auto user=sym<int(*)()>("SteamAPI_GetHSteamUser"), pipe=sym<int(*)()>("SteamAPI_GetHSteamPipe");
    using Interface=void*(*)(void*,int,int,const char*);
    auto getFriends=sym<Interface>("SteamAPI_ISteamClient_GetISteamFriends");
    auto getStats=sym<Interface>("SteamAPI_ISteamClient_GetISteamUserStats");
    auto utils=sym<void*(*)(void*,int,const char*)>("SteamAPI_ISteamClient_GetISteamUtils");
    auto app=sym<unsigned(*)(void*)>("SteamAPI_ISteamUtils_GetAppID");
    auto request=sym<bool(*)(void*)>("SteamAPI_ISteamUserStats_RequestCurrentStats");
#define EDVR_BIND(x,s) x=sym<decltype(x)>("SteamAPI_" s); if (!x) {closeSession();return false;}
    EDVR_BIND(stop,"Shutdown")
    EDVR_BIND(pump,"RunCallbacks")
    EDVR_BIND(presence,"ISteamFriends_SetRichPresence")
    EDVR_BIND(clear,"ISteamFriends_ClearRichPresence")
    EDVR_BIND(count,"ISteamUserStats_GetNumAchievements")
    EDVR_BIND(name,"ISteamUserStats_GetAchievementName")
    EDVR_BIND(award,"ISteamUserStats_SetAchievement")
    EDVR_BIND(get,"ISteamUserStats_GetAchievement")
    EDVR_BIND(store,"ISteamUserStats_StoreStats")
    EDVR_BIND(getInt,"ISteamUserStats_GetStat")
    EDVR_BIND(stat,"ISteamUserStats_SetStat")
#undef EDVR_BIND
    if (!init || !client || !user || !pipe || !getFriends || !getStats || !utils || !app || !request)
    { closeSession(); return false; }
    char value[16]; snprintf(value,sizeof(value),"%u",id);
    const char *prev=getenv("SteamAppId"); std::string old=prev?prev:"";
    setenv("SteamAppId",value,1);
    bool const ok=init();
    if (prev) setenv("SteamAppId",old.c_str(),1); else unsetenv("SteamAppId");
    if (!ok) { closeSession();return false; }
    auto c=client("SteamClient017");
    auto u=c?utils(c,pipe(),"SteamUtils009"):nullptr;
    if (u && app(u)==id)
    {
        friends=getFriends(c,user(),pipe(),"SteamFriends015");
        stats=getStats(c,user(),pipe(),"STEAMUSERSTATS_INTERFACE_VERSION011");
    }
    if (!friends || !stats || !request(stats)) { stop();closeSession(); return false; }
    game=id;
    flushed=std::chrono::steady_clock::now();
    return true;
}
static bool unlock(const char *key)
{
    if (!game || !key || !*key) return false;
    bool have=false;
    if (get(stats,key,&have) && have) return true;
    if (!award(stats,key)) return false;
    pending=true;
    return true;
}
}
#endif
