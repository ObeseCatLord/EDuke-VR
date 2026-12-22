// SPDX-License-Identifier: GPL-2.0-only
// Copyright (C) 2026 EDuke32 VR contributors

#include "eduke_xr.h"
#include <chrono>
extern uint32_t polymost_xr2DDraws;
#include "../build/include/polymost_color_correction.h"

#ifdef _WIN32
// Windows: WGL binding; modern GL entry points come from the engine's glad loader.
# define WIN32_LEAN_AND_MEAN
# include <windows.h>
# include <unknwn.h>   // openxr_platform.h's D3D bindings name IUnknown
# include "glad/glad.h"
# ifndef GL_MAX_VIEWS_OVR
#  define GL_MAX_VIEWS_OVR 0x9631
# endif
# define XR_USE_PLATFORM_WIN32
# ifndef GL_OVR_multiview
typedef void (APIENTRYP PFNGLFRAMEBUFFERTEXTUREMULTIVIEWOVRPROC)(GLenum target, GLenum attachment, GLuint texture, GLint level,
                                                                 GLint baseViewIndex, GLsizei numViews);
# endif
#else
# define XR_USE_PLATFORM_XLIB
# define GL_GLEXT_PROTOTYPES 1
# include <GL/gl.h>
# include <GL/glext.h>
# include <GL/glx.h>
#endif
#define XR_USE_GRAPHICS_API_OPENGL
#include <SDL2/SDL.h>
#include <SDL2/SDL_syswm.h>
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include "steamvr_keyboard.h"
#include <string>
#include <vector>

namespace eduke_xr
{
namespace
{
constexpr uint32_t kViewCount = 2;
constexpr float    kNearZ = .05f, kFarZ = 100.f;

XrVector3f rotateVector(XrQuaternionf const &q, XrVector3f const &v)
{
    // v + 2w(u x v) + 2u x (u x v)
    XrVector3f const u { q.x, q.y, q.z };
    XrVector3f const t { 2 * (u.y * v.z - u.z * v.y), 2 * (u.z * v.x - u.x * v.z), 2 * (u.x * v.y - u.y * v.x) };
    return { v.x + q.w * t.x + (u.y * t.z - u.z * t.y), v.y + q.w * t.y + (u.z * t.x - u.x * t.z), v.z + q.w * t.z + (u.x * t.y - u.y * t.x) };
}

template <typename T> T clampTo(T value, T low, T high) { return value < low ? low : value > high ? high : value; }

bool containsNoCase(std::string const &text, char const *wanted)
{
    std::string a(text), b(wanted);
    for (auto &c : a) c = char(std::tolower((unsigned char)c));
    for (auto &c : b) c = char(std::tolower((unsigned char)c));
    return a.find(b) != std::string::npos;
}

std::string xrError(XrInstance instance, XrResult result, char const *where)
{
    char message[XR_MAX_RESULT_STRING_SIZE] = {};
    if (instance != XR_NULL_HANDLE)
        xrResultToString(instance, result, message);
    return std::string(where) + ": " + (message[0] ? message : std::to_string(result));
}

// Create an instance with the newest OpenXR version this build knows (1.1), falling back to 1.0
// for runtimes that only offer 1.0 (SteamVR on the Steam Frame answers 1.1 with
// XR_ERROR_API_VERSION_UNSUPPORTED). Nothing here needs 1.1-only functions.
XrResult createXrInstance(XrInstanceCreateInfo &info, XrInstance *instance)
{
    // Test hook: EDUKE32_XR_TEST_API10=1 asks for 1.0 straight away (a 1.0-only runtime's path).
    static bool const only10 = std::getenv("EDUKE32_XR_TEST_API10") != nullptr;
    info.applicationInfo.apiVersion = only10 ? XR_API_VERSION_1_0 : XR_CURRENT_API_VERSION;
    XrResult result = xrCreateInstance(&info, instance);
    if (result == XR_ERROR_API_VERSION_UNSUPPORTED && !only10)
    {
        info.applicationInfo.apiVersion = XR_API_VERSION_1_0;
        result = xrCreateInstance(&info, instance);
        static bool logged;
        if (!logged && XR_SUCCEEDED(result))
        {
            logged = true;
            std::fprintf(stderr, "OpenXR: the runtime offers OpenXR 1.0 only; using 1.0.\n");
        }
    }
    return result;
}

bool hasExtension(char const *wanted)
{
    GLint count = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &count);
    if (count > 0)
    {
        auto getStringi = reinterpret_cast<PFNGLGETSTRINGIPROC>(SDL_GL_GetProcAddress("glGetStringi"));
        for (GLint i = 0; getStringi && i < count; ++i)
            if (!std::strcmp(reinterpret_cast<char const *>(getStringi(GL_EXTENSIONS, i)), wanted))
                return true;
    }
    char const *all = reinterpret_cast<char const *>(glGetString(GL_EXTENSIONS));
    if (!all)
        return false;
    size_t length = std::strlen(wanted);
    for (char const *p = all; (p = std::strstr(p, wanted)); p += length)
        if ((p == all || p[-1] == ' ') && (p[length] == '\0' || p[length] == ' '))
            return true;
    return false;
}

struct GLState
{
    GLint     readFbo = 0, drawFbo = 0, readBuffer = GL_BACK, drawBuffer = GL_BACK, program = 0, vao = 0, arrayBuffer = 0, pixelPackBuffer = 0,
              renderbuffer = 0;
    GLint     activeTexture = GL_TEXTURE0, active2d = 0, activeArray = 0, unit02d = 0, unit0Array = 0, unit0Sampler = 0;
    GLint     viewport[4] = {}, scissor[4] = {}, packAlignment = 4, packRowLength = 0, packSkipPixels = 0, packSkipRows = 0;
    GLfloat   clearColor[4] = {}, clearDepth = 1;
    GLint     clearStencil = 0;
    GLint srcRgb=GL_ONE, dstRgb=GL_ZERO, srcAlpha=GL_ONE, dstAlpha=GL_ZERO, equationRgb=GL_FUNC_ADD, equationAlpha=GL_FUNC_ADD;
    GLboolean depthMask = GL_TRUE, colorMask[4] = { GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE };
    GLint     depthFunc = GL_LESS, stencilWriteMask = ~0, stencilBackWriteMask = ~0;
    GLboolean depthTest = GL_FALSE, scissorTest = GL_FALSE, blend = GL_FALSE, cull = GL_FALSE, alphaTest = GL_FALSE, rasterizerDiscard = GL_FALSE, srgb = GL_FALSE,
              dither = GL_FALSE, stencilTest = GL_FALSE;

    void save()
    {
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &readFbo);
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &drawFbo);
        glGetIntegerv(GL_READ_BUFFER, &readBuffer);
        glGetIntegerv(GL_DRAW_BUFFER, &drawBuffer);
        glGetIntegerv(GL_CURRENT_PROGRAM, &program);
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
        glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &arrayBuffer);
        glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &pixelPackBuffer);
        glGetIntegerv(GL_RENDERBUFFER_BINDING, &renderbuffer);
        glGetIntegerv(GL_ACTIVE_TEXTURE, &activeTexture);
        glGetIntegerv(GL_VIEWPORT, viewport);
        glGetIntegerv(GL_SCISSOR_BOX, scissor);
        glGetFloatv(GL_COLOR_CLEAR_VALUE, clearColor);
        glGetFloatv(GL_DEPTH_CLEAR_VALUE, &clearDepth);
        glGetIntegerv(GL_STENCIL_CLEAR_VALUE, &clearStencil);
        glGetIntegerv(GL_DEPTH_FUNC, &depthFunc);
        glGetIntegerv(GL_BLEND_SRC_RGB,&srcRgb); glGetIntegerv(GL_BLEND_DST_RGB,&dstRgb);
        glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcAlpha); glGetIntegerv(GL_BLEND_DST_ALPHA,&dstAlpha);
        glGetIntegerv(GL_BLEND_EQUATION_RGB,&equationRgb); glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&equationAlpha);
        glGetIntegerv(GL_STENCIL_WRITEMASK, &stencilWriteMask);
        glGetIntegerv(GL_STENCIL_BACK_WRITEMASK, &stencilBackWriteMask);
        glGetIntegerv(GL_PACK_ALIGNMENT, &packAlignment);
        glGetIntegerv(GL_PACK_ROW_LENGTH, &packRowLength);
        glGetIntegerv(GL_PACK_SKIP_PIXELS, &packSkipPixels);
        glGetIntegerv(GL_PACK_SKIP_ROWS, &packSkipRows);
        glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMask);
        glGetBooleanv(GL_COLOR_WRITEMASK, colorMask);
        depthTest         = glIsEnabled(GL_DEPTH_TEST);
        scissorTest       = glIsEnabled(GL_SCISSOR_TEST);
        blend             = glIsEnabled(GL_BLEND);
        cull              = glIsEnabled(GL_CULL_FACE);
        alphaTest         = glIsEnabled(GL_ALPHA_TEST);
        rasterizerDiscard = glIsEnabled(GL_RASTERIZER_DISCARD);
        srgb              = glIsEnabled(GL_FRAMEBUFFER_SRGB);
        dither            = glIsEnabled(GL_DITHER);
        stencilTest       = glIsEnabled(GL_STENCIL_TEST);
        glActiveTexture(GL_TEXTURE0);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &unit02d);
        glGetIntegerv(GL_TEXTURE_BINDING_2D_ARRAY, &unit0Array);
        glGetIntegerv(GL_SAMPLER_BINDING, &unit0Sampler);
        glActiveTexture(activeTexture);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &active2d);
        glGetIntegerv(GL_TEXTURE_BINDING_2D_ARRAY, &activeArray);
    }
    void restore() const
    {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, readFbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, drawFbo);
        glReadBuffer(readBuffer);
        glDrawBuffer(drawBuffer);
        glUseProgram(program);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, arrayBuffer);
        glBindBuffer(GL_PIXEL_PACK_BUFFER, pixelPackBuffer);
        glBindRenderbuffer(GL_RENDERBUFFER, renderbuffer);
        glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
        glScissor(scissor[0], scissor[1], scissor[2], scissor[3]);
        glClearColor(clearColor[0], clearColor[1], clearColor[2], clearColor[3]);
        glClearDepth(clearDepth);
        glClearStencil(clearStencil);
        glDepthFunc(depthFunc);
        glBlendFuncSeparate(srcRgb,dstRgb,srcAlpha,dstAlpha);
        glBlendEquationSeparate(equationRgb,equationAlpha);
        glStencilMaskSeparate(GL_FRONT, stencilWriteMask);
        glStencilMaskSeparate(GL_BACK, stencilBackWriteMask);
        glPixelStorei(GL_PACK_ALIGNMENT, packAlignment);
        glPixelStorei(GL_PACK_ROW_LENGTH, packRowLength);
        glPixelStorei(GL_PACK_SKIP_PIXELS, packSkipPixels);
        glPixelStorei(GL_PACK_SKIP_ROWS, packSkipRows);
        glDepthMask(depthMask);
        glColorMask(colorMask[0], colorMask[1], colorMask[2], colorMask[3]);
        (depthTest ? glEnable : glDisable)(GL_DEPTH_TEST);
        (scissorTest ? glEnable : glDisable)(GL_SCISSOR_TEST);
        (blend ? glEnable : glDisable)(GL_BLEND);
        (cull ? glEnable : glDisable)(GL_CULL_FACE);
        (alphaTest ? glEnable : glDisable)(GL_ALPHA_TEST);
        (rasterizerDiscard ? glEnable : glDisable)(GL_RASTERIZER_DISCARD);
        (srgb ? glEnable : glDisable)(GL_FRAMEBUFFER_SRGB);
        (dither ? glEnable : glDisable)(GL_DITHER);
        (stencilTest ? glEnable : glDisable)(GL_STENCIL_TEST);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, unit02d);
        glBindTexture(GL_TEXTURE_2D_ARRAY, unit0Array);
        glBindSampler(0, unit0Sampler);
        glActiveTexture(activeTexture);
        glBindTexture(GL_TEXTURE_2D, active2d);
        glBindTexture(GL_TEXTURE_2D_ARRAY, activeArray);
    }
};

GLuint compile(GLenum type, char const *source, std::string &error)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok)
    {
        char log[2048] = {};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        error = std::string("multiview shader compilation failed: ") + log;
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

void multiply(float *out, float const *a, float const *b)
{
    for (int column = 0; column < 4; ++column)
        for (int row = 0; row < 4; ++row)
        {
            out[column * 4 + row] = 0;
            for (int k = 0; k < 4; ++k) out[column * 4 + row] += a[k * 4 + row] * b[column * 4 + k];
        }
}

void viewMatrix(XrPosef const &pose, float *out)
{
    float x = pose.orientation.x, y = pose.orientation.y, z = pose.orientation.z, w = pose.orientation.w;
    float r[3][3] = { { 1 - 2 * y * y - 2 * z * z, 2 * x * y - 2 * z * w, 2 * x * z + 2 * y * w },
                      { 2 * x * y + 2 * z * w, 1 - 2 * x * x - 2 * z * z, 2 * y * z - 2 * x * w },
                      { 2 * x * z - 2 * y * w, 2 * y * z + 2 * x * w, 1 - 2 * x * x - 2 * y * y } };
    std::memset(out, 0, 16 * sizeof(float));
    for (int row = 0; row < 3; ++row)
        for (int column = 0; column < 3; ++column) out[column * 4 + row] = r[column][row];
    out[12] = -(r[0][0] * pose.position.x + r[1][0] * pose.position.y + r[2][0] * pose.position.z);
    out[13] = -(r[0][1] * pose.position.x + r[1][1] * pose.position.y + r[2][1] * pose.position.z);
    out[14] = -(r[0][2] * pose.position.x + r[1][2] * pose.position.y + r[2][2] * pose.position.z);
    out[15] = 1;
}

void poseMatrix(XrPosef const &pose, float *out)
{
    float const x = pose.orientation.x, y = pose.orientation.y, z = pose.orientation.z, w = pose.orientation.w;
    out[0] = 1 - 2 * y * y - 2 * z * z; out[1] = 2 * x * y + 2 * z * w;     out[2] = 2 * x * z - 2 * y * w;     out[3] = 0;
    out[4] = 2 * x * y - 2 * z * w;     out[5] = 1 - 2 * x * x - 2 * z * z; out[6] = 2 * y * z + 2 * x * w;     out[7] = 0;
    out[8] = 2 * x * z + 2 * y * w;     out[9] = 2 * y * z - 2 * x * w;     out[10] = 1 - 2 * x * x - 2 * y * y; out[11] = 0;
    out[12] = pose.position.x; out[13] = pose.position.y; out[14] = pose.position.z; out[15] = 1;
}

void projectionMatrix(XrFovf const &fov, float *out)
{
    float left = std::tan(fov.angleLeft), right = std::tan(fov.angleRight), down = std::tan(fov.angleDown), up = std::tan(fov.angleUp);
    std::memset(out, 0, 16 * sizeof(float));
    out[0]  = 2 / (right - left);
    out[5]  = 2 / (up - down);
    out[8]  = (right + left) / (right - left);
    out[9]  = (up + down) / (up - down);
    out[10] = -(kFarZ + kNearZ) / (kFarZ - kNearZ);
    out[11] = -1;
    out[14] = -2 * kFarZ * kNearZ / (kFarZ - kNearZ);
}

uint64_t hashPixels(std::vector<unsigned char> const &pixels)
{
    uint64_t h = 1469598103934665603ULL;
    for (unsigned char c : pixels)
    {
        h ^= c;
        h *= 1099511628211ULL;
    }
    return h;
}

bool writePpm(char const *path, std::vector<unsigned char> const &pixels, uint32_t width, uint32_t height)
{
    FILE *file = std::fopen(path, "wb");
    if (!file)
        return false;
    std::fprintf(file, "P6\n%u %u\n255\n", width, height);
    for (uint32_t y = 0; y < height; ++y)
        for (uint32_t x = 0; x < width; ++x) std::fwrite(&pixels[((height - 1 - y) * width + x) * 4], 1, 3, file);
    return std::fclose(file) == 0;
}

bool glSucceeded(char const *where, std::string &error)
{
    GLenum result = glGetError();
    if (result == GL_NO_ERROR)
        return true;
    error = std::string(where) + ": OpenGL error " + std::to_string(result);
    while (glGetError() != GL_NO_ERROR) { }
    return false;
}

// The caller owns the read FBO and pack state. No rendering or GL cache changes.
bool writeDepthReadback(char const *path, uint32_t width, uint32_t height, std::string &error)
{
    std::vector<uint32_t> depth(size_t(width)*height);
    glReadPixels(0,0,width,height,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,depth.data());
    if (!glSucceeded("reading world depth",error)) return false;
    FILE *file=std::fopen(path,"wb");
    if (!file) { error="could not open depth capture"; return false; }
    bool good=std::fwrite(depth.data(),sizeof(uint32_t),depth.size(),file) == depth.size();
    if (std::fclose(file) != 0) good=false;
    if (!good) error="could not write depth capture";
    return good;
}
}  // namespace

bool captureFramebuffer(char const *path, uint32_t width, uint32_t height, std::string &error)
{
    if (!path || !width || !height)
    {
        error="invalid framebuffer capture parameters";
        return false;
    }
    GLState state;
    state.save();
    glBindFramebuffer(GL_READ_FRAMEBUFFER,state.drawFbo);
    glReadBuffer(state.drawFbo ? GL_COLOR_ATTACHMENT0 : GL_BACK);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    glPixelStorei(GL_PACK_ROW_LENGTH,0);
    glPixelStorei(GL_PACK_SKIP_PIXELS,0);
    glPixelStorei(GL_PACK_SKIP_ROWS,0);
    std::vector<unsigned char> pixels(size_t(width)*height*4);
    glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    bool good=glSucceeded("reading native world framebuffer",error);
    if (good && !writePpm(path,pixels,width,height))
    {
        error="could not write native world framebuffer capture";
        good=false;
    }
    state.restore();
    return good;
}

bool captureFramebufferDepth(char const *path, uint32_t width, uint32_t height, std::string &error)
{
    if (!path || !width || !height) { error="invalid depth capture parameters"; return false; }
    GLState state;
    state.save();
    glBindFramebuffer(GL_READ_FRAMEBUFFER,state.drawFbo);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    glPixelStorei(GL_PACK_ROW_LENGTH,0);
    glPixelStorei(GL_PACK_SKIP_PIXELS,0);
    glPixelStorei(GL_PACK_SKIP_ROWS,0);
    bool good=writeDepthReadback(path,width,height,error);
    state.restore();
    return good;
}

bool writeTexturePpm(GLuint texture, uint32_t width, uint32_t height, char const *path, std::string &error, char const *alphaPath = nullptr)
{
    if (!texture || !width || !height || !path)
    {
        error = "invalid menu capture parameters";
        return false;
    }
    GLState state;
    state.save();
    GLuint read = 0;
    glGenFramebuffers(1, &read);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, read);
    glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_PACK_ROW_LENGTH, 0);
    glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
    glPixelStorei(GL_PACK_SKIP_ROWS, 0);
    std::vector<unsigned char> pixels(size_t(width) * height * 4);
    bool good = glCheckFramebufferStatus(GL_READ_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    if (good)
    {
        glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        good = glSucceeded("reading menu capture", error);
    }
    if (good && !writePpm(path, pixels, width, height))
    {
        error = "could not write menu capture PPM";
        good = false;
    }
    if (good && alphaPath)
    {
        FILE *alpha=std::fopen(alphaPath,"wb");
        if (!alpha) { good=false; error="could not open UI coverage capture"; }
        else
        {
            std::fprintf(alpha,"P5\n%u %u\n255\n",width,height);
            std::vector<unsigned char> row(width);
            for (uint32_t y=0; y<height && good; ++y)
            {
                for (uint32_t x=0;x<width;++x) row[x]=pixels[((height-1-y)*width+x)*4+3];
                good=std::fwrite(row.data(),1,width,alpha)==width;
            }
            if (std::fclose(alpha)) good=false;
            if (!good) error="could not write UI coverage capture";
        }
    }
    glDeleteFramebuffers(1, &read);
    if (good)
        good = glSucceeded("cleaning up menu capture readback", error);
    state.restore();
    return good;
}

struct Runtime::Impl
{
    XrInstance                              instance = XR_NULL_HANDLE;
    XrSystemId                              system   = XR_NULL_SYSTEM_ID;
    XrSession                               session  = XR_NULL_HANDLE;
    XrSpace                                 space    = XR_NULL_HANDLE;
    std::vector<XrEventDataReferenceSpaceChangePending> referenceChanges;
    XrSpace                                 viewSpace = XR_NULL_HANDLE;
    XrSpace                                 stageSpace = XR_NULL_HANDLE;   // floor level (eye height for the world scale)
    bool                                    stageTried = false;
    XrActionSet                             actionSet = XR_NULL_HANDLE;
    std::array<XrAction, 9>                 buttonActions {};
    XrAction                                stickAction = XR_NULL_HANDLE, gripPoseAction = XR_NULL_HANDLE, aimPoseAction = XR_NULL_HANDLE;
    XrAction                                hapticAction = XR_NULL_HANDLE;
    // Valve Index: grip is the force sensor (squeeze/force: on at 15%, off below 5%). squeeze/value
    // follows how far the fingers curl round the handle, which is nearly 1 just holding the
    // controller: as the grip button it stayed held, so Use (left grip) only fired again after the
    // hand opened fully. It is read separately and used only when a runtime gives no force.
    XrAction                                gripForceAction = XR_NULL_HANDLE, gripValueAction = XR_NULL_HANDLE;
    bool                                    gripForceDown[2] {}, gripValueDown[2] {};
    // Optional XR_EXT_hand_tracking.
    std::array<XrHandTrackerEXT, 2>         handTrackers {};
    PFN_xrLocateHandJointsEXT               locateHandJoints = nullptr;
    PFN_xrDestroyHandTrackerEXT             destroyHandTracker = nullptr;

    void createHandTrackers()
    {
        XrSystemHandTrackingPropertiesEXT tracking { XR_TYPE_SYSTEM_HAND_TRACKING_PROPERTIES_EXT };
        XrSystemProperties properties { XR_TYPE_SYSTEM_PROPERTIES };
        properties.next = &tracking;
        if (XR_FAILED(xrGetSystemProperties(instance, system, &properties)) || !tracking.supportsHandTracking)
            return;
        PFN_xrCreateHandTrackerEXT create = nullptr;
        xrGetInstanceProcAddr(instance, "xrCreateHandTrackerEXT", reinterpret_cast<PFN_xrVoidFunction *>(&create));
        xrGetInstanceProcAddr(instance, "xrLocateHandJointsEXT", reinterpret_cast<PFN_xrVoidFunction *>(&locateHandJoints));
        xrGetInstanceProcAddr(instance, "xrDestroyHandTrackerEXT", reinterpret_cast<PFN_xrVoidFunction *>(&destroyHandTracker));
        if (!create || !locateHandJoints || !destroyHandTracker)
            return;
        for (uint32_t hand = 0; hand < 2; ++hand)
        {
            XrHandTrackerCreateInfoEXT info { XR_TYPE_HAND_TRACKER_CREATE_INFO_EXT };
            info.hand         = hand ? XR_HAND_RIGHT_EXT : XR_HAND_LEFT_EXT;
            info.handJointSet = XR_HAND_JOINT_SET_DEFAULT_EXT;
            if (XR_FAILED(create(session, &info, &handTrackers[hand])))
                handTrackers[hand] = XR_NULL_HANDLE;
        }
        std::fprintf(stderr, "OpenXR hand tracking: %s.\n", handTrackers[0] || handTrackers[1] ? "enabled" : "unavailable");
    }
    void destroyHandTrackers()
    {
        for (auto &tracker : handTrackers)
            if (tracker != XR_NULL_HANDLE && destroyHandTracker) destroyHandTracker(tracker);
        handTrackers = {};
        locateHandJoints = nullptr;
        destroyHandTracker = nullptr;
    }
    std::array<XrPath, kViewCount>          handPaths {};
    std::array<XrSpace, kViewCount>         gripSpaces {}, aimSpaces {};
    XrSwapchain                             color    = XR_NULL_HANDLE;
    std::vector<XrSwapchainImageOpenGLKHR>  colorImages;
    std::array<XrView, kViewCount>          views {};
    uint32_t                                width = 0, height = 0;
    GLuint                                  fbo = 0, depth = 0, program = 0, vao = 0, vbo = 0;
    GLuint                                  menuFbo = 0, menuColor = 0, menuDepth = 0, menuProgram = 0, menuFlatProgram = 0, menuVao = 0, menuVbo = 0;
    PFNGLFRAMEBUFFERTEXTUREMULTIVIEWOVRPROC multiview = nullptr;
    int64_t                                 colorFormat = 0;
    // Supersampling: a render size beyond the runtime's limits renders into ssColor at that size;
    // each submitted frame is filtered down into the swapchain (swapWidth x swapHeight).
    uint32_t                                swapWidth = 0, swapHeight = 0;
    GLuint                                  ssColor = 0, ssReadFbo = 0, ssDrawFbo = 0;
    GLuint targetImage() const { return ssColor ? ssColor : colorImages[imageIndex].image; }
    // Foveated rendering: a 4-layer multiview target (both eyes whole at `foveationScale`, then
    // their full-detail insets) blended into the swapchain by resolveFoveation.
    Foveation                               foveationMode = Foveation::Off;
    float                                   foveationScale = 1;
    bool                                    foveationViews = false;   // GL_MAX_VIEWS_OVR >= 4
    bool                                    maskBroken = false;       // the masked method failed once
    bool foveationUsable() const { return foveationMasked ? !maskBroken : foveationViews; }
    void foveationFailed() { if (foveationMasked) maskBroken = true; else foveationViews = false; }
    bool                                    foveateNow = false, foveationPending = false;
    uint32_t                                boundViews = 2;
    GLuint                                  fovFbo = 0, fovColor = 0, fovDepth = 0, fovProgram = 0;
    GLuint                                  fovInsetProgram = 0, fovReadFbo = 0, fovDrawFbo = 0;
    uint32_t                                fovWidth = 0, fovHeight = 0, fovLayers = 0;
    // Masked method (radial density masking): the same 2-view target at full size; outside the
    // full-detail circle a depth mask culls 2x2-pixel quads (every other one, then 3 of 4 beyond
    // twice the radius) before anything is drawn, and the resolve fills them from their neighbours.
    bool                                    foveationMasked = false;
    GLuint                                  fovMaskProgram = 0, fovFillProgram = 0;
    std::array<std::array<int32_t, 2>, kViewCount> insetOrigin {};  // inset's lower-left pixel per eye
    std::array<std::array<float, 4>, kViewCount>   insetClip {};    // clip xy scale/offset per eye
    std::array<std::array<float, 2>, kViewCount>   insetCenter {};  // full-detail circle centre (pixels)
    bool                                    insetPlaced[kViewCount] {};
    GLint                                   gameViewport[4] {};
    bool                                    gameViewportSaved = false;
    // Optional XR_EXT_eye_gaze_interaction.
    bool                                    eyeGazeExtension = false, eyeGazeSupported = false, steamFrame = false;
    XrAction                                gazeAction = XR_NULL_HANDLE;
    XrSpace                                 gazeSpace = XR_NULL_HANDLE;
    bool                                    gazeTracked = false;
    XrQuaternionf                           gazeOrientation { 0, 0, 0, 1 };
    std::chrono::steady_clock::time_point   gazeSeen {};
    std::string                             systemName, runtimeName;
    bool                                    running = false, exiting = false;
    bool                                    exitRequested = false;     // the user ended the session (not a loss)
    XrSessionState                          sessionState = XR_SESSION_STATE_UNKNOWN;
    bool                                    frameBegun = false, imageAcquired = false, imageReady = false;
    uint32_t                                imageIndex = 0;
    XrFrameState                            frameState { XR_TYPE_FRAME_STATE };
    GLint                                   previousReadFbo = 0, previousDrawFbo = 0;
    uint64_t                                submitted = 0, frameSerial = 0, submittedSerial = 0;
    uint64_t                                actionGeneration = 0;
    uint64_t                                nextMenuOwner = 0, menuOwner = 0;
    uint32_t                                menuWidth = 0, menuHeight = 0;
    bool                                    pointerEnabled = false, pointerHit = false;
    bool                                    handDotEnabled = false;
    XrVector3f                              handDotPoint {};
    float                                   handDotColour[3] {1.f,1.f,1.f};
    XrPosef                                 pointerAim {};
    float                                   pointerU = 0.f, pointerV = 0.f;
    XrTime                                  pointerDrawnAt = 0;
    // Floating virtual screen for full-screen 2D (menus, intermissions, cutscenes, the console): placed
    // in front of the head and left where it is while you look around it; once the gaze is well away
    // it glides back in front (see Runtime::anchoredScreen).
    // EDUKE32_XR_PERF accumulators (see Runtime::takePerf).
    PerfStats                               perf {};
    std::chrono::steady_clock::time_point   renderStart {};
    GLuint                                  gpuQueries[4] {};
    bool                                    gpuPending[4] {};
    unsigned                                gpuNext = 0;
    bool                                    gpuActive = false;
    uint32_t                                lastFlushDraws = 0;
    bool                                    overlayKept = false;
    bool                                    screenAnchorValid = false, screenFollowing = false, panelFollow = false;
    XrPosef                                 screenAnchor {};
    std::chrono::steady_clock::time_point   screenAnchorUsed {}, screenLogged {};
    bool                                    menuActive = false, menuArmed = false, menuOverlay = false;
    struct NativeTarget { GLint readFbo=0, drawFbo=0, readBuffer=GL_BACK, drawBuffer=GL_BACK; } menuNativeState;

    void restoreMenuTarget()
    {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, menuNativeState.readFbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, menuNativeState.drawFbo);
        glReadBuffer(menuNativeState.readBuffer);
        glDrawBuffer(menuNativeState.drawBuffer);
    }

    void clearMenuPresentation()
    {
        menuActive = menuArmed = menuOverlay = false;
        menuOwner = 0;
    }

    void destroyMenuGl()
    {
        if (menuVbo)
            glDeleteBuffers(1, &menuVbo);
        if (menuVao)
            glDeleteVertexArrays(1, &menuVao);
        if (menuProgram)
            glDeleteProgram(menuProgram);
        if (menuFlatProgram) glDeleteProgram(menuFlatProgram);
        if (menuDepth)
            glDeleteRenderbuffers(1, &menuDepth);
        if (menuColor)
            glDeleteTextures(1, &menuColor);
        if (menuFbo)
            glDeleteFramebuffers(1, &menuFbo);
        menuFbo = menuColor = menuDepth = menuProgram = menuFlatProgram = menuVao = menuVbo = 0;
        menuWidth = menuHeight = 0;
        clearMenuPresentation();
    }

    bool ensureViewSpace(std::string &error)
    {
        if (viewSpace!=XR_NULL_HANDLE) return true;
        XrReferenceSpaceCreateInfo info {XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
        info.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_VIEW;
        info.poseInReferenceSpace.orientation.w=1;
        auto result=xrCreateReferenceSpace(session,&info,&viewSpace);
        if (XR_SUCCEEDED(result)) return true;
        error=xrError(instance,result,"xrCreateReferenceSpace view");
        return false;
    }

    // The STAGE space, once, where the runtime offers one (floor height for the world scale).
    bool ensureStageSpace()
    {
        if (stageSpace!=XR_NULL_HANDLE) return true;
        if (stageTried) return false;
        stageTried=true;
        uint32_t count=0;
        if (XR_FAILED(xrEnumerateReferenceSpaces(session,0,&count,nullptr)) || !count) return false;
        std::vector<XrReferenceSpaceType> types(count);
        if (XR_FAILED(xrEnumerateReferenceSpaces(session,count,&count,types.data()))) return false;
        if (std::find(types.begin(),types.end(),XR_REFERENCE_SPACE_TYPE_STAGE)==types.end()) return false;
        XrReferenceSpaceCreateInfo info {XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
        info.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_STAGE;
        info.poseInReferenceSpace.orientation.w=1;
        return XR_SUCCEEDED(xrCreateReferenceSpace(session,&info,&stageSpace));
    }

    bool ensureMenuProgram(std::string &error)
    {
        if (menuProgram && menuFlatProgram && menuVao && menuVbo && viewSpace != XR_NULL_HANDLE) return true;
        auto fail = [&] {
            destroyMenuGl();
            if (viewSpace != XR_NULL_HANDLE) xrDestroySpace(viewSpace);
            viewSpace=XR_NULL_HANDLE;
            return false;
        };
        if (!ensureViewSpace(error)) return fail();
        std::string shaderError;
        char const *menuVert = "#version 410 compatibility\n#extension GL_OVR_multiview2 : require\nlayout(num_views=2) in; layout(location=0) in vec3 p; "
                               "layout(location=1) in vec2 uv; uniform mat4 uViewProj[2]; uniform int uMode; uniform vec4 uUvRect; out vec2 texcoord; void main(){ gl_Position=uMode==2 ? vec4(p,1) : uViewProj[gl_ViewID_OVR]*vec4(p,1); texcoord=mix(uUvRect.xy,uUvRect.zw,uv); }";
        std::string const fragment = std::string("#version 410 compatibility\nin vec2 texcoord; uniform sampler2D uTexture; uniform int uMode; uniform vec4 uTint, uCorrection; out vec4 outColor; ")
            + eduke_native_glsl::ColorCorrection
            + "void main(){ if(uMode==2) outColor=edukeColorCorrection(uTint,uCorrection); else if(uMode==3) outColor=uTint; else { outColor=texture(uTexture,texcoord); if(uMode==0) outColor.a=1; } }";
        char const *menuFrag=fragment.c_str();
        GLuint menuVs = compile(GL_VERTEX_SHADER, menuVert, shaderError), menuFs = menuVs ? compile(GL_FRAGMENT_SHADER, menuFrag, shaderError) : 0;
        if (menuVs && menuFs)
        {
            menuProgram = glCreateProgram();
            glAttachShader(menuProgram, menuVs);
            glAttachShader(menuProgram, menuFs);
            glLinkProgram(menuProgram);
            GLint linked = 0;
            glGetProgramiv(menuProgram, GL_LINK_STATUS, &linked);
            if (!linked)
            {
                char log[2048] = {};
                glGetProgramInfoLog(menuProgram, sizeof(log), nullptr, log);
                shaderError = std::string("menu presentation shader link failed: ") + log;
            }
        }
        if (menuFs && shaderError.empty())
        {
            char const *flatVert="#version 410 compatibility\nlayout(location=0) in vec3 p; layout(location=1) in vec2 uv; out vec2 texcoord; void main(){gl_Position=vec4(p,1);texcoord=uv;}";
            GLuint flatVs=compile(GL_VERTEX_SHADER,flatVert,shaderError);
            if (flatVs)
            {
                menuFlatProgram=glCreateProgram();
                glAttachShader(menuFlatProgram,flatVs); glAttachShader(menuFlatProgram,menuFs); glLinkProgram(menuFlatProgram);
                GLint linked=0; glGetProgramiv(menuFlatProgram,GL_LINK_STATUS,&linked);
                if (!linked) shaderError="flat UI presentation shader link failed";
                glDeleteShader(flatVs);
            }
        }
        if (menuVs)
            glDeleteShader(menuVs);
        if (menuFs)
            glDeleteShader(menuFs);
        if (!shaderError.empty()) { error=shaderError; return fail(); }
        float menuVertices[] = { -1, -1, 0, 0, 0, 1, -1, 0, 1, 0, 1, 1, 0, 1, 1, -1, -1, 0, 0, 0, 1, 1, 0, 1, 1, -1, 1, 0, 0, 1 };
        glGenVertexArrays(1, &menuVao);
        glBindVertexArray(menuVao);
        glGenBuffers(1, &menuVbo);
        glBindBuffer(GL_ARRAY_BUFFER, menuVbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(menuVertices), menuVertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), nullptr);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), reinterpret_cast<void *>(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        if (!menuProgram || !menuVao || !menuVbo || !glSucceeded("initializing menu presentation", shaderError))
            shaderError = shaderError.empty() ? "could not initialize menu presentation resources" : shaderError;
        if (!shaderError.empty()) { error=shaderError; return fail(); }
        return true;
    }

    bool ensureMenuCapture(uint32_t width, uint32_t height, std::string &error)
    {
        if (!width || !height)
        {
            error = "menu presentation requires a nonzero native extent";
            return false;
        }
        if (!ensureMenuProgram(error)) return false;
        if (menuFbo && menuWidth == width && menuHeight == height)
            return true;
        if (!menuFbo)
            glGenFramebuffers(1, &menuFbo);
        if (!menuColor)
            glGenTextures(1, &menuColor);
        if (!menuDepth)
            glGenRenderbuffers(1, &menuDepth);
        if (!menuFbo || !menuColor || !menuDepth)
        {
            error = "could not allocate menu presentation GL objects";
            destroyMenuGl();
            return false;
        }
        glBindFramebuffer(GL_FRAMEBUFFER, menuFbo);
        glBindTexture(GL_TEXTURE_2D, menuColor);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, menuColor, 0);
        glBindRenderbuffer(GL_RENDERBUFFER, menuDepth);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, menuDepth);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        if (status != GL_FRAMEBUFFER_COMPLETE || !glSucceeded("setting up menu presentation framebuffer", error))
        {
            if (status != GL_FRAMEBUFFER_COMPLETE)
                error = "menu presentation framebuffer incomplete: " + std::to_string(status);
            destroyMenuGl();
            return false;
        }
        menuWidth = width;
        menuHeight = height;
        return true;
    }

    bool mirrorMenuToNative(std::string &error)
    {
        GLState state;
        state.save();
        glDisable(GL_SCISSOR_TEST);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, menuFbo);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, menuNativeState.drawFbo);
        glDrawBuffer(menuNativeState.drawBuffer);
        if (!menuOverlay)
            glBlitFramebuffer(0, 0, menuWidth, menuHeight, 0, 0, menuWidth, menuHeight, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        else
        {
            glViewport(0,0,menuWidth,menuHeight);
            glDisable(GL_DEPTH_TEST); glDepthMask(GL_FALSE);
            glDisable(GL_ALPHA_TEST); glDisable(GL_STENCIL_TEST); glDisable(GL_CULL_FACE);
            glDisable(GL_RASTERIZER_DISCARD); glDisable(GL_FRAMEBUFFER_SRGB); glDisable(GL_DITHER);
            glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
            glEnable(GL_BLEND); glBlendEquation(GL_FUNC_ADD);
            glBlendFuncSeparate(GL_ONE,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
            glUseProgram(menuFlatProgram);
            glUniform1i(glGetUniformLocation(menuFlatProgram,"uMode"),1);
            glUniform1i(glGetUniformLocation(menuFlatProgram,"uTexture"),0);
            glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D,menuColor); glBindSampler(0,0);
            glBindVertexArray(menuVao); glDrawArrays(GL_TRIANGLES,0,6);
        }
        bool good = glSucceeded("mirroring menu presentation", error);
        state.restore();
        restoreMenuTarget();
        return good;
    }

    void restoreGameViewport()
    {
        if (gameViewportSaved) glViewport(gameViewport[0], gameViewport[1], gameViewport[2], gameViewport[3]);
        gameViewportSaved = false;
    }

    void destroyFoveation()
    {
        if (fovFbo) glDeleteFramebuffers(1, &fovFbo);
        if (fovColor) glDeleteTextures(1, &fovColor);
        if (fovDepth) glDeleteTextures(1, &fovDepth);
        if (fovProgram) glDeleteProgram(fovProgram);
        if (fovMaskProgram) glDeleteProgram(fovMaskProgram);
        if (fovInsetProgram) glDeleteProgram(fovInsetProgram);
        if (fovReadFbo) glDeleteFramebuffers(1, &fovReadFbo);
        if (fovDrawFbo) glDeleteFramebuffers(1, &fovDrawFbo);
        fovInsetProgram = fovReadFbo = fovDrawFbo = 0;
        if (fovFillProgram) glDeleteProgram(fovFillProgram);
        fovFbo = fovColor = fovDepth = fovProgram = fovMaskProgram = fovFillProgram = 0;
        fovWidth = fovHeight = fovLayers = 0;
        foveateNow = foveationPending = false;
    }

    // Target size for the current scale; the inset is the same size, cut from the full image.
    void foveationSize(uint32_t &w, uint32_t &h) const
    {
        if (foveationMasked)
        {
            w = width;
            h = height;
            return;
        }
        w = std::max<uint32_t>(16, std::min(width, uint32_t(std::lround(width * foveationScale))));
        h = std::max<uint32_t>(16, std::min(height, uint32_t(std::lround(height * foveationScale))));
    }

    bool ensureFoveation(std::string &error)
    {
        uint32_t w, h;
        foveationSize(w, h);
        uint32_t const layers = foveationMasked ? kViewCount : 2 * kViewCount;
        if (fovFbo && fovWidth == w && fovHeight == h && fovLayers == layers) return true;
        if (!fovMaskProgram)
        {
            // keep(): whether a pixel's 2x2 quad is shaded. Mask: the culled quads (stencil).
            // Fill: culled pixels take the average of the shaded pixels 2 away (axes, else diagonals).
            std::string const keep = "uniform vec2 uCenter[2]; uniform float uRadius; "
                                     "bool keep(ivec2 p, int view){ ivec2 q=p>>1; float d=distance(vec2(q*2)+1.0,uCenter[view]); "
                                     "if(d<uRadius) return true; if(d<2.0*uRadius) return ((q.x+q.y)&1)==0; return ((q.x|q.y)&1)==0; } ";
            char const *vert = "#version 410 compatibility\n#extension GL_OVR_multiview2 : require\nlayout(num_views=2) in; flat out int view; "
                               "void main(){ vec2 p=vec2((gl_VertexID<<1)&2, gl_VertexID&2); gl_Position=vec4(p*2.0-1.0,0.0,1.0); view=int(gl_ViewID_OVR); }";
            std::string const mask = "#version 410 compatibility\nflat in int view; " + keep
                + "void main(){ if(keep(ivec2(gl_FragCoord.xy),view)) discard; gl_FragDepth=0.0; }";
            std::string const fill = "#version 410 compatibility\nuniform sampler2DArray uColor; uniform sampler2DArray uDepth; flat in int view; out vec4 outColor; " + keep
                + "void main(){ ivec2 p=ivec2(gl_FragCoord.xy); ivec2 top=textureSize(uColor,0).xy-1; "
                  "if(keep(p,view)){ outColor=texelFetch(uColor,ivec3(p,view),0); gl_FragDepth=texelFetch(uDepth,ivec3(p,view),0).r; return; } "
                  "vec4 sum=vec4(0.0); float n=0.0, depth=1.0; "
                  "ivec2 o[8]=ivec2[8](ivec2(2,0),ivec2(-2,0),ivec2(0,2),ivec2(0,-2),ivec2(2,2),ivec2(-2,2),ivec2(2,-2),ivec2(-2,-2)); "
                  "for(int i=0;i<8;++i){ if(i==4&&n>0.0) break; ivec2 q=clamp(p+o[i],ivec2(0),top); if(!keep(q,view)) continue; "
                  "sum+=texelFetch(uColor,ivec3(q,view),0); depth=min(depth,texelFetch(uDepth,ivec3(q,view),0).r); n+=1.0; } "
                  "outColor=n>0.0 ? sum/n : texelFetch(uColor,ivec3(p,view),0); gl_FragDepth=n>0.0 ? depth : 1.0; }";
            std::string shaderError;
            auto const link = [&](char const *fragment, char const *what) -> GLuint {
                GLuint vs = compile(GL_VERTEX_SHADER, vert, shaderError), fs = vs ? compile(GL_FRAGMENT_SHADER, fragment, shaderError) : 0, program = 0;
                if (vs && fs)
                {
                    program = glCreateProgram();
                    glAttachShader(program, vs);
                    glAttachShader(program, fs);
                    glLinkProgram(program);
                    GLint linked = 0;
                    glGetProgramiv(program, GL_LINK_STATUS, &linked);
                    if (!linked)
                    {
                        char log[2048] = {};
                        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
                        shaderError = std::string(what) + " shader link failed: " + log;
                        glDeleteProgram(program);
                        program = 0;
                    }
                }
                if (vs) glDeleteShader(vs);
                if (fs) glDeleteShader(fs);
                return program;
            };
            fovMaskProgram = link(mask.c_str(), "foveation mask");
            fovFillProgram = fovMaskProgram ? link(fill.c_str(), "foveation fill") : 0;
            if (!fovFillProgram)
            {
                error = shaderError;
                destroyFoveation();
                return false;
            }
        }
        if (!fovProgram)
        {
            char const *vert = "#version 410 compatibility\n#extension GL_OVR_multiview2 : require\nlayout(num_views=2) in; flat out int view; "
                               "void main(){ vec2 p=vec2((gl_VertexID<<1)&2, gl_VertexID&2); gl_Position=vec4(p*2.0-1.0,0.0,1.0); view=int(gl_ViewID_OVR); }";
            // The full-detail area is a circle (uRadius pixels) around the gaze or lens centre, inside the
            // rendered inset rectangle. There the full-detail texel is copied 1:1 (it is pixel-aligned with
            // the image); elsewhere the low-resolution whole view is filtered up. A band of uFeather pixels
            // inside the circle's edge blends the two, as does one inside the rectangle's edges (except
            // where it meets the image border). Depth follows the colour's source.
            char const *frag = "#version 410 compatibility\nuniform sampler2DArray uColor; uniform sampler2DArray uDepth; uniform ivec4 uRect[2]; "
                               "uniform vec2 uCenter[2]; uniform float uRadius; "
                               "uniform ivec2 uImage; uniform float uFeather; flat in int view; out vec4 outColor; void main(){ "
                               "ivec2 px=ivec2(gl_FragCoord.xy); ivec4 r=uRect[view]; ivec2 q=px-r.xy; vec2 uv=gl_FragCoord.xy/vec2(uImage); "
                               "vec4 c=texture(uColor,vec3(uv,float(view))); float w=0.0; "
                               "if(all(greaterThanEqual(q,ivec2(0)))&&all(lessThan(q,r.zw))){ "
                               "vec2 lo=vec2(q)+0.5, hi=vec2(r.zw-q)-0.5; "
                               "if(r.x==0) lo.x=1e6; if(r.y==0) lo.y=1e6; if(r.x+r.z>=uImage.x) hi.x=1e6; if(r.y+r.w>=uImage.y) hi.y=1e6; "
                               "vec2 e=min(lo,hi); float edge=(uRadius-distance(gl_FragCoord.xy,uCenter[view]))/uFeather; "
                               "w=clamp(min(min(e.x,e.y)/uFeather,edge),0.0,1.0); "
                               "if(w>0.0) c=mix(c,texelFetch(uColor,ivec3(q,view+2),0),w); } "
                               "ivec2 low=min(ivec2(uv*vec2(r.zw)),r.zw-1); "
                               "gl_FragDepth = w>=0.5 ? texelFetch(uDepth,ivec3(q,view+2),0).r : texelFetch(uDepth,ivec3(low,view),0).r; "
                               "outColor=c; }";
            std::string shaderError;
            GLuint vs = compile(GL_VERTEX_SHADER, vert, shaderError), fs = vs ? compile(GL_FRAGMENT_SHADER, frag, shaderError) : 0;
            if (vs && fs)
            {
                fovProgram = glCreateProgram();
                glAttachShader(fovProgram, vs);
                glAttachShader(fovProgram, fs);
                glLinkProgram(fovProgram);
                GLint linked = 0;
                glGetProgramiv(fovProgram, GL_LINK_STATUS, &linked);
                if (!linked)
                {
                    char log[2048] = {};
                    glGetProgramInfoLog(fovProgram, sizeof(log), nullptr, log);
                    shaderError = std::string("foveation resolve shader link failed: ") + log;
                }
            }
            if (vs) glDeleteShader(vs);
            if (fs) glDeleteShader(fs);
            if (!shaderError.empty())
            {
                error = shaderError;
                destroyFoveation();
                return false;
            }
        }
        if (!fovInsetProgram)
        {
            // Inset method's blend: drawn over the inset rectangle only (after the periphery and the
            // depth were blitted), the full-detail texel weighted by the circle and rectangle feathers.
            char const *vert = "#version 410 compatibility\nvoid main(){ vec2 p=vec2((gl_VertexID<<1)&2, gl_VertexID&2); gl_Position=vec4(p*2.0-1.0,0.0,1.0); }";
            char const *frag = "#version 410 compatibility\nuniform sampler2DArray uColor; uniform int uLayer; uniform ivec4 uRect; uniform ivec2 uImage; "
                               "uniform vec2 uCenter; uniform float uRadius, uFeather; out vec4 outColor; void main(){ "
                               "ivec2 q=ivec2(gl_FragCoord.xy)-uRect.xy; vec2 lo=vec2(q)+0.5, hi=vec2(uRect.zw-q)-0.5; "
                               "if(uRect.x==0) lo.x=1e6; if(uRect.y==0) lo.y=1e6; if(uRect.x+uRect.z>=uImage.x) hi.x=1e6; if(uRect.y+uRect.w>=uImage.y) hi.y=1e6; "
                               "vec2 e=min(lo,hi); float w=clamp(min(min(e.x,e.y)/uFeather,(uRadius-distance(gl_FragCoord.xy,uCenter))/uFeather),0.0,1.0); "
                               "if(w<=0.0) discard; outColor=vec4(texelFetch(uColor,ivec3(q,uLayer),0).rgb,w); }";
            std::string shaderError;
            GLuint vs = compile(GL_VERTEX_SHADER, vert, shaderError), fs = vs ? compile(GL_FRAGMENT_SHADER, frag, shaderError) : 0;
            if (vs && fs)
            {
                fovInsetProgram = glCreateProgram();
                glAttachShader(fovInsetProgram, vs);
                glAttachShader(fovInsetProgram, fs);
                glLinkProgram(fovInsetProgram);
                GLint linked = 0;
                glGetProgramiv(fovInsetProgram, GL_LINK_STATUS, &linked);
                if (!linked) shaderError = "foveation inset blend shader link failed";
            }
            if (vs) glDeleteShader(vs);
            if (fs) glDeleteShader(fs);
            if (!shaderError.empty())
            {
                error = shaderError;
                destroyFoveation();
                return false;
            }
        }
        GLint previousArray = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D_ARRAY, &previousArray);
        if (!fovFbo) glGenFramebuffers(1, &fovFbo);
        if (!fovReadFbo) glGenFramebuffers(1, &fovReadFbo);
        if (!fovDrawFbo) glGenFramebuffers(1, &fovDrawFbo);
        if (!fovColor) glGenTextures(1, &fovColor);
        if (!fovDepth) glGenTextures(1, &fovDepth);
        glBindTexture(GL_TEXTURE_2D_ARRAY, fovColor);
        glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GLenum(colorFormat), w, h, layers, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D_ARRAY, fovDepth);
        glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH24_STENCIL8, w, h, layers, 0, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, nullptr);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_NONE);
        glBindTexture(GL_TEXTURE_2D_ARRAY, previousArray);
        fovWidth = w;
        fovHeight = h;
        fovLayers = layers;
        insetPlaced[0] = insetPlaced[1] = false;
        if (!glSucceeded("allocating the foveated target", error))
        {
            destroyFoveation();
            return false;
        }
        return true;
    }

    // Place each eye's inset around its lens centre, or around the gaze when it is tracked (or was
    // within the last half second). Small moves are ignored so the blend band does not shimmer.
    void placeInsets()
    {
        uint32_t w, h;
        foveationSize(w, h);
        bool const gaze = foveationMode == Foveation::EyeTracked && eyeGazeSupported
            && std::chrono::steady_clock::now() - gazeSeen < std::chrono::milliseconds(500);
        XrVector3f const gazeDirection = rotateVector(gazeOrientation, { 0, 0, -1 });
        for (uint32_t eye = 0; eye < kViewCount; ++eye)
        {
            auto const &fov = views[eye].fov;
            float const l = std::tan(fov.angleLeft), r = std::tan(fov.angleRight), d = std::tan(fov.angleDown), u = std::tan(fov.angleUp);
            float tx = 0, ty = 0;
            if (gaze)
            {
                auto const &q = views[eye].pose.orientation;
                XrVector3f const local = rotateVector({ -q.x, -q.y, -q.z, q.w }, gazeDirection);
                if (local.z < -.1f)
                {
                    tx = clampTo(local.x / -local.z, l, r);
                    ty = clampTo(local.y / -local.z, d, u);
                }
            }
            // Tangent to image pixel: the image spans [l, r] x [d, u].
            float const cx = (tx - l) / (r - l) * width, cy = (ty - d) / (u - d) * height;
            int32_t const ox = clampTo(int32_t(std::lround(cx - w * .5f)), 0, int32_t(width - w));
            int32_t const oy = clampTo(int32_t(std::lround(cy - h * .5f)), 0, int32_t(height - h));
            auto &origin = insetOrigin[eye];
            float const deadzone = width * .015f;
            if (!insetPlaced[eye] || std::abs(ox - origin[0]) > deadzone || std::abs(oy - origin[1]) > deadzone)
            {
                origin = { ox, oy };
                // The circle follows the gaze; while the rectangle is held at the image border the centre
                // stays nearer that border, where the circle runs off the image.
                insetCenter[eye] = { clampTo(cx, 0.f, float(width)), clampTo(cy, 0.f, float(height)) };
            }
            insetPlaced[eye] = true;
            // Full-view NDC x maps to inset NDC x' = x*W/w - (2*ox + w - W)/w (and likewise y).
            insetClip[eye] = { float(width) / w, float(height) / h, -float(2 * origin[0] + int32_t(w) - int32_t(width)) / w,
                               -float(2 * origin[1] + int32_t(h) - int32_t(height)) / h };
        }
    }

    bool attachSwapchainMultiview(std::string &error)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        multiview(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, targetImage(), 0, 0, kViewCount);
        multiview(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, depth, 0, 0, kViewCount);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        if (status != GL_FRAMEBUFFER_COMPLETE)
        {
            error = "OpenXR multiview framebuffer incomplete: " + std::to_string(status);
            return false;
        }
        boundViews = kViewCount;
        return true;
    }

    float maskRadius() const { return .5f * foveationScale * std::min(width, height); }

    void setMaskUniforms(GLuint program)
    {
        GLfloat const centers[4] = { insetCenter[0][0], insetCenter[0][1], insetCenter[1][0], insetCenter[1][1] };
        glUniform2fv(glGetUniformLocation(program, "uCenter"), 2, centers);
        glUniform1f(glGetUniformLocation(program, "uRadius"), maskRadius());
    }

    // Masked method: cull the periphery's quads in the freshly cleared target. The stencil does it: the world's
    // replay draws in painter's order with the depth test always passing, so a depth value would not stop it.
    // The test stays on for everything drawn until endMask().
    bool maskStencil = false;
    void endMask()
    {
        if (maskStencil) glDisable(GL_STENCIL_TEST);
        maskStencil = false;
    }
    bool maskFoveation(std::string &error)
    {
        if (!foveationPending || !foveationMasked) return true;
        GLState state;
        state.save();
        glDisable(GL_SCISSOR_TEST); glDisable(GL_BLEND); glDisable(GL_CULL_FACE); glDisable(GL_ALPHA_TEST);
        glDisable(GL_RASTERIZER_DISCARD);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glStencilMask(~0u); glClearStencil(0); glClear(GL_STENCIL_BUFFER_BIT);
        glEnable(GL_STENCIL_TEST); glStencilFunc(GL_ALWAYS, 1, 0xFF); glStencilOp(GL_REPLACE, GL_REPLACE, GL_REPLACE);
        glEnable(GL_DEPTH_TEST); glDepthFunc(GL_ALWAYS); glDepthMask(GL_TRUE);
        glViewport(0, 0, fovWidth, fovHeight);
        glUseProgram(fovMaskProgram);
        setMaskUniforms(fovMaskProgram);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        bool const good = glSucceeded("masking the foveated periphery", error);
        state.restore();
        glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
        glStencilFunc(GL_EQUAL, 0, 0xFF);
        if (good) { glEnable(GL_STENCIL_TEST); maskStencil = true; }
        return good;
    }

    // Inset method: per eye, the whole view is filtered up with a framebuffer blit (colour) and
    // copied up (depth), the inset's depth is copied 1:1 into its rectangle, and only that
    // rectangle is shaded: the full-detail texels blended in through the circular feather.
    bool resolveInsetByBlits(std::string &error)
    {
        bool const srgb = colorFormat == GL_SRGB8_ALPHA8;
        glDisable(GL_DEPTH_TEST); glDepthMask(GL_FALSE);
        for (uint32_t eye = 0; eye < kViewCount; ++eye)
        {
            glBindFramebuffer(GL_READ_FRAMEBUFFER, fovReadFbo);
            glFramebufferTextureLayer(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, fovColor, 0, eye);
            glFramebufferTextureLayer(GL_READ_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, fovDepth, 0, eye);
            glReadBuffer(GL_COLOR_ATTACHMENT0);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fovDrawFbo);
            glFramebufferTextureLayer(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, targetImage(), 0, eye);
            glFramebufferTextureLayer(GL_DRAW_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, depth, 0, eye);
            glDrawBuffer(GL_COLOR_ATTACHMENT0);
            glDisable(GL_FRAMEBUFFER_SRGB);
            glBlitFramebuffer(0, 0, fovWidth, fovHeight, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_LINEAR);
            glBlitFramebuffer(0, 0, fovWidth, fovHeight, 0, 0, width, height, GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT, GL_NEAREST);
            int32_t const ox = insetOrigin[eye][0], oy = insetOrigin[eye][1];
            glFramebufferTextureLayer(GL_READ_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, fovDepth, 0, kViewCount + eye);
            glFramebufferTextureLayer(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, fovColor, 0, kViewCount + eye);
            glBlitFramebuffer(0, 0, fovWidth, fovHeight, ox, oy, ox + fovWidth, oy + fovHeight, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
            glBindFramebuffer(GL_FRAMEBUFFER, fovDrawFbo);
            if (srgb) glEnable(GL_FRAMEBUFFER_SRGB);
            glViewport(ox, oy, fovWidth, fovHeight);
            glEnable(GL_BLEND); glBlendEquation(GL_FUNC_ADD);
            glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
            glUseProgram(fovInsetProgram);
            float const radius = .5f * std::min(fovWidth, fovHeight);
            glUniform1i(glGetUniformLocation(fovInsetProgram, "uColor"), 0);
            glUniform1i(glGetUniformLocation(fovInsetProgram, "uLayer"), GLint(kViewCount + eye));
            glUniform4i(glGetUniformLocation(fovInsetProgram, "uRect"), ox, oy, GLint(fovWidth), GLint(fovHeight));
            glUniform2i(glGetUniformLocation(fovInsetProgram, "uImage"), GLint(width), GLint(height));
            glUniform2f(glGetUniformLocation(fovInsetProgram, "uCenter"), insetCenter[eye][0], insetCenter[eye][1]);
            glUniform1f(glGetUniformLocation(fovInsetProgram, "uRadius"), radius);
            glUniform1f(glGetUniformLocation(fovInsetProgram, "uFeather"), std::max(4.f, radius * .18f));
            glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D_ARRAY, fovColor); glBindSampler(0, 0);
            glBindVertexArray(vao);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            glDisable(GL_BLEND);
        }
        return glSucceeded("resolving the foveated frame", error);
    }

    // Blend the foveated target into the swapchain image and depth; closes foveation for this frame.
    bool resolveFoveation(std::string &error)
    {
        foveateNow = false;
        endMask();
        if (!foveationPending)
        {
            restoreGameViewport();
            return true;
        }
        foveationPending = false;
        GLState state;
        state.save();
        GLint unit1Array = 0, unit1Sampler = 0;
        glActiveTexture(GL_TEXTURE1);
        glGetIntegerv(GL_TEXTURE_BINDING_2D_ARRAY, &unit1Array);
        glGetIntegerv(GL_SAMPLER_BINDING, &unit1Sampler);
        bool good = attachSwapchainMultiview(error);
        if (good)
        {
            glViewport(0, 0, width, height);
            glDisable(GL_SCISSOR_TEST); glDisable(GL_BLEND); glDisable(GL_CULL_FACE); glDisable(GL_ALPHA_TEST);
            glDisable(GL_STENCIL_TEST); glDisable(GL_RASTERIZER_DISCARD); glDisable(GL_DITHER);
            if (colorFormat == GL_SRGB8_ALPHA8) glEnable(GL_FRAMEBUFFER_SRGB); else glDisable(GL_FRAMEBUFFER_SRGB);
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glStencilMask(~0u);
            glClearStencil(0);
            glClear(GL_STENCIL_BUFFER_BIT);
            glEnable(GL_DEPTH_TEST); glDepthFunc(GL_ALWAYS); glDepthMask(GL_TRUE);
            if (foveationMasked)
            {
                glUseProgram(fovFillProgram);
                glUniform1i(glGetUniformLocation(fovFillProgram, "uColor"), 0);
                glUniform1i(glGetUniformLocation(fovFillProgram, "uDepth"), 1);
                setMaskUniforms(fovFillProgram);
            }
            else if (!std::getenv("EDUKE32_XR_FOVEATION_SHADER_RESOLVE"))
            {
                good = resolveInsetByBlits(error);
                goto resolved;
            }
            else
            {
            glUseProgram(fovProgram);
            glUniform1i(glGetUniformLocation(fovProgram, "uColor"), 0);
            glUniform1i(glGetUniformLocation(fovProgram, "uDepth"), 1);
            GLint const rects[8] = { insetOrigin[0][0], insetOrigin[0][1], GLint(fovWidth), GLint(fovHeight),
                                     insetOrigin[1][0], insetOrigin[1][1], GLint(fovWidth), GLint(fovHeight) };
            glUniform4iv(glGetUniformLocation(fovProgram, "uRect"), 2, rects);
            glUniform2i(glGetUniformLocation(fovProgram, "uImage"), GLint(width), GLint(height));
            float const radius = .5f * std::min(fovWidth, fovHeight);
            GLfloat const centers[4] = { insetCenter[0][0], insetCenter[0][1], insetCenter[1][0], insetCenter[1][1] };
            glUniform2fv(glGetUniformLocation(fovProgram, "uCenter"), 2, centers);
            glUniform1f(glGetUniformLocation(fovProgram, "uRadius"), radius);
            glUniform1f(glGetUniformLocation(fovProgram, "uFeather"), std::max(4.f, radius * .18f));
            }
            glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D_ARRAY, fovDepth); glBindSampler(1, 0);
            glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D_ARRAY, fovColor); glBindSampler(0, 0);
            glBindVertexArray(vao);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            good = glSucceeded("resolving the foveated frame", error);
        }
    resolved:
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D_ARRAY, unit1Array);
        glBindSampler(1, unit1Sampler);
        state.restore();
        // Whatever was bound now draws into the swapchain image, never the closed foveated target.
        GLint drawFbo = 0;
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &drawFbo);
        if (good && GLuint(drawFbo) == fbo) good = attachSwapchainMultiview(error);
        restoreGameViewport();
        return good;
    }

    bool createActions(std::string &error)
    {
        auto fail = [&](XrResult result, char const *where) { error = xrError(instance, result, where); return false; };
        auto path = [&](char const *name, XrPath &out) { return XR_SUCCEEDED(xrStringToPath(instance, name, &out)); };
        if (!path("/user/hand/left", handPaths[0]) || !path("/user/hand/right", handPaths[1]))
        {
            error = "OpenXR runtime rejected hand subaction paths";
            return false;
        }
        XrActionSetCreateInfo setInfo { XR_TYPE_ACTION_SET_CREATE_INFO };
        std::snprintf(setInfo.actionSetName, sizeof(setInfo.actionSetName), "eduke32_physical_input");
        std::snprintf(setInfo.localizedActionSetName, sizeof(setInfo.localizedActionSetName), "EDuke32 physical input");
        XrResult result = xrCreateActionSet(instance, &setInfo, &actionSet);
        if (XR_FAILED(result)) return fail(result, "xrCreateActionSet");
        auto create = [&](XrAction &action, XrActionType type, char const *name, char const *localized)
        {
            XrActionCreateInfo info { XR_TYPE_ACTION_CREATE_INFO };
            info.actionType = type;
            info.countSubactionPaths = handPaths.size();
            info.subactionPaths = handPaths.data();
            std::snprintf(info.actionName, sizeof(info.actionName), "%s", name);
            std::snprintf(info.localizedActionName, sizeof(info.localizedActionName), "%s", localized);
            result = xrCreateAction(actionSet, &info, &action);
            return XR_SUCCEEDED(result);
        };
        char const * const names[] = { "select", "grip", "primary", "secondary", "menu", "stickclick", "weaponwheel", "gadgetwheel", "thumbclick" };
        char const * const labels[] = { "Select", "Grip", "Primary", "Secondary", "Menu", "Stick click", "Weapon wheel", "Gadget wheel", "Both sticks: recenter" };
        for (size_t i = 0; i < buttonActions.size(); ++i)
            if (!create(buttonActions[i], XR_ACTION_TYPE_BOOLEAN_INPUT, names[i], labels[i])) return fail(result, "xrCreateAction button");
        if (!create(stickAction, XR_ACTION_TYPE_VECTOR2F_INPUT, "stick", "Stick")) return fail(result, "xrCreateAction stick");
        if (!create(gripForceAction, XR_ACTION_TYPE_FLOAT_INPUT, "grip_force", "Grip force")) return fail(result, "xrCreateAction grip force");
        if (!create(gripValueAction, XR_ACTION_TYPE_FLOAT_INPUT, "grip_curl", "Grip curl (Index)")) return fail(result, "xrCreateAction grip curl");
        if (!create(gripPoseAction, XR_ACTION_TYPE_POSE_INPUT, "grip_pose", "Grip pose")) return fail(result, "xrCreateAction grip pose");
        if (!create(aimPoseAction, XR_ACTION_TYPE_POSE_INPUT, "aim_pose", "Aim pose")) return fail(result, "xrCreateAction aim pose");
        if (!create(hapticAction, XR_ACTION_TYPE_VIBRATION_OUTPUT, "haptic", "Haptic feedback")) return fail(result, "xrCreateAction haptic");

        struct Binding { XrAction action; char const *path; };
        auto suggest = [&](char const *profile, std::initializer_list<Binding> bindings)
        {
            XrPath profilePath = XR_NULL_PATH;
            result = xrStringToPath(instance, profile, &profilePath);
            if (XR_FAILED(result)) return false;
            std::vector<XrActionSuggestedBinding> suggested;
            suggested.reserve(bindings.size());
            for (Binding const &binding : bindings)
            {
                XrPath bindingPath = XR_NULL_PATH;
                result = xrStringToPath(instance, binding.path, &bindingPath);
                if (XR_FAILED(result)) return false;
                suggested.push_back({ binding.action, bindingPath });
            }
            XrInteractionProfileSuggestedBinding info { XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING };
            info.interactionProfile = profilePath;
            info.countSuggestedBindings = suggested.size();
            info.suggestedBindings = suggested.data();
            result = xrSuggestInteractionProfileBindings(instance, &info);
            return XR_SUCCEEDED(result);
        };
        auto const select = buttonActions[0], grip = buttonActions[1], primary = buttonActions[2], secondary = buttonActions[3], menu = buttonActions[4], click = buttonActions[5], wheel = buttonActions[6], gadget = buttonActions[7], thumb = buttonActions[8];
        if (!suggest("/interaction_profiles/khr/simple_controller", {
                { select, "/user/hand/left/input/select/click" }, { select, "/user/hand/right/input/select/click" },
                { menu, "/user/hand/left/input/menu/click" }, { menu, "/user/hand/right/input/menu/click" },
                { gripPoseAction, "/user/hand/left/input/grip/pose" }, { gripPoseAction, "/user/hand/right/input/grip/pose" },
                { aimPoseAction, "/user/hand/left/input/aim/pose" }, { aimPoseAction, "/user/hand/right/input/aim/pose" },
                { hapticAction, "/user/hand/left/output/haptic" }, { hapticAction, "/user/hand/right/output/haptic" }})) return fail(result, "xrSuggestInteractionProfileBindings simple");
        if (!suggest("/interaction_profiles/oculus/touch_controller", {
                { select, "/user/hand/left/input/trigger/value" }, { select, "/user/hand/right/input/trigger/value" },
                { grip, "/user/hand/left/input/squeeze/value" }, { grip, "/user/hand/right/input/squeeze/value" },
                { primary, "/user/hand/left/input/x/click" }, { secondary, "/user/hand/left/input/y/click" },
                { primary, "/user/hand/right/input/a/click" }, { secondary, "/user/hand/right/input/b/click" },
                { menu, "/user/hand/left/input/menu/click" },
                { thumb, "/user/hand/left/input/thumbstick/click" }, { thumb, "/user/hand/right/input/thumbstick/click" },
                { stickAction, "/user/hand/left/input/thumbstick" }, { stickAction, "/user/hand/right/input/thumbstick" },
                { gadget, "/user/hand/left/input/thumbstick/click" }, { wheel, "/user/hand/right/input/thumbstick/click" },
                { gripPoseAction, "/user/hand/left/input/grip/pose" }, { gripPoseAction, "/user/hand/right/input/grip/pose" },
                { aimPoseAction, "/user/hand/left/input/aim/pose" }, { aimPoseAction, "/user/hand/right/input/aim/pose" },
                { hapticAction, "/user/hand/left/output/haptic" }, { hapticAction, "/user/hand/right/output/haptic" }})) return fail(result, "xrSuggestInteractionProfileBindings touch");
        if (!suggest("/interaction_profiles/valve/index_controller", {
                { select, "/user/hand/left/input/trigger/value" }, { select, "/user/hand/right/input/trigger/value" },
                { gripValueAction, "/user/hand/left/input/squeeze/value" }, { gripValueAction, "/user/hand/right/input/squeeze/value" },
                { primary, "/user/hand/left/input/a/click" }, { secondary, "/user/hand/left/input/b/click" },
                { primary, "/user/hand/right/input/a/click" }, { secondary, "/user/hand/right/input/b/click" },
                { gripForceAction, "/user/hand/left/input/squeeze/force" }, { gripForceAction, "/user/hand/right/input/squeeze/force" },
                { menu, "/user/hand/left/input/thumbstick/click" }, { click, "/user/hand/right/input/thumbstick/click" },
                { wheel, "/user/hand/right/input/trackpad/touch" }, { gadget, "/user/hand/left/input/trackpad/touch" },
                { thumb, "/user/hand/left/input/thumbstick/click" }, { thumb, "/user/hand/right/input/thumbstick/click" },
                { stickAction, "/user/hand/left/input/thumbstick" }, { stickAction, "/user/hand/right/input/thumbstick" },
                { gripPoseAction, "/user/hand/left/input/grip/pose" }, { gripPoseAction, "/user/hand/right/input/grip/pose" },
                { aimPoseAction, "/user/hand/left/input/aim/pose" }, { aimPoseAction, "/user/hand/right/input/aim/pose" },
                { hapticAction, "/user/hand/left/output/haptic" }, { hapticAction, "/user/hand/right/output/haptic" }})) return fail(result, "xrSuggestInteractionProfileBindings index");
        if (!suggest("/interaction_profiles/microsoft/motion_controller", {
                { select, "/user/hand/left/input/trigger/value" }, { select, "/user/hand/right/input/trigger/value" },
                { grip, "/user/hand/left/input/squeeze/click" }, { grip, "/user/hand/right/input/squeeze/click" },
                { menu, "/user/hand/left/input/menu/click" }, { secondary, "/user/hand/right/input/menu/click" },
                { thumb, "/user/hand/left/input/thumbstick/click" }, { thumb, "/user/hand/right/input/thumbstick/click" },
                { stickAction, "/user/hand/left/input/thumbstick" }, { stickAction, "/user/hand/right/input/thumbstick" },
                { gadget, "/user/hand/left/input/thumbstick/click" }, { wheel, "/user/hand/right/input/thumbstick/click" },
                { primary, "/user/hand/right/input/trackpad/click" }, { primary, "/user/hand/left/input/trackpad/click" },
                { gripPoseAction, "/user/hand/left/input/grip/pose" }, { gripPoseAction, "/user/hand/right/input/grip/pose" },
                { aimPoseAction, "/user/hand/left/input/aim/pose" }, { aimPoseAction, "/user/hand/right/input/aim/pose" },
                { hapticAction, "/user/hand/left/output/haptic" }, { hapticAction, "/user/hand/right/output/haptic" }})) return fail(result, "xrSuggestInteractionProfileBindings motion");
        // HTC Vive wands: the trackpad stands in for the stick.
        if (!suggest("/interaction_profiles/htc/vive_controller", {
                { select, "/user/hand/left/input/trigger/value" }, { select, "/user/hand/right/input/trigger/value" },
                { grip, "/user/hand/left/input/squeeze/click" }, { grip, "/user/hand/right/input/squeeze/click" },
                { menu, "/user/hand/left/input/menu/click" }, { secondary, "/user/hand/right/input/menu/click" },
                { thumb, "/user/hand/left/input/trackpad/click" }, { thumb, "/user/hand/right/input/trackpad/click" },
                { stickAction, "/user/hand/left/input/trackpad" }, { stickAction, "/user/hand/right/input/trackpad" },
                { primary, "/user/hand/right/input/trackpad/click" }, { gadget, "/user/hand/left/input/trackpad/click" },
                { gripPoseAction, "/user/hand/left/input/grip/pose" }, { gripPoseAction, "/user/hand/right/input/grip/pose" },
                { aimPoseAction, "/user/hand/left/input/aim/pose" }, { aimPoseAction, "/user/hand/right/input/aim/pose" },
                { hapticAction, "/user/hand/left/output/haptic" }, { hapticAction, "/user/hand/right/output/haptic" }})) return fail(result, "xrSuggestInteractionProfileBindings vive");

        if (eyeGazeSupported)
        {
            // Eye gaze is optional: without it foveation stays fixed.
            XrActionCreateInfo info { XR_TYPE_ACTION_CREATE_INFO };
            info.actionType = XR_ACTION_TYPE_POSE_INPUT;
            std::snprintf(info.actionName, sizeof(info.actionName), "eye_gaze");
            std::snprintf(info.localizedActionName, sizeof(info.localizedActionName), "Eye gaze");
            XrResult gazeResult = xrCreateAction(actionSet, &info, &gazeAction);
            if (XR_SUCCEEDED(gazeResult) && !suggest("/interaction_profiles/ext/eye_gaze_interaction", { { gazeAction, "/user/eyes_ext/input/gaze_ext/pose" } }))
                gazeResult = result;
            if (XR_SUCCEEDED(gazeResult))
            {
                XrActionSpaceCreateInfo spaceInfo { XR_TYPE_ACTION_SPACE_CREATE_INFO };
                spaceInfo.action = gazeAction;
                spaceInfo.poseInActionSpace.orientation.w = 1.f;
                gazeResult = xrCreateActionSpace(session, &spaceInfo, &gazeSpace);
            }
            if (XR_FAILED(gazeResult))
            {
                std::fprintf(stderr, "OpenXR eye gaze: unavailable (%s).\n", xrError(instance, gazeResult, "eye gaze action").c_str());
                eyeGazeSupported = false;
                gazeSpace = XR_NULL_HANDLE;
            }
        }
        for (size_t hand = 0; hand < handPaths.size(); ++hand)
        {
            XrActionSpaceCreateInfo info { XR_TYPE_ACTION_SPACE_CREATE_INFO };
            info.action = gripPoseAction;
            info.subactionPath = handPaths[hand];
            info.poseInActionSpace.orientation.w = 1.f;
            result = xrCreateActionSpace(session, &info, &gripSpaces[hand]);
            if (XR_FAILED(result)) return fail(result, "xrCreateActionSpace grip");
            info.action = aimPoseAction;
            result = xrCreateActionSpace(session, &info, &aimSpaces[hand]);
            if (XR_FAILED(result)) return fail(result, "xrCreateActionSpace aim");
        }
        XrSessionActionSetsAttachInfo attach { XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO };
        attach.countActionSets = 1;
        attach.actionSets = &actionSet;
        result = xrAttachSessionActionSets(session, &attach);
        return XR_SUCCEEDED(result) ? true : fail(result, "xrAttachSessionActionSets");
    }

    void destroyGl()
    {
        destroyMenuGl();
        destroyFoveation();
        if (ssColor) glDeleteTextures(1, &ssColor);
        if (ssReadFbo) glDeleteFramebuffers(1, &ssReadFbo);
        if (ssDrawFbo) glDeleteFramebuffers(1, &ssDrawFbo);
        ssColor = ssReadFbo = ssDrawFbo = 0;
        if (vbo)
            glDeleteBuffers(1, &vbo);
        if (vao)
            glDeleteVertexArrays(1, &vao);
        if (program)
            glDeleteProgram(program);
        if (depth)
            glDeleteTextures(1, &depth);
        if (fbo)
            glDeleteFramebuffers(1, &fbo);
        fbo = depth = program = vao = vbo = 0;
    }
    void destroyXr()
    {
        destroyHandTrackers();
        if (color != XR_NULL_HANDLE)
            xrDestroySwapchain(color);
        for (XrSpace &actionSpace : gripSpaces)
            if (actionSpace != XR_NULL_HANDLE) xrDestroySpace(actionSpace);
        for (XrSpace &actionSpace : aimSpaces)
            if (actionSpace != XR_NULL_HANDLE) xrDestroySpace(actionSpace);
        if (gazeSpace != XR_NULL_HANDLE)
            xrDestroySpace(gazeSpace);
        gazeSpace = XR_NULL_HANDLE;
        gazeAction = XR_NULL_HANDLE;
        eyeGazeExtension = eyeGazeSupported = steamFrame = gazeTracked = false;
        if (space != XR_NULL_HANDLE)
            xrDestroySpace(space);
        if (viewSpace != XR_NULL_HANDLE)
            xrDestroySpace(viewSpace);
        if (stageSpace != XR_NULL_HANDLE)
            xrDestroySpace(stageSpace);
        stageSpace = XR_NULL_HANDLE;
        stageTried = false;
        if (session != XR_NULL_HANDLE)
            xrDestroySession(session);
        if (actionSet != XR_NULL_HANDLE)
            xrDestroyActionSet(actionSet);
        if (instance != XR_NULL_HANDLE)
            xrDestroyInstance(instance);
        instance = XR_NULL_HANDLE;
        system   = XR_NULL_SYSTEM_ID;
        session  = XR_NULL_HANDLE;
        space    = XR_NULL_HANDLE;
        viewSpace = XR_NULL_HANDLE;
        actionSet = XR_NULL_HANDLE;
        buttonActions = {};
        stickAction = gripPoseAction = aimPoseAction = hapticAction = XR_NULL_HANDLE;
        gripForceAction = gripValueAction = XR_NULL_HANDLE;
        handPaths = {};
        gripSpaces = {};
        aimSpaces = {};
        color    = XR_NULL_HANDLE;
        colorImages.clear();
        width = height = swapWidth = swapHeight = 0;
        multiview      = nullptr;
        running = exiting = exitRequested = false;
        sessionState = XR_SESSION_STATE_UNKNOWN;
        frameBegun = imageAcquired = imageReady = false;
        clearMenuPresentation();
    }
};

bool queryRecommendedExtent(uint32_t &width, uint32_t &height, std::string &error)
{
    // A short-lived instance: no graphics binding is needed to read view sizes.
    static bool queried, found;
    static uint32_t cachedWidth, cachedHeight;
    static std::string cachedError;
    if (!queried)
    {
        queried = true;
        XrInstance instance = XR_NULL_HANDLE;
        XrInstanceCreateInfo info { XR_TYPE_INSTANCE_CREATE_INFO };
        std::snprintf(info.applicationInfo.applicationName, sizeof(info.applicationInfo.applicationName), "EDuke32 VR");
        XrResult result = createXrInstance(info, &instance);
        if (XR_FAILED(result))
            cachedError = xrError(XR_NULL_HANDLE, result, "xrCreateInstance");
        else
        {
            XrSystemGetInfo systemInfo { XR_TYPE_SYSTEM_GET_INFO };
            systemInfo.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
            XrSystemId system = XR_NULL_SYSTEM_ID;
            std::array<XrViewConfigurationView, kViewCount> views {};
            for (auto &view : views) view.type = XR_TYPE_VIEW_CONFIGURATION_VIEW;
            uint32_t count = 0;
            result = xrGetSystem(instance, &systemInfo, &system);
            if (XR_SUCCEEDED(result))
                result = xrEnumerateViewConfigurationViews(instance, system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
                                                           kViewCount, &count, views.data());
            if (XR_FAILED(result) || count != kViewCount)
                cachedError = XR_FAILED(result) ? xrError(instance, result, "querying OpenXR view sizes") : "OpenXR did not expose two views";
            else
            {
                for (auto const &view : views)
                {
                    cachedWidth  = std::max(cachedWidth, view.recommendedImageRectWidth);
                    cachedHeight = std::max(cachedHeight, view.recommendedImageRectHeight);
                }
                found = cachedWidth && cachedHeight;
                if (!found) cachedError = "OpenXR recommended an empty view size";
            }
            xrDestroyInstance(instance);
        }
    }
    width = cachedWidth; height = cachedHeight; error = cachedError;
    return found;
}

Runtime::Runtime() : m_impl(new Impl)
{
}
Runtime::~Runtime()
{
    shutdown();
    delete m_impl;
}

bool Runtime::initialize(SDL_Window *window, std::string &error, uint32_t renderWidth, uint32_t renderHeight)
{
    shutdown();
    error.clear();
    if (!window || !SDL_GL_GetCurrentContext())
    {
        error = "OpenXR requires a current SDL compatibility OpenGL context";
        return false;
    }
    SDL_SysWMinfo wm {};
    SDL_VERSION(&wm.version);
#ifdef _WIN32
    HDC const   hdc  = wglGetCurrentDC();
    HGLRC const hglrc = wglGetCurrentContext();
    if (!SDL_GetWindowWMInfo(window, &wm) || wm.subsystem != SDL_SYSWM_WINDOWS || !hdc || !hglrc)
    {
        error = "OpenXR requires a current WGL context on an SDL window";
        return false;
    }
#else
    if (!SDL_GetWindowWMInfo(window, &wm) || wm.subsystem != SDL_SYSWM_X11)
    {
        error = "OpenXR GLX diagnostic requires an SDL X11 window";
        return false;
    }
    Display    *display    = wm.info.x11.display;
    GLXContext  context    = glXGetCurrentContext();
    GLXDrawable drawable   = glXGetCurrentDrawable();
    int         fbconfigId = 0;
    if (!display || !context || !drawable || glXQueryContext(display, context, GLX_FBCONFIG_ID, &fbconfigId) != 0 || !fbconfigId)
    {
        error = "could not obtain current GLX FBConfig";
        return false;
    }
    int          attrs[] = { GLX_FBCONFIG_ID, fbconfigId, None };
    int          configs = 0;
    GLXFBConfig *found   = glXChooseFBConfig(display, DefaultScreen(display), attrs, &configs);
    if (!found || configs != 1)
    {
        if (found)
            XFree(found);
        error = "could not resolve current GLX FBConfig";
        return false;
    }
    GLXFBConfig  fbconfig = found[0];
    XVisualInfo *visual   = glXGetVisualFromFBConfig(display, fbconfig);
    XFree(found);
    if (!visual)
    {
        error = "could not resolve GLX visual ID";
        return false;
    }
    uint32_t visualid = visual->visualid;
    XFree(visual);
#endif
    if (!hasExtension("GL_OVR_multiview2"))
    {
        error = "single-pass stereo unavailable: current GL context lacks GL_OVR_multiview2 (no two-pass fallback)";
        return false;
    }
    m_impl->multiview = reinterpret_cast<PFNGLFRAMEBUFFERTEXTUREMULTIVIEWOVRPROC>(SDL_GL_GetProcAddress("glFramebufferTextureMultiviewOVR"));
    if (!m_impl->multiview)
    {
        error = "single-pass stereo unavailable: glFramebufferTextureMultiviewOVR is not exposed by current GL context";
        return false;
    }

    uint32_t extensionCount = 0;
    XrResult result         = xrEnumerateInstanceExtensionProperties(nullptr, 0, &extensionCount, nullptr);
    if (XR_FAILED(result))
    {
        error = xrError(XR_NULL_HANDLE, result, "xrEnumerateInstanceExtensionProperties");
        return false;
    }
    std::vector<XrExtensionProperties> extensions(extensionCount, { XR_TYPE_EXTENSION_PROPERTIES });
    result      = xrEnumerateInstanceExtensionProperties(nullptr, extensionCount, &extensionCount, extensions.data());
    bool opengl = false, handTracking = false;
    for (auto const &extension : extensions)
    {
        if (!std::strcmp(extension.extensionName, XR_KHR_OPENGL_ENABLE_EXTENSION_NAME))
            opengl = true;
        if (!std::strcmp(extension.extensionName, XR_EXT_HAND_TRACKING_EXTENSION_NAME))
            handTracking = true;
        if (!std::strcmp(extension.extensionName, XR_EXT_EYE_GAZE_INTERACTION_EXTENSION_NAME))
            m_impl->eyeGazeExtension = true;
    }
    if (XR_FAILED(result) || !opengl)
    {
        error = XR_FAILED(result) ? xrError(XR_NULL_HANDLE, result, "xrEnumerateInstanceExtensionProperties") : "OpenXR runtime lacks XR_KHR_opengl_enable";
        return false;
    }
    // Finger tracking and eye gaze are optional: enabled only when the runtime offers them.
    std::vector<char const *> enabled { XR_KHR_OPENGL_ENABLE_EXTENSION_NAME };
    if (handTracking) enabled.push_back(XR_EXT_HAND_TRACKING_EXTENSION_NAME);
    if (m_impl->eyeGazeExtension) enabled.push_back(XR_EXT_EYE_GAZE_INTERACTION_EXTENSION_NAME);
    XrInstanceCreateInfo instanceInfo { XR_TYPE_INSTANCE_CREATE_INFO };
    std::snprintf(instanceInfo.applicationInfo.applicationName, sizeof(instanceInfo.applicationInfo.applicationName), "EDuke32 VR");
    instanceInfo.enabledExtensionCount      = uint32_t(enabled.size());
    instanceInfo.enabledExtensionNames      = enabled.data();
    result                                  = createXrInstance(instanceInfo, &m_impl->instance);
    if (XR_FAILED(result))
    {
        error = xrError(XR_NULL_HANDLE, result, "xrCreateInstance");
        shutdown();
        return false;
    }
    XrSystemGetInfo systemInfo { XR_TYPE_SYSTEM_GET_INFO };
    systemInfo.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    result                = xrGetSystem(m_impl->instance, &systemInfo, &m_impl->system);
    if (XR_FAILED(result))
    {
        error = xrError(m_impl->instance, result, "xrGetSystem");
        shutdown();
        return false;
    }
    {
        XrInstanceProperties instanceProperties { XR_TYPE_INSTANCE_PROPERTIES };
        if (XR_SUCCEEDED(xrGetInstanceProperties(m_impl->instance, &instanceProperties)))
            m_impl->runtimeName = instanceProperties.runtimeName;
        XrSystemEyeGazeInteractionPropertiesEXT gaze { XR_TYPE_SYSTEM_EYE_GAZE_INTERACTION_PROPERTIES_EXT };
        XrSystemProperties properties { XR_TYPE_SYSTEM_PROPERTIES };
        if (m_impl->eyeGazeExtension) properties.next = &gaze;
        if (XR_SUCCEEDED(xrGetSystemProperties(m_impl->instance, m_impl->system, &properties)))
        {
            m_impl->systemName = properties.systemName;
            m_impl->eyeGazeSupported = m_impl->eyeGazeExtension && gaze.supportsEyeGazeInteraction;
        }
        // The Steam Frame, standalone (SteamVR on the headset) or streamed (SteamVR on a PC). SteamVR
        // names the system after its driver; an eye tracker under SteamVR is taken to be a Frame too.
        // EDUKE32_XR_HEADSET=frame / other overrides the detection.
        char const *headset = std::getenv("EDUKE32_XR_HEADSET");
        bool const steamVr = containsNoCase(m_impl->runtimeName, "steamvr");
        if (headset && *headset)
            m_impl->steamFrame = containsNoCase(headset, "frame");
        else
            m_impl->steamFrame = (containsNoCase(m_impl->systemName, "frame") && (steamVr || containsNoCase(m_impl->systemName, "steam")))
                || (steamVr && m_impl->eyeGazeSupported);
        // Lab hook: a synthetic gaze (EDUKE32_XR_TEST_GAZE=yawDeg,pitchDeg from the head) stands in for a tracker.
        if (std::getenv("EDUKE32_XR_TEST_GAZE")) m_impl->eyeGazeSupported = true;
        std::fprintf(stderr, "OpenXR system: \"%s\" on \"%s\"; eye gaze %s; Steam Frame %s.\n", m_impl->systemName.c_str(),
                     m_impl->runtimeName.c_str(), m_impl->eyeGazeSupported ? "supported" : m_impl->eyeGazeExtension ? "extension only" : "unavailable",
                     m_impl->steamFrame ? "yes" : "no");
    }
    PFN_xrGetOpenGLGraphicsRequirementsKHR getRequirements = nullptr;
    result = xrGetInstanceProcAddr(m_impl->instance, "xrGetOpenGLGraphicsRequirementsKHR", reinterpret_cast<PFN_xrVoidFunction *>(&getRequirements));
    XrGraphicsRequirementsOpenGLKHR requirements { XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_KHR };
    if (XR_FAILED(result) || !getRequirements || XR_FAILED(result = getRequirements(m_impl->instance, m_impl->system, &requirements)))
    {
        error = XR_FAILED(result) ? xrError(m_impl->instance, result, "xrGetOpenGLGraphicsRequirementsKHR") : "OpenXR runtime did not expose graphics requirements";
        shutdown();
        return false;
    }
    GLint major = 0, minor = 0;
    glGetIntegerv(GL_MAJOR_VERSION, &major);
    glGetIntegerv(GL_MINOR_VERSION, &minor);
    XrVersion glVersion = XR_MAKE_VERSION(major, minor, 0);
    if (glVersion < requirements.minApiVersionSupported || glVersion > requirements.maxApiVersionSupported)
    {
        error = "current OpenGL version is outside OpenXR runtime graphics requirements";
        shutdown();
        return false;
    }
#ifdef _WIN32
    XrGraphicsBindingOpenGLWin32KHR binding { XR_TYPE_GRAPHICS_BINDING_OPENGL_WIN32_KHR };
    binding.hDC   = hdc;
    binding.hGLRC = hglrc;
#else
    XrGraphicsBindingOpenGLXlibKHR binding { XR_TYPE_GRAPHICS_BINDING_OPENGL_XLIB_KHR };
    binding.xDisplay    = display;
    binding.visualid    = visualid;
    binding.glxFBConfig = fbconfig;
    binding.glxDrawable = drawable;
    binding.glxContext  = context;
#endif
    XrSessionCreateInfo sessionInfo { XR_TYPE_SESSION_CREATE_INFO };
    sessionInfo.next     = &binding;
    sessionInfo.systemId = m_impl->system;
    result               = xrCreateSession(m_impl->instance, &sessionInfo, &m_impl->session);
    if (XR_FAILED(result))
    {
        error = xrError(m_impl->instance, result, "xrCreateSession");
        shutdown();
        return false;
    }
    if (handTracking)
        m_impl->createHandTrackers();
    uint32_t blendCount = 0;
    result              = xrEnumerateEnvironmentBlendModes(m_impl->instance, m_impl->system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 0, &blendCount, nullptr);
    std::vector<XrEnvironmentBlendMode> blends(blendCount);
    if (XR_SUCCEEDED(result))
        result
        = xrEnumerateEnvironmentBlendModes(m_impl->instance, m_impl->system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, blendCount, &blendCount, blends.data());
    if (XR_FAILED(result) || std::find(blends.begin(), blends.end(), XR_ENVIRONMENT_BLEND_MODE_OPAQUE) == blends.end())
    {
        error
        = XR_FAILED(result) ? xrError(m_impl->instance, result, "xrEnumerateEnvironmentBlendModes") : "OpenXR runtime does not support opaque stereo composition";
        shutdown();
        return false;
    }
    XrReferenceSpaceCreateInfo spaceInfo { XR_TYPE_REFERENCE_SPACE_CREATE_INFO };
    spaceInfo.referenceSpaceType                 = XR_REFERENCE_SPACE_TYPE_LOCAL;
    spaceInfo.poseInReferenceSpace.orientation.w = 1;
    result                                       = xrCreateReferenceSpace(m_impl->session, &spaceInfo, &m_impl->space);
    if (XR_FAILED(result))
    {
        error = xrError(m_impl->instance, result, "xrCreateReferenceSpace");
        shutdown();
        return false;
    }
    if (!m_impl->createActions(error))
    {
        shutdown();
        return false;
    }
    uint32_t viewCount = 0;
    result             = xrEnumerateViewConfigurationViews(m_impl->instance, m_impl->system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 0, &viewCount, nullptr);
    if (XR_FAILED(result) || viewCount != kViewCount)
    {
        error
        = XR_FAILED(result) ? xrError(m_impl->instance, result, "xrEnumerateViewConfigurationViews") : "OpenXR runtime did not expose exactly two stereo views";
        shutdown();
        return false;
    }
    std::array<XrViewConfigurationView, kViewCount> viewConfig {};
    for (auto &view : viewConfig) view.type = XR_TYPE_VIEW_CONFIGURATION_VIEW;
    result
    = xrEnumerateViewConfigurationViews(m_impl->instance, m_impl->system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, kViewCount, &viewCount, viewConfig.data());
    if (XR_FAILED(result))
    {
        error = xrError(m_impl->instance, result, "xrEnumerateViewConfigurationViews");
        shutdown();
        return false;
    }
    XrSystemProperties systemProperties { XR_TYPE_SYSTEM_PROPERTIES };
    result = xrGetSystemProperties(m_impl->instance, m_impl->system, &systemProperties);
    for (auto const &view : viewConfig)
    {
        m_impl->width  = std::max(m_impl->width, view.recommendedImageRectWidth);
        m_impl->height = std::max(m_impl->height, view.recommendedImageRectHeight);
    }
    if (XR_FAILED(result) || !m_impl->width || !m_impl->height || m_impl->width > systemProperties.graphicsProperties.maxSwapchainImageWidth
        || m_impl->height > systemProperties.graphicsProperties.maxSwapchainImageHeight)
    {
        error = XR_FAILED(result) ? xrError(m_impl->instance, result, "xrGetSystemProperties") : "recommended stereo extent exceeds OpenXR system swapchain limits";
        shutdown();
        return false;
    }
    uint32_t formatCount = 0;
    result               = xrEnumerateSwapchainFormats(m_impl->session, 0, &formatCount, nullptr);
    std::vector<int64_t> formats(formatCount);
    if (XR_SUCCEEDED(result))
        result = xrEnumerateSwapchainFormats(m_impl->session, formatCount, &formatCount, formats.data());
    int64_t chosen = 0;
    for (int64_t wanted : { int64_t(GL_SRGB8_ALPHA8), int64_t(GL_RGBA8) })
        if (std::find(formats.begin(), formats.end(), wanted) != formats.end())
        {
            chosen = wanted;
            break;
        }
    if (XR_FAILED(result) || !chosen)
    {
        error = XR_FAILED(result) ? xrError(m_impl->instance, result, "xrEnumerateSwapchainFormats")
                                  : "OpenXR runtime supports neither GL_SRGB8_ALPHA8 nor GL_RGBA8 swapchain images";
        shutdown();
        return false;
    }
    m_impl->colorFormat = chosen;
    {
        GLint maxViews = 0;
        glGetIntegerv(GL_MAX_VIEWS_OVR, &maxViews);
        while (glGetError() != GL_NO_ERROR) {}
        m_impl->foveationViews = maxViews >= GLint(2 * kViewCount);
        if (!m_impl->foveationViews)
            std::fprintf(stderr, "OpenXR foveated rendering: unavailable (GL_MAX_VIEWS_OVR=%d, 4 needed).\n", maxViews);
    }
    if (renderWidth && renderHeight && (renderWidth < m_impl->width || renderHeight < m_impl->height))
        std::fprintf(stderr, "OpenXR: runtime recommends %ux%u per eye; rendering at the game resolution %ux%u. "
                     "Set the game video mode to the recommended size for full sharpness.\n",
                     m_impl->width, m_impl->height, renderWidth, renderHeight);
    if (renderWidth || renderHeight)
    {
        if (!renderWidth || !renderHeight)
        {
            error = "both OpenXR render dimensions must be specified";
            shutdown();
            return false;
        }
        // Beyond the runtime's limits: supersample. The swapchain takes the largest size of the same
        // aspect the runtime allows; the game renders at the requested size and is filtered down.
        uint32_t maxWidth = systemProperties.graphicsProperties.maxSwapchainImageWidth,
                 maxHeight = systemProperties.graphicsProperties.maxSwapchainImageHeight;
        for (auto const &view : viewConfig)
        {
            maxWidth = std::min(maxWidth, view.maxImageRectWidth);
            maxHeight = std::min(maxHeight, view.maxImageRectHeight);
        }
        GLint maxTexture = 0;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTexture);
        if (renderWidth > uint32_t(maxTexture) || renderHeight > uint32_t(maxTexture))
        {
            error = "requested render extent exceeds GL_MAX_TEXTURE_SIZE";
            shutdown();
            return false;
        }
        m_impl->width  = renderWidth;
        m_impl->height = renderHeight;
        if (renderWidth > maxWidth || renderHeight > maxHeight)
        {
            double const fit = std::min(double(maxWidth) / renderWidth, double(maxHeight) / renderHeight);
            m_impl->swapWidth = std::max(1u, uint32_t(renderWidth * fit));
            m_impl->swapHeight = std::max(1u, uint32_t(renderHeight * fit));
            std::fprintf(stderr, "OpenXR: supersampling: rendering %ux%u per eye into a %ux%u swapchain (the runtime's limit).\n",
                         renderWidth, renderHeight, m_impl->swapWidth, m_impl->swapHeight);
        }
    }
    if (!m_impl->swapWidth)
    {
        m_impl->swapWidth = m_impl->width;
        m_impl->swapHeight = m_impl->height;
    }
    XrSwapchainCreateInfo swapInfo { XR_TYPE_SWAPCHAIN_CREATE_INFO };
    swapInfo.usageFlags  = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT;
    swapInfo.format      = chosen;
    swapInfo.sampleCount = 1;
    swapInfo.width       = m_impl->swapWidth;
    swapInfo.height      = m_impl->swapHeight;
    swapInfo.faceCount   = 1;
    swapInfo.arraySize   = kViewCount;
    swapInfo.mipCount    = 1;
    result               = xrCreateSwapchain(m_impl->session, &swapInfo, &m_impl->color);
    if (XR_FAILED(result))
    {
        error = xrError(m_impl->instance, result, "xrCreateSwapchain");
        shutdown();
        return false;
    }
    uint32_t imageCount = 0;
    result              = xrEnumerateSwapchainImages(m_impl->color, 0, &imageCount, nullptr);
    if (XR_FAILED(result) || !imageCount)
    {
        error = XR_FAILED(result) ? xrError(m_impl->instance, result, "xrEnumerateSwapchainImages") : "OpenXR runtime returned no swapchain images";
        shutdown();
        return false;
    }
    m_impl->colorImages.assign(imageCount, { XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_KHR });
    result = xrEnumerateSwapchainImages(m_impl->color, imageCount, &imageCount, reinterpret_cast<XrSwapchainImageBaseHeader *>(m_impl->colorImages.data()));
    if (XR_FAILED(result))
    {
        error = xrError(m_impl->instance, result, "xrEnumerateSwapchainImages");
        shutdown();
        return false;
    }
    GLState state;
    state.save();
    std::string shaderError;
    char const *vert = "#version 410 compatibility\n#extension GL_OVR_multiview2 : require\nlayout(num_views=2) in; layout(location=0) in vec3 p; "
                       "layout(location=1) in vec3 c; uniform mat4 uViewProj[2]; flat out vec3 color; void main(){ gl_Position=uViewProj[gl_ViewID_OVR]*vec4(p,1); "
                       "color=c+vec3(0.0,0.08*float(gl_ViewID_OVR),0.22*float(gl_ViewID_OVR)); }";
    char const *frag = "#version 410 compatibility\nflat in vec3 color; out vec4 outColor; void main(){outColor=vec4(color,1);}";
    GLuint      vs = compile(GL_VERTEX_SHADER, vert, shaderError), fs = vs ? compile(GL_FRAGMENT_SHADER, frag, shaderError) : 0;
    if (vs && fs)
    {
        m_impl->program = glCreateProgram();
        glAttachShader(m_impl->program, vs);
        glAttachShader(m_impl->program, fs);
        glLinkProgram(m_impl->program);
        GLint linked = 0;
        glGetProgramiv(m_impl->program, GL_LINK_STATUS, &linked);
        if (!linked)
        {
            char log[2048] = {};
            glGetProgramInfoLog(m_impl->program, sizeof(log), nullptr, log);
            shaderError = std::string("multiview shader link failed: ") + log;
        }
    }
    if (vs)
        glDeleteShader(vs);
    if (fs)
        glDeleteShader(fs);
    if (!shaderError.empty())
    {
        state.restore();
        error = shaderError;
        shutdown();
        return false;
    }
    float vertices[] = { -1, -.75f, -3, .95f, .08f, .05f, 1, -.75f, -3, .1f, .75f, .15f, 1,  .75f, -3, .1f, .25f, .95f,
                         -1, -.75f, -3, .95f, .08f, .05f, 1, .75f,  -3, .1f, .25f, .95f, -1, .75f, -3, .9f, .75f, .05f };
    glGenFramebuffers(1, &m_impl->fbo);
    if (m_impl->swapWidth != m_impl->width || m_impl->swapHeight != m_impl->height)
    {
        glGenTextures(1, &m_impl->ssColor);
        glBindTexture(GL_TEXTURE_2D_ARRAY, m_impl->ssColor);
        glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GLenum(chosen), m_impl->width, m_impl->height, kViewCount, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, 0);
        glGenFramebuffers(1, &m_impl->ssReadFbo);
        glGenFramebuffers(1, &m_impl->ssDrawFbo);
    }
    glGenTextures(1, &m_impl->depth);
    glBindTexture(GL_TEXTURE_2D_ARRAY, m_impl->depth);
    // Depth plus stencil: native Polymost mirrors mark their region in stencil.
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH24_STENCIL8, m_impl->width, m_impl->height, kViewCount, 0, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, nullptr);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glGenVertexArrays(1, &m_impl->vao);
    glBindVertexArray(m_impl->vao);
    glGenBuffers(1, &m_impl->vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_impl->vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void *>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    state.restore();
    return true;
}

void Runtime::shutdown()
{
    if (!m_impl)
        return;
    ++m_impl->actionGeneration;
    bool hasGlResources = m_impl->fbo || m_impl->depth || m_impl->program || m_impl->vao || m_impl->vbo || m_impl->menuFbo || m_impl->menuColor
                       || m_impl->menuDepth || m_impl->menuProgram || m_impl->menuVao || m_impl->menuVbo;
    bool hasXrResources
    = m_impl->instance != XR_NULL_HANDLE || m_impl->session != XR_NULL_HANDLE || m_impl->space != XR_NULL_HANDLE || m_impl->viewSpace != XR_NULL_HANDLE
      || m_impl->color != XR_NULL_HANDLE;
    bool    hasContext = hasGlResources && SDL_GL_GetCurrentContext() != nullptr;
    GLState state;
    if (hasContext && m_impl->menuActive)
    {
        m_impl->restoreMenuTarget();
        m_impl->clearMenuPresentation();
    }
    if (hasContext)
        state.save();
    if (hasContext)
    {
        // xrDestroySwapchain requires application graphics work referring to
        // its images to have completed.  xrEndFrame alone does not wait for
        // our last draw, and the native hook only reads back the first frame.
        glFinish();
        m_impl->destroyGl();
    }
    if (hasXrResources)
    {
        steamvrKeyboardShutdown();   // its overlay lives in the runtime's own SteamVR connection
        m_impl->destroyXr();
    }
    m_impl->colorImages.clear();
    m_impl->system = XR_NULL_SYSTEM_ID;
    m_impl->width = m_impl->height = 0;
    m_impl->multiview              = nullptr;
    m_impl->submitted              = 0;
    m_impl->running = m_impl->exiting = m_impl->exitRequested = false;
    m_impl->referenceChanges.clear();
    if (hasContext)
        state.restore();
}

Runtime::FrameResult Runtime::beginFrame(Frame &frame, std::string &error)
{
    error.clear();
    frame = {};
    if (!m_impl->instance || !m_impl->session || m_impl->frameBegun)
    {
        error = m_impl->frameBegun ? "previous OpenXR frame is still open" : "OpenXR runtime is not initialized";
        return FrameResult::Error;
    }
    XrEventDataBuffer event { XR_TYPE_EVENT_DATA_BUFFER };
    while (true)
    {
        XrResult result = xrPollEvent(m_impl->instance, &event);
        if (result == XR_EVENT_UNAVAILABLE)
            break;
        if (XR_FAILED(result))
        {
            error = xrError(m_impl->instance, result, "xrPollEvent");
            return FrameResult::Error;
        }
        if (event.type == XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING)
        {
            m_impl->exiting = true;
            m_impl->running = false;
        }
        else if (event.type == XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING)
        {
            auto const &changed=*reinterpret_cast<XrEventDataReferenceSpaceChangePending const *>(&event);
            if (changed.session==m_impl->session && changed.referenceSpaceType==XR_REFERENCE_SPACE_TYPE_LOCAL)
            {
                m_impl->referenceChanges.push_back(changed);
                std::stable_sort(m_impl->referenceChanges.begin(),m_impl->referenceChanges.end(),
                    [](XrEventDataReferenceSpaceChangePending const &a, XrEventDataReferenceSpaceChangePending const &b) {
                        return a.changeTime<b.changeTime;
                    });
            }
        }
        else if (event.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED)
        {
            auto const *changed = reinterpret_cast<XrEventDataSessionStateChanged const *>(&event);
            m_impl->sessionState = changed->state;
            static char const *const names[] = { "UNKNOWN", "IDLE", "READY", "SYNCHRONIZED", "VISIBLE",
                                                 "FOCUSED", "STOPPING", "LOSS_PENDING", "EXITING" };
            std::fprintf(stderr, "OpenXR session state: %s.\n",
                         unsigned(changed->state) < 9 ? names[changed->state] : "?");
            if (changed->state == XR_SESSION_STATE_READY)
            {
                XrSessionBeginInfo begin { XR_TYPE_SESSION_BEGIN_INFO };
                begin.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
                result                             = xrBeginSession(m_impl->session, &begin);
                if (XR_FAILED(result))
                {
                    error = xrError(m_impl->instance, result, "xrBeginSession");
                    return FrameResult::Error;
                }
                m_impl->running = true;
            }
            else if (changed->state == XR_SESSION_STATE_STOPPING)
            {
                if (m_impl->running)
                {
                    result = xrEndSession(m_impl->session);
                    if (XR_FAILED(result))
                    {
                        error = xrError(m_impl->instance, result, "xrEndSession");
                        return FrameResult::Error;
                    }
                }
                m_impl->running = false;
            }
            else if (changed->state == XR_SESSION_STATE_EXITING || changed->state == XR_SESSION_STATE_LOSS_PENDING)
            {
                if (changed->state == XR_SESSION_STATE_EXITING) m_impl->exitRequested = true;
                m_impl->exiting = true;
                m_impl->running = false;
            }
        }
        event = { XR_TYPE_EVENT_DATA_BUFFER };
    }
    if (m_impl->exiting)
        return FrameResult::Exit;
    if (!m_impl->running)
        return FrameResult::Idle;
    XrFrameWaitInfo waitInfo { XR_TYPE_FRAME_WAIT_INFO };
    m_impl->frameState  = { XR_TYPE_FRAME_STATE };
    auto    &frameState = m_impl->frameState;
    auto const waitStart = std::chrono::steady_clock::now();
    XrResult result     = xrWaitFrame(m_impl->session, &waitInfo, &frameState);
    m_impl->perf.waitMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - waitStart).count();
    if (XR_FAILED(result))
    {
        error = xrError(m_impl->instance, result, "xrWaitFrame");
        return FrameResult::Error;
    }
    // Input uses this timestamp even when the frame will not render or view
    // tracking is temporarily unavailable.
    frame.predictedDisplayTime = frameState.predictedDisplayTime;
    auto &changes=m_impl->referenceChanges;
    auto const due=std::find_if(changes.begin(),changes.end(),[&](XrEventDataReferenceSpaceChangePending const &change) {
        return change.changeTime>frame.predictedDisplayTime;
    });
    frame.referenceChanges.assign(changes.begin(),due);
    changes.erase(changes.begin(),due);
    XrFrameBeginInfo beginInfo { XR_TYPE_FRAME_BEGIN_INFO };
    result = xrBeginFrame(m_impl->session, &beginInfo);
    if (XR_FAILED(result))
    {
        error = xrError(m_impl->instance, result, "xrBeginFrame");
        return FrameResult::Error;
    }
    m_impl->frameBegun = true;
    frame.serial=++m_impl->frameSerial;
    if (!frameState.shouldRender)
        return finishFrame(false, error) ? FrameResult::Idle : FrameResult::Error;
    XrViewLocateInfo locate { XR_TYPE_VIEW_LOCATE_INFO };
    locate.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
    locate.displayTime           = frameState.predictedDisplayTime;
    locate.space                 = m_impl->space;
    XrViewState viewState { XR_TYPE_VIEW_STATE };
    uint32_t    count = 0;
    for (auto &view : m_impl->views) view.type = XR_TYPE_VIEW;
    result = xrLocateViews(m_impl->session, &locate, &viewState, kViewCount, &count, m_impl->views.data());
    if (XR_FAILED(result) || count != kViewCount)
    {
        error = XR_FAILED(result) ? xrError(m_impl->instance, result, "xrLocateViews") : "OpenXR did not provide valid stereo view poses";
        finishFrame(false, error);
        return FrameResult::Error;
    }
    // Validity can be temporarily absent at session start or while tracking
    // recovers.  Keep polling instead of treating this as a fatal API error.
    if ((viewState.viewStateFlags & (XR_VIEW_STATE_POSITION_VALID_BIT | XR_VIEW_STATE_ORIENTATION_VALID_BIT))
        != (XR_VIEW_STATE_POSITION_VALID_BIT | XR_VIEW_STATE_ORIENTATION_VALID_BIT))
        return finishFrame(false, error) ? FrameResult::Idle : FrameResult::Error;
    // Test hook: the left eye's field of view "left,right,down,up" in degrees (the right eye
    // mirrored), e.g. a wide, asymmetric headset's in a runtime whose views are symmetric.
    if (char const *test = std::getenv("EDUKE32_XR_TEST_FOV"))
    {
        float l = 0, r = 0, d = 0, u = 0;
        if (std::sscanf(test, "%f,%f,%f,%f", &l, &r, &d, &u) == 4)
            for (uint32_t i = 0; i < kViewCount; ++i)
            {
                float const k = 3.14159265f / 180.f;
                auto &fov = m_impl->views[i].fov;
                fov.angleLeft = (i ? -r : l) * k; fov.angleRight = (i ? -l : r) * k;
                fov.angleDown = d * k; fov.angleUp = u * k;
            }
    }
    m_impl->foveateNow = m_impl->foveationPending = m_impl->gameViewportSaved = false;
    m_impl->boundViews = kViewCount;
    m_impl->gazeTracked = false;
    if (char const *test = std::getenv("EDUKE32_XR_TEST_GAZE"))
    {
        float yaw = 0, pitch = 0;
        std::sscanf(test, "%f,%f", &yaw, &pitch);
        yaw *= 3.14159265f / 360.f; pitch *= 3.14159265f / 360.f;   // half angles
        XrQuaternionf const y { 0, std::sin(yaw), 0, std::cos(yaw) }, x { std::sin(pitch), 0, 0, std::cos(pitch) };
        auto const multiply = [](XrQuaternionf a, XrQuaternionf b) {
            return XrQuaternionf { a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                                   a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z };
        };
        m_impl->gazeOrientation = multiply(multiply(m_impl->views[0].pose.orientation, y), x);
        m_impl->gazeTracked = true;
    }
    else if (m_impl->gazeSpace != XR_NULL_HANDLE)
    {
        XrSpaceLocation location { XR_TYPE_SPACE_LOCATION };
        XrSpaceLocationFlags const wanted = XR_SPACE_LOCATION_ORIENTATION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT;
        m_impl->gazeTracked = XR_SUCCEEDED(xrLocateSpace(m_impl->gazeSpace, m_impl->space, frameState.predictedDisplayTime, &location))
            && (location.locationFlags & wanted) == wanted;
        if (m_impl->gazeTracked) m_impl->gazeOrientation = location.pose.orientation;
    }
    if (m_impl->gazeTracked) m_impl->gazeSeen = std::chrono::steady_clock::now();
    if (m_impl->foveationMode != Foveation::Off) m_impl->placeInsets();
    auto                       &imageIndex = m_impl->imageIndex;
    XrSwapchainImageAcquireInfo acquire { XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO };
    result = xrAcquireSwapchainImage(m_impl->color, &acquire, &imageIndex);
    if (XR_FAILED(result))
    {
        error = xrError(m_impl->instance, result, "xrAcquireSwapchainImage");
        finishFrame(false, error);
        return FrameResult::Error;
    }
    m_impl->imageAcquired = true;
    XrSwapchainImageWaitInfo imageWait { XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO };
    imageWait.timeout = 1000LL * 1000LL * 1000LL;
    result            = xrWaitSwapchainImage(m_impl->color, &imageWait);
    if (result != XR_SUCCESS)
    {
        error = xrError(m_impl->instance, result, "xrWaitSwapchainImage");
        return FrameResult::Error;
    }
    m_impl->imageReady = true;
    m_impl->renderStart = std::chrono::steady_clock::now();
    if (m_impl->perf.enabled)
    {
        // GPU time of this frame's rendering, read back frames later without stalling.
        if (!m_impl->gpuQueries[0]) glGenQueries(4, m_impl->gpuQueries);
        for (unsigned i = 0; i < 4; ++i)
            if (m_impl->gpuPending[i])
            {
                GLint available = 0;
                glGetQueryObjectiv(m_impl->gpuQueries[i], GL_QUERY_RESULT_AVAILABLE, &available);
                if (available)
                {
                    GLuint64 ns = 0;
                    glGetQueryObjectui64v(m_impl->gpuQueries[i], GL_QUERY_RESULT, &ns);
                    m_impl->perf.gpuMs += double(ns) * 1e-6;
                    ++m_impl->perf.gpuFrames;
                    m_impl->gpuPending[i] = false;
                }
            }
        unsigned const slot = m_impl->gpuNext++ % 4;
        if (!m_impl->gpuPending[slot])
        {
            glBeginQuery(GL_TIME_ELAPSED, m_impl->gpuQueries[slot]);
            m_impl->gpuActive = true;
            m_impl->gpuPending[slot] = true;
        }
    }
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &m_impl->previousReadFbo);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &m_impl->previousDrawFbo);
    frame.width                = m_impl->width;
    frame.height               = m_impl->height;
    frame.predictedDisplayTime = frameState.predictedDisplayTime;
    std::copy(m_impl->views.begin(), m_impl->views.end(), frame.views);
    return FrameResult::Ready;
}

bool Runtime::bindEye(uint32_t eye, std::string &error)
{
    if (!m_impl->frameBegun || !m_impl->imageReady || eye >= kViewCount)
    {
        error = "cannot bind an eye without a ready OpenXR frame";
        return false;
    }
    // A pending foveated frame stays pending: per-eye collection draws nothing, and per-eye native
    // drawing resolves first (see the header).
    m_impl->restoreGameViewport();
    m_impl->endMask();
    glBindFramebuffer(GL_FRAMEBUFFER, m_impl->fbo);
    glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, m_impl->targetImage(), 0, eye);
    glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, m_impl->depth, 0, eye);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE)
    {
        error = "OpenXR eye framebuffer incomplete: " + std::to_string(status);
        return false;
    }
    return glSucceeded("binding OpenXR eye", error);
}

bool Runtime::bindMultiview(std::string &error)
{
    if (!m_impl->frameBegun || !m_impl->imageReady)
    {
        error = "cannot bind multiview without a ready OpenXR frame";
        return false;
    }
    if (m_impl->foveateNow && m_impl->foveationMode != Foveation::Off && m_impl->foveationUsable())
    {
        std::string why;
        bool good = m_impl->ensureFoveation(why);
        if (good)
        {
            if (!m_impl->gameViewportSaved)
            {
                glGetIntegerv(GL_VIEWPORT, m_impl->gameViewport);
                m_impl->gameViewportSaved = true;
            }
            glBindFramebuffer(GL_FRAMEBUFFER, m_impl->fovFbo);
            m_impl->multiview(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, m_impl->fovColor, 0, 0, m_impl->fovLayers);
            m_impl->multiview(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, m_impl->fovDepth, 0, 0, m_impl->fovLayers);
            glDrawBuffer(GL_COLOR_ATTACHMENT0);
            GLenum const status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
            good = status == GL_FRAMEBUFFER_COMPLETE && glSucceeded("binding the foveated target", why);
            if (status != GL_FRAMEBUFFER_COMPLETE) why = "foveated framebuffer incomplete: " + std::to_string(status);
        }
        if (good)
        {
            glViewport(0, 0, m_impl->fovWidth, m_impl->fovHeight);
            m_impl->foveationPending = true;
            m_impl->boundViews = m_impl->fovLayers;
            return true;
        }
        // Nothing was drawn into it yet this frame: carry on unfoveated, and stay so.
        std::fprintf(stderr, "OpenXR foveated rendering disabled: %s.\n", why.c_str());
        m_impl->foveationFailed();
        m_impl->foveateNow = m_impl->foveationPending = false;
    }
    m_impl->restoreGameViewport();
    if (!m_impl->attachSwapchainMultiview(error))
        return false;
    return glSucceeded("binding OpenXR multiview", error);
}

void Runtime::setFoveation(Foveation mode, float scale, bool masked)
{
    scale = clampTo(scale, .3f, 1.f);
    if (mode != m_impl->foveationMode || scale != m_impl->foveationScale || masked != m_impl->foveationMasked)
        m_impl->insetPlaced[0] = m_impl->insetPlaced[1] = false;
    // The masked method needs no 4-view multiview, so it also stands in where the inset method
    // cannot run (GL_MAX_VIEWS_OVR < 4, or its target failed).
    if (!m_impl->foveationPending) m_impl->foveationMasked = masked || !m_impl->foveationViews;
    m_impl->foveationMode = mode == Foveation::EyeTracked && !m_impl->eyeGazeSupported ? Foveation::Fixed : mode;
    m_impl->foveationScale = scale;
}

FoveationStatus Runtime::foveation() const
{
    FoveationStatus status;
    status.available = m_impl->foveationUsable();
    status.masked = m_impl->foveationMasked;
    status.eyeTracking = m_impl->eyeGazeSupported;
    status.steamFrame = m_impl->steamFrame;
    status.gazeTracked = m_impl->gazeTracked;
    status.mode = status.available ? m_impl->foveationMode : Foveation::Off;
    status.scale = m_impl->foveationScale;
    m_impl->foveationSize(status.width, status.height);
    status.systemName = m_impl->systemName;
    status.runtimeName = m_impl->runtimeName;
    return status;
}

void Runtime::foveateFrame(bool on)
{
    // Opting out after foveated drawing began would lose it: resolve instead.
    if (!m_impl->foveationPending)
        m_impl->foveateNow = on && m_impl->imageReady && m_impl->foveationMode != Foveation::Off && m_impl->foveationUsable() && m_impl->foveationScale < 1;
}

bool Runtime::maskFoveation(std::string &error) { return m_impl->maskFoveation(error); }

bool Runtime::resolveFoveation(std::string &error)
{
    if (!m_impl->imageReady)
    {
        m_impl->foveateNow = m_impl->foveationPending = false;
        m_impl->endMask();
        return true;
    }
    return m_impl->resolveFoveation(error);
}

uint32_t Runtime::boundViews() const { return m_impl->boundViews; }

void Runtime::foveationInset(float *out) const
{
    for (uint32_t eye = 0; eye < kViewCount; ++eye)
        for (uint32_t i = 0; i < 4; ++i) out[eye * 4 + i] = m_impl->insetClip[eye][i];
}

bool Runtime::beginMenuPresentation(uint32_t width, uint32_t height, uint64_t &owner, std::string &error, bool overlay)
{
    // The swapchain image is read or drawn: blend a pending foveated world into it first.
    if (m_impl && (m_impl->foveationPending || m_impl->foveateNow) && !m_impl->resolveFoveation(error)) return false;
    owner = 0;
    error.clear();
    if (!m_impl || !m_impl->frameBegun || !m_impl->imageReady)
    {
        error = "menu presentation requires a ready OpenXR frame";
        return false;
    }
    if (m_impl->menuActive)
    {
        error = "a menu presentation is already active";
        return false;
    }
    GLState state;
    state.save();
    if (!m_impl->ensureMenuCapture(width, height, error))
    {
        state.restore();
        return false;
    }
    m_impl->menuNativeState = { state.readFbo, state.drawFbo, state.readBuffer, state.drawBuffer };
    state.restore();
    glBindFramebuffer(GL_READ_FRAMEBUFFER, m_impl->menuFbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, m_impl->menuFbo);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);

    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glStencilMaskSeparate(GL_FRONT, ~0u);
    glStencilMaskSeparate(GL_BACK, ~0u);
    glClearColor(0, 0, 0, overlay ? 0 : 1);
    glClearDepth(1);
    glClearStencil(0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glClearColor(state.clearColor[0], state.clearColor[1], state.clearColor[2], state.clearColor[3]);
    glClearDepth(state.clearDepth);
    glClearStencil(state.clearStencil);
    glColorMask(state.colorMask[0], state.colorMask[1], state.colorMask[2], state.colorMask[3]);
    glDepthMask(state.depthMask);
    glStencilMaskSeparate(GL_FRONT, state.stencilWriteMask);
    glStencilMaskSeparate(GL_BACK, state.stencilBackWriteMask);
    if (state.scissorTest)
        glEnable(GL_SCISSOR_TEST);
    if (!glSucceeded("clearing menu presentation", error))
    {
        m_impl->restoreMenuTarget();
        m_impl->clearMenuPresentation();
        return false;
    }
    owner = ++m_impl->nextMenuOwner;
    if (!owner)
        owner = ++m_impl->nextMenuOwner;
    m_impl->menuOwner = owner;
    m_impl->menuActive = true;
    m_impl->menuOverlay = overlay;
    m_impl->menuArmed = false;
    if (overlay) glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    return true;
}

bool Runtime::armMenuPresentation(uint64_t owner, uint32_t width, uint32_t height)
{
    if (!m_impl || !m_impl->menuActive || !m_impl->frameBegun || !m_impl->imageReady || !owner || owner != m_impl->menuOwner
        || width != m_impl->menuWidth || height != m_impl->menuHeight)
        return false;
    m_impl->menuArmed = true;
    return true;
}

bool Runtime::menuPresentationActive() const
{ return m_impl && m_impl->menuActive; }

bool Runtime::menuPresentationArmed() const
{ return m_impl && m_impl->menuActive && m_impl->menuArmed; }

bool Runtime::clearMenuOverlayRect(float const *uvRect, float const *rgba)
{
    if (!menuOverlayTargetBound() || !uvRect) return false;
    auto const w=float(m_impl->menuWidth), h=float(m_impl->menuHeight);
    int const x0=int(std::floor(uvRect[0]*w)), y0=int(std::floor(uvRect[1]*h));
    int const x1=int(std::ceil(uvRect[2]*w)), y1=int(std::ceil(uvRect[3]*h));
    if (x1<=x0 || y1<=y0) return true;
    GLState state; state.save();
    glEnable(GL_SCISSOR_TEST); glScissor(x0,y0,x1-x0,y1-y0);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    if (rgba) glClearColor(rgba[0],rgba[1],rgba[2],rgba[3]);
    else glClearColor(0,0,0,0);
    glClear(GL_COLOR_BUFFER_BIT);
    state.restore();
    return true;
}

bool Runtime::menuOverlayTargetBound() const
{
    if (!m_impl || !m_impl->menuActive || !m_impl->menuOverlay) return false;
    GLint draw=0; glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);
    return GLuint(draw)==m_impl->menuFbo;
}

bool Runtime::tintMenuWorld(float const *rgba, float const *correction, std::string &error)
{
    // The swapchain image is read or drawn: blend a pending foveated world into it first.
    if (m_impl && (m_impl->foveationPending || m_impl->foveateNow) && !m_impl->resolveFoveation(error)) return false;
    if (!menuOverlayTargetBound()) { error="full-eye tint requires the active UI target"; return false; }
    GLState state; state.save();
    bool good=bindMultiview(error);
    if (good)
    {
        glViewport(0,0,m_impl->width,m_impl->height); glDisable(GL_SCISSOR_TEST);
        glDisable(GL_DEPTH_TEST); glDepthMask(GL_FALSE);
        glDisable(GL_ALPHA_TEST); glDisable(GL_STENCIL_TEST); glDisable(GL_CULL_FACE);
        glDisable(GL_RASTERIZER_DISCARD); glDisable(GL_FRAMEBUFFER_SRGB); glDisable(GL_DITHER);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        glEnable(GL_BLEND); glBlendEquation(GL_FUNC_ADD); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(m_impl->menuProgram);
        glUniform1i(glGetUniformLocation(m_impl->menuProgram,"uMode"),2);
        glUniform4fv(glGetUniformLocation(m_impl->menuProgram,"uTint"),1,rgba);
        glUniform4fv(glGetUniformLocation(m_impl->menuProgram,"uCorrection"),1,correction);
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D,0); glBindSampler(0,0);
        glBindVertexArray(m_impl->menuVao); glDrawArrays(GL_TRIANGLES,0,6);
        good=glSucceeded("full-eye native palette tint",error);
    }
    state.restore();
    if (!good) return false;
    // Keep the native desktop world under its flat UI capture in sync too.
    state.save();
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,m_impl->menuNativeState.drawFbo);
    glDrawBuffer(m_impl->menuNativeState.drawBuffer);
    glViewport(0,0,m_impl->menuWidth,m_impl->menuHeight); glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST); glDepthMask(GL_FALSE); glDisable(GL_ALPHA_TEST); glDisable(GL_STENCIL_TEST);
    glDisable(GL_CULL_FACE); glDisable(GL_RASTERIZER_DISCARD); glDisable(GL_FRAMEBUFFER_SRGB); glDisable(GL_DITHER);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    glEnable(GL_BLEND); glBlendEquation(GL_FUNC_ADD); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(m_impl->menuFlatProgram);
    glUniform1i(glGetUniformLocation(m_impl->menuFlatProgram,"uMode"),2);
    glUniform4fv(glGetUniformLocation(m_impl->menuFlatProgram,"uTint"),1,rgba);
    glUniform4fv(glGetUniformLocation(m_impl->menuFlatProgram,"uCorrection"),1,correction);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D,0); glBindSampler(0,0);
    glBindVertexArray(m_impl->menuVao); glDrawArrays(GL_TRIANGLES,0,6);
    good=glSucceeded("desktop native palette tint",error);
    state.restore();
    return good;
}

bool Runtime::cancelMenuPresentation(std::string &error, bool mirror)
{
    // The swapchain image is read or drawn: blend a pending foveated world into it first.
    if (m_impl && (m_impl->foveationPending || m_impl->foveateNow) && !m_impl->resolveFoveation(error)) return false;
    error.clear();
    if (!m_impl || !m_impl->menuActive)
    {
        error = "no menu presentation is active";
        return false;
    }
    bool good = true;
    if (mirror)
        good = m_impl->mirrorMenuToNative(error);
    else
        m_impl->restoreMenuTarget();
    m_impl->clearMenuPresentation();
    std::string finishError;
    if (m_impl->frameBegun && !finishFrame(false, finishError))
    {
        if (error.empty())
            error = finishError;
        good = false;
    }
    return good;
}

void Runtime::setMenuPointer(bool enabled, XrPosef const &aim)
{
    if (!m_impl) return;
    m_impl->pointerEnabled=enabled;
    m_impl->pointerAim=aim;
    if (!enabled) m_impl->pointerHit=false;
}

bool Runtime::menuPointerHit(float &u, float &v) const
{
    if (!m_impl || !m_impl->pointerEnabled || !m_impl->pointerHit) return false;
    u=m_impl->pointerU; v=m_impl->pointerV;
    return true;
}

bool Runtime::drawMenuCapture(XrPosef const &pose, float halfWidth, float halfHeight, std::string &error, float const *worldClipMatrices,
                              float const *uvRect, bool pointer)
{
    // The swapchain image is read or drawn: blend a pending foveated world into it first.
    if (m_impl && (m_impl->foveationPending || m_impl->foveateNow) && !m_impl->resolveFoveation(error)) return false;
    GLState state;
    state.save();
    bool rendered = bindMultiview(error);
    if (rendered)
    {
        glViewport(0, 0, m_impl->width, m_impl->height);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDisable(GL_BLEND);
        glDisable(GL_CULL_FACE);
        glDisable(GL_ALPHA_TEST);
        glDisable(GL_STENCIL_TEST);
        glDisable(GL_RASTERIZER_DISCARD);
        glDisable(GL_FRAMEBUFFER_SRGB);
        glDisable(GL_DITHER);
        glClearColor(0, 0, 0, 1);
        glClearDepth(1);
        glClearStencil(0);
        if (!m_impl->menuOverlay) glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        else { glEnable(GL_BLEND); glBlendEquation(GL_FUNC_ADD); glBlendFuncSeparate(GL_ONE,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA); }
        glDepthMask(GL_FALSE);
        float placement[16], scale[16] = { halfWidth, 0, 0, 0, 0, halfHeight, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
        float model[16], matrices[kViewCount][16];
        poseMatrix(pose, placement);
        multiply(model, placement, scale);
        for (uint32_t i = 0; i < kViewCount; ++i)
        {
            float projection[16], view[16], viewProjection[16];
            projectionMatrix(m_impl->views[i].fov, projection);
            viewMatrix(m_impl->views[i].pose, view);
            multiply(viewProjection, projection, view);
            multiply(matrices[i], viewProjection, model);
            if (worldClipMatrices) std::memcpy(matrices[i],worldClipMatrices+i*16,sizeof(matrices[i]));
        }
        if (worldClipMatrices) { glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); }
        glUseProgram(m_impl->menuProgram);
        glUniform1i(glGetUniformLocation(m_impl->menuProgram,"uMode"),m_impl->menuOverlay ? 1 : 0);
        glUniformMatrix4fv(glGetUniformLocation(m_impl->menuProgram, "uViewProj[0]"), kViewCount, GL_FALSE, &matrices[0][0]);
        static float const fullRect[4] = { 0, 0, 1, 1 };
        glUniform4fv(glGetUniformLocation(m_impl->menuProgram, "uUvRect"), 1, uvRect ? uvRect : fullRect);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_impl->menuColor);
        glBindSampler(0, 0);
        glUniform1i(glGetUniformLocation(m_impl->menuProgram, "uTexture"), 0);
        glBindVertexArray(m_impl->menuVao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        rendered = glSucceeded("drawing menu presentation", error);
        // The laser meets the screen the menu is on (the frame's final UI panel), not a HUD segment
        // flushed before it at another place: hit test and beam both use this panel.
        if (rendered && pointer && m_impl->pointerEnabled && !worldClipMatrices && !uvRect)
            rendered = drawMenuPointer(pose, halfWidth, halfHeight, error);
        // In play (no laser) the off hand's Use dot goes over the game's 2D layer.
        else if (rendered && pointer && m_impl->menuOverlay && !worldClipMatrices && !uvRect)
            rendered = drawHandDot(error);
    }
    state.restore();
    return rendered;
}

// The menu laser: the aim ray meets the panel plane (front side, inside the panel) or ends 1.5 m out.
bool Runtime::drawMenuPointer(XrPosef const &pose, float halfWidth, float halfHeight, std::string &error)
{
    auto &impl=*m_impl;
    float panel[16], aim[16];
    poseMatrix(pose,panel); poseMatrix(impl.pointerAim,aim);
    auto const dot=[](float const *a, float const *b) { return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]; };
    float const origin[3]={impl.pointerAim.position.x,impl.pointerAim.position.y,impl.pointerAim.position.z};
    float const dir[3]={-aim[8],-aim[9],-aim[10]};                    // aim forward: -Z
    float const rel[3]={origin[0]-pose.position.x,origin[1]-pose.position.y,origin[2]-pose.position.z};
    float const height=dot(rel,panel+8), approach=dot(dir,panel+8);  // along the panel normal (+Z, towards the viewer)
    float length=1.5f;
    impl.pointerHit=false;
    if (height>0.f && approach<-1e-4f)
    {
        float const t=-height/approach;
        float const hit[3]={rel[0]+dir[0]*t,rel[1]+dir[1]*t,rel[2]+dir[2]*t};
        float const x=dot(hit,panel), y=dot(hit,panel+4);
        if (std::fabs(x)<=halfWidth && std::fabs(y)<=halfHeight)
        {
            impl.pointerHit=true; length=t;
            impl.pointerU=.5f+.5f*x/halfWidth; impl.pointerV=.5f-.5f*y/halfHeight;
        }
    }
    // One beam per displayed frame, however many panels draw.
    if (impl.pointerDrawnAt==impl.frameState.predictedDisplayTime) return true;
    impl.pointerDrawnAt=impl.frameState.predictedDisplayTime;
    float const end[3]={origin[0]+dir[0]*length,origin[1]+dir[1]*length,origin[2]+dir[2]*length};
    float const centre[3]={(origin[0]+end[0])*.5f,(origin[1]+end[1])*.5f,(origin[2]+end[2])*.5f};
    float eye[3]={0,0,0};
    for (uint32_t i=0;i<kViewCount;++i)
    { eye[0]+=impl.views[i].pose.position.x/kViewCount; eye[1]+=impl.views[i].pose.position.y/kViewCount; eye[2]+=impl.views[i].pose.position.z/kViewCount; }
    float toEye[3]={eye[0]-centre[0],eye[1]-centre[1],eye[2]-centre[2]};
    float side[3]={dir[1]*toEye[2]-dir[2]*toEye[1],dir[2]*toEye[0]-dir[0]*toEye[2],dir[0]*toEye[1]-dir[1]*toEye[0]};
    float sl=std::sqrt(dot(side,side));
    if (sl<1e-5f) { side[0]=panel[0]; side[1]=panel[1]; side[2]=panel[2]; sl=1.f; }
    for (float &c : side) c/=sl;
    struct Quad { float x[3], y[3], c[3]; float rgba[4]; };
    Quad quads[3]; int count=0;
    float const half=length*.5f, thick=.0015f;
    quads[count++]={{dir[0]*half,dir[1]*half,dir[2]*half},{side[0]*thick,side[1]*thick,side[2]*thick},
                    {centre[0],centre[1],centre[2]},{1.f,.38f,.18f,1.f}};
    if (impl.pointerHit)
    {
        // A bright dot with a dark rim where the beam meets the screen, readable on any background.
        float const r=.009f, rim=.0135f, lift=.003f;
        quads[count++]={{panel[0]*rim,panel[1]*rim,panel[2]*rim},{panel[4]*rim,panel[5]*rim,panel[6]*rim},
                        {end[0]+panel[8]*lift,end[1]+panel[9]*lift,end[2]+panel[10]*lift},{.05f,.05f,.05f,1.f}};
        quads[count++]={{panel[0]*r,panel[1]*r,panel[2]*r},{panel[4]*r,panel[5]*r,panel[6]*r},
                        {end[0]+panel[8]*lift*1.5f,end[1]+panel[9]*lift*1.5f,end[2]+panel[10]*lift*1.5f},{1.f,.92f,.35f,1.f}};
    }
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glUniform1i(glGetUniformLocation(impl.menuProgram,"uMode"),3);
    for (int q=0;q<count;++q)
    {
        auto const &quad=quads[q];
        float const normal[3]={quad.x[1]*quad.y[2]-quad.x[2]*quad.y[1],quad.x[2]*quad.y[0]-quad.x[0]*quad.y[2],quad.x[0]*quad.y[1]-quad.x[1]*quad.y[0]};
        float const model[16]={quad.x[0],quad.x[1],quad.x[2],0, quad.y[0],quad.y[1],quad.y[2],0, normal[0],normal[1],normal[2],0,
                               quad.c[0],quad.c[1],quad.c[2],1};
        float matrices[kViewCount][16];
        for (uint32_t i=0;i<kViewCount;++i)
        {
            float projection[16], view[16], viewProjection[16];
            projectionMatrix(impl.views[i].fov,projection);
            viewMatrix(impl.views[i].pose,view);
            multiply(viewProjection,projection,view);
            multiply(matrices[i],viewProjection,model);
        }
        glUniformMatrix4fv(glGetUniformLocation(impl.menuProgram,"uViewProj[0]"),kViewCount,GL_FALSE,&matrices[0][0]);
        glUniform4fv(glGetUniformLocation(impl.menuProgram,"uTint"),1,quad.rgba);
        glDrawArrays(GL_TRIANGLES,0,6);
    }
    return glSucceeded("drawing the menu pointer",error);
}

bool Runtime::flushMenuOverlay(XrPosef const &pose, float halfWidth, float halfHeight, bool visible,
                              std::string &error, char const *capturePrefix, float const *worldClipMatrices,
                              float const *uvRect, bool keep, bool mirror)
{
    error.clear();
    if (!menuOverlayTargetBound()) { error="overlay flush requires the active UI target"; return false; }
    // Nothing drawn into the UI layer since the last flush: no composite, mirror or clear needed
    // (a kept segment that drew is still shown by its later flushes).
    if (polymost_xr2DDraws==m_impl->lastFlushDraws && !capturePrefix && !m_impl->overlayKept) return true;
    m_impl->lastFlushDraws=polymost_xr2DDraws;
    m_impl->overlayKept=keep;
    auto const flushStart=std::chrono::steady_clock::now();
    struct FlushTimer { PerfStats &perf; std::chrono::steady_clock::time_point start;
        ~FlushTimer() { perf.flushMs+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count(); ++perf.flushes; } }
        const flushTimer{m_impl->perf,flushStart};
    bool good=!visible || drawMenuCapture(pose,halfWidth,halfHeight,error,worldClipMatrices,uvRect);
    // A segment shown in several places (one crop per wrist) is mirrored and cleared once, by its last flush.
    if (good && keep && !capturePrefix) return true;
    if (good && capturePrefix)
    {
        GLint bits=0; glGetIntegerv(GL_SUBPIXEL_BITS,&bits);
        std::fprintf(stderr,"OpenXR overlay raster: subpixelBits=%d.\n",bits);
        std::string path=std::string(capturePrefix)+"-ui.ppm", alpha=std::string(capturePrefix)+"-coverage.pgm";
        good=writeTexturePpm(m_impl->menuColor,m_impl->menuWidth,m_impl->menuHeight,path.c_str(),error,alpha.c_str())
            && captureFrame(capturePrefix,false,error,true);
    }
    // Mirror each native segment once, in its original flat coordinates. Restore
    // capture binding afterwards; the same owner/target continues through HUD.
    GLState state; state.save();
    // A segment placed in the world (wheel rings) is already in the mirrored eye: no flat copy.
    if (good && mirror) good=m_impl->mirrorMenuToNative(error);
    state.restore();
    if (!good) return false;
    glDisable(GL_SCISSOR_TEST); glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE); glDepthMask(GL_TRUE);
    glStencilMaskSeparate(GL_FRONT,~0u); glStencilMaskSeparate(GL_BACK,~0u);
    glClearColor(0,0,0,0); glClearDepth(1); glClearStencil(0);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
    good=glSucceeded("clearing reused overlay capture",error);
    state.restore();
    return good;
}

void Runtime::setPanelFollow(bool follow) { if (m_impl) m_impl->panelFollow=follow; }
Runtime::Controllers Runtime::controllers() const
{
    if (!m_impl || m_impl->session==XR_NULL_HANDLE) return Controllers::Unknown;
    for (size_t hand=m_impl->handPaths.size();hand-->0;)
    {
        XrInteractionProfileState state { XR_TYPE_INTERACTION_PROFILE_STATE };
        if (XR_FAILED(xrGetCurrentInteractionProfile(m_impl->session,m_impl->handPaths[hand],&state)) || state.interactionProfile==XR_NULL_PATH)
            continue;
        char path[XR_MAX_PATH_LENGTH]; uint32_t length=0;
        if (XR_FAILED(xrPathToString(m_impl->instance,state.interactionProfile,sizeof(path),&length,path))) continue;
        if (std::strstr(path,"index_controller")) return Controllers::Index;
        if (std::strstr(path,"vive_controller")) return Controllers::Vive;
        if (std::strstr(path,"motion_controller")) return Controllers::WindowsMR;
        if (std::strstr(path,"touch_controller") || std::strstr(path,"oculus") || std::strstr(path,"meta")) return Controllers::Touch;
    }
    return Controllers::Unknown;
}
void Runtime::setHandDot(bool enabled, XrVector3f const &point, float r, float g, float b)
{
    if (!m_impl) return;
    m_impl->handDotEnabled=enabled; m_impl->handDotPoint=point;
    m_impl->handDotColour[0]=r; m_impl->handDotColour[1]=g; m_impl->handDotColour[2]=b;
}

// The off hand's Use dot: a dark-rimmed square facing the eyes, about 0.6 degrees across wherever it is,
// drawn over everything (it marks the surface the ray meets, so nothing in the world is in front of it).
bool Runtime::drawHandDot(std::string &error)
{
    auto &impl=*m_impl;
    if (!impl.handDotEnabled) return true;
    float eye[3]={0,0,0};
    for (uint32_t i=0;i<kViewCount;++i)
    { eye[0]+=impl.views[i].pose.position.x/kViewCount; eye[1]+=impl.views[i].pose.position.y/kViewCount; eye[2]+=impl.views[i].pose.position.z/kViewCount; }
    float const c[3]={impl.handDotPoint.x,impl.handDotPoint.y,impl.handDotPoint.z};
    float toEye[3]={eye[0]-c[0],eye[1]-c[1],eye[2]-c[2]};
    float const distance=std::sqrt(toEye[0]*toEye[0]+toEye[1]*toEye[1]+toEye[2]*toEye[2]);
    if (distance<.05f) return true;
    for (float &v : toEye) v/=distance;
    // Billboard axes: right = up x toEye (world up), up = toEye x right.
    float right[3]={toEye[2],0.f,-toEye[0]};
    float rl=std::sqrt(right[0]*right[0]+right[2]*right[2]);
    if (rl<1e-4f) { right[0]=1.f; right[2]=0.f; rl=1.f; }
    for (float &v : right) v/=rl;
    float const up[3]={toEye[1]*right[2]-toEye[2]*right[1],toEye[2]*right[0]-toEye[0]*right[2],toEye[0]*right[1]-toEye[1]*right[0]};
    float const r=distance*.006f, rim=distance*.0095f;
    struct Quad { float size; float rgba[4]; } const quads[2]={{rim,{.04f,.04f,.04f,1.f}},
        {r,{impl.handDotColour[0],impl.handDotColour[1],impl.handDotColour[2],1.f}}};
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glUniform1i(glGetUniformLocation(impl.menuProgram,"uMode"),3);
    for (auto const &quad : quads)
    {
        float const s=quad.size, lift=quad.size==r ? distance*.002f : 0.f;
        float const model[16]={right[0]*s,right[1]*s,right[2]*s,0, up[0]*s,up[1]*s,up[2]*s,0, toEye[0],toEye[1],toEye[2],0,
                               c[0]+toEye[0]*lift,c[1]+toEye[1]*lift,c[2]+toEye[2]*lift,1};
        float matrices[kViewCount][16];
        for (uint32_t i=0;i<kViewCount;++i)
        {
            float projection[16], view[16], viewProjection[16];
            projectionMatrix(impl.views[i].fov,projection);
            viewMatrix(impl.views[i].pose,view);
            multiply(viewProjection,projection,view);
            multiply(matrices[i],viewProjection,model);
        }
        glUniformMatrix4fv(glGetUniformLocation(impl.menuProgram,"uViewProj[0]"),kViewCount,GL_FALSE,&matrices[0][0]);
        glUniform4fv(glGetUniformLocation(impl.menuProgram,"uTint"),1,quad.rgba);
        glDrawArrays(GL_TRIANGLES,0,6);
    }
    return glSucceeded("drawing the hand dot",error);
}
void Runtime::resetScreenAnchor() { if (m_impl) m_impl->screenAnchorValid=false; }

// Virtual screen pose for full-screen 2D (see Impl::screenAnchor). The screen stays put in the world
// while the gaze is within ScreenFollowYaw / ScreenFollowPitch of its centre (seen from the head), so
// you can look over it and around it; past that, or when the head has moved well away from its
// distance, it glides back in front (time-based easing), until it is nearly centred again. It always
// faces the head, upright (no roll), tilted up or down to at most ScreenMaxPitch. First use (or use
// after a pause) puts it straight in front.
XrPosef Runtime::anchoredScreen(XrPosef const &head)
{
    constexpr float Degree=3.14159265f/180.f;
    constexpr float ScreenFollowYaw=25.f*Degree, ScreenFollowPitch=20.f*Degree, ScreenSettled=1.5f*Degree,
                    ScreenMaxPitch=50.f*Degree, ScreenFollowRate=2.2f, ScreenDistanceSlack=.3f;
    auto &impl=*m_impl;
    float headMatrix[16]; poseMatrix(head,headMatrix);
    float const fx=-headMatrix[8], fy=-headMatrix[9], fz=-headMatrix[10];
    float const flat=std::sqrt(fx*fx+fz*fz);
    float const gazeYaw=flat>1e-3f ? std::atan2(-fx,-fz) : 0.f;
    float const gazePitch=std::max(-ScreenMaxPitch,std::min(ScreenMaxPitch,std::atan2(fy,std::max(flat,1e-4f))));
    auto const now=std::chrono::steady_clock::now();
    float dt=std::chrono::duration<float>(now-impl.screenAnchorUsed).count();
    bool const recentre=!impl.screenAnchorValid || dt>.75f;
    dt=std::max(0.f,std::min(dt,.1f));
    float yaw=gazeYaw, pitch=gazePitch, distance=PanelDistance;
    if (!recentre)
    {
        float const vx=impl.screenAnchor.position.x-head.position.x, vy=impl.screenAnchor.position.y-head.position.y,
                    vz=impl.screenAnchor.position.z-head.position.z;
        float const vflat=std::sqrt(vx*vx+vz*vz);
        distance=std::sqrt(vx*vx+vy*vy+vz*vz);
        yaw=vflat>1e-3f ? std::atan2(-vx,-vz) : gazeYaw;
        pitch=std::atan2(vy,std::max(vflat,1e-4f));
        float dyaw=gazeYaw-yaw;
        while (dyaw>3.14159265f) dyaw-=2*3.14159265f;
        while (dyaw<-3.14159265f) dyaw+=2*3.14159265f;
        float const dpitch=gazePitch-pitch, ddistance=PanelDistance-distance;
        if (std::fabs(dyaw)>ScreenFollowYaw || std::fabs(dpitch)>ScreenFollowPitch || std::fabs(ddistance)>ScreenDistanceSlack)
            impl.screenFollowing=true;
        if (impl.screenFollowing)
        {
            float const step=1.f-std::exp(-ScreenFollowRate*dt);
            yaw+=dyaw*step; pitch+=dpitch*step; distance+=ddistance*step;
        }
    }
    bool const moved=recentre || impl.screenFollowing;
    if (impl.screenFollowing && std::fabs(gazeYaw-yaw)<ScreenSettled && std::fabs(gazePitch-pitch)<ScreenSettled
        && std::fabs(PanelDistance-distance)<.05f)
        impl.screenFollowing=false;
    if (recentre) impl.screenFollowing=false;
    if (moved)
    {
        float const c=std::cos(pitch);
        impl.screenAnchor.position={head.position.x-std::sin(yaw)*c*distance,head.position.y+std::sin(pitch)*distance,
                                    head.position.z-std::cos(yaw)*c*distance};
    }
    // Face the head: yaw about +Y, then pitch about the panel's own +X (no roll).
    float const sy=std::sin(yaw*.5f), cy=std::cos(yaw*.5f), sp=std::sin(pitch*.5f), cp=std::cos(pitch*.5f);
    impl.screenAnchor.orientation={cy*sp,sy*cp,-sy*sp,cy*cp};
    impl.screenAnchorValid=true;
    impl.screenAnchorUsed=now;
    static int const logPanel=[] { char const *v=std::getenv("EDUKE32_XR_TEST_PANEL"); return v && *v=='1'; }();
    if (logPanel && now-impl.screenLogged>std::chrono::milliseconds(400))
    {
        impl.screenLogged=now;
        std::fprintf(stderr,"OpenXR screen: yaw=%.1f pitch=%.1f distance=%.2f gaze=%.1f,%.1f following=%d%s.\n",yaw/Degree,
                     pitch/Degree,distance,gazeYaw/Degree,gazePitch/Degree,int(impl.screenFollowing),recentre ? " placed" : "");
    }
    return impl.screenAnchor;
}

bool Runtime::presentNativeFrame(uint32_t width, uint32_t height, std::string &error, char const *capturePrefix, bool held)
{
    // The swapchain image is read or drawn: blend a pending foveated world into it first.
    if (m_impl && (m_impl->foveationPending || m_impl->foveateNow) && !m_impl->resolveFoveation(error)) return false;
    error.clear();
    if (!m_impl || !m_impl->frameBegun || !m_impl->imageReady || m_impl->menuActive)
    { error="native frame presentation requires a ready OpenXR frame"; return false; }
    XrSpaceLocation head { XR_TYPE_SPACE_LOCATION };
    XrResult result=xrLocateSpace(m_impl->viewSpace,m_impl->space,m_impl->frameState.predictedDisplayTime,&head);
    bool const located=XR_SUCCEEDED(result) && (head.locationFlags & (XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT))
        == (XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT);
    GLState state; state.save();
    bool good;
    if (held)
    {
        good=m_impl->menuFbo && m_impl->menuWidth==width && m_impl->menuHeight==height;
        if (!good) error="no flat screen to show again";
    }
    else good=m_impl->ensureMenuCapture(width,height,error);
    if (good && !held)
    {
        // The flat frame was drawn into the native back buffer: copy it into the UI texture.
        glBindFramebuffer(GL_READ_FRAMEBUFFER,state.drawFbo);
        glReadBuffer(state.drawFbo ? GL_COLOR_ATTACHMENT0 : GL_BACK);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,m_impl->menuFbo);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        glDisable(GL_SCISSOR_TEST);
        glBlitFramebuffer(0,0,int(width),int(height),0,0,int(width),int(height),GL_COLOR_BUFFER_BIT,GL_NEAREST);
        good=glSucceeded("copying the native frame",error);
    }
    state.restore();
    m_impl->menuOverlay=false;   // opaque: black around the screen
    if (good && located)
        good=drawMenuCapture(anchoredScreen(head.pose),PanelHalfWidth,PanelHalfWidth*float(height)/width,error,nullptr,nullptr,true);
    if (good && located && capturePrefix) good=captureFrame(capturePrefix,false,error,false);
    std::string finishError;
    bool const submitted=finishFrame(good && located,finishError);
    if (good && !submitted) error=finishError;
    return good && submitted;
}

bool Runtime::completeMenuPresentation(std::string &error, char const *capturePrefix)
{
    // The swapchain image is read or drawn: blend a pending foveated world into it first.
    if (m_impl && (m_impl->foveationPending || m_impl->foveateNow) && !m_impl->resolveFoveation(error)) return false;
    error.clear();
    if (!m_impl || !m_impl->menuActive)
    {
        error = "no menu presentation is active";
        return false;
    }
    if (!m_impl->menuArmed)
        return cancelMenuPresentation(error, true);

    XrSpaceLocation head { XR_TYPE_SPACE_LOCATION };
    XrResult result = xrLocateSpace(m_impl->viewSpace, m_impl->space, m_impl->frameState.predictedDisplayTime, &head);
    if (XR_FAILED(result))
    {
        error=xrError(m_impl->instance,result,"xrLocateSpace view");
        std::string cleanup;
        cancelMenuPresentation(cleanup,true);
        return false;
    }
    static bool injectedPoseLoss;
    if (auto test=std::getenv("EDUKE32_XR_TEST_MENU_POSE"))
        if (!injectedPoseLoss && !std::strcmp(test,"1"))
        {
            injectedPoseLoss=true;
            head.locationFlags=0;
            std::fprintf(stderr,"OpenXR menu pose test: injected temporary invalidity.\n");
        }
    if ((head.locationFlags & (XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT))
        != (XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT))
        return cancelMenuPresentation(error,true);

    // Residual HUD and script overlays share the menu's world-space anchor.
    auto const panel=anchoredScreen(head.pose);
    bool rendered=drawMenuCapture(panel,PanelHalfWidth,PanelHalfWidth*float(m_impl->menuHeight)/m_impl->menuWidth,error,nullptr,nullptr,true);
    if (!rendered)
    {
        std::string cleanup;
        cancelMenuPresentation(cleanup, true);
        return false;
    }

    bool captureOk = true;
    if (capturePrefix)
    {
        std::string path = std::string(capturePrefix) + "-ui.ppm";
        std::string const alphaPath=std::string(capturePrefix)+"-coverage.pgm";
        captureOk = writeTexturePpm(m_impl->menuColor, m_impl->menuWidth, m_impl->menuHeight, path.c_str(), error,
                                    m_impl->menuOverlay ? alphaPath.c_str() : nullptr);
        if (captureOk)
            captureOk = captureFrame(capturePrefix, false, error, m_impl->menuOverlay);
    }
    std::string mirrorError;
    bool mirrored = m_impl->mirrorMenuToNative(mirrorError);
    if (capturePrefix && captureOk && mirrored)
    {
        std::string path=std::string(capturePrefix)+"-desktop.ppm";
        captureOk=captureFramebuffer(path.c_str(),m_impl->menuWidth,m_impl->menuHeight,error);
    }
    m_impl->clearMenuPresentation();
    std::string finishError;
    bool submitted = finishFrame(mirrored, finishError);
    if (!captureOk || !mirrored || !submitted)
    {
        if (error.empty())
            error = !mirrored ? mirrorError : finishError;
        return false;
    }
    return true;
}

bool Runtime::captureFrame(char const *outputPrefix, bool requireDistinct, std::string &error, bool captureDepth)
{
    // The swapchain image is read or drawn: blend a pending foveated world into it first.
    if (m_impl && (m_impl->foveationPending || m_impl->foveateNow) && !m_impl->resolveFoveation(error)) return false;
    if (!m_impl->frameBegun || !m_impl->imageReady)
    {
        error = "cannot capture without a ready OpenXR frame";
        return false;
    }
    GLState state;
    state.save();
    uint32_t imageIndex = m_impl->imageIndex;
    bool     pixelsOk   = true;
    {
        std::array<uint64_t, kViewCount> hashes {};
        std::vector<unsigned char>       pixels(size_t(m_impl->width) * m_impl->height * 4);
        GLuint                           read = 0;
        glGenFramebuffers(1, &read);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, read);
        glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glPixelStorei(GL_PACK_ROW_LENGTH, 0);
        glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
        glPixelStorei(GL_PACK_SKIP_ROWS, 0);
        for (uint32_t layer = 0; layer < kViewCount; ++layer)
        {
            glFramebufferTextureLayer(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, m_impl->targetImage(), 0, layer);
            if (captureDepth)
                glFramebufferTextureLayer(GL_READ_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,m_impl->depth,0,layer);
            glReadBuffer(GL_COLOR_ATTACHMENT0);
            if (glCheckFramebufferStatus(GL_READ_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE || !glSucceeded("setting up diagnostic readback", error))
            {
                pixelsOk = false;
                break;
            }
            glReadPixels(0, 0, m_impl->width, m_impl->height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
            if (!glSucceeded("reading diagnostic layer", error))
            {
                pixelsOk = false;
                break;
            }
            bool nonBackground = false;
            for (size_t i = 0; i < pixels.size(); i += 4)
                if (pixels[i] > 20 || pixels[i + 1] > 25 || pixels[i + 2] > 45)
                {
                    nonBackground = true;
                    break;
                }
            hashes[layer] = hashPixels(pixels);
            if (outputPrefix)
            {
                std::string path = std::string(outputPrefix) + (layer ? "-right.ppm" : "-left.ppm");
                if (!writePpm(path.c_str(), pixels, m_impl->width, m_impl->height))
                {
                    error    = "could not write diagnostic PPM";
                    pixelsOk = false;
                    break;
                }
                if (captureDepth)
                {
                    std::string depthPath=std::string(outputPrefix)+(layer ? "-right-depth.bin" : "-left-depth.bin");
                    if (!writeDepthReadback(depthPath.c_str(),m_impl->width,m_impl->height,error))
                    {
                        pixelsOk=false;
                        break;
                    }
                }
            }
            if (requireDistinct && !nonBackground)
            {
                error    = "diagnostic layer contains only its background";
                pixelsOk = false;
                break;
            }
        }
        if (pixelsOk && requireDistinct && hashes[0] == hashes[1])
        {
            error    = "diagnostic layers are identical";
            pixelsOk = false;
        }
        glDeleteFramebuffers(1, &read);
        if (!glSucceeded("cleaning up diagnostic readback", error))
            pixelsOk = false;
    }
    state.restore();
    return pixelsOk;
}

bool Runtime::mirrorEye(uint32_t eye, std::string &error)
{
    // The swapchain image is read or drawn: blend a pending foveated world into it first.
    if (m_impl && (m_impl->foveationPending || m_impl->foveateNow) && !m_impl->resolveFoveation(error)) return false;
    if (!bindEye(eye, error))
        return false;
    // FBOs and scissor are restored exactly; no engine-cached state is changed.
    GLboolean const scissor = glIsEnabled(GL_SCISSOR_TEST);
    glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, m_impl->fbo);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, m_impl->previousDrawFbo);
    glBlitFramebuffer(0, 0, m_impl->width, m_impl->height, 0, 0,
                      m_impl->width, m_impl->height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    if (scissor)
        glEnable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, m_impl->previousReadFbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, m_impl->previousDrawFbo);
    return glSucceeded("mirroring OpenXR eye", error);
}

bool Runtime::finishFrame(bool submit, std::string &error)
{
    if (m_impl->foveationPending || m_impl->foveateNow)
    {
        std::string why;
        if (submit && m_impl->imageReady && !m_impl->menuActive)
        {
            if (!m_impl->resolveFoveation(why))
            {
                std::fprintf(stderr, "OpenXR foveated rendering disabled: %s.\n", why.c_str());
                m_impl->foveationFailed();
            }
        }
        else
        {
            m_impl->foveateNow = m_impl->foveationPending = false;
            m_impl->endMask();
            m_impl->restoreGameViewport();
        }
    }
    if (m_impl->menuActive)
    {
        // An early caller must not retain the private target or submit an
        // incomplete logical presentation frame.
        m_impl->restoreMenuTarget();
        m_impl->clearMenuPresentation();
        submit = false;
    }
    if (!m_impl->frameBegun)
    {
        error = "no OpenXR frame is open";
        return false;
    }
    if (m_impl->imageAcquired && !m_impl->imageReady)
    {
        error = "acquired OpenXR image never became ready; runtime shutdown is required";
        return false;
    }
    if (m_impl->imageReady && submit && m_impl->ssColor)
    {
        // Supersampling: filter the rendered eyes down into the acquired swapchain image.
        GLboolean const scissor = glIsEnabled(GL_SCISSOR_TEST), srgb = glIsEnabled(GL_FRAMEBUFFER_SRGB);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_FRAMEBUFFER_SRGB);
        for (uint32_t eye = 0; eye < kViewCount; ++eye)
        {
            glBindFramebuffer(GL_READ_FRAMEBUFFER, m_impl->ssReadFbo);
            glFramebufferTextureLayer(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, m_impl->ssColor, 0, eye);
            glReadBuffer(GL_COLOR_ATTACHMENT0);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, m_impl->ssDrawFbo);
            glFramebufferTextureLayer(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, m_impl->colorImages[m_impl->imageIndex].image, 0, eye);
            glDrawBuffer(GL_COLOR_ATTACHMENT0);
            glBlitFramebuffer(0, 0, m_impl->width, m_impl->height, 0, 0, m_impl->swapWidth, m_impl->swapHeight, GL_COLOR_BUFFER_BIT, GL_LINEAR);
        }
        if (scissor) glEnable(GL_SCISSOR_TEST);
        if (srgb) glEnable(GL_FRAMEBUFFER_SRGB);
    }
    if (m_impl->imageReady)
    {
        // Rendering belongs to the caller.  Preserve its engine GL state cache:
        // only the framebuffer bindings owned by this adapter are restored.
        glBindFramebuffer(GL_READ_FRAMEBUFFER, m_impl->previousReadFbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, m_impl->previousDrawFbo);
        if (m_impl->gpuActive) { glEndQuery(GL_TIME_ELAPSED); m_impl->gpuActive = false; }
        m_impl->perf.renderMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - m_impl->renderStart).count();
        ++m_impl->perf.frames;
        XrSwapchainImageReleaseInfo release { XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO };
        XrResult                    result = xrReleaseSwapchainImage(m_impl->color, &release);
        if (XR_FAILED(result))
        {
            error = xrError(m_impl->instance, result, "xrReleaseSwapchainImage");
            return false;
        }
        m_impl->imageReady = m_impl->imageAcquired = false;
    }
    else if (submit)
    {
        error = "cannot submit without rendering a ready OpenXR image";
        return false;
    }
    if (!submit)
    {
        XrFrameEndInfo end { XR_TYPE_FRAME_END_INFO };
        end.displayTime          = m_impl->frameState.predictedDisplayTime;
        end.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
        XrResult result          = xrEndFrame(m_impl->session, &end);
        m_impl->frameBegun       = false;
        if (XR_FAILED(result))
        {
            error = xrError(m_impl->instance, result, "xrEndFrame");
            return false;
        }
        return true;
    }
    XrResult                                                 result;
    std::array<XrCompositionLayerProjectionView, kViewCount> layerViews {};
    for (uint32_t i = 0; i < kViewCount; ++i)
    {
        layerViews[i].type                      = XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW;
        layerViews[i].pose                      = m_impl->views[i].pose;
        layerViews[i].fov                       = m_impl->views[i].fov;
        layerViews[i].subImage.swapchain        = m_impl->color;
        layerViews[i].subImage.imageRect.extent = { int32_t(m_impl->swapWidth), int32_t(m_impl->swapHeight) };
        layerViews[i].subImage.imageArrayIndex  = i;
    }
    XrCompositionLayerProjection projection { XR_TYPE_COMPOSITION_LAYER_PROJECTION };
    projection.space                             = m_impl->space;
    projection.viewCount                         = kViewCount;
    projection.views                             = layerViews.data();
    XrCompositionLayerBaseHeader const *layers[] = { reinterpret_cast<XrCompositionLayerBaseHeader const *>(&projection) };
    XrFrameEndInfo                      end { XR_TYPE_FRAME_END_INFO };
    end.displayTime          = m_impl->frameState.predictedDisplayTime;
    end.environmentBlendMode = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
    end.layerCount           = 1;
    end.layers               = layers;
    result                   = xrEndFrame(m_impl->session, &end);
    if (XR_FAILED(result))
    {
        error = xrError(m_impl->instance, result, "xrEndFrame");
        return false;
    }
    m_impl->frameBegun = false;
    m_impl->submittedSerial=m_impl->frameSerial;
    ++m_impl->submitted;
    return true;
}

bool Runtime::vibrate(uint32_t hand, float amplitude, float seconds)
{
    if (hand >= m_impl->handPaths.size() || m_impl->hapticAction == XR_NULL_HANDLE || !m_impl->running
        || m_impl->sessionState != XR_SESSION_STATE_FOCUSED)
        return false;
    XrHapticVibration vibration { XR_TYPE_HAPTIC_VIBRATION };
    vibration.amplitude = std::max(0.f, std::min(amplitude, 1.f));
    vibration.duration  = XrDuration(std::max(0.f, seconds) * 1e9f);
    vibration.frequency = XR_FREQUENCY_UNSPECIFIED;
    XrHapticActionInfo info { XR_TYPE_HAPTIC_ACTION_INFO };
    info.action        = m_impl->hapticAction;
    info.subactionPath = m_impl->handPaths[hand];
    return XR_SUCCEEDED(xrApplyHapticFeedback(m_impl->session, &info, reinterpret_cast<XrHapticBaseHeader const *>(&vibration)));
}

bool Runtime::readInput(ActionInput &out, XrTime const atTime, std::string &error)
{
    out = {};
    error.clear();
    if (!m_impl || !m_impl->running)
        return true;
    if (m_impl->sessionState != XR_SESSION_STATE_FOCUSED)
    {
        // VISIBLE (SteamVR's dashboard or a system UI has input focus): no controller input, but
        // the head is still tracked and the app must keep rendering. Without the head pose the
        // game never set its reference and showed only the flat fallback screen (seen on the
        // Steam Frame, where an app launched outside Steam can stay unfocused).
        if (atTime && m_impl->sessionState == XR_SESSION_STATE_VISIBLE && m_impl->ensureViewSpace(error))
        {
            XrSpaceLocation head {XR_TYPE_SPACE_LOCATION};
            if (XR_SUCCEEDED(xrLocateSpace(m_impl->viewSpace,m_impl->space,atTime,&head))
                && (head.locationFlags & (XR_SPACE_LOCATION_ORIENTATION_VALID_BIT | XR_SPACE_LOCATION_POSITION_VALID_BIT))
                    == (XR_SPACE_LOCATION_ORIENTATION_VALID_BIT | XR_SPACE_LOCATION_POSITION_VALID_BIT))
            {
                out.headValid=true;
                out.headPose=head.pose;
            }
        }
        error.clear();
        return true;
    }
    if (m_impl->actionSet == XR_NULL_HANDLE)
    {
        error = "OpenXR input action set is unavailable";
        return false;
    }
    XrActiveActionSet activeSet {};
    activeSet.actionSet = m_impl->actionSet;
    XrActionsSyncInfo sync { XR_TYPE_ACTIONS_SYNC_INFO };
    sync.countActiveActionSets = 1;
    sync.activeActionSets = &activeSet;
    XrResult result = xrSyncActions(m_impl->session, &sync);
    if (result == XR_SESSION_NOT_FOCUSED)
        return true;
    if (XR_FAILED(result))
    {
        error = xrError(m_impl->instance, result, "xrSyncActions");
        return false;
    }

    ActionInput sample {};
    sample.focused = true;
    if (atTime)
    {
        if (!m_impl->ensureViewSpace(error)) return false;
        XrSpaceLocation head {XR_TYPE_SPACE_LOCATION};
        result=xrLocateSpace(m_impl->viewSpace,m_impl->space,atTime,&head);
        if (XR_FAILED(result)) { error=xrError(m_impl->instance,result,"OpenXR head pose query"); return false; }
        sample.headValid=(head.locationFlags & (XR_SPACE_LOCATION_ORIENTATION_VALID_BIT | XR_SPACE_LOCATION_POSITION_VALID_BIT))
            == (XR_SPACE_LOCATION_ORIENTATION_VALID_BIT | XR_SPACE_LOCATION_POSITION_VALID_BIT);
        if (sample.headValid) sample.headPose=head.pose;
        if (sample.headValid && m_impl->ensureStageSpace())
        {
            XrSpaceLocation stage {XR_TYPE_SPACE_LOCATION};
            if (XR_SUCCEEDED(xrLocateSpace(m_impl->viewSpace,m_impl->stageSpace,atTime,&stage))
                && (stage.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT) && std::isfinite(stage.pose.position.y))
            {
                sample.eyeAboveFloor=stage.pose.position.y;
                sample.floorValid=true;
            }
        }
    }
    auto boolean = [&](XrAction action, XrPath hand, XrActionStateBoolean &state)
    {
        XrActionStateGetInfo info { XR_TYPE_ACTION_STATE_GET_INFO };
        info.action = action;
        info.subactionPath = hand;
        state = { XR_TYPE_ACTION_STATE_BOOLEAN };
        result = xrGetActionStateBoolean(m_impl->session, &info, &state);
        return XR_SUCCEEDED(result);
    };
    auto neutralIfUnfocused = [&]()
    {
        if (result == XR_SESSION_NOT_FOCUSED)
        {
            out = {};
            return true;
        }
        return false;
    };
    for (size_t hand = 0; hand < m_impl->handPaths.size(); ++hand)
    {
        HandInput &target = sample.hands[hand];
        for (size_t button = 0; button < m_impl->buttonActions.size(); ++button)
        {
            XrActionStateBoolean state { XR_TYPE_ACTION_STATE_BOOLEAN };
            if (!boolean(m_impl->buttonActions[button], m_impl->handPaths[hand], state))
            {
                if (neutralIfUnfocused()) return true;
                error = xrError(m_impl->instance, result, "xrGetActionStateBoolean");
                return false;
            }
            uint32_t const bit = 1u << button;
            if (state.isActive)
            {
                target.activeButtons |= bit;
                if (state.currentState) target.buttons |= bit;
            }
        }
        if (m_impl->gripForceAction != XR_NULL_HANDLE)
        {
            XrActionStateGetInfo forceInfo { XR_TYPE_ACTION_STATE_GET_INFO };
            forceInfo.action = m_impl->gripForceAction;
            forceInfo.subactionPath = m_impl->handPaths[hand];
            XrActionStateFloat force { XR_TYPE_ACTION_STATE_FLOAT };
            bool &down = m_impl->gripForceDown[hand];
            uint32_t const gripBit = 1u << 1;   // buttonActions[1] is grip
            if (XR_SUCCEEDED(xrGetActionStateFloat(m_impl->session, &forceInfo, &force)) && force.isActive)
            {
                down = force.currentState >= (down ? .05f : .15f);
                target.activeButtons |= gripBit;
                if (down) target.buttons |= gripBit;
                m_impl->gripValueDown[hand] = false;
            }
            else
            {
                down = false;
                // No force from this runtime: the curl, but only a full close (on at 95%, off below 80%).
                XrActionStateGetInfo curlInfo { XR_TYPE_ACTION_STATE_GET_INFO };
                curlInfo.action = m_impl->gripValueAction;
                curlInfo.subactionPath = m_impl->handPaths[hand];
                XrActionStateFloat curl { XR_TYPE_ACTION_STATE_FLOAT };
                bool &curlDown = m_impl->gripValueDown[hand];
                if (m_impl->gripValueAction != XR_NULL_HANDLE && XR_SUCCEEDED(xrGetActionStateFloat(m_impl->session, &curlInfo, &curl)) && curl.isActive)
                {
                    curlDown = curl.currentState >= (curlDown ? .8f : .95f);
                    target.activeButtons |= gripBit;
                    if (curlDown) target.buttons |= gripBit;
                }
                else
                    curlDown = false;
            }
        }
        XrActionStateGetInfo stickInfo { XR_TYPE_ACTION_STATE_GET_INFO };
        stickInfo.action = m_impl->stickAction;
        stickInfo.subactionPath = m_impl->handPaths[hand];
        XrActionStateVector2f stick { XR_TYPE_ACTION_STATE_VECTOR2F };
        result = xrGetActionStateVector2f(m_impl->session, &stickInfo, &stick);
        if (XR_FAILED(result))
        {
            if (neutralIfUnfocused()) return true;
            error = xrError(m_impl->instance, result, "xrGetActionStateVector2f");
            return false;
        }
        if (stick.isActive)
        {
            target.stickActive = true;
            target.stick = stick.currentState;
        }
        auto pose = [&](XrAction action, XrSpace actionSpace, XrPosef &value, bool &valid, XrVector3f *velocity = nullptr, bool *velocityValid = nullptr,
                        XrVector3f *angular = nullptr, bool *angularValid = nullptr)
        {
            XrActionStateGetInfo info { XR_TYPE_ACTION_STATE_GET_INFO };
            info.action = action;
            info.subactionPath = m_impl->handPaths[hand];
            XrActionStatePose state { XR_TYPE_ACTION_STATE_POSE };
            result = xrGetActionStatePose(m_impl->session, &info, &state);
            if (XR_FAILED(result)) return false;
            if (!state.isActive || !atTime) return true;
            XrSpaceVelocity motion { XR_TYPE_SPACE_VELOCITY };
            XrSpaceLocation location { XR_TYPE_SPACE_LOCATION };
            if (velocity) location.next = &motion;
            result = xrLocateSpace(actionSpace, m_impl->space, atTime, &location);
            if (XR_FAILED(result)) return false;
            if ((location.locationFlags & (XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT))
                == (XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT))
            {
                value = location.pose;
                valid = true;
                if (velocity && (motion.velocityFlags & XR_SPACE_VELOCITY_LINEAR_VALID_BIT))
                {
                    *velocity = motion.linearVelocity;
                    *velocityValid = true;
                }
                if (angular && (motion.velocityFlags & XR_SPACE_VELOCITY_ANGULAR_VALID_BIT))
                {
                    *angular = motion.angularVelocity;
                    *angularValid = true;
                }
            }
            return true;
        };
        if (!pose(m_impl->gripPoseAction, m_impl->gripSpaces[hand], target.gripPose, target.gripValid,
                  &target.gripVelocity, &target.gripVelocityValid, &target.gripAngularVelocity, &target.gripAngularVelocityValid))
        {
            if (neutralIfUnfocused()) return true;
            error = xrError(m_impl->instance, result, "OpenXR grip pose query");
            return false;
        }
        if (!pose(m_impl->aimPoseAction, m_impl->aimSpaces[hand], target.aimPose, target.aimValid))
        {
            if (neutralIfUnfocused()) return true;
            error = xrError(m_impl->instance, result, "OpenXR aim pose query");
            return false;
        }
        // Finger tracking is best-effort: a failed locate just leaves the
        // hand on its controller-driven pose.
        if (atTime && m_impl->handTrackers[hand] != XR_NULL_HANDLE && m_impl->locateHandJoints)
        {
            XrHandJointLocationEXT joints[HandInput::JointCount];
            XrHandJointLocationsEXT locations { XR_TYPE_HAND_JOINT_LOCATIONS_EXT };
            locations.jointCount     = HandInput::JointCount;
            locations.jointLocations = joints;
            XrHandJointsLocateInfoEXT locate { XR_TYPE_HAND_JOINTS_LOCATE_INFO_EXT };
            locate.baseSpace = m_impl->space;
            locate.time      = atTime;
            if (XR_SUCCEEDED(m_impl->locateHandJoints(m_impl->handTrackers[hand], &locate, &locations)) && locations.isActive)
            {
                XrSpaceLocationFlags const needed = XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
                bool valid = true;
                for (uint32_t joint = 0; joint < HandInput::JointCount; ++joint)
                {
                    valid = valid && (joints[joint].locationFlags & needed) == needed;
                    target.joints[joint]     = joints[joint].pose;
                    target.jointRadii[joint] = joints[joint].radius;
                }
                target.jointsValid = valid;
            }
        }
    }
    out = sample;
    return true;
}

Runtime::TickResult Runtime::diagnosticFrame(bool verifyPixels, char const *outputPrefix, std::string &error)
{
    Frame       frame;
    FrameResult result = beginFrame(frame, error);
    if (result == FrameResult::Idle)
        return TickResult::Idle;
    if (result == FrameResult::Exit)
        return TickResult::Exit;
    if (result != FrameResult::Ready)
        return TickResult::Error;
    GLState state;
    state.save();
    while (glGetError() != GL_NO_ERROR) { }
    if (!bindMultiview(error))
    {
        state.restore();
        finishFrame(false, error);
        return TickResult::Error;
    }
    glViewport(0, 0, m_impl->width, m_impl->height);
    glDisable(GL_SCISSOR_TEST);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_RASTERIZER_DISCARD);
    glDisable(GL_FRAMEBUFFER_SRGB);
    glDisable(GL_DITHER);
    glClearColor(.015f, .02f, .04f, 1);
    glClearDepth(1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    float matrices[kViewCount][16];
    for (uint32_t i = 0; i < kViewCount; ++i)
    {
        float p[16], v[16];
        projectionMatrix(m_impl->views[i].fov, p);
        viewMatrix(m_impl->views[i].pose, v);
        multiply(matrices[i], p, v);
    }
    glUseProgram(m_impl->program);
    glUniformMatrix4fv(glGetUniformLocation(m_impl->program, "uViewProj[0]"), kViewCount, GL_FALSE, &matrices[0][0]);
    glBindVertexArray(m_impl->vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    bool rendered = glSucceeded("drawing multiview diagnostic", error);
    if (rendered && verifyPixels)
        rendered = captureFrame(outputPrefix, true, error);
    state.restore();
    if (!rendered)
    {
        finishFrame(false, error);
        return TickResult::Error;
    }
    return finishFrame(true, error) ? TickResult::Submitted : TickResult::Error;
}

uint64_t Runtime::lastSubmittedSerial() const { return m_impl ? m_impl->submittedSerial : 0; }
void Runtime::enablePerf(bool on) { if (m_impl) m_impl->perf.enabled = on; }
PerfStats Runtime::takePerf()
{
    if (!m_impl) return {};
    PerfStats const taken = m_impl->perf;
    m_impl->perf = {};
    m_impl->perf.enabled = taken.enabled;
    return taken;
}

uint64_t Runtime::submittedFrames() const
{ return m_impl ? m_impl->submitted : 0; }

bool Runtime::sessionRunning() const { return m_impl->running; }
bool Runtime::exitRequested() const { return m_impl && m_impl->exitRequested; }

uint64_t Runtime::generation() const
{ return m_impl ? m_impl->actionGeneration : 0; }
}  // namespace eduke_xr
