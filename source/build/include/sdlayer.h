// SDL interface layer
// for the Build Engine
// by Jonathon Fowler (jf@jonof.id.au)

#ifndef build_interface_layer_
#define build_interface_layer_ SDL

#include "baselayer.h"
#include "compat.h"
#include "sdl_inc.h"

#define EDUKE32_SDL_LINKED_PREREQ(x, a, b, c) ((x).major > (a) || ((x).major == (a) && ((x).minor > (b) || ((x).minor == (b) && (x).patch >= (c)))))

// getenv for variables read every frame and never set while the game runs: looked up once per thread.
char const *sdlayer_getenv_cached(char const *name);

#ifdef USE_OPENXR
namespace eduke_xr { class Runtime; }
eduke_xr::Runtime *sdlayer_xr_worldRuntime();
// Called at every swap; the game shows flat frames the headset did not receive (intermissions, logos).
extern void (*sdlayer_xr_flatFrameHook)(void);
bool sdlayer_xr_requested();
// Environment option, or its EDUKE32_XR=play preset default, else nullptr.
char const *sdlayer_xr_option(char const *name);
void sdlayer_xr_disableWorld(char const *reason, bool retry = true);
bool sdlayer_xr_worldActive();
// True while a running OpenXR session paces frames through xrWaitFrame.
bool sdlayer_xr_paced();
// Game render size from OpenXR (EDUKE32_XR_RESOLUTION=auto|WxH|window and
// EDUKE32_XR_RENDER_SCALE). Returns false to keep the requested mode.
bool sdlayer_xr_renderExtent(int32_t &x, int32_t &y);
void sdlayer_xr_cancelMenuPresentation();
bool sdlayer_xr_overlayTargetBound();
bool sdlayer_xr_tintWorld(float const *rgba, float const *correction);
#endif

extern int32_t maxrefreshfreq;

#ifdef _WIN32
HWND win_gethwnd(void);
HINSTANCE win_gethinstance(void);
#endif

#include "sdlappicon.h"

#if (SDL_MAJOR_VERSION < 2 && SDL_MINOR_VERSION < 3) // SDL 1.2
int32_t SDL_WaitEventTimeout(SDL_Event *event, int32_t timeout);
#endif

#define SDL_GL_ATTRIBUTES(iter, attrib)                                                                                \
    for (iter = 0; iter < (int32_t)ARRAY_SIZE(attrib); iter++)                                                         \
    {                                                                                                                  \
        int32_t j = attrib[iter].value;                                                                                \
        SDL_GL_SetAttribute(attrib[iter].attr, j);                                                                     \
    }

#define SDL_ADDMODE(x, y, c, f)                                                                                        \
    {                                                                                                                  \
        int fullscreen;                                                                                                \
        for (fullscreen = f; fullscreen >= 0; --fullscreen)                                                            \
        {                                                                                                              \
            if (validmodecnt < MAXVALIDMODES)                                                                          \
            {                                                                                                          \
                int32_t mn;                                                                                            \
                for (mn = 0; mn < validmodecnt; mn++)                                                                  \
                    if (validmode[mn].xdim == x && validmode[mn].ydim == y && validmode[mn].bpp == c &&                \
                        validmode[mn].fs == fullscreen)                                                                \
                        break;                                                                                         \
                if (mn == validmodecnt)                                                                                \
                {                                                                                                      \
                    validmode[validmodecnt].xdim = x;                                                                  \
                    validmode[validmodecnt].ydim = y;                                                                  \
                    validmode[validmodecnt].bpp = c;                                                                   \
                    validmode[validmodecnt].fs = fullscreen;                                                           \
                    validmodecnt++;                                                                                    \
                    /*initprintf("  - %dx%d %d-bit %s\n", x, y, c, (fullscreen&1)?"fullscreen":"windowed");*/          \
                }                                                                                                      \
            }                                                                                                          \
        }                                                                                                              \
    }

#define SDL_CHECKMODE(w, h) ((w < MAXXDIM) && (h < MAXYDIM) && (w >= MINXDIM) && (h >= MINYDIM) && (((float)w/(float)h) >= 1.2f))

#define SDL_CHECKFSMODES(w, h)                                                                                         \
    if (w == 0 && h == 0)                                                                                              \
    {                                                                                                                  \
        initprintf("No fullscreen modes available!\n");                                                                \
        w = MAXXDIM;                                                                                                   \
        h = MAXYDIM;                                                                                                   \
    }

#if SDL_MAJOR_VERSION >= 2
#define SDL2_VIDEO_ERR(XX)                                                                                             \
    {                                                                                                                  \
        initprintf("Unable to set video mode: " XX " failed: %s\n", SDL_GetError());                                   \
        destroy_window_resources();                                                                                    \
        return -1;                                                                                                     \
    }
#endif

static inline void idle_waitevent_timeout(uint32_t timeout)
{
    SDL_WaitEventTimeout(NULL, timeout);
}

static inline void idle_waitevent(void)
{
    SDL_WaitEvent(NULL);
}

static inline void idle(int const msec = 1)
{
#ifdef _WIN32
    Sleep(msec);
#else
    timespec req = { 0, msec * 1000000 };
    do { } while (nanosleep(&req, &req));
#endif
}

#else
#if (build_interface_layer_ != SDL)
#error "Already using the " build_interface_layer_ ". Can't now use SDL."
#endif
#endif // build_interface_layer_
