// SPDX-License-Identifier: GPL-2.0-only
// SteamVR's on-screen keyboard for text fields (see steamvr_keyboard.h).
//
// OpenVR is reached the way its own loader (openvr_api) does it, without shipping that library:
// SteamVR's location comes from openvrpaths.vrpath, vrclient is loaded from there and its
// IVRClientCore gives the C function table of IVROverlay. The keyboard belongs to a small invisible
// overlay of ours; in "minimal" mode it sends every key at once, and those keys are typed into the
// field like keyboard input.
#include "steamvr_keyboard.h"

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#else
#include <dlfcn.h>
#endif

namespace
{
void (*g_steamvrKeyboardLog)(char const *message);
void logf(char const *format, ...) __attribute__((format(printf, 1, 2)));
void logf(char const *format, ...)
{
    if (!g_steamvrKeyboardLog) return;
    char buffer[512];
    va_list args;
    va_start(args, format);
    std::vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    g_steamvrKeyboardLog(buffer);
}

// IVRClientCore_003 (OpenVR src/ivrclientcore.h): a C++ interface without a virtual destructor,
// called through its vtable by hand (a class with no implementation in sight would let the
// optimiser treat calls to it as unreachable). Slots: 0 Init, 1 Cleanup, 2 IsInterfaceVersionValid,
// 3 GetGenericInterface, 4 BIsHmdPresent. The object is the first ("this") argument on every ABI
// used here (x86-64 System V, Windows x64).
struct ClientCore
{
    void *self;
    void **vtable() const { return *static_cast<void ***>(self); }
    int Init(int applicationType, char const *startupInfo) const
    { return reinterpret_cast<int (*)(void *, int, char const *)>(vtable()[0])(self,applicationType,startupInfo); }
    void *GetGenericInterface(char const *nameAndVersion, int *error) const
    { return reinterpret_cast<void *(*)(void *, char const *, int *)>(vtable()[3])(self,nameAndVersion,error); }
};
using FactoryFn = void *(*)(char const *interfaceName, int *returnCode);

// IVROverlay_028 function table (openvr_capi.h of SteamVR 2.15): the slots used here.
constexpr char const *OverlayTable = "FnTable:IVROverlay_028";
enum : unsigned { SlotCreateOverlay=1, SlotDestroyOverlay=3, SlotPollNextOverlayEvent=48, SlotShowKeyboardForOverlay=75,
                  SlotHideKeyboard=77 };
#ifdef _WIN32
#define OVR_CALL __stdcall
constexpr uint32_t EventSize=64, EventTextOffset=16;   // VREvent_t (8-byte aligned union)
#else
#define OVR_CALL
constexpr uint32_t EventSize=60, EventTextOffset=12;   // VREvent_t (packed 4 on Linux)
#endif
using CreateOverlayFn = int (OVR_CALL *)(char *key, char *name, uint64_t *handle);
using DestroyOverlayFn = int (OVR_CALL *)(uint64_t handle);
using PollEventFn = bool (OVR_CALL *)(uint64_t handle, void *event, uint32_t size);
using ShowKeyboardFn = int (OVR_CALL *)(uint64_t handle, int inputMode, int lineMode, uint32_t flags, char *description,
                                         uint32_t maxChars, char *existingText, uint64_t userValue);
using HideKeyboardFn = void (OVR_CALL *)();
constexpr int ApplicationOverlay=2;
constexpr uint32_t EventKeyboardClosed=1200, EventKeyboardCharInput=1201, EventKeyboardDone=1202, EventKeyboardClosedGlobal=1204;
constexpr uint32_t KeyboardMinimal=1, KeyboardModal=2;

struct State
{
    bool tried=false, ready=false, shown=false, dismissed=false, wanted=false;
    void *module=nullptr;
    ClientCore core{};
    void **overlay=nullptr;
    uint64_t handle=0;
} state;

std::string registryPath()
{
    if (char const *over=std::getenv("VR_PATHREG_OVERRIDE")) if (*over) return over;
#ifdef _WIN32
    char path[MAX_PATH];
    if (SHGetFolderPathA(nullptr,CSIDL_LOCAL_APPDATA,nullptr,0,path)!=S_OK) return {};
    return std::string(path)+"\\openvr\\openvrpaths.vrpath";
#else
    char const *config=std::getenv("XDG_CONFIG_HOME");
    std::string base=config && *config ? config : std::string(std::getenv("HOME") ? std::getenv("HOME") : "")+"/.config";
    return base+"/openvr/openvrpaths.vrpath";
#endif
}

// The first entry of the "runtime" list in openvrpaths.vrpath (a small JSON file).
std::string runtimePath()
{
    std::ifstream file(registryPath());
    if (!file) return {};
    std::stringstream text; text<<file.rdbuf();
    std::string const json=text.str();
    size_t at=json.find("\"runtime\"");
    if (at==std::string::npos || (at=json.find('[',at))==std::string::npos || (at=json.find('"',at))==std::string::npos) return {};
    std::string out;
    for (++at;at<json.size() && json[at]!='"';++at)
    {
        if (json[at]=='\\' && at+1<json.size()) ++at;
        out+=json[at];
    }
    return out;
}

void *loadLibrary(std::string const &path)
{
#ifdef _WIN32
    return LoadLibraryA(path.c_str());
#else
    return dlopen(path.c_str(),RTLD_NOW|RTLD_LOCAL);
#endif
}
void *symbol(void *module, char const *name)
{
#ifdef _WIN32
    return reinterpret_cast<void *>(GetProcAddress(static_cast<HMODULE>(module),name));
#else
    return dlsym(module,name);
#endif
}

bool start()
{
    state.tried=true;
    std::string const runtime=runtimePath();
    if (runtime.empty()) { logf("SteamVR keyboard: no OpenVR path registry (%s).",registryPath().c_str()); return false; }
#ifdef _WIN32
    std::string const client=runtime+"\\bin\\vrclient_x64.dll";
#else
    std::string const client=runtime+"/bin/linux64/vrclient.so";
#endif
    state.module=loadLibrary(client);
    if (!state.module) { logf("SteamVR keyboard: cannot load %s.",client.c_str()); return false; }
    auto const factory=reinterpret_cast<FactoryFn>(symbol(state.module,"VRClientCoreFactory"));
    int code=0;
    state.core.self=factory ? factory("IVRClientCore_003",&code) : nullptr;
    if (!state.core.self) { logf("SteamVR keyboard: no IVRClientCore_003 in %s (%d).",client.c_str(),code); return false; }
    // The game is already SteamVR's scene application through OpenXR, so vrclient is normally set
    // up in this process: ask for the overlay interface first, and only without it start an
    // overlay context of our own (never a second scene context, which could disturb the session).
    int init=-1, error=0;
    state.overlay=static_cast<void **>(state.core.GetGenericInterface(OverlayTable,&error));
    if (!state.overlay)
    {
        init=state.core.Init(ApplicationOverlay,nullptr);
        state.overlay=static_cast<void **>(state.core.GetGenericInterface(OverlayTable,&error));
    }
    if (!state.overlay)
    {
        logf("SteamVR keyboard: no %s (init %d, error %d).",OverlayTable,init,error);
        return false;
    }
    char key[]="eduke32vr.textentry", name[]="EDuke VR keyboard";
    int const created=reinterpret_cast<CreateOverlayFn>(state.overlay[SlotCreateOverlay])(key,name,&state.handle);
    if (created!=0 || !state.handle) { logf("SteamVR keyboard: CreateOverlay failed (%d, init %d).",created,init); return false; }
    logf("SteamVR keyboard: ready (%s).",init<0 ? "the OpenXR session's OpenVR context" : "own overlay context");
    return state.ready=true;
}
}

namespace eduke_xr
{
void steamvrKeyboardSetLog(void (*log)(char const *message)) { g_steamvrKeyboardLog=log; }

void steamvrKeyboardUpdate(bool runtimeIsSteamVR, bool wantOpen, char const *description, unsigned maxChars, void (*typeChar)(char))
{
    if (!wantOpen) state.dismissed=false;   // the next field may open it again
    bool const open=wantOpen && !state.dismissed;
    if (!runtimeIsSteamVR || (!state.ready && (state.tried || !open))) return;
    if (!state.ready && !start()) return;
    if (open && !state.shown)
    {
        char text[]="";
        char label[64];
        std::snprintf(label,sizeof(label),"%s",description && *description ? description : "EDuke VR");
        int const shown=reinterpret_cast<ShowKeyboardFn>(state.overlay[SlotShowKeyboardForOverlay])
            (state.handle,0,0,KeyboardMinimal|KeyboardModal,label,maxChars ? maxChars : 64u,text,0);
        state.shown=shown==0;
        logf("SteamVR keyboard: show \"%s\" -> %d.",label,shown);
        if (!state.shown) state.dismissed=true;   // don't retry every frame
    }
    else if (!open && state.shown)
    {
        reinterpret_cast<HideKeyboardFn>(state.overlay[SlotHideKeyboard])();
        state.shown=false;
    }
    alignas(8) unsigned char event[64];
    auto const poll=reinterpret_cast<PollEventFn>(state.overlay[SlotPollNextOverlayEvent]);
    while (poll(state.handle,event,EventSize))
    {
        uint32_t type; std::memcpy(&type,event,sizeof(type));
        if (type==EventKeyboardCharInput)
        {
            char input[9]{}; std::memcpy(input,event+EventTextOffset,8);
            for (char const *c=input;*c;++c)
                if (typeChar) typeChar(*c=='\n' ? char(13) : *c);
        }
        else if (type==EventKeyboardDone)
        {
            if (typeChar && state.shown) typeChar(char(13));   // Done submits the field
            state.shown=false; state.dismissed=true;
        }
        else if (type==EventKeyboardClosed || type==EventKeyboardClosedGlobal)
        {
            state.shown=false; state.dismissed=true;   // closed by the player: not again for this field
        }
    }
}

void steamvrKeyboardShutdown()
{
    if (state.ready && state.overlay)
    {
        if (state.shown) reinterpret_cast<HideKeyboardFn>(state.overlay[SlotHideKeyboard])();
        reinterpret_cast<DestroyOverlayFn>(state.overlay[SlotDestroyOverlay])(state.handle);
    }
    // The vrclient context is SteamVR's own for the OpenXR session as well: never Cleanup() it here.
    state=State{};
}
}
