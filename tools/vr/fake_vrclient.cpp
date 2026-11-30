// Build: g++ -shared -fPIC -o DIR/bin/linux64/vrclient.so tools/vr/fake_vrclient.cpp, write DIR/openvrpaths.vrpath
// ({"runtime":["DIR"]}) and run scenes/mp-steamvr-keyboard.json with --env VR_PATHREG_OVERRIDE=DIR/openvrpaths.vrpath
// --env EDUKE32_XR_TEST_STEAMVR_KEYBOARD=1 (the lab has no SteamVR).
// Test stand-in for SteamVR's vrclient: just enough IVRClientCore + IVROverlay to drive the keyboard.
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace {
const char *script="Dukx\be";   // typed one key per poll, then Done
int at=-1; bool open=false;
int createOverlay(char *key, char *, uint64_t *h) { std::fprintf(stderr,"FAKEVR create %s\n",key); *h=42; return 0; }
int destroyOverlay(uint64_t) { return 0; }
int showKeyboard(uint64_t h, int, int, uint32_t flags, char *desc, uint32_t max, char *, uint64_t)
{ std::fprintf(stderr,"FAKEVR show h=%llu flags=%u desc=%s max=%u\n",(unsigned long long)h,flags,desc,max); at=0; open=true; return 0; }
void hideKeyboard() { std::fprintf(stderr,"FAKEVR hide\n"); open=false; }
bool poll(uint64_t, void *event, uint32_t size)
{
    if (!open || at<0 || size!=60) return false;
    unsigned char *e=static_cast<unsigned char *>(event); std::memset(e,0,size);
    uint32_t type;
    if (script[at]) { type=1201; e[12]=script[at++]; }
    else { type=1202; open=false; at=-1; }
    std::memcpy(e,&type,4);
    return true;
}
void *table[100];
struct Core {
    virtual int Init(int type, char const *) { std::fprintf(stderr,"FAKEVR init %d\n",type); return 0; }
    virtual void Cleanup() {}
    virtual int IsInterfaceVersionValid(char const *) { return 0; }
    virtual void *GetGenericInterface(char const *name, int *err)
    {
        std::fprintf(stderr,"FAKEVR interface %s\n",name);
        if (std::strcmp(name,"FnTable:IVROverlay_028")) { *err=105; return nullptr; }
        table[1]=(void *)createOverlay; table[3]=(void *)destroyOverlay; table[48]=(void *)poll;
        table[75]=(void *)showKeyboard; table[77]=(void *)hideKeyboard; *err=0; return table;
    }
    virtual bool BIsHmdPresent() { return true; }
    virtual char const *GetEnglishStringForHmdError(int) { return ""; }
    virtual char const *GetIDForVRInitError(int) { return ""; }
} core;
}
extern "C" __attribute__((visibility("default"))) void *VRClientCoreFactory(char const *name, int *code)
{ *code=0; std::fprintf(stderr,"FAKEVR factory %s\n",name); return std::strcmp(name,"IVRClientCore_003") ? nullptr : &core; }
