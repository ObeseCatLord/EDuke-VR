/**************************************************************************************************
"POLYMOST" code originally written by Ken Silverman
Ken Silverman's official web site: http://www.advsys.net/ken

"POLYMOST2" changes Copyright (c) 2018, Alex Dawson
**************************************************************************************************/


#ifdef USE_OPENGL

#include "build.h"
#include "common.h"
#include "editor.h"
#include "engine_priv.h"
#include "kplib.h"
#include "mdsprite.h"
#include "polymost.h"
#include "polymost_color_correction.h"
#ifdef USE_OPENXR
#include "sdlayer.h"
#endif
#include <string>
#include "microprofile.h"
#include "tilepacker.h"
#include "colmatch.h"
#include "texcache.h"
#include "hash.h"

#ifdef USE_OPENXR
# include <vector>
# include <cmath>
#endif

#ifdef POLYMOST2
int32_t r_enablepolymost2 = 0;
#endif // POLYMOST2

#ifdef USE_GLEXT
int32_t r_vbocount = 64;
int32_t r_glowmapping = 1;
int32_t r_detailmapping = 1;
#endif

int32_t r_animsmoothing = 1;
int32_t r_downsize;
int32_t r_downsizevar = -1;
int32_t r_drawpolyVertsBufferLength = 30000;
int32_t r_flatsky = 1;
int32_t r_fullbrights = 1; // This variable, and 'shadeforfullbrightpass' control the drawing of fullbright tiles.  Also see 'fullbrightloadingpass'.
int32_t r_npotwallmode = 2;
int32_t r_parallaxskyclamping = 1;
int32_t r_parallaxskypanning = 1;
int32_t r_polygonmode;     // 0:GL_FILL,1:GL_LINE,2:GL_POINT //FUK
int32_t r_polymostDebug;
int32_t r_shadeinterpolate = 1;
#ifdef AMC_BUILD
int32_t r_skyzbufferhack = 1;
#else
int32_t r_skyzbufferhack;
#endif
int32_t r_useindexedcolortextures = 1;
int32_t r_usenewshading = 4;
int32_t r_usesamplerobjects = 1;
int32_t r_usetileshades = 1;
int32_t r_vertexarrays = 1;
int32_t r_yshearing;
int32_t r_persistentStreamBuffer = 1;

extern char textfont[2048], smalltextfont[2048];

int32_t rendmode=0;
int32_t usemodels=1;

typedef struct { float x, cy[2], fy[2]; int32_t tag; int16_t n, p, ctag, ftag; } vsptyp;
#define VSPMAX 2048 //<- careful!
static vsptyp vsp[VSPMAX];
static int32_t gtag, viewportNodeCount;
static float xbl, xbr, xbt, xbb;
int32_t domost_rejectcount;
#ifdef YAX_ENABLE
typedef struct { float x, cy[2]; int32_t tag; int16_t n, p, ctag; } yax_vsptyp;
static int numyaxbunchesallocated;
static yax_vsptyp *yax_vsp[YAX_MAXBUNCHES*2];
typedef struct { float x0, x1, cy[2], fy[2]; } yax_hole_t;
static yax_hole_t yax_holecf[2][VSPMAX];
static int32_t yax_holencf[2];
static int32_t yax_drawcf = -1;
#endif

static float dxb1[MAXWALLSB], dxb2[MAXWALLSB];

//POGOTODO: the SCISDIST could be set to 0 now to allow close objects to render properly,
//          but there's a nasty rendering bug that needs to be dug into when setting SCISDIST lower than 1
#ifdef USE_OPENXR
// Native near plane is 1 unit. Split full-pitch XR passes meet at the yaw
// plane, where that distance would leave a visible seam in nearby geometry.
static float polymost_scisdist = 1.f;
#define SCISDIST polymost_scisdist
#else
#define SCISDIST 1.f  //close plane clipping distance
#endif

#define SOFTROTMAT 0

float shadescale = 1.0f;
int32_t shadescale_unbounded = 0;

int32_t polymostcenterhoriz = 100;

static float gviewxrange;
static float ghoriz, ghoriz2;
static float ghorizcorrect;
double gxyaspect;
float gyxscale, ghalfx, grhalfxdown10, grhalfxdown10x, ghalfy;
float gcosang, gsinang, gcosang2, gsinang2;
float gchang, gshang, gctang, gstang, gvisibility;
float gtang = 0.f;
float gvrcorrection = 1.f;

static vec3d_t xtex, ytex, otex, xtex2, ytex2, otex2;

float fcosglobalang, fsinglobalang;
float fxdim, fydim, fydimen, fviewingrange;

float fsearchx, fsearchy, fsearchz;
int psectnum, pwallnum, pbottomwall, pisbottomwall, psearchstat, doeditorcheck = 0;

static int32_t drawpoly_srepeat = 0, drawpoly_trepeat = 0;
#define MAX_DRAWPOLY_VERTS 8
#define BUFFER_OFFSET(bytes) (GLintptr) ((GLubyte*) NULL + (bytes))
// these cvars are never used directly in rendering -- only when glinit() is called/renderer reset
// We do this because we don't want to accidentally overshoot our existing buffer's bounds
static bool persistentStreamBuffer = !!r_persistentStreamBuffer;
static int32_t drawpolyVertsBufferLength = r_drawpolyVertsBufferLength;
GLuint drawpolyVertsID = 0;
static GLint drawpolyVertsOffset = 0;
static GLint drawpolyVertsCnt = 0;
static int32_t drawpolyVertsSubBufferIndex = 0;
static GLsync drawpolyVertsSync[3] = { 0 };
static float defaultDrawpolyVertsArray[MAX_DRAWPOLY_VERTS*5];
static float* drawpolyVerts = defaultDrawpolyVertsArray;

struct glfiltermodes glfiltermodes[NUMGLFILTERMODES] = { { "GL_NEAREST",                GL_NEAREST,                GL_NEAREST },
                                                         { "GL_LINEAR",                 GL_LINEAR,                 GL_LINEAR  },
                                                         { "GL_NEAREST_MIPMAP_NEAREST", GL_NEAREST_MIPMAP_NEAREST, GL_NEAREST },
                                                         { "GL_LINEAR_MIPMAP_NEAREST",  GL_LINEAR_MIPMAP_NEAREST,  GL_LINEAR  },
                                                         { "GL_NEAREST_MIPMAP_LINEAR",  GL_NEAREST_MIPMAP_LINEAR,  GL_NEAREST },
                                                         { "GL_LINEAR_MIPMAP_LINEAR",   GL_LINEAR_MIPMAP_LINEAR,   GL_LINEAR  } };

int32_t glanisotropy = 16;
int32_t gltexfiltermode = TEXFILTER_OFF;
int32_t glhightilefiltermode = -1;
uint32_t polymost_xr2DDraws;

#ifdef EDUKE32_GLES
int32_t glusetexcompr = 2;
int32_t glusetexcache = 0, glusememcache = 0;
#else
int32_t glusetexcompr = 1;
int32_t glusetexcache = 2, glusememcache = 1;
static int32_t lastglpolygonmode = 0; //FUK
#endif

int polymost2d;

int32_t gltexmaxsize = 0;      // 0 means autodetection on first run
int32_t gltexmiplevel = 0;		// discards this many mipmap levels
int32_t glprojectionhacks = 2;
#ifdef USE_OPENXR
static struct
{
    float left, right, down, up;
    bool active;
    // Explicit view pitch for full-pitch XR views. gchang may be negative: a
    // pass behind the yaw plane is the same camera expressed with yaw+pi.
    bool pitchOverride;
    float pitchSin, pitchCos, viewportClip, nearClip;
} xrProjection;
#endif
static GLuint polymosttext = 0;
int32_t glrendmode = REND_POLYMOST;


// used for fogcalc
static float fogresult, fogresult2;
coltypef fogcol, fogtable[MAXPALOOKUPS];

static GLuint quadVertsID = 0;
#ifdef POLYMOST2
static GLuint polymost2BasicShaderProgramID = 0;
static GLint texSamplerLoc = -1;
static GLint fullBrightSamplerLoc = -1;
static GLint projMatrixLoc = -1;
static GLint mvMatrixLoc = -1;
static GLint texOffsetLoc = -1;
static GLint texScaleLoc = -1;
static GLint tintLoc = -1;
static GLint alphaLoc = -1;
static GLint fogRangeLoc = -1;
static GLint fogColorLoc = -1;
#endif // POLYMOST2

#define PALSWAP_TEXTURE_SIZE 2048
static GLuint tilesheetTexIDs[MAXTILESHEETS];
static GLint tilesheetSize = 0;
static float tilesheetSizeRecip;
static vec2f_t tilesheetHalfTexelSize = { 0.f, 0.f };
static int32_t lastbasepal = -1;
static GLuint paletteTextureIDs[MAXBASEPALS];
static GLuint palswapTextureID = 0;
extern char const *polymost1Frag;

static char const *polymost1FragmentSource()
{
    static std::string const source=[] {
        std::string code(polymost1Frag);
        // Keep version/extension directives first. Both native variants and
        // multiview replay compile the same color-correction function.
        code.insert(code.find("void main()"),eduke_native_glsl::ColorCorrection);
        return code;
    }();
    return source.c_str();
}

extern char const *polymost1Vert;
#ifdef USE_OPENXR
extern char const *polymost1VertXR;
#endif
static GLuint polymost1CurrentShaderProgramID = 0;
static GLuint polymost1BasicShaderProgramID = 0;
static GLuint polymost1ExtendedShaderProgramID = 0;
static GLint polymost1TexSamplerLoc = -1;
static GLint polymost1PalSwapSamplerLoc = -1;
static GLint polymost1PaletteSamplerLoc = -1;
static GLint polymost1DetailSamplerLoc = -1;
static GLint polymost1GlowSamplerLoc = -1;
static GLint polymost1TexturePosSizeLoc = -1;
static vec4f_t polymost1TexturePosSize = { 0.f, 0.f, 1.f, 1.f };
static GLint polymost1HalfTexelSizeLoc = -1;
static vec2f_t polymost1HalfTexelSize = { 0.f, 0.f };
static GLint polymost1PalswapPosLoc = -1;
static vec2f_t polymost1PalswapPos = { 0.f, 0.f };
static GLint polymost1PalswapSizeLoc = -1;
static vec2f_t polymost1PalswapSize = { 0.f, 0.f };
static vec2f_t polymost1PalswapInnerSize = { 0.f, 0.f };
static GLint polymost1ClampLoc = -1;
static vec2f_t polymost1Clamp = { 0.f, 0.f };
static GLint polymost1ShadeLoc = -1;
static float polymost1Shade = 0.f;
static GLint polymost1NumShadesLoc = -1;
static vec2f_t polymost1NumShades = { 64.f, 1.f / 64.f };
static GLint polymost1VisFactorLoc = -1;
static float polymost1VisFactor = 128.f;
static GLint polymost1FogEnabledLoc = -1;
static float polymost1FogEnabled = 1.f;
static GLint polymost1UseColorOnlyLoc = -1;
static float polymost1UseColorOnly = 0.f;
static GLint polymost1UsePaletteLoc = -1;
static float polymost1UsePalette = 1.f;
static GLint polymost1UseDetailMappingLoc = -1;
static float polymost1UseDetailMapping = 0.f;
static GLint polymost1UseGlowMappingLoc = -1;
static float polymost1UseGlowMapping = 0.f;
static GLint polymost1NPOTEmulationLoc = -1;
static vec4f_t polymost1NPOTEmulation = { 0.f, 1.f, 0.f, 1.f };
static GLint polymost1RotMatrixLoc = -1;
static float polymost1RotMatrix[16] = { 1.f, 0.f, 0.f, 0.f,
                                        0.f, 1.f, 0.f, 0.f,
                                        0.f, 0.f, 1.f, 0.f,
                                        0.f, 0.f, 0.f, 1.f };
static GLint polymost1ShadeInterpolateLoc = -1;
static float polymost1ShadeInterpolate = 1.f;
static GLint polymost1ColorCorrectionLoc = -1;
vec4f_t g_glColorCorrection = { 1.f, 1.f, 1.f, 0.f };
#ifdef USE_OPENXR
// This follows the value actually sent to the native program.  The public
// setter takes an argument and intentionally does not update g_glColorCorrection.
static vec4f_t polymost1UploadedColorCorrection = { 1.f, 1.f, 1.f, 0.f };

// This is deliberately a transport for the already-resolved indexed ART
// path, not a second Polymost material implementation.  drawpoly continues
// to select textures, update uniforms, and run its usual cleanup; only its
// final fan submission is diverted while a collection is active.
static constexpr uint32_t XR_OPAQUE_MAX_PACKETS = 8192;
static constexpr uint32_t XR_OPAQUE_MAX_VERTICES = 262144;
static constexpr uint32_t XR_SKYBOX_COLOR = 3;

struct xr_opaque_vertex_t
{
    float x, y, z, u, v, eye;
};

struct xr_opaque_packet_t
{
    uint32_t first, count;
    GLuint texture, palswap, palette, sampler;
    vec4f_t texturePosSize, npot, color, correction;
    vec2f_t halfTexel, palswapPos, palswapSize, clamp, numShades;
    float shade, vis, fog, colorOnly, paletteEnabled, shadeInterpolate;
    uint32_t skyKind;  // 0 ordinary, 1 native flat-sky color, 2 sky-Z depth-only, 3 truecolor skybox
    uint32_t phase;
    bool voxel;
    // Borrow native immutable geometry only for this synchronous collection.
    // Include identity AND count in the shared-state comparison below texture.
    uintptr_t voxelGeometry;
    GLuint voxelVbo, voxelIbo;
    uint32_t voxelIndexCount;
    GLenum alphaFunc, blendSrc, blendDst;
    float alphaRef;
    bool depthWrite, colorWrite, translucent;
    bool cull;
    GLenum cullMode, frontFace;
    float fogStart, fogEnd;
    vec4f_t fogColor;
    float textureMatrix[16];
    uint32_t modelInstance, modelSurface;
    // Eye-dependent transforms excluded from material compatibility. For ART
    // modelview is identity and MVP equals the saved projection.
    float projection[16], rotation[16], modelview[16];
};

struct xr_opaque_transport_t
{
    bool pending = false;
    xr_opaque_packet_t packet{};
    std::vector<xr_opaque_vertex_t> fan;
};

struct xr_opaque_collection_t
{
    bool active = false;
    bool rejected = false;
    bool flatSky = false, skyDepthRecursion = false;
    uint32_t eye = 0;
    polymost_xr_collect_phase phase = POLYMOST_XR_OPAQUE;
    bool replaySubmitted = false;
    char const *injectedFault = nullptr;
    char const *reason = "not collected";
    float projection[2][16]{};
    bool projectionValid[2]{};
    struct ModelInstance { int32_t identity, model; uint32_t first, count; };
    std::vector<ModelInstance> modelInstances[2];
    bool modelInstanceActive=false;
    std::vector<xr_opaque_packet_t> packets[2];
    std::vector<xr_opaque_vertex_t> vertices[2];
    xr_opaque_transport_t transport;
    polymost_xr_collect_stats stats{};
    GLuint program = 0, vbo = 0;
};

static xr_opaque_collection_t xrOpaque;

static struct
{
    int eye=-1;
    uint64_t voxelVertices=0, fanVertices=0;
    unsigned voxelDraws=0, fanDraws=0;
} xrNativeMaskDemand;

void polymost_xrMeasureNativeMasks(int eye, uint32_t frame)
{
    static unsigned reports;
    if (eye<0)
    {
        if (xrNativeMaskDemand.eye>=0)
            LOG_F(INFO,"OpenXR native mask demand: frame=%u eye=%d voxelDraws=%u voxelVertices=%llu fanDraws=%u fanVertices=%llu.",
                  frame,xrNativeMaskDemand.eye,xrNativeMaskDemand.voxelDraws,
                  (unsigned long long)xrNativeMaskDemand.voxelVertices,xrNativeMaskDemand.fanDraws,
                  (unsigned long long)xrNativeMaskDemand.fanVertices);
        xrNativeMaskDemand.eye=-1;
        return;
    }
    static auto const diagnostics=Bgetenv("EDUKE32_XR_TEST_MASK_REJECTIONS");
    xrNativeMaskDemand={};
    if (diagnostics && !Bstrcmp(diagnostics,"1") && reports<6)
    { xrNativeMaskDemand.eye=eye; ++reports; }
}

static void polymost_xrRejectOpaque(char const *reason, bool const capacity = false)
{
    if (!xrOpaque.active || xrOpaque.rejected)
        return;

    xrOpaque.rejected = true;
    xrOpaque.reason = capacity ? "opaque collection capacity" : reason;
    xrOpaque.transport.pending = false;
    xrOpaque.transport.fan.clear();
}

static void polymost_xrTextureMutation()
{
    polymost_xrRejectOpaque("texture or palette mutation");
}

static bool polymost_xrCollectingMasks()
{
    return xrOpaque.active && xrOpaque.phase == POLYMOST_XR_MASKS;
}

bool polymost_xrCollectingModels() { return xrOpaque.active && xrOpaque.phase==POLYMOST_XR_MODELS; }
bool polymost_xrCollectingRooms() { return xrOpaque.active && !xrOpaque.rejected && xrOpaque.phase==POLYMOST_XR_OPAQUE; }

void polymost_xrSwitchCollectionPhase(polymost_xr_collect_phase const phase)
{
    if (!xrOpaque.active || xrOpaque.rejected) return;
    if ((phase!=POLYMOST_XR_OPAQUE && phase!=POLYMOST_XR_MASKS)
        || (xrOpaque.phase!=POLYMOST_XR_OPAQUE && xrOpaque.phase!=POLYMOST_XR_MASKS))
    { polymost_xrRejectOpaque("unsupported collection phase switch"); return; }
    if (xrOpaque.transport.pending) { polymost_xrRejectOpaque("collection phase switch inside a draw"); return; }
    if (phase!=POLYMOST_XR_OPAQUE && (editstatus || r_polygonmode))
    { polymost_xrRejectOpaque("unsupported mask editor or polygon mode"); return; }
    xrOpaque.phase=phase;
}
void polymost_xrRejectModel(char const *reason) { polymost_xrRejectOpaque(reason); }

void polymost_xrBeginModelInstance(int32_t instance, int32_t model, int32_t surfaces)
{
    if (!polymost_xrCollectingModels() || xrOpaque.rejected) return;
    unsigned const eye=xrOpaque.eye;
    auto &instances=xrOpaque.modelInstances[eye];
    if (xrOpaque.modelInstanceActive || instance<0 || model<0 || surfaces<=0
        || uint64_t(surfaces)+xrOpaque.packets[eye].size()>XR_OPAQUE_MAX_PACKETS)
    { polymost_xrRejectOpaque("invalid model instance boundary"); return; }
    for (auto const &prior:instances)
        if (prior.identity==instance)
        { polymost_xrRejectOpaque("duplicate model instance"); return; }
    if (eye==1)
    {
        auto const &left=xrOpaque.modelInstances[0];
        size_t const index=instances.size();
        if (index>=left.size() || left[index].identity!=instance || left[index].model!=model
            || left[index].count!=unsigned(surfaces) || left[index].first!=xrOpaque.packets[eye].size())
        { polymost_xrRejectOpaque("mismatched model instance traversal"); return; }
    }
    instances.push_back({instance,model,uint32_t(xrOpaque.packets[eye].size()),uint32_t(surfaces)});
    xrOpaque.modelInstanceActive=true;
}

void polymost_xrEndModelInstance()
{
    if (!polymost_xrCollectingModels()) return;
    if (!xrOpaque.rejected)
    {
        auto const &instances=xrOpaque.modelInstances[xrOpaque.eye];
        if (!xrOpaque.modelInstanceActive || instances.empty()
            || xrOpaque.packets[xrOpaque.eye].size()!=instances.back().first+instances.back().count)
            polymost_xrRejectOpaque("incomplete model instance");
    }
    xrOpaque.modelInstanceActive=false;
}

// Fault-injection test hooks: EDUKE32_XR_TEST_FAIL is set at launch, so a normal run never reads the
// environment again (these are asked per sprite and per packet, per eye, every frame).
static bool polymost_xrFaultTests()
{
    static bool const enabled = Bgetenv("EDUKE32_XR_TEST_FAIL") != nullptr;
    return enabled;
}

static bool polymost_xrMaskFaultArmed(char const * const name)
{
    if (!polymost_xrFaultTests())
        return false;
    char const * const armed = Bgetenv("EDUKE32_XR_TEST_MASK_ARMED");
    char const * const failure = Bgetenv("EDUKE32_XR_TEST_FAIL");
    return armed && !Bstrcmp(armed, "1") && failure && !Bstrcmp(failure, name);
}

static bool polymost_xrModelFaultArmed(char const *name)
{
    if (!polymost_xrFaultTests())
        return false;
    auto const armed=Bgetenv("EDUKE32_XR_TEST_MODELS_ARMED");
    auto const fault=Bgetenv("EDUKE32_XR_TEST_FAIL");
    return xrOpaque.phase==POLYMOST_XR_MODELS && armed && !Bstrcmp(armed,"1") && fault && !Bstrcmp(fault,name);
}

bool polymost_xrBeginCollection(polymost_xr_collect_phase const phase, uint32_t const eye)
{
    if (eye > 1 || phase > POLYMOST_XR_MODELS)
        return false;

    if (eye == 0)
    {
        xrOpaque.packets[0].clear();
        xrOpaque.packets[1].clear();
        xrOpaque.vertices[0].clear();
        xrOpaque.vertices[1].clear();
        xrOpaque.transport = {};
        xrOpaque.projectionValid[0] = xrOpaque.projectionValid[1] = false;
        xrOpaque.modelInstances[0].clear(); xrOpaque.modelInstances[1].clear();
        xrOpaque.modelInstanceActive=false;
        xrOpaque.stats = {};
        xrOpaque.rejected = false;
        xrOpaque.flatSky = xrOpaque.skyDepthRecursion = false;
        xrOpaque.phase = phase;
        xrOpaque.replaySubmitted = false;
        xrOpaque.injectedFault = nullptr;
        xrOpaque.reason = "collecting";
        xrOpaque.active = true;
        xrOpaque.eye = eye;
        GLenum priorError = GL_NO_ERROR;
        while (GLenum const error = glGetError()) priorError = error;
        if (priorError != GL_NO_ERROR)
            polymost_xrRejectOpaque("preexisting GL error before collection");
        if (phase != POLYMOST_XR_OPAQUE && (editstatus || r_polygonmode))
            polymost_xrRejectOpaque("unsupported mask editor or polygon mode");
    }
    else if (!xrOpaque.active)
    {
        xrOpaque.active = true;
        xrOpaque.rejected = true;
        xrOpaque.reason = "missing left collection";
    }
    else if (xrOpaque.phase != phase)
        polymost_xrRejectOpaque("collection phase changed between eyes");

    xrOpaque.active = true;
    xrOpaque.eye = eye;
    return !xrOpaque.rejected;
}

polymost_xr_collect_result polymost_xrEndCollection(uint32_t const eye)
{
    if (!xrOpaque.active || eye != xrOpaque.eye)
        return POLYMOST_XR_COLLECT_ERROR;
    if (xrOpaque.transport.pending)
        polymost_xrRejectOpaque("incomplete collection transport");
    if (xrOpaque.phase==POLYMOST_XR_MODELS
        && (xrOpaque.modelInstanceActive || xrOpaque.modelInstances[eye].empty()
            || (eye==1 && xrOpaque.modelInstances[0].size()!=xrOpaque.modelInstances[1].size())))
        polymost_xrRejectOpaque("incomplete model surface set");
    static bool injectedRight;
    if (xrOpaque.phase == POLYMOST_XR_MASKS && eye == 1 && !injectedRight && polymost_xrMaskFaultArmed("mask-collect-right"))
    {
        injectedRight = true;
        polymost_xrRejectOpaque("injected mask-collect-right");
        glBindBuffer(GL_TEXTURE_2D, 0);
    }
    static bool injectedModelRight;
    if (eye==1 && !injectedModelRight && polymost_xrModelFaultArmed("model-collect-right"))
    { injectedModelRight=true; polymost_xrRejectOpaque("injected model-collect-right"); }
    static bool injectedVoxelReference;
    if (xrOpaque.phase==POLYMOST_XR_MASKS && eye==1 && !injectedVoxelReference
        && polymost_xrMaskFaultArmed("mask-voxel-reference"))
        for (auto &packet:xrOpaque.packets[eye])
            if (packet.voxel)
            {
                packet.voxelVbo=0; injectedVoxelReference=true;
                LOG_F(INFO,"OpenXR voxel replay reference invalidated before validation.");
                break;
            }
    GLenum collectionError = GL_NO_ERROR;
    while (GLenum const error = glGetError()) collectionError = error;
    if (collectionError != GL_NO_ERROR)
        polymost_xrRejectOpaque("collection GL error");
    if (xrOpaque.rejected)
        return !Bstrcmp(xrOpaque.reason, "opaque collection capacity") ? POLYMOST_XR_COLLECT_CAPACITY : POLYMOST_XR_COLLECT_REJECTED;
    return POLYMOST_XR_COLLECT_OK;
}

void polymost_xrDiscardCollection()
{
    xrOpaque.active = false;
    xrOpaque.rejected = false;
    xrOpaque.flatSky = xrOpaque.skyDepthRecursion = false;
    xrOpaque.transport = {};
    xrOpaque.packets[0].clear();
    xrOpaque.packets[1].clear();
    xrOpaque.vertices[0].clear();
    xrOpaque.vertices[1].clear();
    xrOpaque.reason = "discarded";
}

polymost_xr_collect_stats polymost_xrCollectionStats()
{
    return xrOpaque.stats;
}

char const *polymost_xrCollectionReason()
{
    return xrOpaque.reason;
}

bool polymost_xrReplaySubmitted()
{
    return xrOpaque.replaySubmitted;
}
#endif

static inline float float_trans(uint32_t maskprops, uint8_t blend)
{
    switch (maskprops)
    {
    case DAMETH_TRANS1:
    case DAMETH_TRANS2:
        return glblend[blend].def[maskprops-2].alpha;
    default:
        return 1.0f;
    }
}

char ptempbuf[MAXWALLSB<<1];

uint8_t didwall[bitmap_size(MAXWALLS)];

#define MIN_CACHETIME_PRINT 10

// this was faster in MSVC but slower with GCC... currently unknown on ARM where both
// the FPU and possibly the optimization path in the compiler need improvement
#if 0
static inline int32_t __float_as_int(float f) { return *(int32_t *) &f; }
static inline float __int_as_float(int32_t d) { return *(float *) &d; }
static inline float Bfabsf(float f) { return __int_as_float(__float_as_int(f)&0x7fffffff); }
#else
#define Bfabsf fabsf
#endif

int32_t mdtims, omdtims;
uint8_t alphahackarray[MAXTILES];
int32_t drawingskybox = 0;
int32_t hicprecaching = 0;

hitdata_t polymost_hitdata;

#if 0
static inline int32_t gltexmayhavealpha(picnum32_t dapicnum, int32_t dapalnum)
{
    const int32_t j = (dapicnum&(GLTEXCACHEADSIZ-1));
    pthtyp *pth;

    for (pth=texcache.list[j]; pth; pth=pth->next)
        if (pth->picnum == dapicnum && pth->palnum == dapalnum)
            return ((pth->flags&PTH_HASALPHA) != 0);

    return 1;
}
#endif

void gltexinvalidate(picnum32_t dapicnum, int32_t dapalnum, int32_t dameth)
{
#ifdef USE_OPENXR
    polymost_xrTextureMutation();
#endif
    const int32_t pic = (dapicnum&(GLTEXCACHEADSIZ-1));

    for (pthtyp *pth=texcache.list[pic]; pth; pth=pth->next)
        if (pth->picnum == dapicnum && pth->palnum == dapalnum &&
            (pth->flags & PTH_CLAMPED) == TO_PTH_CLAMPED(dameth))
        {
            pth->flags |= PTH_INVALIDATED;
            if (pth->flags & PTH_HASFULLBRIGHT)
                pth->ofb->flags |= PTH_INVALIDATED;
        }
}

//Make all textures "dirty" so they reload, but not re-allocate
//This should be much faster than polymost_glreset()
//Use this for palette effects ... but not ones that change every frame!
void gltexinvalidatetype(int32_t type)
{
#ifdef USE_OPENXR
    polymost_xrTextureMutation();
#endif
    for (bssize_t j=0; j<=GLTEXCACHEADSIZ-1; j++)
    {
        for (pthtyp *pth=texcache.list[j]; pth; pth=pth->next)
        {
            if (type == INVALIDATE_ALL ||
                (type == INVALIDATE_ALL_NON_INDEXED && !(pth->flags & PTH_INDEXED)) ||
                (type == INVALIDATE_ART && pth->hicr == NULL) ||
                (type == INVALIDATE_ART_NON_INDEXED && pth->hicr == NULL && !(pth->flags & PTH_INDEXED)))
            {
                pth->flags |= PTH_INVALIDATED;
                if (pth->flags & PTH_HASFULLBRIGHT)
                    pth->ofb->flags |= PTH_INVALIDATED;
            }
        }
    }

    clearskins(type);

    DVLOG_F(LOG_DEBUG, "gltexinvalidateall()");
}

void bind_2d_texture(GLuint texture, int filter)
{
    UNREFERENCED_PARAMETER(texture);

    if (filter == -1)
        filter = gltexfiltermode;

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, glfiltermodes[filter].mag);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, glfiltermodes[filter].min);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, polymost_getanisotropy());
}

void gltexapplyprops(void)
{
    if (videoGetRenderMode() == REND_CLASSIC)
        return;

    buildgl_resetSamplerObjects();

    for (bssize_t i=0; i<=GLTEXCACHEADSIZ-1; i++)
    {
        for (pthtyp *pth=texcache.list[i]; pth; pth=pth->next)
        {
            if (pth->flags & PTH_INDEXED)
            {
                //POGO: indexed textures should not be filtered
                continue;
            }

            int32_t const filter = (pth->flags & PTH_FORCEFILTER) ? TEXFILTER_ON : -1;

            bind_2d_texture(pth->glpic, filter);

            if (pth->flags & PTH_HASFULLBRIGHT)
                bind_2d_texture(pth->ofb->glpic, filter);
        }
    }

    for (bssize_t i=0; i<nextmodelid; i++)
    {
        md2model_t *m = (md2model_t *)models[i];

        if (m->mdnum < 2)
            continue;

        for (bssize_t j = 0; j < m->numskins * HICTINT_MEMORY_COMBINATIONS; j++)
        {
            if (!m->texid[j])
                continue;
            bind_2d_texture(m->texid[j], -1);
        }

        for (mdskinmap_t *sk = m->skinmap; sk; sk = sk->next)
            for (bssize_t j = 0; j < HICTINT_MEMORY_COMBINATIONS; j++)
            {
                if (!sk->texid[j])
                    continue;
                bind_2d_texture(sk->texid[j], (sk->flags & HICR_FORCEFILTER) ? TEXFILTER_ON : -1);
            }
    }

    buildgl_bindTexture(GL_TEXTURE_2D, polymosttext);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
}

//--------------------------------------------------------------------------------------------------

//Use this for both initialization and uninitialization of OpenGL.
static int32_t gltexcacnum = -1;

//in-place multiply m0=m0*m1
float* multiplyMatrix4f(float m0[4*4], const float m1[4*4])
{
    float mR[4*4];

#define multMatrix4RowCol(r, c) mR[r*4+c] = m0[r*4]*m1[c] + m0[r*4+1]*m1[c+4] + m0[r*4+2]*m1[c+8] + m0[r*4+3]*m1[c+12]

    multMatrix4RowCol(0, 0);
    multMatrix4RowCol(0, 1);
    multMatrix4RowCol(0, 2);
    multMatrix4RowCol(0, 3);

    multMatrix4RowCol(1, 0);
    multMatrix4RowCol(1, 1);
    multMatrix4RowCol(1, 2);
    multMatrix4RowCol(1, 3);

    multMatrix4RowCol(2, 0);
    multMatrix4RowCol(2, 1);
    multMatrix4RowCol(2, 2);
    multMatrix4RowCol(2, 3);

    multMatrix4RowCol(3, 0);
    multMatrix4RowCol(3, 1);
    multMatrix4RowCol(3, 2);
    multMatrix4RowCol(3, 3);

    Bmemcpy(m0, mR, sizeof(float)*4*4);

    return m0;

#undef multMatrix4RowCol
}

#ifdef POLYMOST2
static void calcmat(vec3f_t a0, const vec2f_t *offset, float f, float mat[16], int16_t angle)
{
    float g;
    float k0, k1, k2, k3, k4, k5, k6, k7;

    k0 = a0.y;
    k1 = a0.x;
    a0.x += offset->x;
    a0.z += offset->y;
    f = gcosang2*gshang;
    g = gsinang2*gshang;
    k4 = (float)sintable[(angle+1024)&2047] * (1.f/16384.f);
    k5 = (float)sintable[(angle+512)&2047] * (1.f/16384.f);
    k2 = k0*(1-k4)+k1*k5;
    k3 = k1*(1-k4)-k0*k5;
    k6 = f*gstang - gsinang*gctang; k7 = g*gstang + gcosang*gctang;
    mat[0] = k4*k6 + k5*k7; mat[4] = gchang*gstang; mat[ 8] = k4*k7 - k5*k6; mat[12] = k2*k6 + k3*k7;
    k6 = f*gctang + gsinang*gstang; k7 = g*gctang - gcosang*gstang;
    mat[1] = k4*k6 + k5*k7; mat[5] = gchang*gctang; mat[ 9] = k4*k7 - k5*k6; mat[13] = k2*k6 + k3*k7;
    k6 =           gcosang2*gchang; k7 =           gsinang2*gchang;
    mat[2] = k4*k6 + k5*k7; mat[6] =-gshang;        mat[10] = k4*k7 - k5*k6; mat[14] = k2*k6 + k3*k7;

    mat[12] = (mat[12] + a0.y*mat[0]) + (a0.z*mat[4] + a0.x*mat[ 8]);
    mat[13] = (mat[13] + a0.y*mat[1]) + (a0.z*mat[5] + a0.x*mat[ 9]);
    mat[14] = (mat[14] + a0.y*mat[2]) + (a0.z*mat[6] + a0.x*mat[10]);
}
#endif // POLYMOST2

static GLuint polymost2_compileShader(GLenum shaderType, const char* const source, int * pLength = nullptr)
{
    GLuint shaderID = glCreateShader(shaderType);
    if (shaderID == 0)
    {
        VLOG_F(LOG_GL, "glCreateShader failed!");
        return 0;
    }

    glShaderSource(shaderID,
                   1,
                   &source,
                   pLength);
    glCompileShader(shaderID);

    GLint compileStatus;
    glGetShaderiv(shaderID, GL_COMPILE_STATUS, &compileStatus);
    if (!compileStatus)
    {
        GLint logLength;
        glGetShaderiv(shaderID, GL_INFO_LOG_LENGTH, &logLength);
        VLOG_F(LOG_GL, "Compile Status: %u", compileStatus);
        if (logLength > 0)
        {
            char *infoLog = (char*)Xmalloc(logLength);
            glGetShaderInfoLog(shaderID, logLength, &logLength, infoLog);
            VLOG_F(LOG_GL, "Log:\n%s", infoLog);
            Xfree(infoLog);
        }
    }

    return shaderID;
}

static GLuint polymost2_compileShader(GLenum shaderType, const char* const source, int length)
{
    return polymost2_compileShader(shaderType, source, &length);
}

#ifdef USE_OPENXR
static GLuint polymost_xrCompileShader(GLenum const shaderType, char const * const * const source, GLint const * const lengths,
                                       char const * const label)
{
    GLuint const shader = glCreateShader(shaderType);
    if (!shader)
    {
        LOG_F(INFO, "OpenXR single-pass shader probe: unable to create %s shader.", label);
        return 0;
    }

    GLint const count = lengths ? 2 : 1;
    glShaderSource(shader, count, source, lengths);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled)
        return shader;

    GLint logLength = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
    if (logLength > 1)
    {
        auto const log = (char *)Xmalloc(logLength);
        glGetShaderInfoLog(shader, logLength, nullptr, log);
        LOG_F(INFO, "OpenXR single-pass shader probe: %s shader failed:\n%s", label, log);
        Xfree(log);
    }
    else
        LOG_F(INFO, "OpenXR single-pass shader probe: %s shader failed.", label);

    glDeleteShader(shader);
    return 0;
}

static bool polymost_xrLinkProbe(GLuint const vertex, GLuint const fragment, char const * const fragmentLabel)
{
    GLuint const program = glCreateProgram();
    if (!program)
    {
        LOG_F(INFO, "OpenXR single-pass shader probe: unable to create program.");
        return false;
    }

    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked)
    {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
        if (logLength > 1)
        {
            auto const log = (char *)Xmalloc(logLength);
            glGetProgramInfoLog(program, logLength, nullptr, log);
            LOG_F(INFO, "OpenXR single-pass shader probe: link with %s fragment failed:\n%s", fragmentLabel, log);
            Xfree(log);
        }
        else
            LOG_F(INFO, "OpenXR single-pass shader probe: link with %s fragment failed.", fragmentLabel);
    }

    glDetachShader(program, vertex);
    glDetachShader(program, fragment);
    glDeleteProgram(program);
    return linked == GL_TRUE;
}

// This probe deliberately only validates shader compatibility.  It does not
// bind a program, issue a draw, or take ownership of Polymost's material state.
static void polymost_xrShaderProbe()
{
    char const * const enabled = Bgetenv("EDUKE32_XR_SHADER_PROBE");
    if (!enabled || enabled[0] != '1' || enabled[1] != '\0')
        return;

    char const * const vertexSources[] = { polymost1VertXR };
    GLuint const vertex = polymost_xrCompileShader(GL_VERTEX_SHADER, vertexSources, nullptr, "GLSL 410 multiview vertex");
    if (!vertex)
        return;

    char const * const nativeFragmentSources[] = { polymost1FragmentSource() };
    GLuint fragment = polymost_xrCompileShader(GL_FRAGMENT_SHADER, nativeFragmentSources, nullptr, "native GLSL 120 fragment");
    bool linked = fragment && polymost_xrLinkProbe(vertex, fragment, "native GLSL 120");
    if (fragment)
        glDeleteShader(fragment);

    if (!linked)
    {
        // The body is the exact embedded native fragment source after its
        // #version line.  Compatibility profiles retain its fixed-function
        // inputs; only the version declaration changes for cross-stage link.
        char const * const fragmentBody = Bstrchr(polymost1FragmentSource(), '\n');
        if (fragmentBody)
        {
            char const * const compatFragmentSources[] = { "#version 410 compatibility\n", fragmentBody + 1 };
            GLint const compatFragmentLengths[] = { -1, -1 };
            fragment = polymost_xrCompileShader(GL_FRAGMENT_SHADER, compatFragmentSources, compatFragmentLengths,
                                                "GLSL 410 compatibility fragment");
            linked = fragment && polymost_xrLinkProbe(vertex, fragment, "GLSL 410 compatibility");
            if (fragment)
                glDeleteShader(fragment);
        }
    }

    glDeleteShader(vertex);
    LOG_F(INFO, "OpenXR single-pass shader probe: %s.", linked ? "linked native fragment policy" : "failed");
}

struct xr_opaque_locations_t
{
    GLint texture, palswap, palette, detail, glow;
    GLint texturePosSize, halfTexel, palswapPos, palswapSize, clamp, shade, numShades, vis, fog;
    GLint colorOnly, paletteEnabled, detailEnabled, glowEnabled, npot, shadeInterpolate, correction;
    GLint projection[2], rotation[2], modelview[2];
    GLint inset[2];
};

static xr_opaque_locations_t xrOpaqueLoc{};
// Replay target: 2 views, or 4 for a foveated frame (see polymost_xrSetStereoViews). The
// 4-view program is built on first use; xrOpaqueLoc holds the active program's locations.
static int xrStereoViews = 2;
static float xrStereoInset[2][4];
static GLuint xrFoveatedProgram;
static xr_opaque_locations_t xrOpaqueLoc2{}, xrOpaqueLoc4{};

void polymost_xrSetStereoViews(int const views, float const *inset)
{
    xrStereoViews = views == 4 ? 4 : 2;
    if (inset) Bmemcpy(xrStereoInset, inset, sizeof(xrStereoInset));
}

static std::string polymost_xrVertexSource(int const views)
{
    std::string code(polymost1VertXR);
    if (views > 2)
    {
        // After the #version and #extension lines: the shader's own default stays 2.
        auto at = code.find('\n');
        at = at == std::string::npos ? at : code.find('\n', at + 1);
        code.insert(at == std::string::npos ? 0 : at + 1, "#define XR_VIEWS " + std::to_string(views) + "\n");
    }
    return code;
}

static GLuint polymost_xrLinkReplay(int views, xr_opaque_locations_t &loc);
static bool xrFoveatedFailed;

// The 4-view program, linked once on first foveated use. A driver that cannot link it
// (GL_MAX_VIEWS_OVR < 4) reports foveation unusable instead of retrying every frame.
static bool polymost_xrInitFoveatedReplay()
{
    if (xrStereoViews != 4 || xrFoveatedProgram) return true;
    if (!xrFoveatedFailed)
    {
        xrFoveatedProgram = polymost_xrLinkReplay(4, xrOpaqueLoc4);
        xrFoveatedFailed = !xrFoveatedProgram;
        if (xrFoveatedFailed) LOG_F(WARNING, "OpenXR foveated rendering: the 4-view replay shader did not link; foveation stays off.");
    }
    return xrFoveatedProgram != 0;
}

bool polymost_xrFoveationUsable() { return !xrFoveatedFailed; }
static std::string polymost_xrReplayFragment();
static bool polymost_xrInitReplayProgram();

static bool polymost_xrInitOpaqueReplay()
{
    if (xrOpaque.program && xrOpaque.vbo)
    {
        return polymost_xrInitFoveatedReplay();
    }

    if (xrOpaque.program) glDeleteProgram(xrOpaque.program);
    if (xrOpaque.vbo) glDeleteBuffers(1, &xrOpaque.vbo);
    xrOpaque.program = xrOpaque.vbo = 0;

    return polymost_xrInitReplayProgram();
}

// Replay variant of the native fragment shader: the replay never enables detail/glow maps (their
// samplers are skipped) and fetches the next shade's palette entries only when shade
// interpolation is on. Same result for the replay's uniforms, fewer texture fetches per pixel.
static std::string polymost_xrReplayFragment()
{
        std::string code(polymost1FragmentSource());
        auto const erase = [&code](char const *text)
        {
            auto const at = code.find(text);
            if (at != std::string::npos) code.erase(at, Bstrlen(text));
        };
        erase(" #define POLYMOST1_EXTENDED\n");
        std::string const fetchNext =
            "    float colorIndexNext = texture2D(s_palswap, u_palswapSize*vec2(color.r, (floor(shade)+c_one)*u_numShades.y)+u_palswapPos).r * c_basepalScale + c_basepalOffset;\n";
        std::string const lookupNext = "    vec4 palettedColorNext = texture2D(s_palette, vec2(colorIndexNext, c_zero));\n";
        auto a = code.find(fetchNext), b = code.find(lookupNext);
        if (a != std::string::npos && b != std::string::npos && b > a)
        {
            code.erase(b, lookupNext.size());
            code.replace(a, fetchNext.size(),
                "    vec4 palettedColorNext = vec4(c_zero);\n"
                "    if (u_shadeInterpolate > c_zero)\n    {\n"
                "        float colorIndexNext = texture2D(s_palswap, u_palswapSize*vec2(color.r, (floor(shade)+c_one)*u_numShades.y)+u_palswapPos).r * c_basepalScale + c_basepalOffset;\n"
                "        palettedColorNext = texture2D(s_palette, vec2(colorIndexNext, c_zero));\n    }\n");
            // palettedColorNext is used after the current palette lookup; move the guarded block there.
            auto const blockStart = code.find("    vec4 palettedColorNext = vec4(c_zero);");
            auto const blockEnd = code.find("    }\n", blockStart) + 6;
            std::string const block = code.substr(blockStart, blockEnd - blockStart);
            code.erase(blockStart, blockEnd - blockStart);
            auto const after = code.find("    vec4 palettedColor = texture2D(s_palette, vec2(colorIndex, c_zero));\n");
            if (after != std::string::npos)
                code.insert(after + Bstrlen("    vec4 palettedColor = texture2D(s_palette, vec2(colorIndex, c_zero));\n"), block);
        }
        return code;
}

static bool polymost_xrInitReplayProgram()
{
    GLuint const program = polymost_xrLinkReplay(2, xrOpaqueLoc2);
    if (!program)
        return false;
    GLuint vbo = 0;
    glGenBuffers(1, &vbo);
    static bool injected;
    char const * const failure = Bgetenv("EDUKE32_XR_TEST_FAIL");
    if (!injected && failure && !Bstrcmp(failure,"replay-init"))
    {
        injected = true;
        // Invalid buffer target deliberately queues an owned GL error. The
        // same cleanup/retry path must work without poisoning Runtime::bindEye.
        glBindBuffer(GL_TEXTURE_2D,0);
        if (vbo) glDeleteBuffers(1,&vbo);
        vbo = 0;
        xrOpaque.reason = "injected opaque replay initialization";
    }
    if (!vbo)
    {
        glDeleteProgram(program);
        return false;
    }
    xrOpaque.program = program;
    xrOpaque.vbo = vbo;
    return polymost_xrInitFoveatedReplay();
}

static GLuint polymost_xrLinkReplay(int const views, xr_opaque_locations_t &loc)
{
    static std::string const replayFragment = polymost_xrReplayFragment();
    std::string const vertexCode = polymost_xrVertexSource(views);
    char const * const vertexSource[] = { vertexCode.c_str() };
    char const * const fragmentSource[] = { replayFragment.c_str() };
    GLuint const vertex = polymost_xrCompileShader(GL_VERTEX_SHADER, vertexSource, nullptr, views > 2 ? "foveated replay vertex" : "opaque replay vertex");
    GLuint const fragment = polymost_xrCompileShader(GL_FRAGMENT_SHADER, fragmentSource, nullptr, "opaque replay fragment");
    if (!vertex || !fragment)
    {
        if (vertex) glDeleteShader(vertex);
        if (fragment) glDeleteShader(fragment);
        return false;
    }

    GLuint const program = glCreateProgram();
    if (!program)
    {
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        return false;
    }
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glBindAttribLocation(program, 7, "a_eye");
    glLinkProgram(program);
    glDetachShader(program, vertex);
    glDetachShader(program, fragment);
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked)
    {
        glDeleteProgram(program);
        return 0;
    }

#define XR_OPAQUE_UNIFORM(name, member) loc.member = glGetUniformLocation(program, name)
    XR_OPAQUE_UNIFORM("s_texture", texture); XR_OPAQUE_UNIFORM("s_palswap", palswap); XR_OPAQUE_UNIFORM("s_palette", palette);
    XR_OPAQUE_UNIFORM("s_detail", detail); XR_OPAQUE_UNIFORM("s_glow", glow);
    XR_OPAQUE_UNIFORM("u_texturePosSize", texturePosSize); XR_OPAQUE_UNIFORM("u_halfTexelSize", halfTexel);
    XR_OPAQUE_UNIFORM("u_palswapPos", palswapPos); XR_OPAQUE_UNIFORM("u_palswapSize", palswapSize);
    XR_OPAQUE_UNIFORM("u_clamp", clamp); XR_OPAQUE_UNIFORM("u_shade", shade); XR_OPAQUE_UNIFORM("u_numShades", numShades);
    XR_OPAQUE_UNIFORM("u_visFactor", vis); XR_OPAQUE_UNIFORM("u_fogEnabled", fog); XR_OPAQUE_UNIFORM("u_useColorOnly", colorOnly);
    XR_OPAQUE_UNIFORM("u_usePalette", paletteEnabled); XR_OPAQUE_UNIFORM("u_useDetailMapping", detailEnabled);
    XR_OPAQUE_UNIFORM("u_useGlowMapping", glowEnabled); XR_OPAQUE_UNIFORM("u_npotEmulation", npot);
    XR_OPAQUE_UNIFORM("u_shadeInterpolate", shadeInterpolate); XR_OPAQUE_UNIFORM("u_colorCorrection", correction);
    XR_OPAQUE_UNIFORM("u_projection[0]", projection[0]); XR_OPAQUE_UNIFORM("u_projection[1]", projection[1]);
    XR_OPAQUE_UNIFORM("u_rotation[0]", rotation[0]); XR_OPAQUE_UNIFORM("u_rotation[1]", rotation[1]);
    XR_OPAQUE_UNIFORM("u_modelview[0]", modelview[0]); XR_OPAQUE_UNIFORM("u_modelview[1]", modelview[1]);
    XR_OPAQUE_UNIFORM("u_inset[0]", inset[0]); XR_OPAQUE_UNIFORM("u_inset[1]", inset[1]);
#undef XR_OPAQUE_UNIFORM
    return program;
}

static bool polymost_xrCompatibleOpaque(xr_opaque_packet_t const &left, xr_opaque_packet_t const &right)
{
    // Projection and rotation intentionally differ by eye.  Every other
    // resolved input is zero-initialized and captured byte-for-byte.
    return Bmemcmp(&left.texture, &right.texture, (char const *)&left.projection - (char const *)&left.texture) == 0;
}

static bool polymost_xrValidateOpaqueStream(uint32_t const eye)
{
    std::vector<xr_opaque_vertex_t> const &vertices = xrOpaque.vertices[eye];
    for (xr_opaque_packet_t const &packet : xrOpaque.packets[eye])
    {
        if (packet.voxel)
        {
            if (packet.phase!=POLYMOST_XR_MASKS || !packet.voxelGeometry || !packet.voxelVbo || !packet.voxelIbo
                || !packet.voxelIndexCount || packet.voxelIndexCount>uint32_t(INT32_MAX)
                || packet.count!=packet.voxelIndexCount || packet.count%6 || packet.first)
                return false;
            continue;
        }
        if (packet.first + packet.count > vertices.size() || packet.count % 3)
            return false;
        for (uint32_t i = packet.first; i < packet.first + packet.count; ++i)
            if (vertices[i].eye != float(eye))
                return false;
    }
    return true;
}

struct xr_opaque_array_state_t
{
    GLint size = 0, type = 0, stride = 0, buffer = 0;
    GLboolean enabled = GL_FALSE;
    GLvoid *pointer = nullptr;
};

static xr_opaque_array_state_t polymost_xrCaptureFixedArray(GLenum const array, GLenum const size, GLenum const type,
                                                              GLenum const stride, GLenum const pointer, GLenum const buffer)
{
    xr_opaque_array_state_t state;
    state.enabled = glIsEnabled(array);
    glGetIntegerv(size, &state.size);
    glGetIntegerv(type, &state.type);
    glGetIntegerv(stride, &state.stride);
    glGetIntegerv(buffer, &state.buffer);
    glGetPointerv(pointer, &state.pointer);
    return state;
}

static void polymost_xrRestoreFixedArray(GLenum const array, xr_opaque_array_state_t const &state, bool const texcoord)
{
    glBindBuffer(GL_ARRAY_BUFFER, state.buffer);
    if (texcoord)
        glTexCoordPointer(state.size, state.type, state.stride, state.pointer);
    else
        glVertexPointer(state.size, state.type, state.stride, state.pointer);
    if (state.enabled) glEnableClientState(array); else glDisableClientState(array);
}

static void polymost_xrUploadOpaquePacket(xr_opaque_packet_t const &left, xr_opaque_packet_t const * const right)
{
    xr_opaque_packet_t const &other = right ? *right : left;
#define XR_OPAQUE_1F(member, value) if (xrOpaqueLoc.member >= 0) glUniform1f(xrOpaqueLoc.member, value)
#define XR_OPAQUE_1I(member, value) if (xrOpaqueLoc.member >= 0) glUniform1i(xrOpaqueLoc.member, value)
    XR_OPAQUE_1I(texture, 0); XR_OPAQUE_1I(palswap, 1); XR_OPAQUE_1I(palette, 2);
    // Detail/glow are qualified out, but the unchanged extended fragment
    // still evaluates their samplers before multiplying by zero.
    XR_OPAQUE_1I(detail, 0); XR_OPAQUE_1I(glow, 0);
    if (xrOpaqueLoc.texturePosSize >= 0) glUniform4f(xrOpaqueLoc.texturePosSize, left.texturePosSize.x, left.texturePosSize.y, left.texturePosSize.z, left.texturePosSize.w);
    if (xrOpaqueLoc.halfTexel >= 0) glUniform2f(xrOpaqueLoc.halfTexel, left.halfTexel.x, left.halfTexel.y);
    if (xrOpaqueLoc.palswapPos >= 0) glUniform2f(xrOpaqueLoc.palswapPos, left.palswapPos.x, left.palswapPos.y);
    if (xrOpaqueLoc.palswapSize >= 0) glUniform2f(xrOpaqueLoc.palswapSize, left.palswapSize.x, left.palswapSize.y);
    if (xrOpaqueLoc.clamp >= 0) glUniform2f(xrOpaqueLoc.clamp, left.clamp.x, left.clamp.y);
    XR_OPAQUE_1F(shade, left.shade); if (xrOpaqueLoc.numShades >= 0) glUniform2f(xrOpaqueLoc.numShades, left.numShades.x, left.numShades.y);
    XR_OPAQUE_1F(vis, left.vis); XR_OPAQUE_1F(fog, left.fog); XR_OPAQUE_1F(colorOnly, left.colorOnly); XR_OPAQUE_1F(paletteEnabled, left.paletteEnabled);
    XR_OPAQUE_1F(detailEnabled, 0.f); XR_OPAQUE_1F(glowEnabled, 0.f);
    if (xrOpaqueLoc.npot >= 0) glUniform4f(xrOpaqueLoc.npot, left.npot.x, left.npot.y, left.npot.z, left.npot.w);
    XR_OPAQUE_1F(shadeInterpolate, left.shadeInterpolate);
    if (xrOpaqueLoc.correction >= 0) glUniform4f(xrOpaqueLoc.correction, left.correction.x, left.correction.y, left.correction.z, left.correction.w);
    if (xrOpaqueLoc.projection[0] >= 0) glUniformMatrix4fv(xrOpaqueLoc.projection[0], 1, GL_FALSE, left.projection);
    if (xrOpaqueLoc.projection[1] >= 0) glUniformMatrix4fv(xrOpaqueLoc.projection[1], 1, GL_FALSE, other.projection);
    if (xrOpaqueLoc.rotation[0] >= 0) glUniformMatrix4fv(xrOpaqueLoc.rotation[0], 1, GL_FALSE, left.rotation);
    if (xrOpaqueLoc.rotation[1] >= 0) glUniformMatrix4fv(xrOpaqueLoc.rotation[1], 1, GL_FALSE, other.rotation);
    if (xrOpaqueLoc.modelview[0] >= 0) glUniformMatrix4fv(xrOpaqueLoc.modelview[0], 1, GL_FALSE, left.modelview);
    if (xrOpaqueLoc.modelview[1] >= 0) glUniformMatrix4fv(xrOpaqueLoc.modelview[1], 1, GL_FALSE, other.modelview);
#undef XR_OPAQUE_1F
#undef XR_OPAQUE_1I

    glColor4f(left.color.x, left.color.y, left.color.z, left.color.w);
    bool const opaque = left.phase == POLYMOST_XR_OPAQUE;
    if (opaque)
    {
        glDisable(GL_BLEND);
        glDisable(GL_ALPHA_TEST);
        glDepthFunc(GL_ALWAYS);
        glDepthMask(GL_TRUE);
    }
    else if (left.phase == POLYMOST_XR_MASKS)
    {
        glEnable(GL_BLEND);
        glEnable(GL_ALPHA_TEST);
        glAlphaFunc(left.alphaFunc, left.alphaRef);
        glBlendEquationSeparate(GL_FUNC_ADD, GL_FUNC_ADD);
        glBlendFuncSeparate(left.blendSrc, left.blendDst, left.blendSrc, left.blendDst);
        glDepthFunc(GL_LEQUAL);
        glDepthMask(left.depthWrite);
        if (left.cull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
        if (left.cull) { glCullFace(left.cullMode); glFrontFace(left.frontFace); }
    }
    else
    {
        glDisable(GL_BLEND); glDisable(GL_ALPHA_TEST);
        glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE);
        if (left.cull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
        glCullFace(left.cullMode); glFrontFace(left.frontFace);
        GLint matrixMode; glGetIntegerv(GL_MATRIX_MODE,&matrixMode);
        glActiveTexture(GL_TEXTURE0); glMatrixMode(GL_TEXTURE); glLoadMatrixf(left.textureMatrix); glMatrixMode(matrixMode);
    }
    if (left.phase == POLYMOST_XR_MODELS || left.skyKind == XR_SKYBOX_COLOR)
    {
        // Indexed ART has no captured fixed-function fog range. Upload only
        // for the native families that own it; zero endpoints are singular.
        static auto const fixture=Bgetenv("EDUKE32_XR_TEST_ZERO_IPD");
        auto const fault=polymost_xrFaultTests() ? Bgetenv("EDUKE32_XR_TEST_FAIL") : nullptr;
        bool const skip=left.skyKind==XR_SKYBOX_COLOR && fixture && !Bstrcmp(fixture,"1")
            && fault && !Bstrcmp(fault,"skybox-fog-upload");
        if (!skip)
        {
            glFogf(GL_FOG_START,left.fogStart); glFogf(GL_FOG_END,left.fogEnd);
            glFogfv(GL_FOG_COLOR,&left.fogColor.x);
        }
        else
        {
            static bool reported;
            if (!reported) LOG_F(INFO,"XR skybox fog upload intentionally skipped.");
            reported=true;
        }
    }
    GLboolean const writesColor = opaque ? left.skyKind != 2 : left.colorWrite;
    glColorMask(writesColor,writesColor,writesColor,writesColor);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, left.texture); glBindSampler(0, left.sampler);
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, left.palswap); glBindSampler(1, 0);
    glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, left.palette); glBindSampler(2, 0);
}

static void polymost_xrReplayOpaqueDraw(xr_opaque_packet_t const &left, uint32_t const eye, xr_opaque_packet_t const * const right)
{
    if (left.voxel)
    {
        polymost_xrUploadOpaquePacket(left,right);
        glBindBuffer(GL_ARRAY_BUFFER,left.voxelVbo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,left.voxelIbo);
        glVertexPointer(3,GL_FLOAT,5*sizeof(float),nullptr);
        glTexCoordPointer(2,GL_FLOAT,5*sizeof(float),(GLvoid *)(3*sizeof(float)));
        glEnableClientState(GL_VERTEX_ARRAY); glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glDisableVertexAttribArray(7);
        glVertexAttrib1f(7,right ? -1.f : float(eye));
        xrOpaque.replaySubmitted=true;
        glDrawElements(GL_TRIANGLES,GLsizei(left.voxelIndexCount),GL_UNSIGNED_INT,nullptr);
        xrOpaque.stats.voxelIndexedIndices+=left.voxelIndexCount;
    }
    else
    {
        static std::vector<xr_opaque_vertex_t> replayVertices;
        replayVertices.clear();
        replayVertices.insert(replayVertices.end(), xrOpaque.vertices[eye].begin() + left.first, xrOpaque.vertices[eye].begin() + left.first + left.count);
        bool shared=right && left.phase==POLYMOST_XR_MODELS && left.count==right->count;
        if (shared)
            for (uint32_t i=0;i<left.count;++i)
                if (Bmemcmp(&replayVertices[i].x,&xrOpaque.vertices[1][right->first+i].x,5*sizeof(float)))
                { shared=false; break; }
        if (shared)
        {
            for (auto &vertex:replayVertices) vertex.eye=-1.f;
            ++xrOpaque.stats.sharedModelCalls; xrOpaque.stats.sharedModelVertices+=left.count;
        }
        else if (right)
            replayVertices.insert(replayVertices.end(), xrOpaque.vertices[1].begin() + right->first, xrOpaque.vertices[1].begin() + right->first + right->count);
        polymost_xrUploadOpaquePacket(left, right);
        glBindBuffer(GL_ARRAY_BUFFER,xrOpaque.vbo);
        glBufferData(GL_ARRAY_BUFFER, replayVertices.size() * sizeof(xr_opaque_vertex_t), replayVertices.data(), GL_STREAM_DRAW);
        glVertexPointer(3, GL_FLOAT, sizeof(xr_opaque_vertex_t), 0);
        glTexCoordPointer(2, GL_FLOAT, sizeof(xr_opaque_vertex_t), (GLvoid *)(3 * sizeof(float)));
        glVertexAttribPointer(7, 1, GL_FLOAT, GL_FALSE, sizeof(xr_opaque_vertex_t), (GLvoid *)(5 * sizeof(float)));
        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glEnableVertexAttribArray(7);
        xrOpaque.replaySubmitted = true;
        glDrawArrays(GL_TRIANGLES, 0, replayVertices.size());
    }
    static bool injectedVoxelAfter;
    if (left.voxel && !injectedVoxelAfter && polymost_xrMaskFaultArmed("mask-voxel-replay-after"))
    {
        injectedVoxelAfter=true;
        xrOpaque.injectedFault="injected mask-voxel-replay-after";
        LOG_F(INFO,"OpenXR voxel replay fault injected after actual draw submission.");
        glBindBuffer(GL_TEXTURE_2D,0);
    }
    static bool injectedAfter;
    if (left.phase == POLYMOST_XR_MASKS && !injectedAfter && polymost_xrMaskFaultArmed("mask-replay-after"))
    {
        injectedAfter = true;
        xrOpaque.injectedFault = "injected mask-replay-after";
        glBindBuffer(GL_TEXTURE_2D, 0);
    }
    static bool injectedModelAfter;
    if (!injectedModelAfter && polymost_xrModelFaultArmed("model-replay-after"))
    {
        injectedModelAfter=true;
        xrOpaque.injectedFault="injected model-replay-after";
        glBindBuffer(GL_TEXTURE_2D,0);
    }
}

// The fixture plants state that its following ART may never observe. Verify
// replay restores it on success and after a submitted-draw failure, then put
// the real entry state back. No sentinel object survives this call.
struct xr_voxel_replay_state_probe_t
{
    GLuint buffer=0;
    GLint element=0, enabled=0;
    GLfloat constant[4]{};
    xr_voxel_replay_state_probe_t()
    {
        // Armed at run time by the zero-IPD and stereo fixtures only.
        static bool const fixtures=Bgetenv("EDUKE32_XR_TEST_ZERO_IPD") || Bgetenv("EDUKE32_XR_TEST_STEREO_POSE");
        auto const armed=fixtures ? Bgetenv("EDUKE32_XR_TEST_MASK_PROBE_ARMED") : nullptr;
        if (xrOpaque.phase!=POLYMOST_XR_MASKS || !armed || Bstrcmp(armed,"1")) return;
        bool voxel=false;
        for (auto const &packets:xrOpaque.packets)
            for (auto const &packet:packets) voxel |= packet.voxel;
        if (!voxel) return;
        // Exercise each shared-geometry key against a real admitted material.
        // This is a comparator proof, not a different-mesh image oracle.
        bool keys=true;
        for (auto const &packets:xrOpaque.packets)
            for (auto const &packet:packets)
                if (packet.voxel)
                {
                    auto changed=packet;
                    keys &= polymost_xrCompatibleOpaque(packet,changed);
                    ++changed.voxelGeometry; keys &= !polymost_xrCompatibleOpaque(packet,changed);
                    changed=packet; ++changed.voxelVbo; keys &= !polymost_xrCompatibleOpaque(packet,changed);
                    changed=packet; ++changed.voxelIbo; keys &= !polymost_xrCompatibleOpaque(packet,changed);
                    changed=packet; changed.voxelIndexCount+=6; keys &= !polymost_xrCompatibleOpaque(packet,changed);
                    changed=packet; changed.projection[0]+=1.f; changed.modelview[12]+=1.f;
                    keys &= polymost_xrCompatibleOpaque(packet,changed);
                    break;
                }
        LOG_F(INFO,"OpenXR voxel geometry key control: frame=12 checks=6 passed=%d.",int(keys));
        glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING,&element);
        glGetVertexAttribiv(7,GL_VERTEX_ATTRIB_ARRAY_ENABLED,&enabled);
        glGetVertexAttribfv(7,GL_CURRENT_VERTEX_ATTRIB,constant);
        glGenBuffers(1,&buffer); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,buffer);
        GLuint const index=0; glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(index),&index,GL_STATIC_DRAW);
        glDisableVertexAttribArray(7); glVertexAttrib4f(7,.125f,.25f,.5f,.75f);
    }
    ~xr_voxel_replay_state_probe_t()
    {
        if (!buffer) return;
        GLint actualElement,actualEnabled; GLfloat actualConstant[4];
        glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING,&actualElement);
        glGetVertexAttribiv(7,GL_VERTEX_ATTRIB_ARRAY_ENABLED,&actualEnabled);
        glGetVertexAttribfv(7,GL_CURRENT_VERTEX_ATTRIB,actualConstant);
        GLfloat const expected[]={.125f,.25f,.5f,.75f};
        bool const restored=GLuint(actualElement)==buffer && !actualEnabled
            && !Bmemcmp(actualConstant,expected,sizeof(expected));
        LOG_F(INFO,"OpenXR voxel replay state sentinel: frame=12 restored=%d submitted=%d fault=%d.",
              int(restored),int(xrOpaque.replaySubmitted),int(xrOpaque.injectedFault!=nullptr));
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,element);
        if (enabled) glEnableVertexAttribArray(7); else glDisableVertexAttribArray(7);
        glVertexAttrib4fv(7,constant); glDeleteBuffers(1,&buffer);
    }
};

polymost_xr_collect_result polymost_xrReplayCollection()
{
    xrOpaque.replaySubmitted = false;
    if (!xrOpaque.active || xrOpaque.rejected)
        return xrOpaque.rejected ? POLYMOST_XR_COLLECT_REJECTED : POLYMOST_XR_COLLECT_ERROR;
    if (!polymost_xrValidateOpaqueStream(0) || !polymost_xrValidateOpaqueStream(1))
    { xrOpaque.reason="invalid indexed or expanded replay stream"; return POLYMOST_XR_COLLECT_ERROR; }
    if (xrOpaque.phase==POLYMOST_XR_MODELS)
    {
        bool paired=xrOpaque.packets[0].size()==xrOpaque.packets[1].size();
        for (size_t i=0;paired && i<xrOpaque.packets[0].size();++i)
            paired=polymost_xrCompatibleOpaque(xrOpaque.packets[0][i],xrOpaque.packets[1][i]);
        if (!paired) { polymost_xrRejectOpaque("mismatched model surface traversal"); return POLYMOST_XR_COLLECT_REJECTED; }
    }
    // Do not mistake a prior native error for a successful replay.  It is
    // drained so the same-frame native fallback begins with a clean interval.
    GLenum priorError = GL_NO_ERROR;
    while (GLenum const error = glGetError()) priorError = error;
    if (priorError != GL_NO_ERROR)
    {
        xrOpaque.reason = "preexisting GL error before replay";
        return POLYMOST_XR_COLLECT_ERROR;
    }
    xrOpaque.reason = "opaque replay initialization";
    if (!polymost_xrInitOpaqueReplay())
    {
        while (glGetError() != GL_NO_ERROR) {}
        return POLYMOST_XR_COLLECT_ERROR;
    }
    GLenum initError = GL_NO_ERROR;
    while (GLenum const error = glGetError()) initError = error;
    if (initError != GL_NO_ERROR)
    {
        glDeleteProgram(xrOpaque.program);
        glDeleteBuffers(1, &xrOpaque.vbo);
        xrOpaque.program = xrOpaque.vbo = 0;
        while (glGetError() != GL_NO_ERROR) {}
        xrOpaque.reason = "opaque replay initialization GL error";
        return POLYMOST_XR_COLLECT_ERROR;
    }

    xr_voxel_replay_state_probe_t const stateProbe;
    GLint program = 0, active = 0, clientActive = 0, arrayBuffer = 0, elementBuffer = 0, depthFunc = 0, vao = 0, alphaFunc = 0;
    GLint cullMode=0, frontFace=0, matrixMode=0;
    GLboolean const cull=glIsEnabled(GL_CULL_FACE);
    GLfloat fogStart, fogEnd, fogColor[4], textureMatrix[16];
    glGetIntegerv(GL_CULL_FACE_MODE,&cullMode); glGetIntegerv(GL_FRONT_FACE,&frontFace);
    glGetIntegerv(GL_MATRIX_MODE,&matrixMode);
    glGetFloatv(GL_FOG_START,&fogStart); glGetFloatv(GL_FOG_END,&fogEnd); glGetFloatv(GL_FOG_COLOR,fogColor);
    GLint blendSrcRgb = 0, blendDstRgb = 0, blendSrcAlpha = 0, blendDstAlpha = 0, blendEquationRgb = 0, blendEquationAlpha = 0;
    GLint textures[3]{}; GLuint samplers[MAXTEXUNIT - GL_TEXTURE0]{};
    GLboolean depthWrite = GL_FALSE, colorMask[4]{}, blend = GL_FALSE, alphaTest = GL_FALSE;
    GLfloat color[4]{}, alphaRef = 0.f;
    glGetIntegerv(GL_CURRENT_PROGRAM, &program); glGetIntegerv(GL_ACTIVE_TEXTURE, &active); glGetIntegerv(GL_CLIENT_ACTIVE_TEXTURE, &clientActive);
    glActiveTexture(GL_TEXTURE0); glGetFloatv(GL_TEXTURE_MATRIX,textureMatrix); glActiveTexture(active);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &arrayBuffer); glGetIntegerv(GL_DEPTH_FUNC, &depthFunc); glGetBooleanv(GL_DEPTH_WRITEMASK, &depthWrite); glGetFloatv(GL_CURRENT_COLOR, color);
    glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING,&elementBuffer);
    glGetBooleanv(GL_COLOR_WRITEMASK,colorMask);
    glGetIntegerv(GL_ALPHA_TEST_FUNC, &alphaFunc); glGetFloatv(GL_ALPHA_TEST_REF, &alphaRef);
    glGetIntegerv(GL_BLEND_SRC_RGB, &blendSrcRgb); glGetIntegerv(GL_BLEND_DST_RGB, &blendDstRgb);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &blendSrcAlpha); glGetIntegerv(GL_BLEND_DST_ALPHA, &blendDstAlpha);
    glGetIntegerv(GL_BLEND_EQUATION_RGB, &blendEquationRgb); glGetIntegerv(GL_BLEND_EQUATION_ALPHA, &blendEquationAlpha);
    blend = glIsEnabled(GL_BLEND); alphaTest = glIsEnabled(GL_ALPHA_TEST);
#ifdef GL_VERTEX_ARRAY_BINDING
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
#endif
    xr_opaque_array_state_t const vertex = polymost_xrCaptureFixedArray(GL_VERTEX_ARRAY, GL_VERTEX_ARRAY_SIZE, GL_VERTEX_ARRAY_TYPE, GL_VERTEX_ARRAY_STRIDE, GL_VERTEX_ARRAY_POINTER, GL_VERTEX_ARRAY_BUFFER_BINDING);
    glClientActiveTexture(GL_TEXTURE0);
    xr_opaque_array_state_t const texcoord = polymost_xrCaptureFixedArray(GL_TEXTURE_COORD_ARRAY, GL_TEXTURE_COORD_ARRAY_SIZE, GL_TEXTURE_COORD_ARRAY_TYPE, GL_TEXTURE_COORD_ARRAY_STRIDE, GL_TEXTURE_COORD_ARRAY_POINTER, GL_TEXTURE_COORD_ARRAY_BUFFER_BINDING);
    glClientActiveTexture(clientActive);
    GLint eyeEnabled = 0, eyeSize = 0, eyeType = 0, eyeNormalized = 0, eyeStride = 0, eyeBuffer = 0; GLvoid *eyePointer = nullptr;
    GLfloat eyeConstant[4]; glGetVertexAttribfv(7,GL_CURRENT_VERTEX_ATTRIB,eyeConstant);
    glGetVertexAttribiv(7, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &eyeEnabled); glGetVertexAttribiv(7, GL_VERTEX_ATTRIB_ARRAY_SIZE, &eyeSize);
    glGetVertexAttribiv(7, GL_VERTEX_ATTRIB_ARRAY_TYPE, &eyeType); glGetVertexAttribiv(7, GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &eyeNormalized);
    glGetVertexAttribiv(7, GL_VERTEX_ATTRIB_ARRAY_STRIDE, &eyeStride); glGetVertexAttribiv(7, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &eyeBuffer); glGetVertexAttribPointerv(7, GL_VERTEX_ATTRIB_ARRAY_POINTER, &eyePointer);
    for (int i = 0; i < 3; ++i) { glActiveTexture(GL_TEXTURE0 + i); glGetIntegerv(GL_TEXTURE_BINDING_2D, &textures[i]); }
    for (int i = 0; i < MAXTEXUNIT - GL_TEXTURE0; ++i) { GLint sampler = 0; glGetIntegeri_v(GL_SAMPLER_BINDING, i, &sampler); samplers[i] = sampler; }

    buildgl_resetStateAccounting();
    GLuint const replayProgram = xrStereoViews == 4 ? xrFoveatedProgram : xrOpaque.program;
    xrOpaqueLoc = xrStereoViews == 4 ? xrOpaqueLoc4 : xrOpaqueLoc2;
    glUseProgram(replayProgram); glBindBuffer(GL_ARRAY_BUFFER, xrOpaque.vbo); glClientActiveTexture(GL_TEXTURE0);
    for (int eye = 0; eye < 2; ++eye)
        if (xrStereoViews == 4 && xrOpaqueLoc.inset[eye] >= 0) glUniform4fv(xrOpaqueLoc.inset[eye], 1, xrStereoInset[eye]);
    size_t left = 0, right = 0;
    xrOpaque.stats = {};
    static bool injectedBefore;
    static bool injectedModelBefore;
    bool const modelBefore=!injectedModelBefore && polymost_xrModelFaultArmed("model-replay-before");
    bool const skipReplay = modelBefore || (xrOpaque.phase == POLYMOST_XR_MASKS && !injectedBefore && polymost_xrMaskFaultArmed("mask-replay-before"));
    if (skipReplay)
    {
        if (modelBefore) injectedModelBefore=true; else injectedBefore=true;
        xrOpaque.injectedFault = modelBefore ? "injected model-replay-before" : "injected mask-replay-before";
        glBindBuffer(GL_TEXTURE_2D, 0);
    }
    auto const recordPacket = [](xr_opaque_packet_t const &packet)
    {
        if (packet.phase==POLYMOST_XR_MODELS) { ++xrOpaque.stats.modelCalls; return; }
        if (packet.phase != POLYMOST_XR_MASKS)
            return;
        ++xrOpaque.stats.maskCalls;
        xrOpaque.stats.translucentCalls += packet.translucent;
        xrOpaque.stats.depthOnlyCalls += !packet.colorWrite;
        xrOpaque.stats.depthWriteOffCalls += !packet.depthWrite;
    };
    // Batched replay: one vertex upload for the whole collection, material state uploaded only when
    // it changes, and consecutive draws with identical state merged into one call. The packet order,
    // pairing and per-eye selection are those of the per-packet path below (kept for fault tests).
    static bool const legacyReplay = Bgetenv("EDUKE32_XR_TEST_FAIL") || Bgetenv("EDUKE32_XR_TEST_MASK_ARMED")
        || Bgetenv("EDUKE32_XR_TEST_MODELS_ARMED") || Bgetenv("EDUKE32_XR_TEST_MASK_PROBE_ARMED") || Bgetenv("EDUKE32_XR_LEGACY_REPLAY");
    if (!skipReplay && !legacyReplay)
    {
        struct item_t { xr_opaque_packet_t const *left, *right; uint32_t eye, first, count; };
        static std::vector<xr_opaque_vertex_t> stream;
        static std::vector<item_t> items;
        stream.clear(); items.clear();
        auto const append = [](xr_opaque_packet_t const &packet, uint32_t eye, xr_opaque_packet_t const *pair, uint32_t &first, uint32_t &count)
        {
            first = uint32_t(stream.size());
            auto const &source = xrOpaque.vertices[eye];
            stream.insert(stream.end(), source.begin() + packet.first, source.begin() + packet.first + packet.count);
            bool shared = pair && packet.phase == POLYMOST_XR_MODELS && packet.count == pair->count;
            if (shared)
                for (uint32_t i = 0; i < packet.count; ++i)
                    if (Bmemcmp(&stream[first + i].x, &xrOpaque.vertices[1][pair->first + i].x, 5*sizeof(float)))
                    { shared = false; break; }
            if (shared)
            {
                for (uint32_t i = 0; i < packet.count; ++i) stream[first + i].eye = -1.f;
                ++xrOpaque.stats.sharedModelCalls; xrOpaque.stats.sharedModelVertices += packet.count;
            }
            else if (pair)
                stream.insert(stream.end(), xrOpaque.vertices[1].begin() + pair->first, xrOpaque.vertices[1].begin() + pair->first + pair->count);
            count = uint32_t(stream.size()) - first;
        };
        while (left < xrOpaque.packets[0].size() || right < xrOpaque.packets[1].size())
        {
            item_t item{};
            if (left < xrOpaque.packets[0].size() && right < xrOpaque.packets[1].size() && polymost_xrCompatibleOpaque(xrOpaque.packets[0][left], xrOpaque.packets[1][right]))
            {
                auto const &a = xrOpaque.packets[0][left], &b = xrOpaque.packets[1][right];
                item = { &a, &b, 0, 0, 0 };
                if (!a.voxel) append(a, 0, &b, item.first, item.count);
                xrOpaque.stats.flatSkyCalls += a.skyKind == 1; xrOpaque.stats.skyDepthCalls += a.skyKind == 2;
                xrOpaque.stats.skyboxCalls += a.skyKind == XR_SKYBOX_COLOR; xrOpaque.stats.skyboxPairedCalls += a.skyKind == XR_SKYBOX_COLOR;
                xrOpaque.stats.voxelCalls += a.voxel; xrOpaque.stats.voxelPairedCalls += a.voxel;
                xrOpaque.stats.npotCalls += a.npot.z != 0.f;
                recordPacket(a);
                ++xrOpaque.stats.pairedCalls; xrOpaque.stats.pairedVertices += a.count + b.count; ++left; ++right;
            }
            else
            {
                uint32_t const eye = left < xrOpaque.packets[0].size() ? 0 : 1;
                size_t &cursor = eye ? right : left;
                auto const &packet = xrOpaque.packets[eye][cursor++];
                item = { &packet, nullptr, eye, 0, 0 };
                if (!packet.voxel) append(packet, eye, nullptr, item.first, item.count);
                xrOpaque.stats.flatSkyCalls += packet.skyKind == 1; xrOpaque.stats.skyDepthCalls += packet.skyKind == 2;
                xrOpaque.stats.skyboxCalls += packet.skyKind == XR_SKYBOX_COLOR; xrOpaque.stats.voxelCalls += packet.voxel;
                xrOpaque.stats.npotCalls += packet.npot.z != 0.f;
                recordPacket(packet);
                ++xrOpaque.stats.eyeOnlyCalls; xrOpaque.stats.eyeOnlyVertices += packet.count;
            }
            items.push_back(item);
        }
        size_t const stateOffset = offsetof(xr_opaque_packet_t, texture);
        auto const sameState = [stateOffset](xr_opaque_packet_t const *a, xr_opaque_packet_t const *b)
        {
            if (!a || !b) return a == b;
            return !Bmemcmp((char const *)a + stateOffset, (char const *)b + stateOffset, sizeof(xr_opaque_packet_t) - stateOffset);
        };
        auto const bindStream = []
        {
            glBindBuffer(GL_ARRAY_BUFFER, xrOpaque.vbo);
            glVertexPointer(3, GL_FLOAT, sizeof(xr_opaque_vertex_t), 0);
            glTexCoordPointer(2, GL_FLOAT, sizeof(xr_opaque_vertex_t), (GLvoid *)(3 * sizeof(float)));
            glVertexAttribPointer(7, 1, GL_FLOAT, GL_FALSE, sizeof(xr_opaque_vertex_t), (GLvoid *)(5 * sizeof(float)));
            glEnableClientState(GL_VERTEX_ARRAY); glEnableClientState(GL_TEXTURE_COORD_ARRAY); glEnableVertexAttribArray(7);
        };
        glBindBuffer(GL_ARRAY_BUFFER, xrOpaque.vbo);
        glBufferData(GL_ARRAY_BUFFER, stream.size() * sizeof(xr_opaque_vertex_t), stream.data(), GL_STREAM_DRAW);
        bindStream();
        xr_opaque_packet_t const *stateLeft = nullptr, *stateRight = nullptr;
        bool haveState = false;
        uint32_t replayDraws = 0;
        for (size_t i = 0; i < items.size(); ++i)
        {
            auto const &item = items[i];
            if (item.left->voxel)
            {
                polymost_xrReplayOpaqueDraw(*item.left, item.eye, item.right);
                bindStream();
                haveState = false;
                continue;
            }
            static bool const alwaysUpload = Bgetenv("EDUKE32_XR_TEST_REPLAY_UPLOAD") != nullptr;
            static bool const noMerge = Bgetenv("EDUKE32_XR_TEST_REPLAY_NOMERGE") != nullptr;
            if (alwaysUpload || !haveState || !sameState(stateLeft, item.left) || !sameState(stateRight, item.right))
            {
                polymost_xrUploadOpaquePacket(*item.left, item.right);
                stateLeft = item.left; stateRight = item.right; haveState = true;
            }
            uint32_t const first = item.first;
            uint32_t count = item.count;
            while (!noMerge && i + 1 < items.size() && !items[i + 1].left->voxel && items[i + 1].first == first + count
                   && sameState(stateLeft, items[i + 1].left) && sameState(stateRight, items[i + 1].right))
                count += items[++i].count;
            xrOpaque.replaySubmitted = true;
            if (count) { glDrawArrays(GL_TRIANGLES, GLint(first), GLsizei(count)); ++replayDraws; }
        }
        static bool const perf = Bgetenv("EDUKE32_XR_PERF") != nullptr;
        static uint32_t frames, packets, draws;
        if (perf)
        {
            packets += uint32_t(items.size()); draws += replayDraws;
            if (++frames == 360)
            {
                LOG_F(INFO, "OpenXR replay: %.0f packets -> %.0f draw calls per collection.", packets/360., draws/360.);
                frames = packets = draws = 0;
            }
        }
    }
    while (!skipReplay && legacyReplay && !xrOpaque.injectedFault && (left < xrOpaque.packets[0].size() || right < xrOpaque.packets[1].size()))
    {
        if (left < xrOpaque.packets[0].size() && right < xrOpaque.packets[1].size() && polymost_xrCompatibleOpaque(xrOpaque.packets[0][left], xrOpaque.packets[1][right]))
        {
            polymost_xrReplayOpaqueDraw(xrOpaque.packets[0][left], 0, &xrOpaque.packets[1][right]);
            xrOpaque.stats.flatSkyCalls += xrOpaque.packets[0][left].skyKind == 1;
            xrOpaque.stats.skyDepthCalls += xrOpaque.packets[0][left].skyKind == 2;
            xrOpaque.stats.skyboxCalls += xrOpaque.packets[0][left].skyKind == XR_SKYBOX_COLOR;
            xrOpaque.stats.skyboxPairedCalls += xrOpaque.packets[0][left].skyKind == XR_SKYBOX_COLOR;
            xrOpaque.stats.voxelCalls += xrOpaque.packets[0][left].voxel;
            xrOpaque.stats.voxelPairedCalls += xrOpaque.packets[0][left].voxel;
            xrOpaque.stats.npotCalls += xrOpaque.packets[0][left].npot.z != 0.f;
            recordPacket(xrOpaque.packets[0][left]);
            ++xrOpaque.stats.pairedCalls; xrOpaque.stats.pairedVertices += xrOpaque.packets[0][left].count + xrOpaque.packets[1][right].count; ++left; ++right;
        }
        else
        {
            uint32_t const eye = left < xrOpaque.packets[0].size() ? 0 : 1;
            size_t &cursor = eye ? right : left;
            auto const &packet = xrOpaque.packets[eye][cursor++];
            polymost_xrReplayOpaqueDraw(packet,eye,nullptr);
            xrOpaque.stats.flatSkyCalls += packet.skyKind == 1;
            xrOpaque.stats.skyDepthCalls += packet.skyKind == 2;
            xrOpaque.stats.skyboxCalls += packet.skyKind == XR_SKYBOX_COLOR;
            xrOpaque.stats.voxelCalls += packet.voxel;
            xrOpaque.stats.npotCalls += packet.npot.z != 0.f;
            recordPacket(packet);
            ++xrOpaque.stats.eyeOnlyCalls;
            xrOpaque.stats.eyeOnlyVertices += packet.count;
        }
    }

    glUseProgram(program); glDepthFunc(depthFunc); glDepthMask(depthWrite); glColor4fv(color); glAlphaFunc(alphaFunc, alphaRef);
    glBlendEquationSeparate(blendEquationRgb, blendEquationAlpha);
    glBlendFuncSeparate(blendSrcRgb, blendDstRgb, blendSrcAlpha, blendDstAlpha);
    if (blend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    if (alphaTest) glEnable(GL_ALPHA_TEST); else glDisable(GL_ALPHA_TEST);
    glColorMask(colorMask[0],colorMask[1],colorMask[2],colorMask[3]);
    if (cull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    glCullFace(cullMode); glFrontFace(frontFace);
    glFogf(GL_FOG_START,fogStart); glFogf(GL_FOG_END,fogEnd); glFogfv(GL_FOG_COLOR,fogColor);
    glActiveTexture(GL_TEXTURE0); glMatrixMode(GL_TEXTURE); glLoadMatrixf(textureMatrix); glMatrixMode(matrixMode);
    for (int i = 0; i < MAXTEXUNIT - GL_TEXTURE0; ++i) glBindSampler(i, samplers[i]);
    for (int i = 0; i < 3; ++i) { glActiveTexture(GL_TEXTURE0 + i); glBindTexture(GL_TEXTURE_2D, textures[i]); }
 #ifdef GL_VERTEX_ARRAY_BINDING
    glBindVertexArray(vao);
 #endif
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,elementBuffer);
    glClientActiveTexture(GL_TEXTURE0); polymost_xrRestoreFixedArray(GL_TEXTURE_COORD_ARRAY, texcoord, true);
    polymost_xrRestoreFixedArray(GL_VERTEX_ARRAY, vertex, false);
    glBindBuffer(GL_ARRAY_BUFFER, eyeBuffer); glVertexAttribPointer(7, eyeSize, eyeType, eyeNormalized, eyeStride, eyePointer); if (eyeEnabled) glEnableVertexAttribArray(7); else glDisableVertexAttribArray(7);
    glVertexAttrib4fv(7,eyeConstant);
    glBindBuffer(GL_ARRAY_BUFFER, arrayBuffer); glClientActiveTexture(clientActive);
    // Entry invalidated accounting; only raw GL was used since. A second
    // reset here would unbind the restored samplers. Reconcile program/unit
    // without calling polymost_resetState() or a native uniform uploader.
    buildgl_useShaderProgram(program); glActiveTexture(active); buildgl_activeTexture(active);
    GLenum replayError = GL_NO_ERROR;
    while (GLenum const error = glGetError()) replayError = error;
    if (replayError != GL_NO_ERROR)
    {
        xrOpaque.reason = xrOpaque.injectedFault ? xrOpaque.injectedFault
                                                : (xrOpaque.phase == POLYMOST_XR_MASKS ? "mask replay GL error" : "opaque replay GL error");
        return POLYMOST_XR_COLLECT_ERROR;
    }
    xrOpaque.reason = "replayed";
    return POLYMOST_XR_COLLECT_OK;
}
#endif

void polymost_glreset()
{
#ifdef USE_OPENXR
    // GL object names are context-local; release the isolated replay objects
    // with the rest of Polymost rather than carrying stale names across reset.
    if (!nogl)
    {
        if (xrOpaque.program) glDeleteProgram(xrOpaque.program);
        if (xrFoveatedProgram) glDeleteProgram(xrFoveatedProgram);
        if (xrOpaque.vbo) glDeleteBuffers(1, &xrOpaque.vbo);
    }
    xrOpaque.program = xrOpaque.vbo = xrFoveatedProgram = 0;
    xrOpaque.active = false;
#endif
    buildgl_resetStateAccounting();
    if (!nogl)
        buildgl_activeTexture(GL_TEXTURE0);

    for (bssize_t i=0; i<=MAXPALOOKUPS-1; i++)
    {
        fogtable[i].r = palookupfog[i].r * (1.f/255.f);
        fogtable[i].g = palookupfog[i].g * (1.f/255.f);
        fogtable[i].b = palookupfog[i].b * (1.f/255.f);
        fogtable[i].a = 0;
    }

    //Reset if this is -1 (meaning 1st texture call ever), or > 0 (textures in memory)
    if (gltexcacnum < 0)
    {
        gltexcacnum = 0;

        //Hack for polymost_dorotatesprite calls before 1st polymost_drawrooms()
        gcosang = gcosang2 = 16384.f/262144.f;
        gsinang = gsinang2 = 0.f;
    }
    else
    {
        for (bssize_t i = 0; i <= GLTEXCACHEADSIZ-1; i++)
        {
            for (pthtyp *pth = texcache.list[i]; pth;)
            {
                pthtyp *const next = pth->next;

                if (pth->flags & PTH_HASFULLBRIGHT)
                {
                    glDeleteTextures(1, &pth->ofb->glpic);
                    Xfree(pth->ofb);
                }

                glDeleteTextures(1, &pth->glpic);
                Xfree(pth);
                pth = next;
            }

            texcache.list[i] = NULL;
        }

        clearskins(INVALIDATE_ALL);
    }

    if (polymosttext)
        glDeleteTextures(1,&polymosttext);
    polymosttext=0;

#ifdef USE_GLEXT
    md_freevbos();
#endif

//    Bmemset(texcache.list,0,sizeof(texcache.list));

    // texcache_freeptrs();
    texcache_syncmemcache();

    if (!nogl)
    {
        polymost_initdrawpoly();
        // Array pointers retain the buffer object bound when they were set.
        // Cache invalidation can resume drawing immediately after this reset,
        // so point them at the replacement VBO and restore native draw state.
        polymost_resetState();
    }

    DVLOG_F(LOG_DEBUG, "polymost_glreset()");
}

#if defined EDUKE32_GLES
static void Polymost_DetermineTextureFormatSupport(void);
#endif

// reset vertex pointers to polymost default
void polymost_resetVertexPointers()
{
    buildgl_bindBuffer(GL_ARRAY_BUFFER, drawpolyVertsID);

    glVertexPointer(3, GL_FLOAT, 5 * sizeof(float), 0);
    glTexCoordPointer(2, GL_FLOAT, 5 * sizeof(float), (GLvoid*)(3 * sizeof(float)));

#ifdef USE_GLEXT
    if (r_detailmapping)
    {
        glClientActiveTexture(GL_TEXTURE3);
        glTexCoordPointer(2, GL_FLOAT, 5 * sizeof(float), (GLvoid*)(3 * sizeof(float)));
    }
    if (r_glowmapping)
    {
        glClientActiveTexture(GL_TEXTURE4);
        glTexCoordPointer(2, GL_FLOAT, 5 * sizeof(float), (GLvoid*)(3 * sizeof(float)));
    }
    glClientActiveTexture(GL_TEXTURE0);
#endif
}

void polymost_resetState()
{
    buildgl_outputDebugMessage(3, "polymost_resetState()");
    buildgl_resetStateAccounting();
    polymost_resetVertexPointers();
    polymost_resetProgram();
}

void polymost_disableProgram()
{
    if (videoGetRenderMode() != REND_POLYMOST)
        return;

    buildgl_outputDebugMessage(3, "polymost_disableProgram()");

    buildgl_useShaderProgram(0);
}

void polymost_resetProgram()
{
    if (videoGetRenderMode() != REND_POLYMOST)
        return;

    buildgl_outputDebugMessage(3, "polymost_resetProgram()");

#ifdef POLYMOST2
    if (r_enablepolymost2)
        buildgl_useShaderProgram(polymost2BasicShaderProgramID);
    else
#endif // POLYMOST2
        buildgl_useShaderProgram(polymost1CurrentShaderProgramID);

    // ensure that palswapTexture and paletteTexture[curbasepal] is bound
    buildgl_activeTexture(GL_TEXTURE1);
    buildgl_bindTexture(GL_TEXTURE_2D, palswapTextureID);
    buildgl_activeTexture(GL_TEXTURE2);
    buildgl_bindTexture(GL_TEXTURE_2D, paletteTextureIDs[curbasepal]);
    buildgl_activeTexture(GL_TEXTURE0);
    inthash_delete(&gl.state[ACTIVETEX], gl.currentActiveTexture);
//    buildgl_bindTexture(GL_TEXTURE0, 0);
}

static void polymost_setCurrentShaderProgram(uint32_t programID)
{
    buildgl_outputDebugMessage(3, "polymost_setCurrentShaderProgram(programID:%u)", programID);

    polymost1CurrentShaderProgramID = programID;
    buildgl_useShaderProgram(programID);

    //update the uniform locations
    polymost1TexSamplerLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "s_texture");
    polymost1PalSwapSamplerLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "s_palswap");
    polymost1PaletteSamplerLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "s_palette");
    polymost1DetailSamplerLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "s_detail");
    polymost1GlowSamplerLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "s_glow");
    polymost1TexturePosSizeLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "u_texturePosSize");
    polymost1HalfTexelSizeLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "u_halfTexelSize");
    polymost1PalswapPosLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "u_palswapPos");
    polymost1PalswapSizeLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "u_palswapSize");
    polymost1ClampLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "u_clamp");
    polymost1ShadeLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "u_shade");
    polymost1NumShadesLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "u_numShades");
    polymost1VisFactorLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "u_visFactor");
    polymost1FogEnabledLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "u_fogEnabled");
    polymost1UsePaletteLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "u_usePalette");
    polymost1UseColorOnlyLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "u_useColorOnly");
    polymost1UseDetailMappingLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "u_useDetailMapping");
    polymost1UseGlowMappingLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "u_useGlowMapping");
    polymost1NPOTEmulationLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "u_npotEmulation");
    polymost1RotMatrixLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "u_rotMatrix");
    polymost1ShadeInterpolateLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "u_shadeInterpolate");
    polymost1ColorCorrectionLoc = glGetUniformLocation(polymost1CurrentShaderProgramID, "u_colorCorrection");

    //set the uniforms to the current values
    glUniform4f(polymost1TexturePosSizeLoc, polymost1TexturePosSize.x, polymost1TexturePosSize.y, polymost1TexturePosSize.z, polymost1TexturePosSize.w);
    glUniform2f(polymost1HalfTexelSizeLoc, polymost1HalfTexelSize.x, polymost1HalfTexelSize.y);
    glUniform2f(polymost1PalswapPosLoc, polymost1PalswapPos.x, polymost1PalswapPos.y);
    glUniform2f(polymost1PalswapSizeLoc, polymost1PalswapInnerSize.x, polymost1PalswapInnerSize.y);
    glUniform2f(polymost1ClampLoc, polymost1Clamp.x, polymost1Clamp.y);
    glUniform1f(polymost1ShadeLoc, polymost1Shade);
    glUniform2f(polymost1NumShadesLoc, polymost1NumShades.x, polymost1NumShades.y);
    glUniform1f(polymost1VisFactorLoc, polymost1VisFactor);
    glUniform1f(polymost1FogEnabledLoc, polymost1FogEnabled);
    glUniform1f(polymost1UseColorOnlyLoc, polymost1UseColorOnly);
    glUniform1f(polymost1UsePaletteLoc, polymost1UsePalette);
    glUniform1f(polymost1UseDetailMappingLoc, polymost1UseDetailMapping);
    glUniform1f(polymost1UseGlowMappingLoc, polymost1UseGlowMapping);
    glUniform4f(polymost1NPOTEmulationLoc, polymost1NPOTEmulation.x, polymost1NPOTEmulation.y, polymost1NPOTEmulation.z, polymost1NPOTEmulation.w);
    glUniformMatrix4fv(polymost1RotMatrixLoc, 1, false, polymost1RotMatrix);
    glUniform1f(polymost1ShadeInterpolateLoc, polymost1ShadeInterpolate);
    glUniform4f(polymost1ColorCorrectionLoc, g_glColorCorrection.x, g_glColorCorrection.y, g_glColorCorrection.z, g_glColorCorrection.w);
#ifdef USE_OPENXR
    polymost1UploadedColorCorrection = g_glColorCorrection;
#endif
}

void polymost_setColorCorrection(vec4f_t const &colorCorrection)
{
    if (!gl.currentShaderProgramID || gl.currentShaderProgramID != polymost1CurrentShaderProgramID)
        return;

    glUniform4f(polymost1ColorCorrectionLoc, colorCorrection.x, colorCorrection.y, colorCorrection.z, colorCorrection.w);
#ifdef USE_OPENXR
    polymost1UploadedColorCorrection = colorCorrection;
#endif
}

void polymost_setTexturePosSize(vec4f_t const &texturePosSize)
{
    if (gl.currentShaderProgramID != polymost1CurrentShaderProgramID)
        return;

    polymost1TexturePosSize = texturePosSize;
    glUniform4f(polymost1TexturePosSizeLoc, polymost1TexturePosSize.x, polymost1TexturePosSize.y, polymost1TexturePosSize.z, polymost1TexturePosSize.w);
}

void polymost_setHalfTexelSize(vec2f_t const &halfTexelSize)
{
    if (gl.currentShaderProgramID != polymost1CurrentShaderProgramID || (halfTexelSize.x == polymost1HalfTexelSize.x && halfTexelSize.y == polymost1HalfTexelSize.y))
        return;

    polymost1HalfTexelSize = halfTexelSize;
    glUniform2f(polymost1HalfTexelSizeLoc, polymost1HalfTexelSize.x, polymost1HalfTexelSize.y);
}

static void polymost_setPalswap(uint32_t index)
{
    static uint32_t lastPalswapIndex;

    if (gl.currentShaderProgramID != polymost1CurrentShaderProgramID || index == lastPalswapIndex)
        return;

    lastPalswapIndex = index;
    polymost1PalswapPos.x = index*polymost1PalswapSize.x;
    polymost1PalswapPos.y = floorf(polymost1PalswapPos.x);
    polymost1PalswapPos = { polymost1PalswapPos.x - polymost1PalswapPos.y + (0.5f/PALSWAP_TEXTURE_SIZE),
                            polymost1PalswapPos.y * polymost1PalswapSize.y + (0.5f/PALSWAP_TEXTURE_SIZE) };
    glUniform2f(polymost1PalswapPosLoc, polymost1PalswapPos.x, polymost1PalswapPos.y);
}

static void polymost_setPalswapSize(uint32_t width, uint32_t height)
{
    if (gl.currentShaderProgramID != polymost1CurrentShaderProgramID)
        return;

    polymost1PalswapSize = { width*(1.f/PALSWAP_TEXTURE_SIZE),
                             height*(1.f/PALSWAP_TEXTURE_SIZE) };

    polymost1PalswapInnerSize = { (width-1)*(1.f/PALSWAP_TEXTURE_SIZE),
                                  (height-1)*(1.f/PALSWAP_TEXTURE_SIZE) };

    glUniform2f(polymost1PalswapSizeLoc, polymost1PalswapInnerSize.x, polymost1PalswapInnerSize.y);
}

char polymost_getClamp()
{
    return polymost1Clamp.x + polymost1Clamp.y*2.0;
}

void polymost_setClamp(char clamp)
{
    vec2f_t clampy = { float(clamp & 1), float(clamp >> 1) };

    if (gl.currentShaderProgramID != polymost1CurrentShaderProgramID || clampy == polymost1Clamp)
        return;

    polymost1Clamp = clampy;
    glUniform2f(polymost1ClampLoc, polymost1Clamp.x, polymost1Clamp.y);
}

static void polymost_setShade(int32_t shade)
{
    if (gl.currentShaderProgramID != polymost1CurrentShaderProgramID)
        return;

    if (polymost_usetileshades() != TS_SHADETABLE)
        shade = 0;

    static int32_t lastShade;
    static int32_t lastNumShades;

    if (shade != lastShade)
    {
        lastShade = shade;
        polymost1Shade = shade;
        glUniform1f(polymost1ShadeLoc, polymost1Shade);
    }

    if (numshades != lastNumShades)
    {
        lastNumShades = numshades;
        polymost1NumShades = { (float)numshades, 1.f / numshades };
        glUniform2f(polymost1NumShadesLoc, polymost1NumShades.x, polymost1NumShades.y);
    }
}

void polymost_setVisibility(float visibility)
{
    if (gl.currentShaderProgramID != polymost1CurrentShaderProgramID)
        return;

    if (polymost_usetileshades() != TS_SHADETABLE)
        visibility = -16;

    float visFactor = visibility * fviewingrange * (1.f / (64.f * 65536.f));
    if (visFactor == polymost1VisFactor)
        return;

    polymost1VisFactor = visFactor;
    glUniform1f(polymost1VisFactorLoc, polymost1VisFactor);
}

void polymost_setFogEnabled(char fogEnabled)
{
    if (gl.currentShaderProgramID != polymost1CurrentShaderProgramID || fogEnabled == polymost1FogEnabled)
        return;

    polymost1FogEnabled = fogEnabled;
    glUniform1f(polymost1FogEnabledLoc, polymost1FogEnabled);
}

void polymost_useColorOnly(char useColorOnly)
{
    if (gl.currentShaderProgramID != polymost1CurrentShaderProgramID || useColorOnly == polymost1UseColorOnly)
        return;

    polymost1UseColorOnly = useColorOnly;
    glUniform1f(polymost1UseColorOnlyLoc, polymost1UseColorOnly);
}

void polymost_usePaletteIndexing(char usePaletteIndexing)
{
    if (gl.currentShaderProgramID != polymost1CurrentShaderProgramID || usePaletteIndexing == polymost1UsePalette)
        return;

    polymost1UsePalette = usePaletteIndexing;
    glUniform1f(polymost1UsePaletteLoc, polymost1UsePalette);
}

void polymost_useDetailMapping(char useDetailMapping)
{
    if (gl.currentShaderProgramID != polymost1CurrentShaderProgramID || useDetailMapping == polymost1UseDetailMapping)
        return;

    if (useDetailMapping)
        polymost_setCurrentShaderProgram(polymost1ExtendedShaderProgramID);

    polymost1UseDetailMapping = useDetailMapping;
    glUniform1f(polymost1UseDetailMappingLoc, polymost1UseDetailMapping);
}

void polymost_useGlowMapping(char useGlowMapping)
{
    if (gl.currentShaderProgramID != polymost1CurrentShaderProgramID || useGlowMapping == polymost1UseGlowMapping)
        return;

    if (useGlowMapping)
        polymost_setCurrentShaderProgram(polymost1ExtendedShaderProgramID);

    polymost1UseGlowMapping = useGlowMapping;
    glUniform1f(polymost1UseGlowMappingLoc, polymost1UseGlowMapping);
}

void polymost_npotEmulation(char npotEmulation, float factor, float xOffset)
{
    if (gl.currentShaderProgramID != polymost1CurrentShaderProgramID || npotEmulation == polymost1NPOTEmulation.z)
        return;

    polymost1NPOTEmulation = { xOffset, factor, (float)npotEmulation, 1.f/factor };
    glUniform4f(polymost1NPOTEmulationLoc, polymost1NPOTEmulation.x, polymost1NPOTEmulation.y, polymost1NPOTEmulation.z, polymost1NPOTEmulation.w);
}

void polymost_shadeInterpolate(int32_t shadeInterpolate)
{
    if (gl.currentShaderProgramID != polymost1CurrentShaderProgramID || shadeInterpolate == polymost1ShadeInterpolate)
        return;

    polymost1ShadeInterpolate = shadeInterpolate;
    glUniform1f(polymost1ShadeInterpolateLoc, polymost1ShadeInterpolate);
}

static void polymost_bindPth(pthtyp const * const pPth)
{
    Bassert(pPth);

    vec4f_t texturePosSize = { 0.f, 0.f, 1.f, 1.f };
    vec2f_t halfTexelSize = { 0.f, 0.f };
    if ((pPth->flags & PTH_INDEXED) &&
        !(pPth->flags & PTH_HIGHTILE))
    {
        Tile tile;
        char tileIsPacked = tilepacker_getTile(waloff[pPth->picnum] ? pPth->picnum+1 : 0, &tile);
        //POGO: check the width and height to ensure that the tile hasn't been changed for a user tile that has different dimensions
        if (tileIsPacked &&
            (!waloff[pPth->picnum] ||
             (tile.rect.width >= (uint32_t) tilesiz[pPth->picnum].y &&
              tile.rect.height >= (uint32_t) tilesiz[pPth->picnum].x)))
        {
            texturePosSize = { tile.rect.u*tilesheetSizeRecip,
                               tile.rect.v*tilesheetSizeRecip,
                               tilesiz[pPth->picnum].y*tilesheetSizeRecip,
                               tilesiz[pPth->picnum].x*tilesheetSizeRecip };
            halfTexelSize = tilesheetHalfTexelSize;
        }
    }
    polymost_setTexturePosSize(texturePosSize);
    polymost_setHalfTexelSize(halfTexelSize);
    buildgl_bindTexture(GL_TEXTURE_2D, pPth->glpic);
}

// one-time initialization of OpenGL for polymost
void polymost_clearOrnamentSprites(void);

void polymost_initdrawpoly(void)
{
#if defined USE_GLEXT && !defined EDUKE32_GLES
    if (r_persistentStreamBuffer && ((!glinfo.bufferstorage) || (!glinfo.sync)))
    {
        VLOG_F(LOG_GL, "Unable to use persistent stream buffers: required extensions missing.");
        r_persistentStreamBuffer = 0;
    }
#else
    r_persistentStreamBuffer = 0;
#endif

    drawpolyVertsBufferLength = r_drawpolyVertsBufferLength;
    persistentStreamBuffer = !!r_persistentStreamBuffer;

    drawpolyVertsOffset = 0;
    drawpolyVertsSubBufferIndex = 0;

    if (glIsBuffer(drawpolyVertsID))
        glDeleteBuffers(1, &drawpolyVertsID);

    glGenBuffers(1, &drawpolyVertsID);

    // reset the sync objects, as old ones we had from any last GL context are gone now
    for (int i=0; i<ARRAY_SSIZE(drawpolyVertsSync); i++)
        if (glIsSync(drawpolyVertsSync[i]))
            glDeleteSync(drawpolyVertsSync[i]);

    Bmemset(drawpolyVertsSync, 0, sizeof(drawpolyVertsSync));

    buildgl_bindBuffer(GL_ARRAY_BUFFER, drawpolyVertsID);

    if (persistentStreamBuffer)
    {
        GLbitfield flags = GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT;
        // we want to triple-buffer to avoid having to wait for the buffer to become available again,
        // so triple the buffer size we expect to use
        glBufferStorage(GL_ARRAY_BUFFER, 3*drawpolyVertsBufferLength*sizeof(float)*5, NULL, flags);
        drawpolyVerts = (float*) glMapBufferRange(GL_ARRAY_BUFFER, 0, 3*drawpolyVertsBufferLength*sizeof(float)*5, flags);
    }
    else
    {
        drawpolyVerts = defaultDrawpolyVertsArray;
        glBufferData(GL_ARRAY_BUFFER, drawpolyVertsBufferLength*sizeof(float)*5, NULL, GL_STREAM_DRAW);
    }

    buildgl_bindBuffer(GL_ARRAY_BUFFER, 0);
}

void polymost_glinit()
{
    buildgl_resetStateAccounting();

    glHint(GL_FOG_HINT, GL_NICEST);
    glFogi(GL_FOG_MODE, (r_usenewshading < 2) ? GL_EXP2 : GL_LINEAR);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    if (glinfo.depthclamp)
        buildgl_setEnabled(GL_DEPTH_CLAMP);

    //glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    //glEnable(GL_LINE_SMOOTH);

    polymost_initdrawpoly();

    //POGOTODO: require a max texture size >= 2048
    tilesheetSize = glinfo.maxTextureSize;

#if (defined _MSC_VER) || (!defined BITNESS64)
    if (tilesheetSize > 8192)
        tilesheetSize = 8192;
#endif

    tilesheetSizeRecip = 1.f/tilesheetSize;
    tilesheetHalfTexelSize = { 0.5f/tilesheetSize, 0.5f/tilesheetSize };

    buildgl_resetSamplerObjects();

    vec2_t maxTexDimensions = { tilesheetSize, tilesheetSize };
    char allPacked = false;
    static int numTilesheets = 0;
    //POGO: only pack the tilesheets once
    if (numTilesheets == 0)
    {
        // add a blank texture for tileUID 0
        tilepacker_addTile(0, 2, 2);
        for (picnum32_t picnum = 0; picnum < MAXTILES; ++picnum)
        {
            tilepacker_addTile(picnum+1, (uint32_t) tilesiz[picnum].y, (uint32_t) tilesiz[picnum].x);
        }

        do
        {
            tilepacker_initTilesheet(numTilesheets, tilesheetSize, tilesheetSize);
            allPacked = tilepacker_pack(numTilesheets);
            ++numTilesheets;
        } while (!allPacked && numTilesheets < MAXTILESHEETS);
    }
    for (int i = 0; i < numTilesheets; ++i)
    {
        if (glIsTexture(tilesheetTexIDs[i])) continue;
        glGenTextures(1, tilesheetTexIDs+i);
        buildgl_bindTexture(GL_TEXTURE_2D, tilesheetTexIDs[i]);
        uploadtextureindexed(true, {0, 0}, maxTexDimensions, (intptr_t) NULL);
    }

    const char blankTex[] = {255, 255,
                             255, 255};
    Tile blankTile;
    tilepacker_getTile(0, &blankTile);
    buildgl_bindTexture(GL_TEXTURE_2D, tilesheetTexIDs[blankTile.tilesheetID]);
    uploadtextureindexed(false, {(int32_t) blankTile.rect.u, (int32_t) blankTile.rect.v}, {2, 2}, (intptr_t) blankTex);

    if (!glIsBuffer(quadVertsID))
        glGenBuffers(1, &quadVertsID);
    buildgl_bindBuffer(GL_ARRAY_BUFFER, quadVertsID);
    const float quadVerts[] =
        {
            -0.5f, 1.0f, 0.0f, 0.0f, 1.0f, //top-left
            -0.5f, 0.0f, 0.0f, 0.0f, 0.0f, //bottom-left
             0.5f, 1.0f, 0.0f, 1.0f, 1.0f, //top-right
             0.5f, 0.0f, 0.0f, 1.0f, 0.0f  //bottom-right
        };
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_STATIC_DRAW);

    //specify format/arrangement for vertex positions:
    glVertexAttribPointer(0, 3, GL_FLOAT, false, sizeof(float) * 5, 0);
    //specify format/arrangement for vertex texture coords:
    glVertexAttribPointer(1, 2, GL_FLOAT, false, sizeof(float) * 5, (const void*) (sizeof(float) * 3));

    buildgl_bindBuffer(GL_ARRAY_BUFFER, 0);

#ifdef POLYMOST2
    const char* const POLYMOST2_BASIC_VERTEX_SHADER_CODE =
        "#version 110\n\
         \n\
         // input\n\
         attribute vec3 i_vertPos;\n\
         attribute vec2 i_texCoord;\n\
         uniform mat4 u_mvMatrix;\n\
         uniform mat4 u_projMatrix;\n\
         uniform vec2 u_texOffset;\n\
         uniform vec2 u_texScale;\n\
         \n\
         // output\n\
         varying vec2 v_texCoord;\n\
         varying float v_distance;\n\
         \n\
         void main()\n\
         {\n\
            vec4 eyeCoordPosition = u_mvMatrix * vec4(i_vertPos, 1.0);\n\
            gl_Position = u_projMatrix * eyeCoordPosition;\n\
            \n\
            eyeCoordPosition.xyz /= eyeCoordPosition.w;\n\
            \n\
            v_texCoord = i_texCoord * u_texScale + u_texOffset;\n\
            v_distance = eyeCoordPosition.z;\n\
         }\n";
    const char* const POLYMOST2_BASIC_FRAGMENT_SHADER_CODE =
        "#version 110\n\
         \n\
         varying vec2 v_texCoord;\n\
         uniform sampler2D s_texture;\n\
         uniform sampler2D s_fullBright;\n\
         \n\
         uniform vec4 u_tint;\n\
         uniform float u_alpha;\n\
         \n\
         varying float v_distance;\n\
         uniform vec2 u_fogRange;\n\
         uniform vec4 u_fogColor;\n\
         \n\
         const float c_zero = 0.0;\n\
         const float c_one  = 1.0;\n\
         \n\
         void main()\n\
         {\n\
             vec4 color = texture2D(s_texture, v_texCoord);\n\
             vec4 fullBrightColor = texture2D(s_fullBright, v_texCoord);\n\
             \n\
             float fogFactor = clamp((u_fogRange.y-v_distance)/(u_fogRange.y-u_fogRange.x), c_zero, c_one);\n\
             \n\
             color.rgb = mix(u_fogColor.rgb, color.rgb, fogFactor);\n\
             color.rgb *= u_tint.rgb * u_tint.a * color.a;\n\
             color.rgb = mix(color.rgb, fullBrightColor.rgb, fullBrightColor.a);\n\
             \n\
             color.a *= u_alpha;\n\
             \n\
             gl_FragColor = color;\n\
         }\n";

    polymost2BasicShaderProgramID = glCreateProgram();
    GLuint polymost2BasicVertexShaderID = polymost2_compileShader(GL_VERTEX_SHADER, POLYMOST2_BASIC_VERTEX_SHADER_CODE);
    GLuint polymost2BasicFragmentShaderID = polymost2_compileShader(GL_FRAGMENT_SHADER, POLYMOST2_BASIC_FRAGMENT_SHADER_CODE);
    glBindAttribLocation(polymost2BasicShaderProgramID, 0, "i_vertPos");
    glBindAttribLocation(polymost2BasicShaderProgramID, 1, "i_texCoord");
    glAttachShader(polymost2BasicShaderProgramID, polymost2BasicVertexShaderID);
    glAttachShader(polymost2BasicShaderProgramID, polymost2BasicFragmentShaderID);
    glLinkProgram(polymost2BasicShaderProgramID);

    // Get the attribute/uniform locations
    texSamplerLoc = glGetUniformLocation(polymost2BasicShaderProgramID, "s_texture");
    fullBrightSamplerLoc = glGetUniformLocation(polymost2BasicShaderProgramID, "s_fullBright");
    projMatrixLoc = glGetUniformLocation(polymost2BasicShaderProgramID, "u_projMatrix");
    mvMatrixLoc = glGetUniformLocation(polymost2BasicShaderProgramID, "u_mvMatrix");
    texOffsetLoc = glGetUniformLocation(polymost2BasicShaderProgramID, "u_texOffset");
    texScaleLoc = glGetUniformLocation(polymost2BasicShaderProgramID, "u_texScale");
    tintLoc = glGetUniformLocation(polymost2BasicShaderProgramID, "u_tint");
    alphaLoc = glGetUniformLocation(polymost2BasicShaderProgramID, "u_alpha");
    fogRangeLoc = glGetUniformLocation(polymost2BasicShaderProgramID, "u_fogRange");
    fogColorLoc = glGetUniformLocation(polymost2BasicShaderProgramID, "u_fogColor");
#endif // POLYMOST2

    GLuint polymost1BasicVertexShaderID = 0;
    GLuint polymost1ExtendedFragmentShaderID = 0;
    GLuint polymost1BasicFragmentShaderID = 0;

    if (!glIsProgram(polymost1ExtendedShaderProgramID))
    {
        polymost1ExtendedShaderProgramID = glCreateProgram();

        polymost1BasicVertexShaderID = polymost2_compileShader(GL_VERTEX_SHADER, polymost1Vert);
        polymost1ExtendedFragmentShaderID = polymost2_compileShader(GL_FRAGMENT_SHADER, polymost1FragmentSource());

        glAttachShader(polymost1ExtendedShaderProgramID, polymost1BasicVertexShaderID);
        glAttachShader(polymost1ExtendedShaderProgramID, polymost1ExtendedFragmentShaderID);

        glLinkProgram(polymost1ExtendedShaderProgramID);

        glDetachShader(polymost1ExtendedShaderProgramID, polymost1BasicVertexShaderID);
        glDetachShader(polymost1ExtendedShaderProgramID, polymost1ExtendedFragmentShaderID);
    }

    if (!glIsProgram(polymost1BasicShaderProgramID))
    {
        int const polymost1BasicFragLen = Bstrlen(polymost1FragmentSource());
        auto      polymost1BasicFrag    = (char *)Xmalloc(polymost1BasicFragLen);

        Bmemcpy(polymost1BasicFrag, polymost1FragmentSource(), polymost1BasicFragLen);

        char *extDefineSubstr = Bstrstr(polymost1BasicFrag, " #define POLYMOST1_EXTENDED");

        if (extDefineSubstr)
        {
            //Disable extensions for basic fragment shader
            extDefineSubstr[0] = '/';
            extDefineSubstr[1] = '/';
        }

        polymost1BasicShaderProgramID = glCreateProgram();

        polymost1BasicFragmentShaderID = polymost2_compileShader(GL_FRAGMENT_SHADER, polymost1BasicFrag, polymost1BasicFragLen);

        glAttachShader(polymost1BasicShaderProgramID, polymost1BasicVertexShaderID);
        glAttachShader(polymost1BasicShaderProgramID, polymost1BasicFragmentShaderID);

        glLinkProgram(polymost1BasicShaderProgramID);

        glDetachShader(polymost1BasicShaderProgramID, polymost1BasicVertexShaderID);
        glDetachShader(polymost1BasicShaderProgramID, polymost1BasicFragmentShaderID);

        DO_FREE_AND_NULL(polymost1BasicFrag);
    }

    // GL spec says glDeleteShader() on a shader attached to a program or on a value of 0 are both fine.
    glDeleteShader(polymost1BasicVertexShaderID);
    glDeleteShader(polymost1ExtendedFragmentShaderID);
    glDeleteShader(polymost1BasicFragmentShaderID);

#ifdef USE_OPENXR
    // Normal Polymost programs are initialized above.  The optional probe
    // creates and deletes its own objects, so it cannot alter renderer state.
    polymost_xrShaderProbe();
#endif

    // set defaults
    polymost_setCurrentShaderProgram(polymost1ExtendedShaderProgramID);
    glUniform1i(polymost1TexSamplerLoc, 0);
    glUniform1i(polymost1PalSwapSamplerLoc, 1);
    glUniform1i(polymost1PaletteSamplerLoc, 2);
    glUniform1i(polymost1DetailSamplerLoc, 3);
    glUniform1i(polymost1GlowSamplerLoc, 4);
    polymost_setPalswapSize(256, numshades+1);
    polymost_setCurrentShaderProgram(polymost1BasicShaderProgramID);
    glUniform1i(polymost1TexSamplerLoc, 0);
    glUniform1i(polymost1PalSwapSamplerLoc, 1);
    glUniform1i(polymost1PaletteSamplerLoc, 2);
    buildgl_useShaderProgram(0);

    lastbasepal = -1;
    for (int basepalnum = 0; basepalnum < MAXBASEPALS; ++basepalnum)
        uploadbasepalette(basepalnum);

    for (int palookupnum = 0; palookupnum < MAXPALOOKUPS; ++palookupnum)
        uploadpalswap(palookupnum);

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);

    polymost_resetState();

    texcache_init();
    texcache_openfiles();
    texcache_loadoffsets();

    texcache_setupmemcache();
    texcache_checkgarbage();

    polymost_clearOrnamentSprites();

#if defined EDUKE32_GLES
    Polymost_DetermineTextureFormatSupport();
#endif
}

void polymost_init()
{
    lastbasepal = -1;
    polymost_resetState();
}

////////// VISIBILITY FOG ROUTINES //////////

// only for r_usenewshading < 2 (not preferred)
static void fogcalc_old(int32_t shade, int32_t vis)
{
    float f;

    if (r_usenewshading == 1)
    {
        f = 0.9f * shade;
        f = (vis > 239) ? (float)(gvisibility * (vis - 240 + f)) :
                          (float)(gvisibility * (vis + 16 + f));
    }
    else
    {
        f = (shade < 0) ? shade * 3.5f : shade * .66f;
        f = (vis > 239) ? (float)(gvisibility * ((vis - 240 + f) / (klabs(vis - 256)))) :
                          (float)(gvisibility * (vis + 16 + f));
    }

    fogresult = clamp(f, 0.001f, 100.0f);
}

// For GL_LINEAR fog:
#define FOGDISTCONST 600
#define FULLVIS_BEGIN 2.9e30f
#define FULLVIS_END 3.0e30f

static inline void fogcalc(int32_t shade, int32_t vis, int32_t pal)
{
    fogcol = fogtable[pal];

    if (r_usenewshading < 2)
    {
        fogcalc_old(shade, vis);
        return;
    }

    float combvis = (float) globalvisibility * (uint8_t) (vis+16);

    if (combvis == 0.f)
    {
        if (r_usenewshading == 2 && shade > 0)
        {
            // beg = -D*shade, end = D*(NUMSHADES-1-shade)
            //  => end/beg = -(NUMSHADES-1-shade)/shade
            fogresult = -FULLVIS_BEGIN;
            fogresult2 = FULLVIS_BEGIN * (float)(numshades-1-shade) / shade;
        }
        else
        {
            fogresult  = FULLVIS_BEGIN;
            fogresult2 = FULLVIS_END;
        }
    }
    else if (r_usenewshading == 3 && shade >= numshades-1)
    {
        fogresult = -1;
        fogresult2 = 0;
    }
    else
    {
        combvis = 1.f/combvis;
        fogresult = (r_usenewshading == 3 && shade > 0) ? 0.f : -(FOGDISTCONST * shade) * combvis;
        fogresult2 = (FOGDISTCONST * (numshades-1-shade)) * combvis;
    }
}

#define GL_FOG_MAX 1.0e37f

#ifdef POLYMOST2
void polymost2_calc_fog(int32_t shade, int32_t vis, int32_t pal)
{
    if (nofog) return;

    fogcol = fogtable[pal];

    if (((uint8_t)(vis + 16)) > 0 && g_visibility > 0)
    {
        constexpr GLfloat glfogconstant = 262144.f;
        GLfloat fogrange = (frealmaxshade * glfogconstant) / (((uint8_t)(vis + 16)) * globalvisibility);

        fogresult = 0.f - (((min(shade, 0) - 0.5f) / frealmaxshade) * fogrange); // min() = subtract shades from fog
        fogresult2 = fogrange - (((shade - 0.5f) / frealmaxshade) * fogrange);
    }
    else
    {
        fogresult = 0.f;
        fogresult2 = -GL_FOG_MAX; // hide fog behind the camera
    }
}
#endif // POLYMOST2

void calc_and_apply_fog(int32_t shade, int32_t vis, int32_t pal)
{
    if (nofog) return;

    if (r_usenewshading == 4)
    {
        fogresult = 0.f;
        fogcol = fogtable[pal];

        if (((uint8_t)(vis + 16)) > 0 && globalvisibility > 0)
        {
            constexpr GLfloat glfogconstant = 262144.f;
            GLfloat fogrange = (frealmaxshade * glfogconstant) / (((uint8_t)(vis + 16)) * globalvisibility);

            fogresult = 0.f - (((min(shade, 0) - 0.5f) / frealmaxshade) * fogrange); // min() = subtract shades from fog
            fogresult2 = fogrange - (((shade - 0.5f) / frealmaxshade) * fogrange);
        }
        else
        {
            fogresult = 0.f;
            fogresult2 = -GL_FOG_MAX; // hide fog behind the camera
        }

        glFogf(GL_FOG_START, fogresult);
        glFogf(GL_FOG_END, fogresult2);
        glFogfv(GL_FOG_COLOR, (GLfloat *)&fogcol);

        return;
    }

    fogcalc(shade, vis, pal);
    glFogfv(GL_FOG_COLOR, (GLfloat *)&fogcol);

    if (r_usenewshading < 2)
        glFogf(GL_FOG_DENSITY, fogresult);
    else
    {
        glFogf(GL_FOG_START, fogresult);
        glFogf(GL_FOG_END, fogresult2);
    }
}

void calc_and_apply_fog_factor(int32_t shade, int32_t vis, int32_t pal, float factor)
{
    if (nofog) return;

    if (r_usenewshading == 4)
    {
        fogcol = fogtable[pal];

        if (((uint8_t)(vis + 16)) > 0 && ((((uint8_t)(vis + 16)) / 8.f) + shade) > 0)
        {
            GLfloat normalizedshade = (shade - 0.5f) / frealmaxshade;
            GLfloat fogrange = (((uint8_t)(vis + 16)) / (8.f * frealmaxshade)) + normalizedshade;

            // subtract shades from fog
            if (normalizedshade > 0.f && normalizedshade < 1.f)
                fogrange = (fogrange - normalizedshade) / (1.f - normalizedshade);

            fogresult = -(GL_FOG_MAX * fogrange);
            fogresult2 = GL_FOG_MAX - (GL_FOG_MAX * fogrange);
        }
        else
        {
            fogresult = 0.f;
            fogresult2 = -GL_FOG_MAX; // hide fog behind the camera
        }

        glFogf(GL_FOG_START, fogresult);
        glFogf(GL_FOG_END, fogresult2);
        glFogfv(GL_FOG_COLOR, (GLfloat *)&fogcol);

        return;
    }

    // NOTE: for r_usenewshading >= 2, the fog beginning/ending distance results are
    // unused.
    fogcalc(shade, vis, pal);
    glFogfv(GL_FOG_COLOR, (GLfloat *)&fogcol);

    if (r_usenewshading < 2)
        glFogf(GL_FOG_DENSITY, fogresult*factor);
    else
    {
        glFogf(GL_FOG_START, (GLfloat) FULLVIS_BEGIN);
        glFogf(GL_FOG_END, (GLfloat) FULLVIS_END);
    }
}
////////////////////


static float get_projhack_ratio(void)
{
#ifdef USE_OPENXR
    if (xrProjection.active)
        return 1.f;
#endif

    if ((glprojectionhacks == 1) && !r_yshearing)
    {
        // calculates the extend of the zenith glitch
        float verticalfovtan = (fviewingrange * (windowxy2.y-windowxy1.y) * 5.f) / ((float)yxaspect * (windowxy2.x-windowxy1.x) * 4.f);
        float verticalfov = atanf(verticalfovtan) * (2.f / fPI);
        static constexpr float const maxhorizangle = 0.6361136f; // horiz of 199 in degrees
        float zenglitch = verticalfov + maxhorizangle - 0.95f; // less than 1 because the zenith glitch extends a bit
        if (zenglitch <= 0.f)
            return 1.f;
        float const zenglitchtan = tanf((verticalfov - zenglitch) * (fPI / 2.f));
        static constexpr float const maxcoshoriz = 0.54097117f; // 128/sqrt(128^2+199^2) = cos of an horiz diff of 199
        return 1.f + (((verticalfovtan / zenglitchtan) - 1.f) * ((1.f - Bfabsf(gchang)) / maxcoshoriz ));
    }

    // No projection hacks (legacy or new-aspect)
    return 1.f;
}

static void resizeglcheck(bool clearDebugBuffers = true)
{
#ifndef EDUKE32_GLES
    //FUK
    if (lastglpolygonmode != r_polygonmode)
    {
        lastglpolygonmode = r_polygonmode;
        switch (r_polygonmode)
        {
        default:
        case 0:
            glPolygonMode(GL_FRONT_AND_BACK,GL_FILL); break;
        case 1:
            glPolygonMode(GL_FRONT_AND_BACK,GL_LINE); break;
        case 2:
            glPolygonMode(GL_FRONT_AND_BACK,GL_POINT); break;
        }
    }
    if (r_polygonmode && clearDebugBuffers) //FUK
    {
        glClearColor(1.0,1.0,1.0,0.0);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    }
#else
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
#endif

    const int32_t ourxdimen = (windowxy2.x-windowxy1.x+1);
    float ratio = get_projhack_ratio();
    const int32_t fovcorrect = (int32_t)(ourxdimen*ratio - ourxdimen);

    ratio = 1.f/ratio;

    polymost2d = 0;

    buildgl_setViewport(windowxy1.x-(fovcorrect/2), ydim-(windowxy2.y+1),
                ourxdimen+fovcorrect, windowxy2.y-windowxy1.y+1);

    glMatrixMode(GL_PROJECTION);

    float m[4][4];
    Bmemset(m,0,sizeof(m));
    float nearclip = 4.f / (gxyaspect * gyxscale * 512.f);
    float const farclip = 8.f;
#ifdef USE_OPENXR
    // Hands and held weapons come within a few centimetres of the eyes: a far near plane
    // slices them open (interior faces, fingers seen through the palm).
    static bool const nativeDepthFixture = Bgetenv("EDUKE32_XR_TEST_ZERO_IPD") != nullptr;   // compares depth with native
    if (xrProjection.active && !nativeDepthFixture) nearclip *= 1.f/16.f;
#endif

#ifdef USE_OPENXR
    if (xrProjection.active)
    {
        float const horizontalTan = xrProjection.right - xrProjection.left;
        float const verticalTan = xrProjection.up - xrProjection.down;
        // Keep the zero-IPD covering frustum's vertical multiplication order
        // identical to native Polymost.  This is also the crop scale for an
        // arbitrary asymmetric XR tangent rectangle.
        float const nativeYScale = fxdimen / (fydimen * ratio);
        float const nativeYTan = gvrcorrection / nativeYScale;

        m[0][0] = 2.f * gvrcorrection / horizontalTan;
        m[1][1] = (2.f * nativeYTan / verticalTan) * nativeYScale;
        m[2][0] = -(xrProjection.right + xrProjection.left) / horizontalTan;
        m[2][1] = -(xrProjection.up + xrProjection.down) / verticalTan;
    }
    else
#endif
    {
        m[0][0] = 1.f;
        m[1][1] = fxdimen / (fydimen * ratio);
        m[2][0] = 2.f * ghoriz2 * gstang / fxdimen;
        m[2][1] = 2.f * (ghoriz2 * gctang + ghorizcorrect) / fydimen;
    }
    m[2][2] = (farclip + nearclip) / (farclip - nearclip);
    m[2][3] = 1.f;
    m[3][2] = -(2.f * farclip * nearclip) / (farclip - nearclip);
#ifdef USE_OPENXR
    if (xrOpaque.active && !xrOpaque.rejected && xrOpaque.eye < 2)
    {
        Bmemcpy(xrOpaque.projection[xrOpaque.eye], m, sizeof(m));
        xrOpaque.projectionValid[xrOpaque.eye] = true;
    }
#endif
    glLoadMatrixf(&m[0][0]);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    if (!nofog) polymost_setFogEnabled(true);
}

static void fixtransparency(coltype *dapic, vec2_t dasiz, vec2_t dasiz2, int32_t dameth)
{
    if (!(dameth & DAMETH_MASKPROPS))
        return;

    vec2_t doxy = { dasiz2.x-1, dasiz2.y-1 };

    if (dameth & DAMETH_CLAMPED)
        doxy = { min(doxy.x, dasiz.x), min(doxy.y, dasiz.y) };
    else  dasiz = dasiz2; //Make repeating textures duplicate top/left parts

    dasiz.x--; dasiz.y--; //Hacks for optimization inside loop
    int32_t const naxsiz2 = -dasiz2.x;

    //Set transparent pixels to average color of neighboring opaque pixels
    //Doing this makes bilinear filtering look much better for masked textures (I.E. sprites)
    for (bssize_t y=doxy.y; y>=0; y--)
    {
        coltype * wpptr = &dapic[y*dasiz2.x+doxy.x];

        for (bssize_t x=doxy.x; x>=0; x--,wpptr--)
        {
            if (wpptr->a) continue;

            int r = 0, g = 0, b = 0, j = 0;

            if ((x>     0) && (wpptr[     -1].a)) { r += wpptr[     -1].r; g += wpptr[     -1].g; b += wpptr[     -1].b; j++; }
            if ((x<dasiz.x) && (wpptr[     +1].a)) { r += wpptr[     +1].r; g += wpptr[     +1].g; b += wpptr[     +1].b; j++; }
            if ((y>     0) && (wpptr[naxsiz2].a)) { r += wpptr[naxsiz2].r; g += wpptr[naxsiz2].g; b += wpptr[naxsiz2].b; j++; }
            if ((y<dasiz.y) && (wpptr[dasiz2.x].a)) { r += wpptr[dasiz2.x].r; g += wpptr[dasiz2.x].g; b += wpptr[dasiz2.x].b; j++; }

            switch (j)
            {
            case 1:
                wpptr->r =   r            ; wpptr->g =   g            ; wpptr->b =   b            ; break;
            case 2:
                wpptr->r = ((r   +  1)>>1); wpptr->g = ((g   +  1)>>1); wpptr->b = ((b   +  1)>>1); break;
            case 3:
                wpptr->r = ((r*85+128)>>8); wpptr->g = ((g*85+128)>>8); wpptr->b = ((b*85+128)>>8); break;
            case 4:
                wpptr->r = ((r   +  2)>>2); wpptr->g = ((g   +  2)>>2); wpptr->b = ((b   +  2)>>2); break;
            }
        }
    }
}

#if defined EDUKE32_GLES
// sorted first in increasing order of size, then in decreasing order of quality
static int32_t const texfmts_rgb_mask[] = { GL_RGB5_A1, GL_RGBA, 0 };
static int32_t const texfmts_rgb[] = { GL_RGB565, GL_RGB5_A1, GL_RGB, GL_RGBA, 0 };
static int32_t const texfmts_rgba[] = { GL_RGBA4, GL_RGBA, 0 } ;

static int32_t texfmt_rgb_mask;
static int32_t texfmt_rgb;
static int32_t texfmt_rgba;

#ifdef SUPPORT_ETC

#if defined EDUKE32_IOS
static int32_t const comprtexfmts_rgb[] = { GL_ETC1_RGB8_OES, 0 };
static int32_t const comprtexfmts_rgba[] = { 0 };
static int32_t const comprtexfmts_rgb_mask[] = { 0 };
#else
static int32_t const comprtexfmts_rgb[] =
{
#ifdef GL_COMPRESSED_RGB8_ETC2
    GL_COMPRESSED_RGB8_ETC2,
#endif
#ifdef GL_ETC1_RGB8_OES
    GL_ETC1_RGB8_OES,
#endif
    0
    };
// TODO: waiting on etcpak support for ETC2 with alpha
static int32_t const comprtexfmts_rgba[] = { /*GL_COMPRESSED_RGBA8_ETC2_EAC,*/ 0 };
static int32_t const comprtexfmts_rgb_mask[] = { /*GL_COMPRESSED_RGB8_PUNCHTHROUGH_ALPHA1_ETC2,*/ 0 };
#endif

static int32_t comprtexfmt_rgb_mask;
static int32_t comprtexfmt_rgb;
static int32_t comprtexfmt_rgba;

# ifdef __cplusplus
extern "C" {
# endif
extern uint64_t ProcessRGB(uint8_t const *);
extern uint64_t ProcessRGB_ETC2(uint8_t const *);
# ifdef __cplusplus
}
# endif

typedef uint64_t (*ETCFunction_t)(uint8_t const *);

static ETCFunction_t Polymost_PickETCFunction(int32_t const comprtexfmt)
{
    switch (comprtexfmt)
    {
# ifdef GL_ETC1_RGB8_OES
        case GL_ETC1_RGB8_OES:
            return ProcessRGB;
# endif

# ifdef GL_COMPRESSED_RGB8_ETC2
        case GL_COMPRESSED_RGB8_ETC2:
            return ProcessRGB_ETC2;
# endif

# if 0
        case GL_COMPRESSED_RGBA8_ETC2_EAC:
            fallthrough__;
        case GL_COMPRESSED_RGB8_PUNCHTHROUGH_ALPHA1_ETC2:
            fallthrough__;
# endif

        default:
            return nullptr;
    }
}

#endif

static int Polymost_ConfirmNoGLError(void)
{
    GLenum checkerr, err = GL_NO_ERROR;
    while ((checkerr = glGetError()) != GL_NO_ERROR)
        err = checkerr;

    return err == GL_NO_ERROR;
}

static int32_t Polymost_TryDummyTexture(coltype const * const pic, int32_t const * formats)
{
    while (*formats)
    {
        glTexImage2D(GL_TEXTURE_2D, 0, *formats, 4,4, 0, GL_RGBA, GL_UNSIGNED_BYTE, pic);

        if (Polymost_ConfirmNoGLError())
            return *formats;

        ++formats;
    }

    LOG_F(ERROR, "No texture formats supported?!");

    return 0;
}

#ifdef SUPPORT_ETC
static int32_t Polymost_TryCompressedDummyTexture(coltype const * const pic, int32_t const * formats)
{
    while (*formats)
    {
        ETCFunction_t func = Polymost_PickETCFunction(*formats);
        uint64_t const comprpic = func((uint8_t const *)pic);
        glad_glCompressedTexImage2D(GL_TEXTURE_2D, 0, *formats, 4,4, 0, sizeof(uint64_t), &comprpic);

        if (Polymost_ConfirmNoGLError())
            return *formats;

        ++formats;
    }

    return 0;
}
#endif

static void Polymost_DetermineTextureFormatSupport(void)
{
    // init dummy texture to trigger possible failure of all compression modes
    coltype pic[4*4] = { { 0, 0, 0, 0 } };
    GLuint tex = 0;

    glGenTextures(1, &tex);
    buildgl_bindTexture(GL_TEXTURE_2D, tex);

    texfmt_rgb = Polymost_TryDummyTexture(pic, texfmts_rgb);
    texfmt_rgba = Polymost_TryDummyTexture(pic, texfmts_rgba);
    texfmt_rgb_mask = Polymost_TryDummyTexture(pic, texfmts_rgb_mask);

#ifdef SUPPORT_ETC
    comprtexfmt_rgb = Polymost_TryCompressedDummyTexture(pic, comprtexfmts_rgb);
    comprtexfmt_rgba = Polymost_TryCompressedDummyTexture(pic, comprtexfmts_rgba);
    comprtexfmt_rgb_mask = Polymost_TryCompressedDummyTexture(pic, comprtexfmts_rgb_mask);
#endif

    glDeleteTextures(1, &tex);
}
#endif

static void Polymost_SendTexToDriver(int32_t const doalloc,
                                     vec2_t const siz,
                                     int32_t const texfmt,
                                     coltype const * const pic,
                                     int32_t const intexfmt,
#if defined EDUKE32_GLES && defined SUPPORT_ETC
                                     int32_t const comprtexfmt,
                                     int32_t const texcompress_ok,
#endif
                                     int32_t const level)
{
#if defined EDUKE32_GLES && defined SUPPORT_ETC
    if (texcompress_ok && comprtexfmt && (siz.x & 3) == 0 && (siz.y & 3) == 0)
    {
        size_t const picLength = siz.x * siz.y;
        size_t const fourRows = siz.x << 2u;
        GLsizei const imageSize = picLength >> 1u; // 4x4 pixels --> 8 bytes
        uint8_t * const comprpic = (uint8_t *)Xaligned_alloc(8, imageSize);

        ETCFunction_t func = Polymost_PickETCFunction(comprtexfmt);

        coltype buf[4*4];
        uint64_t * out = (uint64_t *)comprpic;
        for (coltype const * row = pic, * const pic_end = pic + picLength; row < pic_end; row += fourRows)
            for (coltype const * block = row, * const row_end = row + siz.x; block < row_end; block += 4)
            {
                buf[0] = block[0];
                buf[1] = block[siz.x];
                buf[2] = block[siz.x*2];
                buf[3] = block[siz.x*3];
                buf[4] = block[1];
                buf[5] = block[siz.x+1];
                buf[6] = block[siz.x*2+1];
                buf[7] = block[siz.x*3+1];
                buf[8] = block[2];
                buf[9] = block[siz.x+2];
                buf[10] = block[siz.x*2+2];
                buf[11] = block[siz.x*3+2];
                buf[12] = block[3];
                buf[13] = block[siz.x+3];
                buf[14] = block[siz.x*2+3];
                buf[15] = block[siz.x*3+3];

                *out++ = func((uint8_t const *)buf);
            }

        if (doalloc & 1)
            glad_glCompressedTexImage2D(GL_TEXTURE_2D, level, comprtexfmt, siz.x,siz.y, 0, imageSize, comprpic);
        else
            glad_glCompressedTexSubImage2D(GL_TEXTURE_2D, level, 0,0, siz.x,siz.y, comprtexfmt, imageSize, comprpic);

        Xaligned_free(comprpic);

        return;
    }
#endif

#if B_BIG_ENDIAN
    GLenum type = GL_UNSIGNED_INT_8_8_8_8;
#else
    GLenum type = GL_UNSIGNED_INT_8_8_8_8_REV;
#endif
    if (doalloc & 1)
        glTexImage2D(GL_TEXTURE_2D, level, intexfmt, siz.x,siz.y, 0, texfmt, type, pic);
    else
        glTexSubImage2D(GL_TEXTURE_2D, level, 0,0, siz.x,siz.y, texfmt, type, pic);
}

void uploadtexture(int32_t doalloc, vec2_t siz, int32_t texfmt,
                   coltype *pic, vec2_t tsiz, int32_t dameth)
{
#ifdef USE_OPENXR
    polymost_xrTextureMutation();
#endif
    const int artimmunity = !!(dameth & DAMETH_ARTIMMUNITY);
    const int hi = !!(dameth & DAMETH_HI);
    const int nodownsize = !!(dameth & DAMETH_NODOWNSIZE) || artimmunity;
    const int nomiptransfix  = !!(dameth & DAMETH_NOFIX);
    const int texcompress_ok = !(dameth & DAMETH_NOTEXCOMPRESS) && (glusetexcompr == 2 || (glusetexcompr && !artimmunity));

#if !defined EDUKE32_GLES
    int32_t intexfmt;
    if (texcompress_ok && glinfo.texcompr)
        intexfmt = GL_COMPRESSED_RGBA;
    else
        intexfmt = GL_RGBA8;
#else
    const int hasalpha  = !!(dameth & (DAMETH_HASALPHA|DAMETH_ONEBITALPHA));
    const int onebitalpha  = !!(dameth & DAMETH_ONEBITALPHA);

    int32_t const intexfmt = hasalpha ? (onebitalpha ? texfmt_rgb_mask : texfmt_rgba) : texfmt_rgb;
#ifdef SUPPORT_ETC
    int32_t const comprtexfmt = hasalpha ? (onebitalpha ? comprtexfmt_rgb_mask : comprtexfmt_rgba) : comprtexfmt_rgb;
#else
    (void)texcompress_ok;
#endif
#endif

    dameth &= ~DAMETH_UPLOADTEXTURE_MASK;

    if (gltexmaxsize <= 0)
    {
        GLint i = glinfo.maxTextureSize;
        if (!i) gltexmaxsize = 6;   // 2^6 = 64 == default GL max texture size
        else
        {
            gltexmaxsize = 0;
            for (; i>1; i>>=1) gltexmaxsize++;
#ifdef EDUKE32_GLES
            while ((1<<(gltexmaxsize-1)) > xdim)
                gltexmaxsize--;
#endif
        }
    }

    gltexmiplevel = max(0, min(gltexmaxsize-1, gltexmiplevel));

    int miplevel = gltexmiplevel;

    while ((siz.x >> miplevel) > (1 << gltexmaxsize) || (siz.y >> miplevel) > (1 << gltexmaxsize))
        miplevel++;

    if (hi && !nodownsize && r_downsize > miplevel)
        miplevel = r_downsize;

    // don't use mipmaps if mipmapping is disabled
    //POGO: until the texcacheheader can be updated, generate the mipmaps texcache expects if it's enabled
    if (!glusetexcache &&
        (glfiltermodes[gltexfiltermode].min == GL_NEAREST ||
         glfiltermodes[gltexfiltermode].min == GL_LINEAR))
    {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    }

    if (!miplevel)
        Polymost_SendTexToDriver(doalloc, siz, texfmt, pic,
                                 intexfmt,
#if defined EDUKE32_GLES && defined SUPPORT_ETC
                                 comprtexfmt,
                                 texcompress_ok,
#endif
                                 0);

    // don't generate mipmaps if we're not going to use them
    if (!glusetexcache &&
        (glfiltermodes[gltexfiltermode].min == GL_NEAREST ||
         glfiltermodes[gltexfiltermode].min == GL_LINEAR))
    {
        return;
    }

    vec2_t siz2 = siz;

    for (bssize_t j=1; (siz2.x > 1) || (siz2.y > 1); j++)
    {
        vec2_t const siz3 = { max(1, siz2.x >> 1), max(1, siz2.y >> 1) };  // this came from the GL_ARB_texture_non_power_of_two spec
        //x3 = ((x2+1)>>1); y3 = ((y2+1)>>1);

        for (bssize_t y=0; y<siz3.y; y++)
        {
            coltype *wpptr = &pic[y*siz3.x];
            coltype const *rpptr = &pic[(y<<1)*siz2.x];

            for (bssize_t x=0; x<siz3.x; x++,wpptr++,rpptr+=2)
            {
                int32_t r=0, g=0, b=0, a=0, k=0;

                if (rpptr[0].a)                  { r += rpptr[0].r; g += rpptr[0].g; b += rpptr[0].b; a += rpptr[0].a; k++; }
                if ((x+x+1 < siz2.x) && (rpptr[1].a)) { r += rpptr[1].r; g += rpptr[1].g; b += rpptr[1].b; a += rpptr[1].a; k++; }
                if (y+y+1 < siz2.y)
                {
                    if ((rpptr[siz2.x].a)) { r += rpptr[siz2.x  ].r; g += rpptr[siz2.x  ].g; b += rpptr[siz2.x  ].b; a += rpptr[siz2.x  ].a; k++; }
                    if ((x+x+1 < siz2.x) && (rpptr[siz2.x+1].a)) { r += rpptr[siz2.x+1].r; g += rpptr[siz2.x+1].g; b += rpptr[siz2.x+1].b; a += rpptr[siz2.x+1].a; k++; }
                }
                switch (k)
                {
                case 0:
                case 1:
                    wpptr->r = r; wpptr->g = g; wpptr->b = b; wpptr->a = a; break;
                case 2:
                    wpptr->r = ((r+1)>>1); wpptr->g = ((g+1)>>1); wpptr->b = ((b+1)>>1); wpptr->a = ((a+1)>>1); break;
                case 3:
                    wpptr->r = ((r*85+128)>>8); wpptr->g = ((g*85+128)>>8); wpptr->b = ((b*85+128)>>8); wpptr->a = ((a*85+128)>>8); break;
                case 4:
                    wpptr->r = ((r+2)>>2); wpptr->g = ((g+2)>>2); wpptr->b = ((b+2)>>2); wpptr->a = ((a+2)>>2); break;
                default:
                    EDUKE32_UNREACHABLE_SECTION(break);
                }
                //if (wpptr->a) wpptr->a = 255;
            }
        }

        if (!nomiptransfix)
        {
            vec2_t const tsizzle = { (tsiz.x + (1 << j)-1) >> j, (tsiz.y + (1 << j)-1) >> j };

            fixtransparency(pic, tsizzle, siz3, dameth);
        }

        if (j >= miplevel)
            Polymost_SendTexToDriver(doalloc, siz3, texfmt, pic,
                                     intexfmt,
#if defined EDUKE32_GLES && defined SUPPORT_ETC
                                     comprtexfmt,
                                     texcompress_ok,
#endif
                                     j - miplevel);

        siz2 = siz3;
    }
}

void uploadtextureindexed(int32_t doalloc, vec2_t offset, vec2_t siz, intptr_t tile)
{
#ifdef USE_OPENXR
    polymost_xrTextureMutation();
#endif
    if (doalloc & 1)
    {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 1.f);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, siz.y, siz.x, 0, GL_RED, GL_UNSIGNED_BYTE, (void*) tile);
    }
    else
    {
        glTexSubImage2D(GL_TEXTURE_2D, 0, offset.x, offset.y, siz.y, siz.x, GL_RED, GL_UNSIGNED_BYTE, (void*) tile);
    }
}

void uploadbasepalette(int32_t basepalnum)
{
#ifdef USE_OPENXR
    polymost_xrTextureMutation();
#endif
    if (!polymost1BasicShaderProgramID)
    {
        //POGO: if we haven't initialized properly yet, we shouldn't be uploading base palettes
        return;
    }
    if (!basepaltable[basepalnum])
    {
        return;
    }

    //POGO: this is only necessary for GL fog/vertex color shade compatibility, since those features don't index into shade tables
    uint8_t basepalWFullBrightInfo[4*256];
    for (int i = 0; i < 256; ++i)
    {
        basepalWFullBrightInfo[i*4] = basepaltable[basepalnum][i*3];
        basepalWFullBrightInfo[i*4+1] = basepaltable[basepalnum][i*3+1];
        basepalWFullBrightInfo[i*4+2] = basepaltable[basepalnum][i*3+2];
        basepalWFullBrightInfo[i*4+3] = 0-!!bitmap_test(PaletteIndexFullbright, i);
    }

    char allocateTexture = !paletteTextureIDs[basepalnum];
    if (allocateTexture)
    {
        glGenTextures(1, &paletteTextureIDs[basepalnum]);
    }
    buildgl_bindTexture(GL_TEXTURE_2D, paletteTextureIDs[basepalnum]);
    if (allocateTexture)
    {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 1.f);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 256, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, basepalWFullBrightInfo);
    }
    else
    {
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 1, GL_RGBA, GL_UNSIGNED_BYTE, basepalWFullBrightInfo);
    }
}

void uploadpalswap(int32_t palookupnum)
{
#ifdef USE_OPENXR
    polymost_xrTextureMutation();
#endif
    if (!polymost1BasicShaderProgramID)
    {
        //POGO: if we haven't initialized properly yet, we shouldn't be uploading palette swap tables
        return;
    }
    if (!palookup[palookupnum])
    {
        return;
    }

    char allocateTexture = !palswapTextureID;
    if (allocateTexture)
    {
        glGenTextures(1, &palswapTextureID);
    }
    buildgl_bindTexture(GL_TEXTURE_2D, palswapTextureID);
    if (allocateTexture)
    {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 1.f);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, PALSWAP_TEXTURE_SIZE, PALSWAP_TEXTURE_SIZE, 0, GL_RED, GL_UNSIGNED_BYTE, NULL);
    }

    int32_t column = palookupnum%(PALSWAP_TEXTURE_SIZE/256);
    int32_t row = palookupnum/(PALSWAP_TEXTURE_SIZE/256);
    int32_t rowOffset = (numshades+1)*row;
    if (rowOffset > PALSWAP_TEXTURE_SIZE)
    {
        LOG_F(ERROR, "palswap data too large for tilesheet!");
        return;
    }
    //POGO: There was a reason why having an extra row of black pixels was necessary along the edge of the palswap (I believe it affected a particular IHV/GPU).
    //      It may be worth investigating what this reason was again, but for now, make sure we properly initialize this row.
    static char blackPixels256[256] = {0};
    glTexSubImage2D(GL_TEXTURE_2D, 0, 256*column, rowOffset+numshades, 256, 1, GL_RED, GL_UNSIGNED_BYTE, blackPixels256);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 256*column, rowOffset, 256, numshades, GL_RED, GL_UNSIGNED_BYTE, palookup[palookupnum]);
}


#if 0
// TODO: make configurable
static int32_t tile_is_sky(picnum32_t tilenum)
{
    return return (tilenum >= 78 /*CLOUDYOCEAN*/ && tilenum <= 99 /*REDSKY2*/);
}
# define clamp_if_tile_is_sky(x, y) (tile_is_sky(x) ? (y) : GL_REPEAT)
#else
# define clamp_if_tile_is_sky(x, y) (GL_REPEAT)
#endif


static void polymost_setuptexture(const int32_t dameth, int filter)
{
    gltexfiltermode = clamp(gltexfiltermode, 0, NUMGLFILTERMODES-1);

    if (filter == -1)
        filter = gltexfiltermode;

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, glfiltermodes[filter].mag);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, glfiltermodes[filter].min);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, polymost_getanisotropy((dameth & DAMETH_INDEXED) == 0));

    if (!(dameth & DAMETH_CLAMPED))
    {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, clamp_if_tile_is_sky(dapic, GL_CLAMP_TO_EDGE));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    }
    else
    {
        // For sprite textures, clamping looks better than wrapping
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
}

static void gloadtile_art_indexed(picnum32_t dapic, int32_t dameth, pthtyp *pth, int32_t doalloc)
{
    vec2_16_t const & tsizart = tilesiz[dapic];
    vec2_t siz = { tsizart.x, tsizart.y };
    //POGOTODO: npoty
    char npoty = 0;

    //POGOTODO: if !glinfo.texnpot, then we could allocate a texture of the pow2 size, and then populate the subportion using buffersubdata func
    //if (!glinfo.texnpot)

    Tile tile = {};
    if (waloff[dapic])
    {
        char tileIsPacked = tilepacker_getTile(dapic+1, &tile);
        if (tileIsPacked)
        {
            if (tile.rect.width >= (uint32_t) tsizart.y &&
                tile.rect.height >= (uint32_t) tsizart.x)
            {
                if (pth->glpic != 0 &&
                    pth->glpic != tilesheetTexIDs[tile.tilesheetID])
                {
                    //POGO: we have a separate texture for this tile, but we want to merge it back into the tilesheet
                    glDeleteTextures(1, &pth->glpic);
                }
                pth->glpic = tilesheetTexIDs[tile.tilesheetID];
                doalloc = false;
            } else if (pth->glpic == tilesheetTexIDs[tile.tilesheetID])
            {
                //POGO: we're reloading an invalidated art tile that has changed dimensions and no longer fits into our original tilesheet
                doalloc = true;
            }
        } else
        {
            Tile blankTile = {};
            tilepacker_getTile(0, &blankTile);
            if (pth->glpic == tilesheetTexIDs[blankTile.tilesheetID])
            {
                //POGO: we're reloading an invalidated art tile that had previously been added to the texcache while !waloff[dapic]
                doalloc = true;
            }
        }

        if (doalloc)
            glGenTextures(1, (GLuint *)&pth->glpic);

        buildgl_bindTexture(GL_TEXTURE_2D, pth->glpic);

        if (doalloc)
            polymost_setuptexture(dameth, -1);
        else if (!tileIsPacked && siz != pth->siz)
        {
            //POGO: resize our texture to match the tile data
            doalloc = true;
        }

        uploadtextureindexed(doalloc, {(int32_t) tile.rect.u, (int32_t) tile.rect.v}, siz, waloff[dapic]);
    }
    else
    {
        tilepacker_getTile(0, &tile);
        pth->glpic = tilesheetTexIDs[tile.tilesheetID];
    }

    pth->picnum = dapic;
    pth->palnum = 0;
    pth->shade = 0;
    pth->effects = 0;
    pth->flags = TO_PTH_CLAMPED(dameth) | TO_PTH_NOTRANSFIX(dameth) | (PTH_HASALPHA|PTH_ONEBITALPHA) | (npoty*PTH_NPOTWALL) | PTH_INDEXED;
    pth->hicr = NULL;
    pth->siz = siz;
}

void gloadtile_art(picnum32_t dapic, int32_t dapal, int32_t tintpalnum, int32_t dashade, int32_t dameth, pthtyp *pth, int32_t doalloc)
{
    if (dameth & DAMETH_INDEXED)
    {
        return gloadtile_art_indexed(dapic, dameth, pth, doalloc);
    }

    static int32_t fullbrightloadingpass = 0;
    vec2_16_t const & tsizart = tilesiz[dapic];
    vec2_t siz = { 0, 0 }, tsiz = { tsizart.x, tsizart.y };
    int const picdim = tsiz.x*tsiz.y;
    char hasalpha = 0, hasfullbright = 0;
    char npoty = 0;

    texcacheheader cachead;
    char texcacheid[BMAX_PATH];
    {
        // Absolutely disgusting.
        uint32_t firstint = 0;
        if (waloff[dapic])
            Bmemcpy(&firstint, (void *)waloff[dapic], min(4, picdim));
        sprintf(texcacheid, "%08x", firstint);
    }
    texcache_calcid(texcacheid, texcacheid, picdim | ((unsigned)dapal<<24u), DAMETH_NARROW_MASKPROPS(dameth) | ((unsigned)dapic<<8u) | ((unsigned)dashade<<24u), tintpalnum);
    int32_t gotcache = texcache_readtexheader(texcacheid, &cachead, 0);

    if (gotcache && !texcache_loadtile(&cachead, &doalloc, pth))
    {
        hasalpha = !!(cachead.flags & CACHEAD_HASALPHA);
        hasfullbright = !!(cachead.flags & CACHEAD_HASFULLBRIGHT);
        npoty = !!(cachead.flags & CACHEAD_NPOTWALL);
    }
    else
    {
        if (!glinfo.texnpot)
        {
            for (siz.x = 1; siz.x < tsiz.x; siz.x += siz.x) { }
            for (siz.y = 1; siz.y < tsiz.y; siz.y += siz.y) { }
        }
        else
        {
            if ((tsiz.x|tsiz.y) == 0)
                siz.x = siz.y = 1;
            else
                siz = tsiz;
        }

        coltype *pic = (coltype *)Xmalloc(siz.x*siz.y*sizeof(coltype));

        if (!waloff[dapic])
        {
            //Force invalid textures to draw something - an almost purely transparency texture
            //This allows the Z-buffer to be updated for mirrors (which are invalidated textures)
            pic[0].r = pic[0].g = pic[0].b = 0; pic[0].a = 1;
            tsiz.x = tsiz.y = 1; hasalpha = 1;
        }
        else
        {
            const int dofullbright = !(picanm[dapic].sf & PICANM_NOFULLBRIGHT_BIT) && !(globalflags & GLOBAL_NO_GL_FULLBRIGHT);

            for (bssize_t y = 0; y < siz.y; y++)
            {
                coltype *wpptr = &pic[y * siz.x];
                int32_t y2 = (y < tsiz.y) ? y : y - tsiz.y;

                for (bssize_t x = 0; x < siz.x; x++, wpptr++)
                {
                    int32_t dacol;
                    int32_t x2 = (x < tsiz.x) ? x : x-tsiz.x;

                    if ((dameth & DAMETH_CLAMPED) && (x >= tsiz.x || y >= tsiz.y)) //Clamp texture
                    {
                        wpptr->r = wpptr->g = wpptr->b = wpptr->a = 0;
                        continue;
                    }

                    dacol = *(char *)(waloff[dapic]+x2*tsiz.y+y2);

                    if (dacol == 255)
                    {
                        wpptr->a = 0;
                        hasalpha = 1;
                    }
                    else
                        wpptr->a = 255;

                    char *p = (char *)(palookup[dapal])+(int32_t)(dashade<<8);
                    dacol = (uint8_t)p[dacol];

                    if (!fullbrightloadingpass)
                    {
                        // regular texture
                        if (bitmap_test(PaletteIndexFullbright, dacol) && dofullbright)
                            hasfullbright = 1;
                    }
                    else
                    {
                        // texture with only fullbright areas
                        if (!bitmap_test(PaletteIndexFullbright, dacol))    // regular colors
                        {
                            wpptr->a = 0;
                            hasalpha = 1;
                        }
                    }

                    bricolor((palette_t *)wpptr, dacol);

                    if (!fullbrightloadingpass && tintpalnum >= 0)
                    {
                        hictinting_applypixcolor(wpptr, tintpalnum, true);
                    }

                    //swap r & b so that we deal with the data as BGRA
                    uint8_t tmpR = wpptr->r;
                    wpptr->r = wpptr->b;
                    wpptr->b = tmpR;
                }
            }
        }

        if (doalloc) glGenTextures(1,(GLuint *)&pth->glpic); //# of textures (make OpenGL allocate structure)
        buildgl_bindTexture(GL_TEXTURE_2D, pth->glpic);

        fixtransparency(pic,tsiz,siz,dameth);

        if (picanm[dapic].tileflags & TILEFLAGS_TRUENPOT)
        {
            npoty = 0;
        }
        else if (polymost_want_npotytex(dameth, siz.y) && tsiz.x == siz.x && tsiz.y == siz.y)  // XXX
        {
            const int32_t nextpoty = 1 << ((picsiz[dapic] >> 4) + 1);
            const int32_t ydif = nextpoty - siz.y;
            coltype *paddedpic;

            Bassert(ydif < siz.y);

            paddedpic = (coltype *)Xrealloc(pic, siz.x * nextpoty * sizeof(coltype));

            pic = paddedpic;
            Bmemcpy(&pic[siz.x * siz.y], pic, siz.x * ydif * sizeof(coltype));
            siz.y = tsiz.y = nextpoty;

            npoty = 1;
        }

        if (!doalloc)
        {
            vec2_t pthSiz2 = pth->siz;
            if (!glinfo.texnpot)
            {
                for (pthSiz2.x = 1; pthSiz2.x < pth->siz.x; pthSiz2.x += pthSiz2.x) { }
                for (pthSiz2.y = 1; pthSiz2.y < pth->siz.y; pthSiz2.y += pthSiz2.y) { }
            }
            else
            {
                if ((pthSiz2.x|pthSiz2.y) == 0)
                    pthSiz2.x = pthSiz2.y = 1;
                else
                    pthSiz2 = pth->siz;
            }
            if (siz.x > pthSiz2.x ||
                siz.y > pthSiz2.y)
            {
                //POGO: grow our texture to hold the tile data
                doalloc = true;
            }
        }
        uploadtexture(doalloc, siz, GL_BGRA, pic, tsiz,
                      dameth | DAMETH_ARTIMMUNITY |
                      ((dapic >= MAXUSERTILES) * (DAMETH_NOTEXCOMPRESS|DAMETH_NODOWNSIZE)) | /* never process these short-lived tiles */
                      (hasfullbright * DAMETH_HASFULLBRIGHT) |
                      (npoty * DAMETH_NPOTWALL) |
                      (hasalpha * (DAMETH_HASALPHA|DAMETH_ONEBITALPHA)));

        Xfree(pic);
    }

    polymost_setuptexture(dameth, -1);

    pth->picnum = dapic;
    pth->palnum = dapal;
    pth->shade = dashade;
    pth->effects = 0;
    pth->flags = TO_PTH_CLAMPED(dameth) | TO_PTH_NOTRANSFIX(dameth) | (hasalpha*(PTH_HASALPHA|PTH_ONEBITALPHA)) | (npoty*PTH_NPOTWALL);
    pth->hicr = NULL;
    pth->siz = tsiz;

#if defined USE_GLEXT && !defined EDUKE32_GLES
    if (!gotcache && glinfo.texcompr && glusetexcache && glusetexcompr == 2 && dapic < MAXUSERTILES)
    {
        cachead.quality = 0;
        cachead.xdim = tsiz.x;
        cachead.ydim = tsiz.y;

        cachead.flags = (check_nonpow2(siz.x) || check_nonpow2(siz.y)) * CACHEAD_NONPOW2 |
                        npoty * CACHEAD_NPOTWALL |
                        hasalpha * CACHEAD_HASALPHA | hasfullbright * CACHEAD_HASFULLBRIGHT | CACHEAD_NODOWNSIZE;

        texcache_writetex_fromdriver(texcacheid, &cachead);
    }
#endif

    if (hasfullbright && !fullbrightloadingpass)
    {
        // Load the ONLY texture that'll be assembled with the regular one to
        // make the final texture with fullbright pixels.
        fullbrightloadingpass = 1;

        if (!pth->ofb)
            pth->ofb = (pthtyp *)Xcalloc(1,sizeof(pthtyp));

        pth->flags |= PTH_HASFULLBRIGHT;

        gloadtile_art(dapic, dapal, -1, 0, (dameth & ~DAMETH_MASKPROPS) | DAMETH_MASK, pth->ofb, 1);

        fullbrightloadingpass = 0;
    }
}

int gloadtile_willprint;

static bool gloadtile_mdloadskin_check(char *fn, int32_t picfillen, vec2_t *const tsiz, vec2_t *const siz, int *isart)
{
    *isart = 0;
    int32_t const length = kpzbufload(fn);
    if (length == 0)
        return false;

    // tsizx/y = replacement texture's natural size
    // xsiz/y = 2^x size of replacement

#ifdef WITHKPLIB
    kpgetdim(kpzbuf, picfillen, &tsiz->x, &tsiz->y);
#endif

    if (tsiz->x == 0 || tsiz->y == 0)
    {
        if (artCheckUnitFileHeader((uint8_t*)kpzbuf, picfillen))
            return false;

        *tsiz = { B_LITTLE16(B_UNBUF16(&kpzbuf[16])), B_LITTLE16(B_UNBUF16(&kpzbuf[18])) };

        if (tsiz->x == 0 || tsiz->y == 0)
            return false;

        *isart = 1;
    }

    if (!glinfo.texnpot)
    {
        for (siz->x = 1; siz->x < tsiz->x; siz->x += siz->x) {}
        for (siz->y = 1; siz->y < tsiz->y; siz->y += siz->y) {}
    }
    else
        *siz = *tsiz;

    if (*isart)
    {
        if (tsiz->x * tsiz->y + ARTv1_UNITOFFSET > picfillen)
            return false;
    }

    return true;
}

uint8_t *gloadindexedtile_mdloadskin_shared(char *fn, int32_t picfillen, vec2_t *const tsiz, vec2_t *const siz, hicreplctyp* hicr)
{
    int32_t isart;
    if (!gloadtile_mdloadskin_check(fn, picfillen, tsiz, siz, &isart))
        return nullptr;

    uint8_t *pic = (uint8_t *)Xcalloc(tsiz->x, tsiz->y);

    if (isart)
    {
        Bmemcpy(pic, &kpzbuf[ARTv1_UNITOFFSET], tsiz->x * tsiz->y);
    }
#ifdef WITHKPLIB
    else
    {
        int32_t const bytesperline = tsiz->x * sizeof(coltype);
        coltype *temppic = (coltype *)Xcalloc(tsiz->y, bytesperline);
        if (kprender(kpzbuf,picfillen,(intptr_t)temppic,bytesperline,tsiz->x,tsiz->y))
        {
            Xfree(pic);
            Xfree(temppic);
            return nullptr; //-2;
        }

        paletteFlushClosestColor();

        int alphacut = clamp((int)(255.f - 255.f * hicr->alphacut), 0, 255);

        for (int j = 0; j < tsiz->y; ++j)
        {
            int const ofs = j * tsiz->x;
            for (int i = 0; i < tsiz->x; ++i)
            {
                coltype const *const col = &temppic[ofs + i];
                pic[(i * tsiz->y) + j] =
                (col->a < alphacut) ? 255 : paletteGetClosestColorUpToIndex(col->b, col->g, col->r, 254);
            }
        }
        Xfree(temppic);
    }
#endif
    return pic;
}

coltype *gloadtruecolortile_mdloadskin_shared(char *fn, int32_t picfillen, vec2_t *const tsiz, vec2_t *const siz, char *const onebitalpha, polytintflags_t effect,
                                             int32_t dapalnum, char *const al)
{
    int32_t isart;
    if (!gloadtile_mdloadskin_check(fn, picfillen, tsiz, siz, &isart))
        return nullptr;

    int32_t const bytesperline = siz->x * sizeof(coltype);
    coltype* pic = (coltype*)Xcalloc(siz->y, bytesperline);

    static coltype* lastpic = NULL;
    static char* lastfn = NULL;
    static int32_t lastsize = 0;

    if (lastpic && lastfn && !Bstrcmp(lastfn, fn))
    {
        gloadtile_willprint = 1;
        Bmemcpy(pic, lastpic, siz->x * siz->y * sizeof(coltype));
    }
    else
    {
        if (isart)
        {
            artConvertRGB((palette_t*)pic, (uint8_t*)&kpzbuf[ARTv1_UNITOFFSET], siz->x, tsiz->x, tsiz->y);
        }
#ifdef WITHKPLIB
        else
        {
            if (kprender(kpzbuf, picfillen, (intptr_t)pic, bytesperline, siz->x, siz->y))
            {
                Xfree(pic);
                return nullptr;// -2;
            }
        }
#endif

        gloadtile_willprint = 2;

        if (hicprecaching)
        {
            lastfn = fn;  // careful...
            if (!lastpic)
            {
                lastpic = (coltype*)Xmalloc(siz->x * siz->y * sizeof(coltype));
                lastsize = siz->x * siz->y;
            }
            else if (lastsize < siz->x * siz->y)
            {
                Xfree(lastpic);
                lastpic = (coltype*)Xmalloc(siz->x * siz->y * sizeof(coltype));
            }
            if (lastpic)
                Bmemcpy(lastpic, pic, siz->x * siz->y * sizeof(coltype));
        }
        else if (lastpic)
        {
            DO_FREE_AND_NULL(lastpic);
            lastfn = NULL;
            lastsize = 0;
        }
    }

    char* cptr = britable[gammabrightness ? 0 : curbrightness];

    for (bssize_t y = 0, j = 0; y < tsiz->y; ++y, j += siz->x)
    {
        coltype tcol, * rpptr = &pic[j];

        for (bssize_t x = 0; x < tsiz->x; ++x)
        {
            tcol.b = cptr[rpptr[x].b];
            tcol.g = cptr[rpptr[x].g];
            tcol.r = cptr[rpptr[x].r];
            *al &= tcol.a = rpptr[x].a;
            *onebitalpha &= tcol.a == 0 || tcol.a == 255;

            if (effect)
                hictinting_applypixcolor(&tcol, dapalnum, false);

            rpptr[x] = tcol;
        }
    }

    return pic;
}

int32_t gloadtile_hi(picnum32_t dapic, int32_t dapalnum, int32_t facen, hicreplctyp* hicr,
                            int32_t dameth, pthtyp *pth, int32_t doalloc, polytintflags_t effect)
{
    if (!hicr) return -1;

    char *fn;

    if (facen > 0)
    {
        if (!hicr->skybox || facen > 6 || !hicr->skybox->face[facen-1])
            return -1;

        fn = hicr->skybox->face[facen-1];
    }
    else
    {
        if (!hicr->filename)
            return -1;

        fn = hicr->filename;
    }

    buildvfs_kfd filh;
    if (EDUKE32_PREDICT_FALSE((filh = kopen4load(fn, 0)) == buildvfs_kfd_invalid))
    {
        LOG_F(ERROR, "File %s not found.", fn);
        return -2;
    }

    int32_t picfillen = kfilelength(filh);
    kclose(filh);	// FIXME: shouldn't have to do this. bug in cache1d.c

    int32_t startticks = timerGetTicks();

    char onebitalpha = 1;
    char hasalpha;
    texcacheheader cachead;
    char texcacheid[BMAX_PATH];
    texcache_calcid(texcacheid, fn, picfillen+(dapalnum<<8), DAMETH_NARROW_MASKPROPS(dameth), effect & HICTINT_IN_MEMORY);
    int32_t gotcache = texcache_readtexheader(texcacheid, &cachead, 0);
    vec2_t siz = { 0, 0 }, tsiz = { 0, 0 };
    int32_t indexed = (hicr->flags & HICR_INDEXED) && (dameth & DAMETH_INDEXED);

    if (!indexed && gotcache && !texcache_loadtile(&cachead, &doalloc, pth))
    {
        tsiz = { cachead.xdim, cachead.ydim };
        hasalpha = !!(cachead.flags & CACHEAD_HASALPHA);
    }
    else
    {
        // CODEDUP: mdloadskin
        gotcache = 0;	// the compressed version will be saved to disk
        char al = 255;

        if (indexed)
        {
            uint8_t *pic = gloadindexedtile_mdloadskin_shared(fn, picfillen, &tsiz, &siz, hicr);
            if (!pic) return -1;

            hasalpha = 1;
            gloadtile_willprint=2;

            if ((doalloc&3)==1)
                glGenTextures(1, &pth->glpic); //# of textures (make OpenGL allocate structure)
            buildgl_bindTexture(GL_TEXTURE_2D, pth->glpic);

            if (doalloc)
                polymost_setuptexture(dameth, -1);
            else if (siz != pth->siz)
            {
                //POGO: resize our texture to match the tile data
                doalloc = true;
            }
            uploadtextureindexed(doalloc, {}, tsiz, (intptr_t)pic);

            Xfree(pic);
        }
        else
        {
            coltype *pic = gloadtruecolortile_mdloadskin_shared(fn, picfillen, &tsiz, &siz, &onebitalpha, effect, dapalnum, &al);
            if (!pic) return -1;

            hasalpha = (al != 255);
            onebitalpha &= hasalpha;

            if ((!(dameth & DAMETH_CLAMPED)) || facen) //Duplicate texture pixels (wrapping tricks for non power of 2 texture sizes)
            {
                if (siz.x > tsiz.x)  // Copy left to right
                {
                    for (int32_t y = 0, *lptr = (int32_t *)pic; y < tsiz.y; y++, lptr += siz.x)
                        Bmemcpy(&lptr[tsiz.x], lptr, (siz.x - tsiz.x) << 2);
                }

                if (siz.y > tsiz.y)  // Copy top to bottom
                    Bmemcpy(&pic[siz.x * tsiz.y], pic, (siz.y - tsiz.y) * siz.x << 2);
            }

            if (!glinfo.bgra)
            {
                for (bssize_t i=siz.x*siz.y, j=0; j<i; j++)
                    swapchar(&pic[j].r, &pic[j].b);
            }

            // end CODEDUP

            if (tsiz.x>>r_downsize <= tilesiz[dapic].x || tsiz.y>>r_downsize <= tilesiz[dapic].y)
                hicr->flags |= HICR_ARTIMMUNITY;

            if ((doalloc&3)==1)
                glGenTextures(1, &pth->glpic); //# of textures (make OpenGL allocate structure)
            buildgl_bindTexture(GL_TEXTURE_2D, pth->glpic);

            fixtransparency(pic,tsiz,siz,dameth);

            int32_t const texfmt = glinfo.bgra ? GL_BGRA : GL_RGBA;

            if (!doalloc)
            {
                vec2_t pthSiz2 = pth->siz;
                if (!glinfo.texnpot)
                {
                    for (pthSiz2.x=1; pthSiz2.x < pth->siz.x; pthSiz2.x+=pthSiz2.x) { }
                    for (pthSiz2.y=1; pthSiz2.y < pth->siz.y; pthSiz2.y+=pthSiz2.y) { }
                }
                else
                    pthSiz2 = tsiz;
                if (siz.x > pthSiz2.x ||
                    siz.y > pthSiz2.y)
                {
                    //POGO: grow our texture to hold the tile data
                    doalloc = true;
                }
            }
            uploadtexture(doalloc,siz,texfmt,pic,tsiz,
                          dameth | DAMETH_HI | DAMETH_NOFIX |
                          TO_DAMETH_NODOWNSIZE(hicr->flags) |
                          TO_DAMETH_NOTEXCOMPRESS(hicr->flags) |
                          TO_DAMETH_ARTIMMUNITY(hicr->flags) |
                          (onebitalpha * DAMETH_ONEBITALPHA) |
                          (hasalpha * DAMETH_HASALPHA));

            Xfree(pic);
        }
    }

    // precalculate scaling parameters for replacement
    if (facen > 0)
        pth->scale = { (float)tsiz.x * (1.0f/64.f), (float)tsiz.y * (1.0f/64.f) };
    else
        pth->scale = { (float)tsiz.x / (float)tilesiz[dapic].x, (float)tsiz.y / (float)tilesiz[dapic].y };

    if (!indexed)
        polymost_setuptexture(dameth, (hicr->flags & HICR_FORCEFILTER) ? TEXFILTER_ON : -1);

    if (tsiz.x>>r_downsize <= tilesiz[dapic].x || tsiz.y>>r_downsize <= tilesiz[dapic].y)
        hicr->flags |= HICR_ARTIMMUNITY;

    pth->picnum = dapic;
    pth->effects = effect;
    pth->flags = TO_PTH_CLAMPED(dameth) | TO_PTH_NOTRANSFIX(dameth) |
                 PTH_HIGHTILE | ((facen>0) * PTH_SKYBOX) |
                 (onebitalpha * PTH_ONEBITALPHA) |
                 (hasalpha * PTH_HASALPHA) |
                 ((!!(hicr->flags & HICR_FORCEFILTER)) * PTH_FORCEFILTER) |
                 (indexed * PTH_INDEXED);
    pth->skyface = facen;
    pth->hicr = hicr;
    pth->siz = tsiz;

#if defined USE_GLEXT && !defined EDUKE32_GLES
    if (!gotcache && glinfo.texcompr && glusetexcache && !(hicr->flags & HICR_NOTEXCOMPRESS) &&
        (glusetexcompr == 2 || (glusetexcompr && !(hicr->flags & HICR_ARTIMMUNITY))))
    {
        const int32_t nonpow2 = check_nonpow2(siz.x) || check_nonpow2(siz.y);

        // save off the compressed version
        cachead.quality = (hicr->flags & (HICR_NODOWNSIZE|HICR_ARTIMMUNITY)) ? 0 : r_downsize;
        cachead.xdim = tsiz.x >> cachead.quality;
        cachead.ydim = tsiz.y >> cachead.quality;

        // handle nodownsize:
        cachead.flags = nonpow2 * CACHEAD_NONPOW2 | (hasalpha ? CACHEAD_HASALPHA : 0) |
                        ((hicr->flags & (HICR_NODOWNSIZE|HICR_ARTIMMUNITY)) ? CACHEAD_NODOWNSIZE : 0);

        ///            OSD_Printf("Caching \"%s\"\n", fn);
        texcache_writetex_fromdriver(texcacheid, &cachead);

        if (gloadtile_willprint)
        {
            int32_t etime = timerGetTicks() - startticks;
            if (etime >= MIN_CACHETIME_PRINT)
                LOG_F(INFO, "Load tile %4d: p%d-m%d-e%d %s... cached... %d ms", dapic, dapalnum, dameth, effect,
                            gloadtile_willprint == 2 ? fn : "", etime);
            gloadtile_willprint = 0;
        }
        else
            LOG_F(INFO, "Cached %s", fn);
    }
#endif

    if (gloadtile_willprint)
    {
        int32_t etime = timerGetTicks()-startticks;
        if (etime>=MIN_CACHETIME_PRINT)
            LOG_F(INFO, "Load tile %4d: p%d-m%d-e%d %s... %d ms", dapic, dapalnum, dameth, effect,
                        gloadtile_willprint ==2 ? fn : "", etime);
    }

    return 0;
}

#ifdef USE_GLEXT
void polymost_setupdetailtexture(const int32_t texunit, const int32_t glpic, const int32_t flags)
{
    buildgl_activeTexture(texunit);
    buildgl_bindTexture(GL_TEXTURE_2D, glpic);

    if (!buildgl_samplerObjectsEnabled())
    {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    }
    else buildgl_bindSamplerObject(texunit - GL_TEXTURE0, flags);

    glClientActiveTexture(texunit);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
}

void polymost_setupglowtexture(const int32_t texunit, const int32_t glpic, const int32_t flags)
{
    buildgl_activeTexture(texunit);
    buildgl_bindTexture(GL_TEXTURE_2D, glpic);

    if (!buildgl_samplerObjectsEnabled())
    {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    }
    else buildgl_bindSamplerObject(texunit - GL_TEXTURE0, flags);

    glClientActiveTexture(texunit);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
}
#endif


//(dpx,dpy) specifies an n-sided polygon. The polygon must be a convex clockwise loop.
//    n must be <= 8 (assume clipping can double number of vertices)
//method: 0:solid, 1:masked(255 is transparent), 2:transluscent #1, 3:transluscent #2
//    +4 means it's a sprite, so wraparound isn't needed

// drawpoly's hack globals
static int32_t pow2xsplit = 0, skyclamphack = 0, skyzbufferhack = 0, flatskyrender = 0;
static float drawpoly_alpha = 0.f;
static uint8_t drawpoly_blend = 0;

static inline pthtyp *our_texcache_fetch(int32_t dameth)
{
    return texcache_fetch(globalpicnum, globalpal, getpalookup(0, globalshade), dameth);
}

static inline bool polymost_spriteIsLegacyVoxel(tspritetype const * const tspr)
{
    auto const tsprflags = tspr->clipdist;
    auto const picnum = tspr->picnum;
    return (tsprflags & TSPR_FLAGS_SLAB) && (unsigned)picnum < MAXVOXELS && voxmodels[picnum];
}

static inline bool polymost_spriteIsModernVoxel(tspritetype const * const tspr)
{
    auto const picnum = tspr->picnum;
    if (polymost_spriteIsLegacyVoxel(tspr) || !usevoxels || (unsigned)tiletovox[picnum] >= MAXVOXELS || !voxmodels[tiletovox[picnum]])
        return false;
    if (r_voxeldistance > 0)
    {
        int64_t const dx = tspr->x - globalposx, dy = tspr->y - globalposy, dz = (tspr->z - globalposz) >> 4;
        if (dx*dx + dy*dy + dz*dz > int64_t(r_voxeldistance) * r_voxeldistance)
            return false;
    }
    return true;
}

#ifdef USE_OPENXR
static bool polymost_xrCanCollectVoxel(tspritetype const *tspr, bool const requireWarm = true)
{
    auto const &mapping=tile2model[Ptile2tile(tspr->picnum,tspr->pal)];
    if ((usemodels && mapping.modelid>=0 && mapping.framenum>=0)
        || !polymost_spriteIsModernVoxel(tspr)
        || (tspr->clipdist & (TSPR_FLAGS_SLAB|TSPR_FLAGS_MDHACK))
        || (tspr->cstat & (CSTAT_SPRITE_ALIGNMENT_FLOOR|CSTAT_SPRITE_TRANSLUCENT|CSTAT_SPRITE_TRANSLUCENT_INVERT))
        || spriteext[tspr->owner].alpha!=0.f || !polymost_useindexedtextures())
        return false;
    auto const *model=voxmodels[tiletovox[tspr->picnum]];
    return model->is8bit && model->vertex && model->index && model->qcnt>0
        && (!requireWarm || model->texid8bit);
}
#endif

int32_t polymost_maskWallHasTranslucency(uwalltype const * const wall)
{
    if (wall->cstat & CSTAT_WALL_TRANSLUCENT)
        return true;

    //POGO: only hightiles may have translucency in their texture
    if (!usehightile)
        return false;

    uint8_t pal = wall->pal;
    if (palookup[pal] == NULL)
        pal = 0;

    pthtyp* pth = texcache_fetch(wall->picnum, pal, 0, DAMETH_MASK | DAMETH_WALL);
    return pth && (pth->flags & PTH_HASALPHA) && !(pth->flags & PTH_ONEBITALPHA);
}

int32_t polymost_spriteHasTranslucency(tspritetype const * const tspr)
{
    if (polymost_spriteIsModernVoxel(tspr) && (voxflags[tiletovox[tspr->picnum]] & VF_NOTRANS))
        return false;

    if (polymost_spriteIsLegacyVoxel(tspr) && (voxflags[tspr->picnum] & VF_NOTRANS))
        return false;

    if ((tspr->cstat & CSTAT_SPRITE_TRANSLUCENT) || (tspr->clipdist & TSPR_FLAGS_DRAW_LAST) ||
        ((unsigned)tspr->owner < MAXSPRITES && spriteext[tspr->owner].alpha))
        return true;

    //POGO: only hightiles may have translucency in their texture
    if (!usehightile)
        return false;

    uint8_t pal = tspr->pal;
    if (palookup[pal] == NULL)
        pal = 0;

    pthtyp* pth = texcache_fetch(tspr->picnum, pal, 0, DAMETH_MASK | DAMETH_CLAMPED);
    return pth && (pth->flags & PTH_HASALPHA) && !(pth->flags & PTH_ONEBITALPHA);
}

int32_t polymost_spriteIsModelOrVoxel(tspritetype const * const tspr)
{
    if ((unsigned)tspr->owner < MAXSPRITES && spriteext[tspr->owner].flags&SPREXT_NOTMD)
        return false;

    if (usemodels && tile2model[Ptile2tile(tspr->picnum, tspr->pal)].modelid >= 0 &&
        tile2model[Ptile2tile(tspr->picnum, tspr->pal)].framenum >= 0)
        return true;

    if (polymost_spriteIsModernVoxel(tspr))
        return true;

    if (polymost_spriteIsLegacyVoxel(tspr))
        return true;

    return false;
}

#ifdef POLYMOST2
static void polymost2_drawVBO(GLenum mode,
                              int32_t vertexBufferID,
                              int32_t indexBufferID,
                              const int32_t numElements,
                              float projectionMatrix[4*4],
                              float modelViewMatrix[4*4],
                              int32_t dameth,
                              float texScale[2],
                              float texOffset[2],
                              char cullFaces)
{
    if (dameth == DAMETH_BACKFACECULL ||
    #ifdef YAX_ENABLE
        g_nodraw ||
    #endif
        (uint32_t)globalpicnum >= MAXTILES)
    {
        return;
    }

    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);

    if (cullFaces)
    {
        buildgl_setEnabled(GL_CULL_FACE);
    }
    //POGOTODO: this is temporary, the permanent fix is to not allow the transform to affect the windings in the first place in polymost2_drawSprite()
    if (cullFaces == 1)
    {
        glCullFace(GL_BACK);
    }
    else
    {
        glCullFace(GL_FRONT);
    }

    //POGOTODO: in the future, state changes like binding these buffers can be batched.  For now, just switch on every VBO rendered
    buildgl_bindBuffer(GL_ARRAY_BUFFER, vertexBufferID);
    buildgl_bindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBufferID);

    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);

    if (palookup[globalpal] == NULL)
    {
        globalpal = 0;
    }

    //Load texture (globalpicnum)
    setgotpic(globalpicnum);
    if (!waloff[globalpicnum])
    {
        tileLoad(globalpicnum);
    }

    pthtyp *pth = our_texcache_fetch(dameth | (polymost_useindexedtextures() ? DAMETH_INDEXED : 0));

    if (!pth)
    {
        if (editstatus)
        {
            Bsprintf(ptempbuf, "pth==NULL! (bad pal?) pic=%d pal=%d", globalpicnum, globalpal);
            polymost_printtext256(8,8, editorcolors[15],editorcolors[5], ptempbuf, 0);
        }
        return;
    }

    buildgl_activeTexture(GL_TEXTURE1);
    //POGO: temporarily swapped out blankTextureID for 0 (as the blank texture has been moved into the dynamic tilesheets)
    buildgl_bindTexture(GL_TEXTURE_2D, (pth && pth->flags & PTH_HASFULLBRIGHT && r_fullbrights) ? pth->ofb->glpic : 0);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);

    buildgl_activeTexture(GL_TEXTURE0);
    polymost_bindPth(pth);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);

    //POGOTODO: handle tinting & shading completely with fragment shader
    //POGOTODO: handle fullbright & glow completely with fragment shader

    //POGOTODO: glAlphaFunc is deprecated, move this into the fragment shader
    float const al = waloff[globalpicnum] ? alphahackarray[globalpicnum] != 0 ? alphahackarray[globalpicnum] * (1.f/255.f):
                             (pth && pth->hicr && pth->hicr->alphacut >= 0.f ? pth->hicr->alphacut : 0.f) : 0.f;
    buildgl_setAlphaFunc(GL_GREATER, al);
    //POGOTODO: batch this, only apply it to sprites that actually need blending
    buildgl_setEnabled(GL_BLEND);
    buildgl_setEnabled(GL_ALPHA_TEST);

    handle_blend((dameth & DAMETH_MASKPROPS) > DAMETH_MASK, drawpoly_blend, (dameth & DAMETH_MASKPROPS) == DAMETH_TRANS2);

    buildgl_useShaderProgram(polymost2BasicShaderProgramID);

    //POGOTODO: batch uniform binding
    float tint[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    polytint_t const & polytint = hictinting[globalpal];
    //POGOTODO: full bright pass uses its own globalshade...
    tint[0] = (1.f-(polytint.sr*(1.f/255.f)))*getshadefactor(globalshade)+(polytint.sr*(1.f/255.f));
    tint[1] = (1.f-(polytint.sg*(1.f/255.f)))*getshadefactor(globalshade)+(polytint.sg*(1.f/255.f));
    tint[2] = (1.f-(polytint.sb*(1.f/255.f)))*getshadefactor(globalshade)+(polytint.sb*(1.f/255.f));

    // spriteext full alpha control
    float alpha = float_trans(dameth & DAMETH_MASKPROPS, drawpoly_blend) * (1.f - drawpoly_alpha);

    if (pth)
    {
        // tinting
        polytintflags_t const tintflags = hictinting[globalpal].f;
        if (!(tintflags & HICTINT_PRECOMPUTED))
        {
            if (pth->flags & PTH_HIGHTILE)
            {
                if (pth->palnum != globalpal || (pth->effects & HICTINT_IN_MEMORY) || (tintflags & HICTINT_APPLYOVERALTPAL))
                    hictinting_apply(tint, globalpal);
            }
            else if (tintflags & (HICTINT_USEONART|HICTINT_ALWAYSUSEART))
                hictinting_apply(tint, globalpal);
        }

        // global tinting
        if ((pth->flags & PTH_HIGHTILE) && have_basepal_tint())
            hictinting_apply(tint, MAXPALOOKUPS-1);
    }

    glUniformMatrix4fv(projMatrixLoc, 1, false, projectionMatrix);
    glUniformMatrix4fv(mvMatrixLoc, 1, false, modelViewMatrix);
    glUniform1i(texSamplerLoc, 0);
    glUniform1i(fullBrightSamplerLoc, 1);
    glUniform2fv(texOffsetLoc, 1, texOffset);
    glUniform2fv(texScaleLoc, 1, texScale);
    glUniform4fv(tintLoc, 1, tint);
    glUniform1f(alphaLoc, alpha);
    const float fogRange[2] = {fogresult, fogresult2};
    glUniform2fv(fogRangeLoc, 1, fogRange);
    glUniform4fv(fogColorLoc, 1, (GLfloat*) &fogcol);

    if (indexBufferID == 0)
    {
        glDrawArrays(mode,
                     0,
                     numElements);
    }
    else
    {
        glDrawElements(mode,
                       numElements,
                       GL_UNSIGNED_SHORT,
                       0);
    }

    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);

    //POGOTODO: again, these state changes should be batched in the future, rather than on each VBO rendered
    buildgl_bindBuffer(GL_ARRAY_BUFFER, 0);
    buildgl_bindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    buildgl_setDisabled(GL_CULL_FACE);

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);

    //polymost_resetVertexPointers();
}
#endif // POLYMOST2

void polymost_updatePalette()
{
    if (videoGetRenderMode() != REND_POLYMOST)
        return;

    polymost_setPalswap(globalpal);
    polymost_setShade(globalshade);

    //POGO: only bind the base pal once when it's swapped
    if (curbasepal != lastbasepal)
    {
        buildgl_activeTexture(GL_TEXTURE2);
        buildgl_bindTexture(GL_TEXTURE_2D, paletteTextureIDs[curbasepal]);
        lastbasepal = curbasepal;
        buildgl_activeTexture(GL_TEXTURE0);
    }
}

static void polymost_lockSubBuffer(uint32_t subBufferIndex)
{
    if (drawpolyVertsSync[subBufferIndex])
    {
        glDeleteSync(drawpolyVertsSync[subBufferIndex]);
    }

    drawpolyVertsSync[subBufferIndex] = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
}

static void polymost_waitForSubBuffer(uint32_t subBufferIndex)
{
    if (!drawpolyVertsSync[subBufferIndex])
        return;

    do
    {
        // we only need to flush if there's a possibility that drawpolyVertsBufferLength is
        // so small that we can eat through 3 times the buffer size in a single frame
        GLenum waitResult = glClientWaitSync(drawpolyVertsSync[subBufferIndex], GL_SYNC_FLUSH_COMMANDS_BIT, 500000);

        switch (waitResult)
        {
            case GL_ALREADY_SIGNALED:
            case GL_CONDITION_SATISFIED:
                return;

            case GL_WAIT_FAILED:
            {
                LOG_F(ERROR, "Error 0x%X waiting for OpenGL stream buffer.", glGetError());
                r_persistentStreamBuffer = 0;
                videoResetMode();
                if (videoSetGameMode(fullscreen,xres,yres,bpp,upscalefactor))
                {
                    LOG_F(ERROR, "Unable to set video mode! Please ensure r_persistentStreamBuffer is disabled (= 0) and try restarting the game.");
                    Bexit(EXIT_FAILURE);
                }
                return;
            }
            case GL_TIMEOUT_EXPIRED:
                {
                    static char loggedLongWait = false;
                    if (!loggedLongWait)
                    {
                        LOG_F(WARNING,
                              "Timed out waiting for OpenGL Stream buffer. For performance, try increasing the buffer size with r_drawpolyVertsBufferLength.");
                        loggedLongWait = true;
                    }
                }
                fallthrough__;
            default:
                break;
        }
    }
    while (true);
}

// The world pass's up/down + tilt rotation (polymost1RotMatrix while walls draw).
static void polymost_worldrotmat(float matrix[16])
{
    float const identity[16] = {
        1.f, 0.f, 0.f, 0.f,
        0.f, 1.f, 0.f, 0.f,
        0.f, 0.f, 1.f, 0.f,
        0.f, 0.f, 0.f, 1.f,
    };
    Bmemcpy(matrix, identity, sizeof(identity));
#if !SOFTROTMAT
    float udmatrix[16] = {
        1.f, 0.f, 0.f, 0.f,
        0.f, gchang, -gshang*gvrcorrection, 0.f,
        0.f, gshang/gvrcorrection, gchang, 0.f,
        0.f, 0.f, 0.f, 1.f,
    };
    float tiltmatrix[16] = {
        gctang, -gstang, 0.f, 0.f,
        gstang, gctang, 0.f, 0.f,
        0.f, 0.f, 1.f, 0.f,
        0.f, 0.f, 0.f, 1.f,
    };
    multiplyMatrix4f(matrix, udmatrix);
    multiplyMatrix4f(matrix, tiltmatrix);
#endif
}

static void polymost_updaterotmat(void)
{
    if (gl.currentShaderProgramID == polymost1CurrentShaderProgramID)
    {
        float matrix[16] = {
            1.f, 0.f, 0.f, 0.f,
            0.f, 1.f, 0.f, 0.f,
            0.f, 0.f, 1.f, 0.f,
            0.f, 0.f, 0.f, 1.f,
        };
#if !SOFTROTMAT
        //Up/down rotation
        float udmatrix[16] = {
            1.f, 0.f, 0.f, 0.f,
            0.f, gchang, -gshang*gvrcorrection, 0.f,
            0.f, gshang/gvrcorrection, gchang, 0.f,
            0.f, 0.f, 0.f, 1.f,
        };
        // Tilt rotation
        float tiltmatrix[16] = {
            gctang, -gstang, 0.f, 0.f,
            gstang, gctang, 0.f, 0.f,
            0.f, 0.f, 1.f, 0.f,
            0.f, 0.f, 0.f, 1.f,
        };
        multiplyMatrix4f(matrix, udmatrix);
        multiplyMatrix4f(matrix, tiltmatrix);
#endif
        Bmemcpy(polymost1RotMatrix, matrix, sizeof(matrix));
        glUniformMatrix4fv(polymost1RotMatrixLoc, 1, false, polymost1RotMatrix);
    }
}

static void polymost_identityrotmat(void)
{
    if (gl.currentShaderProgramID == polymost1CurrentShaderProgramID)
    {
        float matrix[16] = {
            1.f, 0.f, 0.f, 0.f,
            0.f, 1.f, 0.f, 0.f,
            0.f, 0.f, 1.f, 0.f,
            0.f, 0.f, 0.f, 1.f,
        };
        Bmemcpy(polymost1RotMatrix, matrix, sizeof(matrix));
        glUniformMatrix4fv(polymost1RotMatrixLoc, 1, false, polymost1RotMatrix);
    }
}

static void polymost_polyeditorfunc(vec2f_t const * const dpxy, int n)
{
    if (!doeditorcheck || n < 3)
        return;

    for (int i = 0; i < n; i++)
    {
        float dx1 = dpxy[(i+1)%n].x-dpxy[i].x;
        float dy1 = dpxy[(i+1)%n].y-dpxy[i].y;
        float dx2 = fsearchx-dpxy[i].x;
        float dy2 = fsearchy-dpxy[i].y;
        float cross = dx1*dy2-dx2*dy1;
        if (cross < 0.f)
            return;
    }

    float const z = otex.d + xtex.d * fsearchx + ytex.d * fsearchy;

    if (z > fsearchz)
    {
        searchit = 1;
        searchsector = psectnum;
        searchwall = pwallnum;
        searchbottomwall = pbottomwall;
        searchisbottom = pisbottomwall;
        searchstat = psearchstat;
        fsearchz = z;
    }
}

static void polymost_flatskyrender(vec2f_t const* const dpxy, int32_t const n, int32_t method);

#ifdef USE_OPENXR
static bool polymost_xrIdentityMatrix(float const matrix[16])
{
    static float const identity[16] = { 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f,
                                        0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f };
    return Bmemcmp(matrix, identity, sizeof(identity)) == 0;
}

static void polymost_xrCaptureNativeMaterial(xr_opaque_packet_t &packet, float const color[4])
{
    packet.texturePosSize = polymost1TexturePosSize;
    packet.halfTexel = polymost1HalfTexelSize;
    packet.palswapPos = polymost1PalswapPos;
    packet.palswapSize = polymost1PalswapInnerSize;
    packet.clamp = polymost1Clamp;
    packet.npot = polymost1NPOTEmulation;
    packet.shade = polymost1Shade;
    packet.numShades = polymost1NumShades;
    packet.vis = polymost1VisFactor;
    packet.fog = polymost1FogEnabled;
    packet.colorOnly = polymost1UseColorOnly;
    packet.paletteEnabled = polymost1UsePalette;
    packet.shadeInterpolate = polymost1ShadeInterpolate;
    packet.correction = polymost1UploadedColorCorrection;
    packet.color = { color[0], color[1], color[2], color[3] };
}

// Test-only first resolved MASK draw observation. The native reference pass can
// change inherited material state; pixels alone cannot certify equal inputs.
static struct
{
    int eye=-1;
    bool reference=false, seen=false, valid[2]{};
    struct sample_t
    {
        xr_opaque_packet_t material{};
        GLint integer[16]{}, textures[5]{}, samplers[5]{};
        GLboolean enabled[9]{}, depthWrite{}, colorMask[4]{};
        GLfloat alphaRef{}, depthRange[2]{}, detail{}, glow{};
        GLint viewport[4]{}, scissor[4]{};
        uintptr_t geometry{};
        bool voxel{};
    } sample[2];
} xrMaskOracleInput;

void polymost_xrObserveMaskInput(int eye, bool reference)
{
    xrMaskOracleInput.eye=eye;
    xrMaskOracleInput.reference=reference;
    xrMaskOracleInput.seen=false;
    if (eye==0 && reference) xrMaskOracleInput.valid[0]=xrMaskOracleInput.valid[1]=false;
}

static void polymost_xrCaptureMaskInput(float const color[4], voxmodel_t const *voxel=nullptr)
{
    if (xrMaskOracleInput.eye<0 || xrMaskOracleInput.seen) return;
    xrMaskOracleInput.seen=true;
    decltype(xrMaskOracleInput)::sample_t sample{};
    auto &material=sample.material;
    polymost_xrCaptureNativeMaterial(material,color);
    Bmemcpy(material.rotation,polymost1RotMatrix,sizeof(material.rotation));
    glGetFloatv(GL_PROJECTION_MATRIX,material.projection);
    glGetFloatv(GL_MODELVIEW_MATRIX,material.modelview);
    glGetFloatv(GL_FOG_START,&material.fogStart); glGetFloatv(GL_FOG_END,&material.fogEnd);
    glGetFloatv(GL_FOG_COLOR,&material.fogColor.x);
    GLenum const integerKeys[]={GL_CURRENT_PROGRAM,GL_ALPHA_TEST_FUNC,GL_DEPTH_FUNC,
        GL_BLEND_SRC_RGB,GL_BLEND_DST_RGB,GL_BLEND_SRC_ALPHA,GL_BLEND_DST_ALPHA,
        GL_BLEND_EQUATION_RGB,GL_BLEND_EQUATION_ALPHA,GL_CULL_FACE_MODE,GL_FRONT_FACE,
        GL_ACTIVE_TEXTURE,GL_CLIENT_ACTIVE_TEXTURE,GL_MATRIX_MODE,GL_ARRAY_BUFFER_BINDING,
        GL_ELEMENT_ARRAY_BUFFER_BINDING};
    for (unsigned i=0;i<ARRAY_SIZE(integerKeys);++i) glGetIntegerv(integerKeys[i],&sample.integer[i]);
    GLenum const enableKeys[]={GL_ALPHA_TEST,GL_DEPTH_TEST,GL_BLEND,GL_CULL_FACE,GL_DEPTH_CLAMP,
        GL_SCISSOR_TEST,GL_STENCIL_TEST,GL_POLYGON_OFFSET_FILL,GL_FOG};
    for (unsigned i=0;i<ARRAY_SIZE(enableKeys);++i) sample.enabled[i]=glIsEnabled(enableKeys[i]);
    glGetBooleanv(GL_DEPTH_WRITEMASK,&sample.depthWrite); glGetBooleanv(GL_COLOR_WRITEMASK,sample.colorMask);
    glGetFloatv(GL_ALPHA_TEST_REF,&sample.alphaRef); glGetFloatv(GL_DEPTH_RANGE,sample.depthRange);
    glGetIntegerv(GL_VIEWPORT,sample.viewport); glGetIntegerv(GL_SCISSOR_BOX,sample.scissor);
    sample.detail=polymost1UseDetailMapping; sample.glow=polymost1UseGlowMapping;
    for (int i=0;i<5;++i)
    {
        glActiveTexture(GL_TEXTURE0+i);
        glGetIntegerv(GL_TEXTURE_BINDING_2D,&sample.textures[i]);
        glGetIntegeri_v(GL_SAMPLER_BINDING,i,&sample.samplers[i]);
        if (!i) glGetFloatv(GL_TEXTURE_MATRIX,material.textureMatrix);
    }
    glActiveTexture(sample.integer[11]);
    sample.geometry=reinterpret_cast<uintptr_t>(voxel); sample.voxel=voxel!=nullptr;
    int const eye=xrMaskOracleInput.eye;
    if (xrMaskOracleInput.reference)
    { xrMaskOracleInput.sample[eye]=sample; xrMaskOracleInput.valid[eye]=true; }
    else
    {
        auto const &reference=xrMaskOracleInput.sample[eye];
        bool const equal=xrMaskOracleInput.valid[eye] && !Bmemcmp(&reference,&sample,sizeof(sample));
        LOG_F(INFO,"OpenXR native mask oracle input: eye=%d family=%s equal=%d.",eye,voxel ? "voxel" : "art",int(equal));
        if (!equal)
            LOG_F(INFO,"OpenXR native mask oracle input difference: eye=%d material=%d integers=%d textures=%d samplers=%d alpha=%.9g/%.9g.",
                  eye,int(Bmemcmp(&reference.material,&sample.material,sizeof(material))!=0),
                  int(Bmemcmp(reference.integer,sample.integer,sizeof(sample.integer))!=0),
                  int(Bmemcmp(reference.textures,sample.textures,sizeof(sample.textures))!=0),
                  int(Bmemcmp(reference.samplers,sample.samplers,sizeof(sample.samplers))!=0),reference.alphaRef,sample.alphaRef);
    }
}

static bool polymost_xrPrepareOpaquePacket(xr_opaque_packet_t &packet, pthtyp const * const pth,
    int32_t const method, float const color[4], bool const skyDepth, voxmodel_t const * const voxel = nullptr)
{
    if (!xrOpaque.active || xrOpaque.rejected)
        return false;
    static bool injectedBeforeVoxel;
    if (!voxel && polymost_xrCollectingMasks() && !injectedBeforeVoxel
        && polymost_xrMaskFaultArmed("mask-before-voxel"))
    {
        injectedBeforeVoxel=true;
        polymost_xrRejectOpaque("injected mask-before-voxel");
        return false;
    }

    GLint depthFunc = 0, program = 0, activeTexture = 0, alphaFunc = 0;
    GLint blendSrcRgb = 0, blendDstRgb = 0, blendSrcAlpha = 0, blendDstAlpha = 0, blendEquationRgb = 0, blendEquationAlpha = 0;
    GLboolean depthWrite = GL_FALSE;
    GLboolean colorMask[4]{};
    GLfloat alphaRef = 0.f, modelview[16], textureMatrix[16];
    glGetIntegerv(GL_DEPTH_FUNC, &depthFunc);
    glGetIntegerv(GL_CURRENT_PROGRAM, &program);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &activeTexture);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &depthWrite);
    glGetBooleanv(GL_COLOR_WRITEMASK, colorMask);
    glGetIntegerv(GL_ALPHA_TEST_FUNC, &alphaFunc);
    glGetFloatv(GL_ALPHA_TEST_REF, &alphaRef);
    glGetIntegerv(GL_BLEND_SRC_RGB, &blendSrcRgb); glGetIntegerv(GL_BLEND_DST_RGB, &blendDstRgb);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &blendSrcAlpha); glGetIntegerv(GL_BLEND_DST_ALPHA, &blendDstAlpha);
    glGetIntegerv(GL_BLEND_EQUATION_RGB, &blendEquationRgb); glGetIntegerv(GL_BLEND_EQUATION_ALPHA, &blendEquationAlpha);
    glGetFloatv(GL_MODELVIEW_MATRIX, modelview);
    glActiveTexture(GL_TEXTURE0);
    glGetFloatv(GL_TEXTURE_MATRIX, textureMatrix);
    glActiveTexture(activeTexture);

    int const sampler = gl.currentBoundSampler[0];
    bool const opaque = xrOpaque.phase == POLYMOST_XR_OPAQUE;
    // One native truecolor family, retaining native sky traversal/UVs. Ordinary
    // high-tile replacements, alpha and the masked sky-depth companion stay
    // outside this admission boundary.
    uint32_t const skyFlags=PTH_CLAMPED|PTH_HIGHTILE|PTH_SKYBOX;
    bool const skybox=opaque && pth && !skyDepth && method==DAMETH_CLAMPED
        && (pth->flags&skyFlags)==skyFlags && !(pth->flags&(PTH_INDEXED|PTH_HASALPHA)) && pth->hicr;
    bool const maskColorWrite = colorMask[0] && colorMask[1] && colorMask[2] && colorMask[3];
    bool const maskDepthOnly = !colorMask[0] && !colorMask[1] && !colorMask[2] && !colorMask[3];
    auto const nativeBlendFactor = [](GLint const factor)
    {
        switch ((GLenum)factor)
        {
        case GL_ZERO: case GL_ONE: case GL_SRC_COLOR: case GL_ONE_MINUS_SRC_COLOR:
        case GL_SRC_ALPHA: case GL_ONE_MINUS_SRC_ALPHA: case GL_DST_ALPHA: case GL_ONE_MINUS_DST_ALPHA:
        case GL_DST_COLOR: case GL_ONE_MINUS_DST_COLOR: return true;
        default: return false;
        }
    };
    auto const rejectUnsupported = [&](char const * const predicate)
    {
        // This is deliberately opt-in and process-bounded: the regular
        // collection rejection remains the native fallback path.
        static unsigned int reports;
        static char const * const diagnostics = Bgetenv("EDUKE32_XR_TEST_OPAQUE_REJECTIONS");
        if (diagnostics && diagnostics[0] == '1' && diagnostics[1] == '\0' && reports < 16)
        {
            ++reports;
            LOG_F(INFO, "OpenXR opaque collection reject %u/16: %s; phase=%u eye=%u method=0x%x pic=%d pth=%d pthFlags=0x%x hightile=%d hicr=%d skyDepth=%d render=%d samplerObjects=%d indexed=%d tileShades=%d indexedTextures=%d program=%d/%u depth=%d/%d/%d colorMask=%d%d%d%d blend=%d alpha=%d/%d/%.9g blendRgb=%d,%d blendAlpha=%d,%d blendEquation=%d,%d sampler=%d projection=%d palswap=%u palette=%u fog=%.9g colorOnly=%.9g paletteEnabled=%.9g detail=%.9g glow=%.9g npot=%.9g,%.9g,%.9g,%.9g.",
                  reports, predicate, unsigned(xrOpaque.phase), xrOpaque.eye, unsigned(method), globalpicnum,
                  int(pth != nullptr), unsigned(pth ? pth->flags : 0), int(pth && (pth->flags & PTH_HIGHTILE)),
                  int(pth && pth->hicr), int(skyDepth), videoGetRenderMode(), int(buildgl_samplerObjectsEnabled()),
                  int(pth && (pth->flags & PTH_INDEXED)),
                  polymost_usetileshades(), int(polymost_useindexedtextures()), program, polymost1CurrentShaderProgramID,
                  int(glIsEnabled(GL_DEPTH_TEST)), depthFunc, int(depthWrite), int(colorMask[0]), int(colorMask[1]),
                  int(colorMask[2]), int(colorMask[3]), int(glIsEnabled(GL_BLEND)), int(glIsEnabled(GL_ALPHA_TEST)), alphaFunc,
                  alphaRef, blendSrcRgb, blendDstRgb, blendSrcAlpha, blendDstAlpha, blendEquationRgb, blendEquationAlpha,
                  sampler, int(xrOpaque.eye < 2 && xrOpaque.projectionValid[xrOpaque.eye]), palswapTextureID, paletteTextureIDs[curbasepal],
                  polymost1FogEnabled, polymost1UseColorOnly, polymost1UsePalette, polymost1UseDetailMapping,
                  polymost1UseGlowMapping, polymost1NPOTEmulation.x, polymost1NPOTEmulation.y,
                  polymost1NPOTEmulation.z, polymost1NPOTEmulation.w);
        }
        polymost_xrRejectOpaque(predicate);
        return false;
    };

    if (videoGetRenderMode() != REND_POLYMOST)
        return rejectUnsupported("unsupported render mode");
    if (!buildgl_samplerObjectsEnabled())
        return rejectUnsupported("sampler objects disabled");
    if (voxel && (xrOpaque.phase!=POLYMOST_XR_MASKS || !voxel->is8bit || !voxel->texid8bit))
        return rejectUnsupported("unsupported voxel material or phase");
    if (!voxel && (!pth || (!(pth->flags & PTH_INDEXED) && !skybox)))
        return rejectUnsupported("non-indexed texture");
    if (!voxel && (pth->flags & PTH_HIGHTILE) && !skybox)
        return rejectUnsupported("high-resolution texture");
    if (!voxel && pth->hicr && !skybox)
        return rejectUnsupported("high-resolution texture replacement");
    if (polymost_usetileshades() != TS_SHADETABLE)
        return rejectUnsupported("non-shadetable tile shading");
    if (!polymost_useindexedtextures())
        return rejectUnsupported("indexed textures disabled");
    if (opaque && (!skyDepth && (method & DAMETH_MASKPROPS)))
        return rejectUnsupported("masked method in opaque phase");
    if (program != (GLint)polymost1CurrentShaderProgramID)
        return rejectUnsupported("unexpected shader program");
    if (!glIsEnabled(GL_DEPTH_TEST))
        return rejectUnsupported("depth test disabled");
    if (opaque)
    {
        if (glIsEnabled(GL_BLEND))
            return rejectUnsupported("blending enabled in opaque phase");
        if (glIsEnabled(GL_ALPHA_TEST))
            return rejectUnsupported("alpha test enabled in opaque phase");
        if (depthFunc != GL_ALWAYS)
            return rejectUnsupported("opaque depth function is not GL_ALWAYS");
        if (!depthWrite)
            return rejectUnsupported("opaque depth writes disabled");
        if (skyDepth ? (colorMask[0] || colorMask[1] || colorMask[2] || colorMask[3]) : !maskColorWrite)
            return rejectUnsupported(skyDepth ? "sky-depth color writes enabled" : "opaque color mask is incomplete");
    }
    else
    {
        if (!glIsEnabled(GL_BLEND))
            return rejectUnsupported("blending disabled in mask phase");
        if (!glIsEnabled(GL_ALPHA_TEST))
            return rejectUnsupported("alpha test disabled in mask phase");
        if (depthFunc != GL_LEQUAL)
            return rejectUnsupported("mask depth function is not GL_LEQUAL");
        if (alphaFunc != GL_GREATER)
            return rejectUnsupported("mask alpha function is not GL_GREATER");
        if (!std::isfinite(alphaRef))
            return rejectUnsupported("mask alpha reference is non-finite");
        if (alphaRef < 0.f)
            return rejectUnsupported("mask alpha reference is negative");
        if (alphaRef > 1.f)
            return rejectUnsupported("mask alpha reference exceeds one");
        if (blendEquationRgb != GL_FUNC_ADD)
            return rejectUnsupported("mask RGB blend equation is not GL_FUNC_ADD");
        if (blendEquationAlpha != GL_FUNC_ADD)
            return rejectUnsupported("mask alpha blend equation is not GL_FUNC_ADD");
        if (blendSrcRgb != blendSrcAlpha)
            return rejectUnsupported("mask RGB and alpha source blend factors differ");
        if (blendDstRgb != blendDstAlpha)
            return rejectUnsupported("mask RGB and alpha destination blend factors differ");
        if (!nativeBlendFactor(blendSrcRgb))
            return rejectUnsupported("unsupported mask source blend factor");
        if (!nativeBlendFactor(blendDstRgb))
            return rejectUnsupported("unsupported mask destination blend factor");
        if (!maskColorWrite && !maskDepthOnly)
            return rejectUnsupported("mask color write mask is neither full nor depth-only");
    }
    if (!voxel && !polymost_xrIdentityMatrix(modelview))
        return rejectUnsupported("non-identity modelview matrix");
    if (!voxel && glIsEnabled(GL_CULL_FACE))
        return rejectUnsupported("unexpected culling for native ART");
    if (!polymost_xrIdentityMatrix(textureMatrix))
        return rejectUnsupported("non-identity texture matrix");
    if (polymost1FogEnabled != (skybox ? 1.f : 0.f))
        return rejectUnsupported("unsupported material fog enable");
    if (skybox && r_usenewshading != 4)
        return rejectUnsupported("skybox shading mode is not qualified");
    if (polymost1UseColorOnly != 0.f)
        return rejectUnsupported("color-only material");
    if (polymost1UsePalette != (skybox ? 0.f : 1.f))
        return rejectUnsupported("unsupported material palette enable");
    if (polymost1UseDetailMapping != 0.f)
        return rejectUnsupported("detail mapping enabled");
    if (polymost1UseGlowMapping != 0.f)
        return rejectUnsupported("glow mapping enabled");
    if (!std::isfinite(polymost1NPOTEmulation.x))
        return rejectUnsupported("NPOT emulation X is non-finite");
    if (!std::isfinite(polymost1NPOTEmulation.y))
        return rejectUnsupported("NPOT emulation Y is non-finite");
    if (!std::isfinite(polymost1NPOTEmulation.z))
        return rejectUnsupported("NPOT emulation Z is non-finite");
    if (!std::isfinite(polymost1NPOTEmulation.w))
        return rejectUnsupported("NPOT emulation W is non-finite");
    if (polymost1NPOTEmulation.y <= 0.f)
        return rejectUnsupported("NPOT emulation Y is non-positive");
    if (polymost1NPOTEmulation.w <= 0.f)
        return rejectUnsupported("NPOT emulation W is non-positive");
    if (polymost1NPOTEmulation.z != 0.f && polymost1NPOTEmulation.z != 1.f)
        return rejectUnsupported("NPOT emulation Z is not zero or one");
    if (sampler < SAMPLER_NONE)
        return rejectUnsupported("sampler index is below range");
    if (sampler >= NUM_SAMPLERS)
        return rejectUnsupported("sampler index is above range");
    if (!xrOpaque.projectionValid[xrOpaque.eye])
        return rejectUnsupported("missing eye projection");
    if (!palswapTextureID)
        return rejectUnsupported("missing palswap texture");
    if (!paletteTextureIDs[curbasepal])
        return rejectUnsupported("missing palette texture");

    if (xrOpaque.packets[xrOpaque.eye].size() == XR_OPAQUE_MAX_PACKETS)
    {
        polymost_xrRejectOpaque("opaque collection capacity", true);
        return false;
    }

    packet = {};
    packet.texture = voxel ? voxel->texid8bit : pth->glpic;
    packet.palswap = palswapTextureID;
    packet.palette = paletteTextureIDs[curbasepal];
    packet.sampler = samplerObjectIDs[sampler];
    polymost_xrCaptureNativeMaterial(packet,color);
    packet.skyKind = skybox ? XR_SKYBOX_COLOR : opaque ? (skyDepth ? 2 : (xrOpaque.flatSky ? 1 : 0)) : 0;
    if (skybox)
    {
        // Capture resolved native state, never recreate the sky fog policy.
        // A reversed range is intentional in native mode4's no-fog result.
        glGetFloatv(GL_FOG_START,&packet.fogStart); glGetFloatv(GL_FOG_END,&packet.fogEnd);
        glGetFloatv(GL_FOG_COLOR,&packet.fogColor.x);
        if (!std::isfinite(packet.fogStart) || !std::isfinite(packet.fogEnd)
            || !std::isfinite(packet.fogEnd-packet.fogStart) || packet.fogStart==packet.fogEnd
            || !std::isfinite(packet.fogColor.x) || !std::isfinite(packet.fogColor.y)
            || !std::isfinite(packet.fogColor.z) || !std::isfinite(packet.fogColor.w))
            return rejectUnsupported("invalid native skybox fog range or color");
    }
    packet.phase = xrOpaque.phase;
    packet.voxel = voxel != nullptr;
    packet.alphaFunc = opaque ? 0 : alphaFunc;
    packet.alphaRef = opaque ? 0.f : alphaRef;
    packet.blendSrc = opaque ? 0 : blendSrcRgb;
    packet.blendDst = opaque ? 0 : blendDstRgb;
    packet.depthWrite = depthWrite;
    packet.colorWrite = opaque ? !skyDepth : maskColorWrite;
    packet.translucent = !opaque && ((method & DAMETH_MASKPROPS) > DAMETH_MASK || (voxel && (color[3] < 1.f || !depthWrite)));
    for (int i=0;i<4;++i) packet.modelview[i*5]=1.f;
    Bmemcpy(packet.projection, xrOpaque.projection[xrOpaque.eye], sizeof(packet.projection));
    Bmemcpy(packet.rotation, polymost1RotMatrix, sizeof(packet.rotation));
    if (voxel)
    {
        GLint texture, cullMode, frontFace, matrixMode;
        glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture); glActiveTexture(activeTexture);
        glGetIntegerv(GL_CULL_FACE_MODE,&cullMode); glGetIntegerv(GL_FRONT_FACE,&frontFace);
        // Translucent voxels (drawmasks' second pass: no depth writes, alpha below one) replay
        // with their captured blend, depth mask and color like translucent ART.
        if (texture!=GLint(voxel->texid8bit) || !glIsEnabled(GL_CULL_FACE)
            || cullMode!=GL_BACK || (frontFace!=GL_CW && frontFace!=GL_CCW)
            || !maskColorWrite || !std::isfinite(color[3]) || color[3]<0.f || color[3]>1.f)
            return rejectUnsupported("unsupported indexed voxel draw state");
        for (float const value:modelview)
            if (!std::isfinite(value)) return rejectUnsupported("nonfinite voxel modelview");
        Bmemcpy(packet.modelview,modelview,sizeof(modelview));
        packet.cull=true; packet.cullMode=cullMode; packet.frontFace=frontFace;
        // Use the same GL multiplication as the native built-in MVP. Preserve
        // projection and matrix mode before returning to native voxel cleanup.
        GLfloat projection[16]; glGetFloatv(GL_PROJECTION_MATRIX,projection);
        glGetIntegerv(GL_MATRIX_MODE,&matrixMode);
        glMatrixMode(GL_PROJECTION); glMultMatrixf(modelview);
        glGetFloatv(GL_PROJECTION_MATRIX,packet.projection);
        glLoadMatrixf(projection); glMatrixMode(matrixMode);
    }
    return true;
}

bool polymost_xrCollectVoxel(voxmodel_t const *model, float const color[4])
{
    polymost_xrCaptureMaskInput(color,model);
    if (xrNativeMaskDemand.eye>=0 && model && model->qcnt>0)
    { ++xrNativeMaskDemand.voxelDraws; xrNativeMaskDemand.voxelVertices+=uint64_t(model->qcnt)*6; }
    if (!polymost_xrCollectingMasks()) return false;
    // Activity, not success, consumes the draw. Later voxels must not leak
    // pixels after an earlier packet rejected this collection.
    if (xrOpaque.rejected)
    {
        static bool reportedSuppressed;
        if (!reportedSuppressed && polymost_xrMaskFaultArmed("mask-before-voxel"))
        {
            LOG_F(INFO,"OpenXR voxel draw suppressed after injected collection rejection.");
            reportedSuppressed=true;
        }
        return true;
    }
    if (xrOpaque.transport.pending || !model || !model->vertex || !model->index || model->qcnt<=0)
    { polymost_xrRejectOpaque("invalid voxel geometry or pending fan"); return true; }
    unsigned const eye=xrOpaque.eye;
    uint64_t const count=uint64_t(model->qcnt)*6;
    // The former expanded-vertex cap also bounded GLsizei arithmetic. Keep an
    // explicit bound while borrowing native buffers instead of copying indices.
    if (count>uint64_t(INT32_MAX) || !model->vbo || !model->vboindex)
    { polymost_xrRejectOpaque("invalid indexed voxel count or buffers"); return true; }
    GLint vertexBuffer, indexBuffer;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&vertexBuffer);
    glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING,&indexBuffer);
    if (GLuint(vertexBuffer)!=model->vbo || GLuint(indexBuffer)!=model->vboindex)
    { polymost_xrRejectOpaque("native voxel buffer binding mismatch"); return true; }
    xr_opaque_packet_t packet{};
    if (!polymost_xrPrepareOpaquePacket(packet,nullptr,DAMETH_MASK,color,false,model)) return true;
    packet.voxelGeometry=reinterpret_cast<uintptr_t>(model);
    packet.voxelVbo=model->vbo; packet.voxelIbo=model->vboindex;
    packet.count=packet.voxelIndexCount=uint32_t(count);
    static unsigned reports;
    static auto const diagnostics=Bgetenv("EDUKE32_XR_TEST_MASK_REJECTIONS");
    if (diagnostics && !Bstrcmp(diagnostics,"1") && reports<16)
    {
        auto const &previous=xrOpaque.packets[eye].empty() ? packet : xrOpaque.packets[eye].back();
        LOG_F(INFO,"OpenXR voxel material %u/16: eye=%u packet=%u pal=%d shade=%.9g alpha=%.9g npot=%.9g,%.9g,%.9g,%.9g front=%u previousVoxel=%d previousAlpha=%.9g previousNpot=%.9g,%.9g,%.9g,%.9g.",
              ++reports,eye,unsigned(xrOpaque.packets[eye].size()),globalpal,packet.shade,packet.alphaRef,
              packet.npot.x,packet.npot.y,packet.npot.z,packet.npot.w,unsigned(packet.frontFace),
              int(previous.voxel),previous.alphaRef,previous.npot.x,previous.npot.y,previous.npot.z,previous.npot.w);
    }
    auto const finite=[](float const *values, unsigned count) {
        for (unsigned i=0;i<count;++i) if (!std::isfinite(values[i])) return false;
        return true;
    };
    if (!finite(packet.projection,16) || !finite(packet.rotation,16)
        || !finite(&packet.texturePosSize.x,4) || !finite(&packet.halfTexel.x,2)
        || !finite(&packet.palswapPos.x,2) || !finite(&packet.palswapSize.x,2)
        || !finite(&packet.clamp.x,2) || !finite(&packet.numShades.x,2)
        || !finite(&packet.color.x,4) || !finite(&packet.correction.x,4)
        || !std::isfinite(packet.shade) || !std::isfinite(packet.vis) || !std::isfinite(packet.shadeInterpolate))
    { polymost_xrRejectOpaque("nonfinite voxel material or transform"); return true; }
    // Earlier admitted packets already validated this immutable native asset.
    // Reuse only within this collection; no persistent cache or ownership layer.
    bool validated=false;
    for (auto const &packets:xrOpaque.packets)
        for (auto const &earlier:packets)
            validated |= earlier.voxel && earlier.voxelGeometry==packet.voxelGeometry
                && earlier.voxelVbo==packet.voxelVbo && earlier.voxelIbo==packet.voxelIbo
                && earlier.voxelIndexCount==packet.voxelIndexCount;
    if (!validated)
        for (uint64_t i=0;i<count;++i)
            if (model->index[i]>=uint64_t(model->qcnt)*4 || !finite(model->vertex+size_t(model->index[i])*5,5))
            { polymost_xrRejectOpaque("invalid voxel index or vertex"); return true; }
    xrOpaque.packets[eye].push_back(packet);
    return true;
}

void polymost_xrCollectModelSurface(md3surf_t const *surface, vec3f_t const *positions,
                                  float const *color, int32_t surfaceIndex, int32_t surfaceCount)
{
    if (!polymost_xrCollectingModels() || xrOpaque.rejected) return;
    auto const reject=[](char const *reason) { polymost_xrRejectOpaque(reason); };
    auto const finite=[](float const *v,int count) {
        for (int i=0;i<count;++i) if (!std::isfinite(v[i])) return false;
        return true;
    };
    unsigned const eye=xrOpaque.eye;
    static bool injectedSurface;
    if (surfaceIndex==1 && !injectedSurface && polymost_xrModelFaultArmed("model-surface-1"))
    { injectedSurface=true; reject("injected model-surface-1"); return; }
    if (!xrOpaque.modelInstanceActive || xrOpaque.modelInstances[eye].empty())
    { reject("model surface outside instance"); return; }
    auto const &instance=xrOpaque.modelInstances[eye].back();
    if (!surface || !positions || !color || surfaceIndex<0 || surfaceCount<=0
        || surfaceIndex>=surfaceCount || instance.first+unsigned(surfaceIndex)!=xrOpaque.packets[eye].size()
        || instance.count!=unsigned(surfaceCount))
    { reject("unexpected model surface set"); return; }
    if (surface->numverts<=0 || surface->numtris<=0 || !surface->uv || !surface->tris
        || uint64_t(surface->numtris)*3+xrOpaque.vertices[eye].size()>XR_OPAQUE_MAX_VERTICES)
    { polymost_xrRejectOpaque("opaque collection capacity",true); return; }

    xr_opaque_packet_t packet{};
    packet.modelInstance=instance.identity; packet.modelSurface=surfaceIndex;
    polymost_xrCaptureNativeMaterial(packet,color);
    GLint program, active, clientActive, matrixMode, depthFunc, sampler=gl.currentBoundSampler[0], cullMode, frontFace;
    GLboolean depthWrite, colorWrite[4];
    GLint viewport[4], scissor[4]; GLfloat depthRange[2];
    glGetIntegerv(GL_CURRENT_PROGRAM,&program); glGetIntegerv(GL_ACTIVE_TEXTURE,&active);
    glGetIntegerv(GL_CLIENT_ACTIVE_TEXTURE,&clientActive);
    glGetIntegerv(GL_MATRIX_MODE,&matrixMode); glGetIntegerv(GL_DEPTH_FUNC,&depthFunc);
    glGetIntegerv(GL_CULL_FACE_MODE,&cullMode); glGetIntegerv(GL_FRONT_FACE,&frontFace);
    glGetBooleanv(GL_DEPTH_WRITEMASK,&depthWrite); glGetBooleanv(GL_COLOR_WRITEMASK,colorWrite);
    glGetIntegerv(GL_VIEWPORT,viewport); glGetIntegerv(GL_SCISSOR_BOX,scissor); glGetFloatv(GL_DEPTH_RANGE,depthRange);
    glGetFloatv(GL_MODELVIEW_MATRIX,packet.modelview);
    glGetFloatv(GL_FOG_START,&packet.fogStart); glGetFloatv(GL_FOG_END,&packet.fogEnd);
    glGetFloatv(GL_FOG_COLOR,&packet.fogColor.x);
    glActiveTexture(GL_TEXTURE0);
    GLint texture; glGetIntegerv(GL_TEXTURE_BINDING_2D,&texture);
    glGetFloatv(GL_TEXTURE_MATRIX,packet.textureMatrix);
    bool auxiliaryFinite=true;
    for (int unit=3;unit<=4;++unit)
    {
        GLfloat matrix[16], coordinates[4];
        glActiveTexture(GL_TEXTURE0+unit);
        glGetFloatv(GL_TEXTURE_MATRIX,matrix); glGetFloatv(GL_CURRENT_TEXTURE_COORDS,coordinates);
        glClientActiveTexture(GL_TEXTURE0+unit);
        auxiliaryFinite &= finite(matrix,16) && finite(coordinates,4) && !glIsEnabled(GL_TEXTURE_COORD_ARRAY);
    }
    glActiveTexture(active); glClientActiveTexture(clientActive);
    bool const fullViewport=viewport[0]==0 && viewport[1]==0 && viewport[2]==xdim && viewport[3]==ydim;
    bool const fullScissor=!glIsEnabled(GL_SCISSOR_TEST)
        || (scissor[0]==0 && scissor[1]==0 && scissor[2]==xdim && scissor[3]==ydim);
    if (videoGetRenderMode()!=REND_POLYMOST || program!=GLint(polymost1CurrentShaderProgramID)
        || !buildgl_samplerObjectsEnabled() || sampler<SAMPLER_NONE || sampler>=NUM_SAMPLERS || !texture
        || !xrOpaque.projectionValid[eye] || !palswapTextureID || !paletteTextureIDs[curbasepal]
        || !glIsEnabled(GL_DEPTH_TEST) || depthFunc!=GL_LEQUAL || !depthWrite
        || !colorWrite[0] || !colorWrite[1] || !colorWrite[2] || !colorWrite[3]
        || glIsEnabled(GL_BLEND) || glIsEnabled(GL_ALPHA_TEST) || !glIsEnabled(GL_CULL_FACE)
        || cullMode!=GL_BACK || (frontFace!=GL_CW && frontFace!=GL_CCW)
        // Native polymost_glinit enables depth clamping when supported. Keep
        // that same invariant through multiview; do not normalize it off.
        || bool(glIsEnabled(GL_DEPTH_CLAMP))!=bool(glinfo.depthclamp)
        || depthRange[0]!=0.f || depthRange[1]!=1.f || !fullViewport || !fullScissor
        || packet.paletteEnabled!=0.f || packet.colorOnly!=0.f
        || polymost1UseDetailMapping!=0.f || polymost1UseGlowMapping!=0.f
        || !finite(packet.modelview,16) || !finite(packet.textureMatrix,16) || !auxiliaryFinite
        || !finite(&packet.texturePosSize.x,4) || !finite(&packet.npot.x,4)
        || !finite(&packet.color.x,4) || !finite(&packet.correction.x,4)
        || !finite(&packet.halfTexel.x,2) || !finite(&packet.palswapPos.x,2)
        || !finite(&packet.palswapSize.x,2) || !finite(&packet.clamp.x,2) || !finite(&packet.numShades.x,2)
        || !std::isfinite(packet.shade) || !std::isfinite(packet.vis) || !std::isfinite(packet.fog)
        || !std::isfinite(packet.shadeInterpolate) || packet.npot.y<=0.f || packet.npot.w<=0.f
        || (packet.npot.z!=0.f && packet.npot.z!=1.f)
        || !std::isfinite(packet.fogStart) || !std::isfinite(packet.fogEnd)
        || !std::isfinite(packet.fogEnd-packet.fogStart) || packet.fogStart==packet.fogEnd
        || !finite(&packet.fogColor.x,4))
    {
        static bool reported;
        if (!reported && Bgetenv("EDUKE32_XR_TEST_MODELS"))
        {
            reported=true;
            LOG_F(INFO,"OpenXR model state: program=%d/%u sampler=%d texture=%d projection=%d depth=%d/%d/%d color=%d,%d,%d,%d blend=%d alpha=%d cull=%d/%d/%d clamp=%d range=%.6g,%.6g viewport=%d scissor=%d palette=%.6g colorOnly=%.6g detail=%.6g glow=%.6g auxiliary=%d fog=%.9g,%.9g npot=%.6g,%.6g,%.6g,%.6g.",
                  program,polymost1CurrentShaderProgramID,sampler,texture,int(xrOpaque.projectionValid[eye]),
                  int(glIsEnabled(GL_DEPTH_TEST)),depthFunc,int(depthWrite),int(colorWrite[0]),int(colorWrite[1]),int(colorWrite[2]),int(colorWrite[3]),
                  int(glIsEnabled(GL_BLEND)),int(glIsEnabled(GL_ALPHA_TEST)),int(glIsEnabled(GL_CULL_FACE)),cullMode,frontFace,
                  int(glIsEnabled(GL_DEPTH_CLAMP)),depthRange[0],depthRange[1],int(fullViewport),int(fullScissor),
                  packet.paletteEnabled,packet.colorOnly,polymost1UseDetailMapping,polymost1UseGlowMapping,int(auxiliaryFinite),
                  packet.fogStart,packet.fogEnd,packet.npot.x,packet.npot.y,packet.npot.z,packet.npot.w);
        }
        reject("unsupported native model material or state"); return;
    }
    for (int i=0;i<surface->numverts;++i)
        if (!finite(&positions[i].x,3) || !finite(&surface->uv[i].u,2))
        { reject("nonfinite model geometry"); return; }
    for (int i=0;i<surface->numtris;++i)
        for (int j=0;j<3;++j)
            if ((unsigned)surface->tris[i].i[j]>=(unsigned)surface->numverts)
            { reject("invalid model triangle index"); return; }

    // Match native built-in MVP multiplication through the GL matrix machinery.
    // Restore projection/mode on this straight-line interval before native cleanup.
    GLfloat projection[16]; glGetFloatv(GL_PROJECTION_MATRIX,projection);
    glMatrixMode(GL_PROJECTION); glMultMatrixf(packet.modelview);
    glGetFloatv(GL_PROJECTION_MATRIX,packet.projection);
    glLoadMatrixf(projection); glMatrixMode(matrixMode);
    if (!finite(packet.projection,16)) { reject("nonfinite model MVP"); return; }
    Bmemcpy(packet.rotation,polymost1RotMatrix,sizeof(packet.rotation));
    packet.texture=texture; packet.palswap=palswapTextureID; packet.palette=paletteTextureIDs[curbasepal];
    packet.sampler=samplerObjectIDs[sampler]; packet.phase=POLYMOST_XR_MODELS;
    packet.depthWrite=packet.colorWrite=packet.cull=true; packet.cullMode=cullMode; packet.frontFace=frontFace;
    packet.first=xrOpaque.vertices[eye].size(); packet.count=surface->numtris*3;
    xrOpaque.vertices[eye].resize(packet.first+packet.count);
    auto *out=xrOpaque.vertices[eye].data()+packet.first;
    for (int i=surface->numtris-1;i>=0;--i)
        for (int j=0;j<3;++j)
        {
            int const k=surface->tris[i].i[j]; auto const &v=positions[k]; auto const &uv=surface->uv[k];
            *out++={v.x,v.y,v.z,uv.u,uv.v,float(eye)};
        }
    xrOpaque.packets[eye].push_back(packet);
}

static void polymost_xrStartOpaqueTransport(int const vertices)
{
    if (!xrOpaque.active || xrOpaque.rejected)
        return;
    if (!xrOpaque.transport.pending || vertices < 3)
    {
        polymost_xrRejectOpaque("unexpected opaque transport");
        return;
    }
    xrOpaque.transport.fan.clear();
    xrOpaque.transport.fan.reserve(vertices);
}

static void polymost_xrBufferOpaqueVertex(vec3f_t const v, vec2f_t const t)
{
    if (!xrOpaque.active || xrOpaque.rejected || !xrOpaque.transport.pending)
        return;
    xrOpaque.transport.fan.push_back({ v.x, v.y, v.z, t.x, t.y, float(xrOpaque.eye) });
}

static void polymost_xrFinishOpaqueTransport(int const mode)
{
    if (!xrOpaque.active || xrOpaque.rejected)
        return;
    if (!xrOpaque.transport.pending || mode != GL_TRIANGLE_FAN || xrOpaque.transport.fan.size() < 3)
    {
        polymost_xrRejectOpaque("unsupported opaque geometry");
        return;
    }

    uint32_t const count = 3u * (xrOpaque.transport.fan.size() - 2u);
    std::vector<xr_opaque_vertex_t> &vertices = xrOpaque.vertices[xrOpaque.eye];
    if (vertices.size() + count > XR_OPAQUE_MAX_VERTICES)
    {
        polymost_xrRejectOpaque("opaque collection capacity", true);
        return;
    }

    xr_opaque_packet_t packet = xrOpaque.transport.packet;
    packet.first = vertices.size();
    packet.count = count;
    for (size_t i = 1; i + 1 < xrOpaque.transport.fan.size(); ++i)
    {
        vertices.push_back(xrOpaque.transport.fan[0]);
        vertices.push_back(xrOpaque.transport.fan[i]);
        vertices.push_back(xrOpaque.transport.fan[i+1]);
    }
    xrOpaque.packets[xrOpaque.eye].push_back(packet);
    xrOpaque.transport.pending = false;
    xrOpaque.transport.fan.clear();
}
#endif

void polymost_startBufferedDrawing(int nn)
{
#ifdef USE_OPENXR
    if (xrOpaque.active)
    {
        polymost_xrStartOpaqueTransport(nn);
        return;
    }
#endif
    if (nn * 5 + drawpolyVertsOffset > (drawpolyVertsSubBufferIndex + 1) * drawpolyVertsBufferLength)
    {
        if (persistentStreamBuffer)
        {
            // lock this sub buffer
            polymost_lockSubBuffer(drawpolyVertsSubBufferIndex);
            drawpolyVertsSubBufferIndex = (drawpolyVertsSubBufferIndex + 1) % 3;
            drawpolyVertsOffset = drawpolyVertsSubBufferIndex * drawpolyVertsBufferLength;
            // wait for the next sub buffer to become available before writing to it
            // our buffer size should be long enough that no waiting is ever necessary
            polymost_waitForSubBuffer(drawpolyVertsSubBufferIndex);
        }
        else
        {
            glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 5 * drawpolyVertsBufferLength, NULL, GL_STREAM_DRAW);
            drawpolyVertsOffset = 0;
        }
    }
}

void polymost_bufferVert(vec3f_t const v, vec2f_t const t)
{
#ifdef USE_OPENXR
    if (xrOpaque.active)
    {
        polymost_xrBufferOpaqueVertex(v, t);
        return;
    }
#endif
    uint32_t const off = (persistentStreamBuffer * drawpolyVertsOffset + drawpolyVertsCnt++) * 5;
    *(vec3f_t *)(&drawpolyVerts[off]) = v;
    *(vec2f_t*)(&drawpolyVerts[off+3]) = t;
}

#ifdef USE_OPENXR
// An opaque draw covers its pixels even when an ART texel carries zero alpha.
// Preserve the native GREATER discard before writing capture coverage one.
struct XROpaqueUICoverage
{
    GLint location=-1;
    XROpaqueUICoverage()
    {
        if (!sdlayer_xr_overlayTargetBound() || glIsEnabled(GL_BLEND)) return;
        GLint program=0; glGetIntegerv(GL_CURRENT_PROGRAM,&program);
        GLint function=GL_ALWAYS; GLfloat reference=-1.f;
        if (glIsEnabled(GL_ALPHA_TEST))
        {
            glGetIntegerv(GL_ALPHA_TEST_FUNC,&function);
            glGetFloatv(GL_ALPHA_TEST_REF,&reference);
        }
        if ((GLuint(program)!=polymost1BasicShaderProgramID && GLuint(program)!=polymost1ExtendedShaderProgramID)
            || (function!=GL_ALWAYS && function!=GL_GREATER))
        {
            LOG_F(WARNING,"OpenXR UI capture canceled: unsupported opaque shader/alpha test.");
            sdlayer_xr_cancelMenuPresentation();
            return;
        }
        if (function==GL_ALWAYS) reference=-1.f;
        location=glGetUniformLocation(program,"u_xrCoverage");
        glUniform2f(location,1.f,reference);
    }
    ~XROpaqueUICoverage() { if (location>=0) glUniform2f(location,0.f,0.f); }
};

bool polymost_xrBeginTint(uint8_t r, uint8_t g, uint8_t b, uint8_t f)
{
    if (!sdlayer_xr_overlayTargetBound()) return false;
    GLint program=0; glGetIntegerv(GL_CURRENT_PROGRAM,&program);
    if (GLuint(program)!=polymost1CurrentShaderProgramID || !program)
    {
        sdlayer_xr_cancelMenuPresentation(); return false;
    }
    float const rgba[]={r/255.f,g/255.f,b/255.f,f/255.f};
    if (!sdlayer_xr_tintWorld(rgba,&polymost1UploadedColorCorrection.x)) return false;
    glUniform2f(glGetUniformLocation(program,"u_xrCoverage"),2.f,0.f);
    return true;
}

void polymost_xrEndTint()
{
    glUniform2f(glGetUniformLocation(polymost1CurrentShaderProgramID,"u_xrCoverage"),0.f,0.f);
    glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
}
#endif

void polymost_finishBufferedDrawing(int mode)
{
#ifdef USE_OPENXR
    if (xrNativeMaskDemand.eye>=0 && mode==GL_TRIANGLE_FAN && drawpolyVertsCnt>=3)
    { ++xrNativeMaskDemand.fanDraws; xrNativeMaskDemand.fanVertices+=uint64_t(drawpolyVertsCnt-2)*3; }
#endif
#ifdef USE_OPENXR
    if (xrOpaque.active)
    {
        polymost_xrFinishOpaqueTransport(mode);
        return;
    }
#endif
    if (!persistentStreamBuffer)
        glBufferSubData(GL_ARRAY_BUFFER, drawpolyVertsOffset * sizeof(float) * 5, drawpolyVertsCnt * sizeof(float) * 5, drawpolyVerts);

#ifdef USE_OPENXR
    XROpaqueUICoverage coverage;
#endif
    glDrawArrays(mode, drawpolyVertsOffset, drawpolyVertsCnt);
    drawpolyVertsOffset += drawpolyVertsCnt;
    drawpolyVertsCnt = 0;
}

static void polymost_drawpoly(vec2f_t const* const dpxy, int32_t const n, int32_t method)
{
    if (doeditorcheck && editstatus)
        polymost_polyeditorfunc(dpxy, n);

    if (method == DAMETH_BACKFACECULL ||
#ifdef YAX_ENABLE
        g_nodraw ||
#endif
        (uint32_t)globalpicnum >= MAXTILES)
        return;

    const int32_t method_ = method;

    if (n == 3)
    {
        if ((dpxy[0].x-dpxy[1].x) * (dpxy[2].y-dpxy[1].y) >=
            (dpxy[2].x-dpxy[1].x) * (dpxy[0].y-dpxy[1].y)) return; //for triangle
    }
    else if (n > 3)
    {
        float f = 0; //f is area of polygon / 2

        for (bssize_t i=n-2, j=n-1,k=0; k<n; i=j,j=k,k++)
            f += (dpxy[i].x-dpxy[k].x)*dpxy[j].y;

        if (f <= 0) return;
    }
    else if (n < 3)
        return;

    static int32_t skyzbufferhack_pass = 0;
    if (flatskyrender && skyzbufferhack_pass == 0)
    {
#ifdef USE_OPENXR
        bool const oldFlatSky=xrOpaque.flatSky;
        if (xrOpaque.active) xrOpaque.flatSky=true;
#endif
        polymost_flatskyrender(dpxy, n, method);
#ifdef USE_OPENXR
        xrOpaque.flatSky=oldFlatSky;
#endif
        return;
    }

    if (palookup[globalpal] == NULL)
        globalpal = 0;

    //Load texture (globalpicnum)
    setgotpic(globalpicnum);
    vec2_16_t const & tsizart = tilesiz[globalpicnum];
    vec2_t tsiz = { tsizart.x, tsizart.y };

    if (!waloff[globalpicnum])
    {
        tileLoad(globalpicnum);
    }

    Bassert(n <= MAX_DRAWPOLY_VERTS);

    int j = 0;
    float px[8], py[8], dd[8], uu[8], vv[8];
#if SOFTROTMAT
    float const ozgs = (ghalfx / gvrcorrection) * gshang,
                ozgc = (ghalfx / gvrcorrection) * gchang;
#endif

    for (bssize_t i=0; i<n; ++i)
    {
#if SOFTROTMAT
        //Up/down rotation
        vec3f_t const orot = { dpxy[i].x - ghalfx,
                              (dpxy[i].y - ghoriz) * gchang - ozgs,
                              (dpxy[i].y - ghoriz) * gshang + ozgc };

        // Tilt rotation
        float const r = (ghalfx / gvrcorrection) / orot.z;

        px[j] = ghalfx + (((orot.x * gctang) - (orot.y * gstang)) * r);
        py[j] = ghoriz + (((orot.x * gstang) + (orot.y * gctang)) * r);

        dd[j] = (dpxy[i].x * xtex.d + dpxy[i].y * ytex.d + otex.d) * r;
        if (dd[j] <= 0.f) // invalid polygon
            return;
        uu[j] = (dpxy[i].x * xtex.u + dpxy[i].y * ytex.u + otex.u) * r;
        vv[j] = (dpxy[i].x * xtex.v + dpxy[i].y * ytex.v + otex.v) * r;

        if ((!j) || (px[j] != px[j-1]) || (py[j] != py[j-1]))
            j++;
#else
        px[j] = dpxy[i].x;
        py[j] = dpxy[i].y;

        dd[j] = (dpxy[i].x * xtex.d + dpxy[i].y * ytex.d + otex.d);
        if (dd[j] <= 0.f) // invalid polygon
            return;
        uu[j] = (dpxy[i].x * xtex.u + dpxy[i].y * ytex.u + otex.u);
        vv[j] = (dpxy[i].x * xtex.v + dpxy[i].y * ytex.v + otex.v);
        j++;
#endif
    }

    while ((j >= 3) && (px[j-1] == px[0]) && (py[j-1] == py[0])) j--;

    if (j < 3)
        return;

    int const npoints = j;

    if (skyclamphack) method |= DAMETH_CLAMPED;

    buildgl_outputDebugMessage(3, "polymost_drawpoly(dpxy:%p, n:%d, method_:%X), method: %X", dpxy, n, method_, method);

    pthtyp *pth = our_texcache_fetch(method | (videoGetRenderMode() == REND_POLYMOST && polymost_useindexedtextures() ? DAMETH_INDEXED : 0));

    if (!pth)
    {
#ifdef USE_OPENXR
        polymost_xrRejectOpaque("unresolved opaque texture");
#endif
        if (editstatus)
        {
            Bsprintf(ptempbuf, "pth==NULL! (bad pal?) pic=%d pal=%d", globalpicnum, globalpal);
            polymost_printtext256(8,8, editorcolors[15],editorcolors[5], ptempbuf, 0);
        }
        return;
    }

    if (!waloff[globalpicnum])
    {
        tsiz.x = tsiz.y = 1;
        glColorMask(false, false, false, false); //Hack to update Z-buffer for invalid mirror textures
    }

    static int32_t fullbright_pass = 0;

    if (pth->flags & PTH_HASFULLBRIGHT && r_fullbrights)
    {
        if (!fullbright_pass)
            fullbright_pass = 1;
        else if (fullbright_pass == 2)
            pth = pth->ofb;
    }

    Bassert(pth);

    // If we aren't rendmode 3, we're in Polymer, which means this code is
    // used for rotatesprite only. Polymer handles all the material stuff,
    // just submit the geometry and don't mess with textures.
    if (videoGetRenderMode() == REND_POLYMOST)
    {
        polymost_bindPth(pth);

        //POGOTODO: I could move this into bindPth
        if (!(pth->flags & PTH_INDEXED))
            polymost_usePaletteIndexing(false);
        else if (polymost_usetileshades() != TS_TEXTURE)
            polymost_setFogEnabled(false);

        if (!buildgl_samplerObjectsEnabled())
        {
            if (drawpoly_srepeat)
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            if (drawpoly_trepeat)
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        }
        else
        {
            int flags = pth->flags;
            if (!polymost_useindexedtextures())
            {
                flags &= ~PTH_INDEXED;
                // kind of a hack... force PTH_HIGHTILE to make tile eligible for texture filtering
                flags |= PTH_HIGHTILE;
            }
            buildgl_bindSamplerObject(0, flags);
        }
    }

    // texture scale by parkar request
    if (pth->hicr && !drawingskybox && ((pth->hicr->scale.x != 1.0f) || (pth->hicr->scale.y != 1.0f)))
    {
        glMatrixMode(GL_TEXTURE);
        glLoadIdentity();
        glScalef(pth->hicr->scale.x, pth->hicr->scale.y, 1.0f);
        glMatrixMode(GL_MODELVIEW);
    }

#ifdef USE_GLEXT
    int32_t texunits = GL_TEXTURE0;

    if (videoGetRenderMode() == REND_POLYMOST)
    {
        polymost_updatePalette();
        texunits += 4;
    }

    // detail texture
    if (r_detailmapping)
    {
        pthtyp *detailpth = NULL;

        if (usehightile && !drawingskybox && hicfindsubst(globalpicnum, DETAILPAL, 1) &&
            (detailpth = texcache_fetch(globalpicnum, DETAILPAL, 0, method & ~DAMETH_MASKPROPS)) &&
            detailpth->hicr && detailpth->hicr->palnum == DETAILPAL)
        {
            polymost_useDetailMapping(true);
            int const unit = videoGetRenderMode() == REND_POLYMOST ? GL_TEXTURE3 : ++texunits;
            polymost_setupdetailtexture(unit, detailpth->glpic, detailpth->flags);
            glMatrixMode(GL_TEXTURE);
            glLoadIdentity();

            if (pth->hicr && ((pth->hicr->scale.x != 1.0f) || (pth->hicr->scale.y != 1.0f)))
                glScalef(pth->hicr->scale.x, pth->hicr->scale.y, 1.0f);

            if ((detailpth->hicr->scale.x != 1.0f) || (detailpth->hicr->scale.y != 1.0f))
                glScalef(detailpth->hicr->scale.x, detailpth->hicr->scale.y, 1.0f);

            glMatrixMode(GL_MODELVIEW);
        }
    }

    // glow texture
    if (r_glowmapping && !(globalclipdist & TSPR_FLAGS_NO_GLOW))
    {
        pthtyp *glowpth = NULL;

        if (usehightile && !drawingskybox && hicfindsubst(globalpicnum, GLOWPAL, 1) &&
            (glowpth = texcache_fetch(globalpicnum, GLOWPAL, 0, (method & ~DAMETH_MASKPROPS) | DAMETH_MASK)) &&
            glowpth->hicr && (glowpth->hicr->palnum == GLOWPAL))
        {
            polymost_useGlowMapping(true);
            int const unit = videoGetRenderMode() == REND_POLYMOST ? GL_TEXTURE4 : ++texunits;
            polymost_setupglowtexture(unit, glowpth->glpic, glowpth->flags);
        }
    }

    buildgl_activeTexture(GL_TEXTURE0);

    if (glinfo.texnpot && r_npotwallmode == 2 && (method & DAMETH_WALL) != 0 && !(picanm[globalpicnum].tileflags & TILEFLAGS_TRUENPOT))
    {
        int32_t size = tilesiz[globalpicnum].y;
        int32_t size2;
        for (size2 = 1; size2 < size; size2 += size2) {}
        if (size == size2)
            polymost_npotEmulation(false, 1.f, 0.f);
        else
        {
            float xOffset = 1.f / tilesiz[globalpicnum].x;
            polymost_npotEmulation(true, (1.f*size2) / size, xOffset);
        }
    }
    else
    {
        polymost_npotEmulation(false, 1.f, 0.f);
    }
#endif

    vec2f_t hacksc = { 1.f, 1.f };

    if (pth->flags & PTH_HIGHTILE)
    {
        hacksc = pth->scale;
        tsiz = pth->siz;
    }

    vec2_t tsiz2 = tsiz;

    if (!glinfo.texnpot)
    {
        for (tsiz2.x = 1; tsiz2.x < tsiz.x; tsiz2.x += tsiz2.x)
            ; /* do nothing */
        for (tsiz2.y = 1; tsiz2.y < tsiz.y; tsiz2.y += tsiz2.y)
            ; /* do nothing */
    }

    if (method & DAMETH_MASKPROPS || fullbright_pass == 2)
    {
        float const al = alphahackarray[globalpicnum] != 0 ? alphahackarray[globalpicnum] * (1.f/255.f) :
                         (pth->hicr && pth->hicr->alphacut >= 0.f ? pth->hicr->alphacut : 0.f);

        buildgl_setAlphaFunc(GL_GREATER, al);
        handle_blend((method & DAMETH_MASKPROPS) > DAMETH_MASK, drawpoly_blend, (method & DAMETH_MASKPROPS) == DAMETH_TRANS2);
    }

    float pc[4];

#ifdef POLYMER
    if (videoGetRenderMode() == REND_POLYMER && polymer_useartmapping() && !(globalflags & GLOBAL_NO_GL_TILESHADES) && polymer_eligible_for_artmap(globalpicnum, pth))
        pc[0] = pc[1] = pc[2] = 1.0f;
    else
#endif
    {
        polytint_t const & tint = hictinting[globalpal];
        float shadeFactor = (pth->flags & PTH_INDEXED) && polymost_usetileshades() == TS_SHADETABLE ? 1.f : getshadefactor(globalshade);
        pc[0] = (1.f-(tint.sr*(1.f/255.f)))*shadeFactor+(tint.sr*(1.f/255.f));
        pc[1] = (1.f-(tint.sg*(1.f/255.f)))*shadeFactor+(tint.sg*(1.f/255.f));
        pc[2] = (1.f-(tint.sb*(1.f/255.f)))*shadeFactor+(tint.sb*(1.f/255.f));
    }

    // spriteext full alpha control
    pc[3] = float_trans(method & DAMETH_MASKPROPS, drawpoly_blend) * (1.f - drawpoly_alpha);

    // tinting
    polytintflags_t const tintflags = hictinting[globalpal].f;
    if (!(tintflags & HICTINT_PRECOMPUTED))
    {
        if (pth->flags & PTH_HIGHTILE)
        {
            if (pth->palnum != globalpal || (pth->effects & HICTINT_IN_MEMORY) || (tintflags & HICTINT_APPLYOVERALTPAL))
                hictinting_apply(pc, globalpal);
        }
        else if (tintflags & (HICTINT_USEONART|HICTINT_ALWAYSUSEART))
            hictinting_apply(pc, globalpal);
    }

    // global tinting
    if ((pth->flags & PTH_HIGHTILE) && have_basepal_tint())
        hictinting_apply(pc, MAXPALOOKUPS-1);

    globaltinting_apply(pc);

    if (skyzbufferhack_pass)
        pc[3] = 0.01f;

    glColor4f(pc[0], pc[1], pc[2], pc[3]);

#ifdef USE_OPENXR
    polymost_xrCaptureMaskInput(pc);
    bool collectOpaque = xrOpaque.active;
    if (collectOpaque && pow2xsplit && tsiz.x != tsiz2.x)
    {
        polymost_xrRejectOpaque("split opaque geometry");
        collectOpaque = false;
    }
    if (collectOpaque)
    {
        collectOpaque = polymost_xrPrepareOpaquePacket(xrOpaque.transport.packet, pth, method, pc,
            xrOpaque.skyDepthRecursion && method_ == DAMETH_MASK);
        xrOpaque.transport.pending = collectOpaque;
    }
#endif

    //POGOTODO: remove this, replace it with a shader implementation
    //Hack for walls&masked walls which use textures that are not a power of 2
    if (
#ifdef USE_OPENXR
        !xrOpaque.active &&
#endif
        (pow2xsplit) && (tsiz.x != tsiz2.x))
    {
        vec3f_t const opxy[3] = { { py[1] - py[2], py[2] - py[0], py[0] - py[1] },
                                  { px[2] - px[1], px[0] - px[2], px[1] - px[0] },
                                  { px[0] - .5f, py[0] - .5f, 0 } };

        float const r = 1.f / (opxy[0].x*px[0] + opxy[0].y*px[1] + opxy[0].z*px[2]);

        vec3f_t ngx = { (opxy[0].x * dd[0] + opxy[0].y * dd[1] + opxy[0].z * dd[2]) * r,
                        ((opxy[0].x * uu[0] + opxy[0].y * uu[1] + opxy[0].z * uu[2]) * r) * hacksc.x,
                        ((opxy[0].x * vv[0] + opxy[0].y * vv[1] + opxy[0].z * vv[2]) * r) * hacksc.y };

        vec3f_t ngy = { (opxy[1].x * dd[0] + opxy[1].y * dd[1] + opxy[1].z * dd[2]) * r,
                        ((opxy[1].x * uu[0] + opxy[1].y * uu[1] + opxy[1].z * uu[2]) * r) * hacksc.x,
                        ((opxy[1].x * vv[0] + opxy[1].y * vv[1] + opxy[1].z * vv[2]) * r) * hacksc.y };

        vec3f_t ngo = { dd[0] - opxy[2].x * ngx.d - opxy[2].y * ngy.d,
                        (uu[0] - opxy[2].x * ngx.u - opxy[2].y * ngy.u) * hacksc.x,
                        (vv[0] - opxy[2].x * ngx.v - opxy[2].y * ngy.v) * hacksc.y };

        float const uoffs = ((float)(tsiz2.x - tsiz.x) * 0.5f);

        ngx.u -= ngx.d * uoffs;
        ngy.u -= ngy.d * uoffs;
        ngo.u -= ngo.d * uoffs;

        float du0 = 0.f, du1 = 0.f;

        //Find min&max u coordinates (du0...du1)
        for (bssize_t i=0; i<npoints; ++i)
        {
            vec2f_t const o = { px[i], py[i] };
            float const f = (o.x*ngx.u + o.y*ngy.u + ngo.u) / (o.x*ngx.d + o.y*ngy.d + ngo.d);
            if (!i) { du0 = du1 = f; continue; }
            if (f < du0) du0 = f;
            else if (f > du1) du1 = f;
        }

        float const rf = 1.0f / tsiz.x;
        int const ix1 = (int)floorf(du1 * rf);

        for (bssize_t ix0 = (int)floorf(du0 * rf); ix0 <= ix1; ++ix0)
        {
            du0 = (float)(ix0 * tsiz.x);        // + uoffs;
            du1 = (float)((ix0 + 1) * tsiz.x);  // + uoffs;

            float duj = (px[0]*ngx.u + py[0]*ngy.u + ngo.u) / (px[0]*ngx.d + py[0]*ngy.d + ngo.d);
            int i = 0, nn = 0;

            do
            {
                j = i + 1;

                if (j == npoints)
                    j = 0;

                float const dui = duj;

                duj = (px[j]*ngx.u + py[j]*ngy.u + ngo.u) / (px[j]*ngx.d + py[j]*ngy.d + ngo.d);

                if ((du0 <= dui) && (dui <= du1))
                {
                    uu[nn] = px[i];
                    vv[nn] = py[i];
                    nn++;
                }

                //ox*(ngx.u-ngx.d*du1) + oy*(ngy.u-ngdy*du1) + (ngo.u-ngo.d*du1) = 0
                //(px[j]-px[i])*f + px[i] = ox
                //(py[j]-py[i])*f + py[i] = oy

                ///Solve for f
                //((px[j]-px[i])*f + px[i])*(ngx.u-ngx.d*du1) +
                //((py[j]-py[i])*f + py[i])*(ngy.u-ngdy*du1) + (ngo.u-ngo.d*du1) = 0

                auto mathyMcMatherson = [&](float const f) {
                    float const ff = -(px[i] * (ngx.u - ngx.d * f) + py[i] * (ngy.u - ngy.d * f) + (ngo.u - ngo.d * f))
                                    / ((px[j] - px[i]) * (ngx.u - ngx.d * f) + (py[j] - py[i]) * (ngy.u - ngy.d * f));
                    uu[nn] = (px[j] - px[i]) * ff + px[i];
                    vv[nn] = (py[j] - py[i]) * ff + py[i];
                    ++nn;
                };

                if (duj <= dui)
                {
                    if ((du1 < duj) != (du1 < dui)) mathyMcMatherson(du1);
                    if ((du0 < duj) != (du0 < dui)) mathyMcMatherson(du0);
                }
                else
                {
                    if ((du0 < duj) != (du0 < dui)) mathyMcMatherson(du0);
                    if ((du1 < duj) != (du1 < dui)) mathyMcMatherson(du1);
                }

                i = j;
            }
            while (i);

            if (nn < 3) continue;

            polymost_startBufferedDrawing(nn);

            vec2f_t const invtsiz2 = { 1.f / tsiz2.x, 1.f / tsiz2.y };
            for (i = 0; i < nn; ++i)
            {
                vec2f_t const o = { uu[i], vv[i] };
                vec3f_t const p = { o.x * ngx.d + o.y * ngy.d + ngo.d,
                                    o.x * ngx.u + o.y * ngy.u + ngo.u,
                                    o.x * ngx.v + o.y * ngy.v + ngo.v };
                float const r = 1.f / p.d;

                polymost_bufferVert({ (o.x - ghalfx) * r * grhalfxdown10x, (ghalfy - o.y) * r * grhalfxdown10, r * (1.f / 1024.f) },
                                    { (p.u * r - du0 + uoffs) * invtsiz2.x, p.v * r * invtsiz2.y });
            }

            polymost_finishBufferedDrawing(GL_TRIANGLE_FAN);
        }
    }
    else
#ifdef USE_OPENXR
    if (!xrOpaque.active || collectOpaque)
#endif
    {
        polymost_startBufferedDrawing(npoints);

        vec2f_t const scale = { 1.f / tsiz2.x * hacksc.x, 1.f / tsiz2.y * hacksc.y };
        for (bssize_t i = 0; i < npoints; ++i)
        {
            float const r = 1.f / dd[i];

            polymost_bufferVert({ (px[i] - ghalfx) * r * grhalfxdown10x, (ghalfy - py[i]) * r * grhalfxdown10, r * (1.f / 1024.f) },
                { uu[i] * r * scale.x, vv[i] * r * scale.y });
        }

        polymost_finishBufferedDrawing(GL_TRIANGLE_FAN);

    }

    if (videoGetRenderMode() != REND_POLYMOST)
    {
#ifdef USE_GLEXT
        while (texunits > GL_TEXTURE0)
        {
            buildgl_activeTexture(texunits);
            glMatrixMode(GL_TEXTURE);
            glLoadIdentity();
            glMatrixMode(GL_MODELVIEW);

            glClientActiveTexture(texunits);
            glDisableClientState(GL_TEXTURE_COORD_ARRAY);

            glTexEnvf(GL_TEXTURE_ENV, GL_RGB_SCALE, 1.0f);

            --texunits;
        }
#endif

        if (!waloff[globalpicnum])
            glColorMask(true, true, true, true);

        return;
    }

    polymost_useDetailMapping(false);
    polymost_useGlowMapping(false);
    polymost_npotEmulation(false, 1.f, 0.f);

    if (pth->hicr)
    {
        glMatrixMode(GL_TEXTURE);
        glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);

#ifdef USE_GLEXT
        // necessary?
        if (r_detailmapping)
        {
            glClientActiveTexture(GL_TEXTURE3);
            glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        }

        if (r_glowmapping)
        {
            glClientActiveTexture(GL_TEXTURE4);
            glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        }
#endif

        glClientActiveTexture(GL_TEXTURE0);
    }

    if (!(pth->flags & PTH_INDEXED))
    {
        // restore palette usage if we were just rendering a non-indexed color texture
        polymost_usePaletteIndexing(true);
    }
    else if (!nofog)
        polymost_setFogEnabled(true);

    if (!buildgl_samplerObjectsEnabled())
    {
        if (drawpoly_srepeat)
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);

        if (drawpoly_trepeat)
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    if (fullbright_pass == 1)
    {
        int32_t const shade = globalshade;

        globalshade = -128;
        fullbright_pass = 2;

        polymost_setFogEnabled(false);

        buildgl_setEnabled(GL_ALPHA_TEST);

        polymost_drawpoly(dpxy, n, method_);

        buildgl_setDisabled(GL_ALPHA_TEST);

        if (!nofog)
            polymost_setFogEnabled(true);

        globalshade = shade;
        fullbright_pass = 0;
    }

    if (r_skyzbufferhack && skyzbufferhack && skyzbufferhack_pass == 0)
    {
        vec3d_t const bxtex = xtex, bytex = ytex, botex = otex;
        xtex = xtex2, ytex = ytex2, otex = otex2;
        skyzbufferhack_pass++;
        glColorMask(false, false, false, false);
#ifdef USE_OPENXR
        // Only this native recursion can qualify as a depth-only sky packet.
        bool const oldSkyDepth=xrOpaque.skyDepthRecursion;
        if (xrOpaque.active) xrOpaque.skyDepthRecursion=true;
#endif
        polymost_drawpoly(dpxy, n, DAMETH_MASK);
#ifdef USE_OPENXR
        xrOpaque.skyDepthRecursion=oldSkyDepth;
#endif
        glColorMask(true, true, true, true);
        xtex = bxtex, ytex = bytex, otex = botex;
        skyzbufferhack_pass--;
    }

    if (!waloff[globalpicnum])
        glColorMask(true, true, true, true);
}


template <typename T> static inline void vsp_finalize_init(T & vsp, int const vcnt)
{
    for (native_t i=0; i<vcnt; ++i)
    {
        vsp[i].cy[1] = vsp[i+1].cy[0]; vsp[i].ctag = i;
        vsp[i].n = i+1; vsp[i].p = i-1;
//        vsp[i].tag = -1;
    }
    vsp[vcnt-1].n = 0; vsp[0].p = vcnt-1;

    //VSPMAX-1 is dummy empty node
    for (native_t i=vcnt; i<VSPMAX; i++) { vsp[i].n = i+1; vsp[i].p = i-1; }
    vsp[VSPMAX-1].n = vcnt; vsp[vcnt].p = VSPMAX-1;
}

static FORCE_INLINE void vsp_finalize_init(int const vcnt)
{
    for (native_t i=0; i<vcnt; ++i)
        vsp[i].fy[1] = vsp[i+1].fy[0], vsp[i].ftag = i;

    vsp_finalize_init(vsp, vcnt);
}

#ifdef YAX_ENABLE
static FORCE_INLINE void yax_vsp_finalize_init(int const yaxbunch, int const vcnt)
{
    vsp_finalize_init(yax_vsp[yaxbunch], vcnt);
}
#endif

#define COMBINE_STRIPS

#ifdef COMBINE_STRIPS
template <typename T> static inline void vsdel(T & vsp, int const i)
{
    //Delete i
    int const pi = vsp[i].p;
    int const ni = vsp[i].n;

    vsp[ni].p = pi;
    vsp[pi].n = ni;

    //Add i to empty list
    vsp[i].n = vsp[VSPMAX-1].n;
    vsp[i].p = VSPMAX-1;
    vsp[vsp[VSPMAX-1].n].p = i;
    vsp[VSPMAX-1].n = i;
}

static FORCE_INLINE void vsdel(int const i)
{
    vsdel(vsp, i);
}

static FORCE_INLINE void vsmerge(int const i, int const ni)
{
    vsp[i].cy[1] = vsp[ni].cy[1];
    vsp[i].fy[1] = vsp[ni].fy[1];
    vsdel(vsp, ni);
}

# ifdef YAX_ENABLE
static FORCE_INLINE void yax_vsdel(int const yaxbunch, int const i)
{
    vsdel(yax_vsp[yaxbunch], i);
}

static FORCE_INLINE void yax_vsmerge(int const yaxbunch, int const i, int const ni)
{
    auto& yvsp = yax_vsp[yaxbunch];
    yvsp[i].cy[1] = yvsp[ni].cy[1];
    vsdel(yvsp, ni);
}

# endif
#endif

template <typename T> static inline int32_t vsinsaft(T & vsp, int const i)
{
    //i = next element from empty list
    int32_t const r = vsp[VSPMAX-1].n;
    vsp[vsp[r].n].p = VSPMAX-1;
    vsp[VSPMAX-1].n = vsp[r].n;

    vsp[r] = vsp[i]; //copy i to r

    //insert r after i
    vsp[r].p = i; vsp[r].n = vsp[i].n;
    vsp[vsp[i].n].p = r; vsp[i].n = r;

    return r;
}

static FORCE_INLINE int32_t vsinsaft(int const i)
{
    return vsinsaft(vsp, i);
}

#ifdef YAX_ENABLE
static FORCE_INLINE int32_t yax_vsinsaft(int const yaxbunch, int const i)
{
    //i = next element from empty list
    auto& yvsp = yax_vsp[yaxbunch];
    return vsinsaft(yvsp, i);
}
#endif

static int32_t domostpolymethod = DAMETH_NOMASK;

#define DOMOST_OFFSET .01f

static void polymost_clipmost(vec2f_t *dpxy, int &n, float x0, float x1, float y0top, float y0bot, float y1top, float y1bot)
{
    if (y0bot < y0top || y1bot < y1top)
        return;

    //Clip to (x0,y0top)-(x1,y1top)

    vec2f_t dp2[8];

    float t0, t1;
    int n2 = 0;
    t1 = -((dpxy[0].x - x0) * (y1top - y0top) - (dpxy[0].y - y0top) * (x1 - x0));

    for (bssize_t i=0; i<n; i++)
    {
        int j = i + 1;

        if (j >= n)
            j = 0;

        t0 = t1;
        t1 = -((dpxy[j].x - x0) * (y1top - y0top) - (dpxy[j].y - y0top) * (x1 - x0));

        if (t0 >= 0)
            dp2[n2++] = dpxy[i];

        if ((t0 >= 0) != (t1 >= 0) && (t0 <= 0) != (t1 <= 0))
        {
            float const r = t0 / (t0 - t1);
            dp2[n2] = { (dpxy[j].x - dpxy[i].x) * r + dpxy[i].x,
                        (dpxy[j].y - dpxy[i].y) * r + dpxy[i].y };
            n2++;
        }
    }

    if (n2 < 3)
    {
        n = 0;
        return;
    }

    //Clip to (x1,y1bot)-(x0,y0bot)
    t1 = -((dp2[0].x - x1) * (y0bot - y1bot) - (dp2[0].y - y1bot) * (x0 - x1));
    n = 0;

    for (bssize_t i = 0, j = 1; i < n2; j = ++i + 1)
    {
        if (j >= n2)
            j = 0;

        t0 = t1;
        t1 = -((dp2[j].x - x1) * (y0bot - y1bot) - (dp2[j].y - y1bot) * (x0 - x1));

        if (t0 >= 0)
            dpxy[n++] = dp2[i];

        if ((t0 >= 0) != (t1 >= 0) && (t0 <= 0) != (t1 <= 0))
        {
            float const r = t0 / (t0 - t1);
            dpxy[n] = { (dp2[j].x - dp2[i].x) * r + dp2[i].x,
                        (dp2[j].y - dp2[i].y) * r + dp2[i].y };
            n++;
        }
    }

    if (n < 3)
    {
        n = 0;
        return;
    }
}

static void polymost_domost(float x0, float y0, float x1, float y1, float y0top = 0.f, float y0bot = -1.f, float y1top = 0.f, float y1bot = -1.f)
{
    int const dir = (x0 < x1);

    buildgl_outputDebugMessage(3, "polymost_domost(x0:%f, y0:%f, x1:%f, y1:%f, y0top:%f, y0bot:%f, y1top:%f, y1bot:%f)",
                                  x0, y0, x1, y1, y0top, y0bot, y1top, y1bot);

    y0top -= DOMOST_OFFSET;
    y1top -= DOMOST_OFFSET;
    y0bot += DOMOST_OFFSET;
    y1bot += DOMOST_OFFSET;

    if (dir) //clip dmost (floor)
    {
        y0 -= DOMOST_OFFSET;
        y1 -= DOMOST_OFFSET;
    }
    else //clip umost (ceiling)
    {
        if (x0 == x1) return;
        swapfloat(&x0, &x1);
        swapfloat(&y0, &y1);
        swapfloat(&y0top, &y1top);
        swapfloat(&y0bot, &y1bot);
        y0 += DOMOST_OFFSET;
        y1 += DOMOST_OFFSET; //necessary?
    }

    // Test if span is outside screen bounds
    if (x1 < xbl || x0 > xbr)
    {
        domost_rejectcount++;
        return;
    }

    vec2f_t dm0 = { x0 - DOMOST_OFFSET, y0 };
    vec2f_t dm1 = { x1 + DOMOST_OFFSET, y1 };

    float const slop = (dm1.y - dm0.y) / (dm1.x - dm0.x);

    if (dm0.x < xbl)
    {
        dm0.y += slop*(xbl-dm0.x);
        dm0.x = xbl;
    }

    if (dm1.x > xbr)
    {
        dm1.y += slop*(xbr-dm1.x);
        dm1.x = xbr;
    }

    drawpoly_alpha = 0.f;
    drawpoly_blend = 0;

    vec2f_t n0, n1;
    float spx[4];
    int32_t  spt[4];
    int firstnode = vsp[0].n;

    for (bssize_t newi, i=vsp[0].n; i; i=newi)
    {
        newi = vsp[i].n; n0.x = vsp[i].x; n1.x = vsp[newi].x;

        if (dm0.x >= n1.x)
        {
            firstnode = i;
            continue;
        }

        if (n0.x >= dm1.x)
            break;

        if (vsp[i].ctag <= 0) continue;

        float const dx = n1.x-n0.x;
        float const cy[2] = { vsp[i].cy[0], vsp[i].fy[0] },
                    cv[2] = { vsp[i].cy[1]-cy[0], vsp[i].fy[1]-cy[1] };

        int scnt = 0;

        //Test if left edge requires split (dm0.x,dm0.y) (nx0,cy(0)),<dx,cv(0)>
        if ((dm0.x > n0.x) && (dm0.x < n1.x))
        {
            float const t = (dm0.x-n0.x)*cv[dir] - (dm0.y-cy[dir])*dx;
            if (((!dir) && (t < 0.f)) || ((dir) && (t > 0.f)))
                { spx[scnt] = dm0.x; spt[scnt] = -1; scnt++; }
        }

        //Test for intersection on umost (0) and dmost (1)

        float const d[2] = { ((dm0.y - dm1.y) * dx) - ((dm0.x - dm1.x) * cv[0]),
                             ((dm0.y - dm1.y) * dx) - ((dm0.x - dm1.x) * cv[1]) };

        float const n[2] = { ((dm0.y - cy[0]) * dx) - ((dm0.x - n0.x) * cv[0]),
                             ((dm0.y - cy[1]) * dx) - ((dm0.x - n0.x) * cv[1]) };

        float const fnx[2] = { dm0.x + ((n[0] / d[0]) * (dm1.x - dm0.x)),
                               dm0.x + ((n[1] / d[1]) * (dm1.x - dm0.x)) };

        if ((Bfabsf(d[0]) > Bfabsf(n[0])) && (d[0] * n[0] >= 0.f) && (fnx[0] > n0.x) && (fnx[0] < n1.x))
            spx[scnt] = fnx[0], spt[scnt++] = 0;

        if ((Bfabsf(d[1]) > Bfabsf(n[1])) && (d[1] * n[1] >= 0.f) && (fnx[1] > n0.x) && (fnx[1] < n1.x))
            spx[scnt] = fnx[1], spt[scnt++] = 1;

        //Nice hack to avoid full sort later :)
        if ((scnt >= 2) && (spx[scnt-1] < spx[scnt-2]))
        {
            swapfloat(&spx[scnt-1], &spx[scnt-2]);
            swaplong(&spt[scnt-1], &spt[scnt-2]);
        }

        //Test if right edge requires split
        if ((dm1.x > n0.x) && (dm1.x < n1.x))
        {
            float const t = (dm1.x-n0.x)*cv[dir] - (dm1.y-cy[dir])*dx;
            if (((!dir) && (t < 0.f)) || ((dir) && (t > 0.f)))
                { spx[scnt] = dm1.x; spt[scnt] = -1; scnt++; }
        }

        vsp[i].tag = vsp[newi].tag = -1;

        float const rdx = 1.f/dx;

        for (bssize_t z=0, vcnt=0; z<=scnt; z++,i=vcnt)
        {
            float t;

            if (z == scnt)
                goto skip;

            t = (spx[z]-n0.x)*rdx;
            vcnt = vsinsaft(i);
            vsp[i].cy[1] = t*cv[0] + cy[0];
            vsp[i].fy[1] = t*cv[1] + cy[1];
            vsp[vcnt].x = spx[z];
            vsp[vcnt].cy[0] = vsp[i].cy[1];
            vsp[vcnt].fy[0] = vsp[i].fy[1];
            vsp[vcnt].tag = spt[z];

skip: ;
            int32_t const ni = vsp[i].n; if (!ni) continue; //this 'if' fixes many bugs!
            float const dx0 = vsp[i].x; if (dm0.x > dx0) continue;
            float const dx1 = vsp[ni].x; if (dm1.x < dx1) continue;
            n0.y = (dx0-dm0.x)*slop + dm0.y;
            n1.y = (dx1-dm0.x)*slop + dm0.y;

            //      dx0           dx1
            //       ~             ~
            //----------------------------
            //     t0+=0         t1+=0
            //   vsp[i].cy[0]  vsp[i].cy[1]
            //============================
            //     t0+=1         t1+=3
            //============================
            //   vsp[i].fy[0]    vsp[i].fy[1]
            //     t0+=2         t1+=6
            //
            //     ny0 ?         ny1 ?

            int k = 4;

            if ((vsp[i].tag == 0) || (n0.y <= vsp[i].cy[0]+DOMOST_OFFSET)) k--;
            if ((vsp[i].tag == 1) || (n0.y >= vsp[i].fy[0]-DOMOST_OFFSET)) k++;
            if ((vsp[ni].tag == 0) || (n1.y <= vsp[i].cy[1]+DOMOST_OFFSET)) k -= 3;
            if ((vsp[ni].tag == 1) || (n1.y >= vsp[i].fy[1]-DOMOST_OFFSET)) k += 3;

#if 0
            //POGO: This GL1 debug code draws a green line that represents the new line, and the current VSP floor & ceil as red and blue respectively.
            //      To enable this, ensure that in polymost_drawrooms() that you are clearing the stencil buffer and color buffer.
            //      Additionally, disable any calls to glColor4f in polymost_drawpoly and disable culling triangles with area==0/removing duplicate points
            //      If you don't want any lines showing up from mirrors/skyboxes, be sure to disable them as well.
            polymost_setEnabled(GL_STENCIL_TEST);
            glStencilOp(GL_REPLACE, GL_REPLACE, GL_REPLACE);
            glStencilFunc(GL_ALWAYS, 1, 0xFF);
            polymost_setDisabled(GL_DEPTH_TEST);
            polymost_useColorOnly(true);
            glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);

            glColor4f(0.f, 1.f, 0.f, 1.f);
            vec2f_t nline[3] = {{dx0, n0.y}, {dx1, n1.y}, {dx0, n0.y}};
            polymost_drawpoly(nline, 3, domostpolymethod);

            glColor4f(1.f, 0.f, 0.f, 1.f);
            vec2f_t floor[3] = {{vsp[i].x, vsp[i].fy[0]}, {vsp[ni].x, vsp[i].fy[1]}, {vsp[i].x, vsp[i].fy[0]}};
            polymost_drawpoly(floor, 3, domostpolymethod);

            glColor4f(0.f, 0.f, 1.f, 1.f);
            vec2f_t ceil[3] = {{vsp[i].x, vsp[i].cy[0]}, {vsp[ni].x, vsp[i].cy[1]}, {vsp[i].x, vsp[i].cy[0]}};
            polymost_drawpoly(ceil, 3, domostpolymethod);

            glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
            polymost_useColorOnly(false);
            polymost_setEnabled(GL_DEPTH_TEST);
            glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
            glStencilFunc(GL_EQUAL, 0, 0xFF);
            glColor4f(1.f, 1.f, 1.f, 1.f);
#endif

            if (!dir)
            {
                switch (k)
                {
                    case 4:
                    case 5:
                    case 7:
                    {
                        vec2f_t dpxy[8] = {
                            { dx0, vsp[i].cy[0] }, { dx1, vsp[i].cy[1] }, { dx1, n1.y }, { dx0, n0.y }
                        };

                        int n = 4;
                        polymost_clipmost(dpxy, n, x0, x1, y0top, y0bot, y1top, y1bot);
#ifdef YAX_ENABLE
                        if (g_nodraw)
                        {
                            if (yax_drawcf != -1)
                                yax_holecf[yax_drawcf][yax_holencf[yax_drawcf]++] = { dx0, dx1, vsp[i].cy[0], vsp[i].cy[1], n0.y, n1.y };

                            if (editstatus && doeditorcheck)
                                polymost_polyeditorfunc(dpxy, n);
                        }
                        else
#endif
                            polymost_drawpoly(dpxy, n, domostpolymethod);

                        vsp[i].cy[0] = n0.y;
                        vsp[i].cy[1] = n1.y;
                        vsp[i].ctag = gtag;
                    }
                    break;
                    case 1:
                    case 2:
                    {
                        vec2f_t dpxy[8] = { { dx0, vsp[i].cy[0] }, { dx1, vsp[i].cy[1] }, { dx0, n0.y } };

                        int n = 3;
                        polymost_clipmost(dpxy, n, x0, x1, y0top, y0bot, y1top, y1bot);
#ifdef YAX_ENABLE
                        if (g_nodraw)
                        {
                            if (yax_drawcf != -1)
                                yax_holecf[yax_drawcf][yax_holencf[yax_drawcf]++] = { dx0, dx1, vsp[i].cy[0], vsp[i].cy[1], n0.y, vsp[i].cy[1] };

                            if (editstatus && doeditorcheck)
                                polymost_polyeditorfunc(dpxy, n);
                        }
                        else
#endif
                            polymost_drawpoly(dpxy, n, domostpolymethod);

                        vsp[i].cy[0] = n0.y;
                        vsp[i].ctag = gtag;
                    }
                    break;
                    case 3:
                    case 6:
                    {
                        vec2f_t dpxy[8] = { { dx0, vsp[i].cy[0] }, { dx1, vsp[i].cy[1] }, { dx1, n1.y } };

                        int n = 3;
                        polymost_clipmost(dpxy, n, x0, x1, y0top, y0bot, y1top, y1bot);
#ifdef YAX_ENABLE
                        if (g_nodraw)
                        {
                            if (yax_drawcf != -1)
                                yax_holecf[yax_drawcf][yax_holencf[yax_drawcf]++] = { dx0, dx1, vsp[i].cy[0], vsp[i].cy[1], vsp[i].cy[0], n1.y };

                            if (editstatus && doeditorcheck)
                                polymost_polyeditorfunc(dpxy, n);
                        }
                        else
#endif
                            polymost_drawpoly(dpxy, n, domostpolymethod);

                        vsp[i].cy[1] = n1.y;
                        vsp[i].ctag = gtag;
                    }
                    break;
                    case 8:
                    {
                        vec2f_t dpxy[8] = {
                            { dx0, vsp[i].cy[0] }, { dx1, vsp[i].cy[1] }, { dx1, vsp[i].fy[1] }, { dx0, vsp[i].fy[0] }
                        };

                        int n = 4;
                        polymost_clipmost(dpxy, n, x0, x1, y0top, y0bot, y1top, y1bot);
#ifdef YAX_ENABLE
                        if (g_nodraw)
                        {
                            if (yax_drawcf != -1)
                                yax_holecf[yax_drawcf][yax_holencf[yax_drawcf]++] = { dx0, dx1, vsp[i].cy[0], vsp[i].cy[1], vsp[i].fy[0], vsp[i].fy[1] };

                            if (editstatus && doeditorcheck)
                                polymost_polyeditorfunc(dpxy, n);
                        }
                        else
#endif
                            polymost_drawpoly(dpxy, n, domostpolymethod);

                        vsp[i].ctag = vsp[i].ftag = -1;
                    }
                    default: break;
                }
            }
            else
            {
                switch (k)
                {
                case 4:
                case 3:
                case 1:
                {
                    vec2f_t dpxy[8] = {
                        { dx0, n0.y }, { dx1, n1.y }, { dx1, vsp[i].fy[1] }, { dx0, vsp[i].fy[0] }
                    };

                    int n = 4;
                    polymost_clipmost(dpxy, n, x0, x1, y0top, y0bot, y1top, y1bot);
#ifdef YAX_ENABLE
                    if (g_nodraw)
                    {
                        if (yax_drawcf != -1)
                            yax_holecf[yax_drawcf][yax_holencf[yax_drawcf]++] = { dx0, dx1, n0.y, n1.y, vsp[i].fy[0], vsp[i].fy[1] };

                        if (editstatus && doeditorcheck)
                            polymost_polyeditorfunc(dpxy, n);
                    }
                    else
#endif
                        polymost_drawpoly(dpxy, n, domostpolymethod);

                    vsp[i].fy[0] = n0.y;
                    vsp[i].fy[1] = n1.y;
                    vsp[i].ftag = gtag;
                }
                    break;
                case 7:
                case 6:
                {
                    vec2f_t dpxy[8] = { { dx0, n0.y }, { dx1, vsp[i].fy[1] }, { dx0, vsp[i].fy[0] } };

                    int n = 3;
                    polymost_clipmost(dpxy, n, x0, x1, y0top, y0bot, y1top, y1bot);
#ifdef YAX_ENABLE
                    if (g_nodraw)
                    {
                        if (yax_drawcf != -1)
                            yax_holecf[yax_drawcf][yax_holencf[yax_drawcf]++] = { dx0, dx1, n0.y, vsp[i].fy[1], vsp[i].fy[0], vsp[i].fy[1] };

                        if (editstatus && doeditorcheck)
                            polymost_polyeditorfunc(dpxy, n);
                    }
                    else
#endif
                        polymost_drawpoly(dpxy, n, domostpolymethod);

                    vsp[i].fy[0] = n0.y;
                    vsp[i].ftag = gtag;
                }
                    break;
                case 5:
                case 2:
                {
                    vec2f_t dpxy[8] = { { dx0, vsp[i].fy[0] }, { dx1, n1.y }, { dx1, vsp[i].fy[1] } };

                    int n = 3;
                    polymost_clipmost(dpxy, n, x0, x1, y0top, y0bot, y1top, y1bot);
#ifdef YAX_ENABLE
                    if (g_nodraw)
                    {
                        if (yax_drawcf != -1)
                            yax_holecf[yax_drawcf][yax_holencf[yax_drawcf]++] = { dx0, dx1, vsp[i].fy[0], n1.y, vsp[i].fy[0], vsp[i].fy[1] };

                        if (editstatus && doeditorcheck)
                            polymost_polyeditorfunc(dpxy, n);
                    }
                    else
#endif
                        polymost_drawpoly(dpxy, n, domostpolymethod);

                    vsp[i].fy[1] = n1.y;
                    vsp[i].ftag = gtag;
                }
                    break;
                case 0:
                {
                    vec2f_t dpxy[8] = { { dx0, vsp[i].cy[0] }, { dx1, vsp[i].cy[1] }, { dx1, vsp[i].fy[1] }, { dx0, vsp[i].fy[0] } };

                    int n = 4;
                    polymost_clipmost(dpxy, n, x0, x1, y0top, y0bot, y1top, y1bot);
#ifdef YAX_ENABLE
                    if (g_nodraw)
                    {
                        if (yax_drawcf != -1)
                            yax_holecf[yax_drawcf][yax_holencf[yax_drawcf]++] = { dx0, dx1, vsp[i].cy[0], vsp[i].cy[1], vsp[i].fy[0], vsp[i].fy[1] };

                        if (editstatus && doeditorcheck)
                            polymost_polyeditorfunc(dpxy, n);
                    }
                    else
#endif
                        polymost_drawpoly(dpxy, n, domostpolymethod);

                    vsp[i].ctag = vsp[i].ftag = -1;
                }
                default:
                    break;
                }
            }
        }
    }

    gtag++;

    //Combine neighboring vertical strips with matching collinear top&bottom edges
    //This prevents x-splits from propagating through the entire scan
#ifdef COMBINE_STRIPS
    int i = firstnode;

    do
    {
        if (vsp[i].x >= dm1.x)
            break;

        if ((vsp[i].cy[0]+DOMOST_OFFSET*2 >= vsp[i].fy[0]) && (vsp[i].cy[1]+DOMOST_OFFSET*2 >= vsp[i].fy[1]))
            vsp[i].ctag = vsp[i].ftag = -1;

        int const ni = vsp[i].n;

        //POGO: specially treat the viewport nodes so that we will never end up in a situation where we accidentally access the sentinel node
        if (ni >= viewportNodeCount)
        {
            if ((vsp[i].ctag == vsp[ni].ctag) && (vsp[i].ftag == vsp[ni].ftag))
            {
                vsmerge(i, ni);
#if 0
                //POGO: This GL1 debug code draws the resulting merged VSP segment with floor and ceiling bounds lines as yellow and cyan respectively
                //      To enable this, ensure that in polymost_drawrooms() that you are clearing the stencil buffer and color buffer.
                //      Additionally, disable any calls to glColor4f in polymost_drawpoly and disable culling triangles with area==0
                //      If you don't want any lines showing up from mirrors/skyboxes, be sure to disable them as well.
                polymost_setEnabled(GL_STENCIL_TEST);
                glStencilOp(GL_REPLACE, GL_REPLACE, GL_REPLACE);
                glStencilFunc(GL_ALWAYS, 1, 0xFF);
                polymost_setDisabled(GL_DEPTH_TEST);
                polymost_useColorOnly(true);
                glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);

                glColor4f(1.f, 1.f, 0.f, 1.f);
                vec2f_t dfloor[3] = {{vsp[i].x, vsp[i].fy[0]}, {vsp[vsp[i].n].x, vsp[i].fy[1]}, {vsp[i].x, vsp[i].fy[0]}};
                polymost_drawpoly(dfloor, 3, domostpolymethod);

                glColor4f(0.f, 1.f, 1.f, 1.f);
                vec2f_t dceil[3] = {{vsp[i].x, vsp[i].cy[0]}, {vsp[vsp[i].n].x, vsp[i].cy[1]}, {vsp[i].x, vsp[i].cy[0]}};
                polymost_drawpoly(dceil, 3, domostpolymethod);

                glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
                polymost_useColorOnly(false);
                polymost_setEnabled(GL_DEPTH_TEST);
                glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
                glStencilFunc(GL_EQUAL, 0, 0xFF);
                glColor4f(1.f, 1.f, 1.f, 1.f);
#endif
                continue;
            }
            if (vsp[ni].x - vsp[i].x < DOMOST_OFFSET)
            {
                vsp[i].x = vsp[ni].x;
                vsp[i].cy[0] = vsp[ni].cy[0];
                vsp[i].fy[0] = vsp[ni].fy[0];
                vsp[i].ctag = vsp[ni].ctag;
                vsp[i].ftag = vsp[ni].ftag;
                vsmerge(i, ni);
                continue;
            }
        }
        i = ni;
    }
    while (i);
#endif
}

#ifdef YAX_ENABLE
static void yax_polymost_domost(const int yaxbunch, float x0, float y0, float x1, float y1)
{
    int const dir = (x0 < x1);

    if (dir) //clip dmost (floor)
    {
        y0 -= DOMOST_OFFSET;
        y1 -= DOMOST_OFFSET;
    }
    else //clip umost (ceiling)
    {
        if (x0 == x1) return;
        swapfloat(&x0, &x1);
        swapfloat(&y0, &y1);
        y0 += DOMOST_OFFSET;
        y1 += DOMOST_OFFSET; //necessary?
    }

    // Test if span is outside screen bounds
    if (x1 < xbl || x0 > xbr)
    {
        domost_rejectcount++;
        return;
    }

    vec2f_t dm0 = { x0, y0 };
    vec2f_t dm1 = { x1, y1 };

    float const slop = (dm1.y - dm0.y) / (dm1.x - dm0.x);

    if (dm0.x < xbl)
    {
        dm0.y += slop*(xbl-dm0.x);
        dm0.x = xbl;
    }

    if (dm1.x > xbr)
    {
        dm1.y += slop*(xbr-dm1.x);
        dm1.x = xbr;
    }

    vec2f_t n0, n1;
    float spx[4];
    int32_t  spt[4];

    for (bssize_t newi, i=yax_vsp[yaxbunch][0].n; i; i=newi)
    {
        newi = yax_vsp[yaxbunch][i].n; n0.x = yax_vsp[yaxbunch][i].x; n1.x = yax_vsp[yaxbunch][newi].x;

        if ((dm0.x >= n1.x) || (n0.x >= dm1.x) || (yax_vsp[yaxbunch][i].ctag <= 0)) continue;

        double const dx = double(n1.x)-double(n0.x);
        double const cy = yax_vsp[yaxbunch][i].cy[0],
                     cv = yax_vsp[yaxbunch][i].cy[1]-cy;

        int scnt = 0;

        //Test if left edge requires split (dm0.x,dm0.y) (nx0,cy(0)),<dx,cv(0)>
        if ((dm0.x > n0.x) && (dm0.x < n1.x))
        {
            double const t = (dm0.x-n0.x)*cv - (dm0.y-cy)*dx;
            if (((!dir) && (t <= 0.0)) || ((dir) && (t >= 0.0)))
                { spx[scnt] = dm0.x; spt[scnt] = -1; scnt++; }
        }

        //Test for intersection on umost (0) and dmost (1)

        double const d = ((double(dm0.y) - double(dm1.y)) * dx) - ((double(dm0.x) - double(dm1.x)) * cv);

        double const n = ((double(dm0.y) - cy) * dx) - ((double(dm0.x) - double(n0.x)) * cv);

        double const fnx = double(dm0.x) + ((n / d) * (double(dm1.x) - double(dm0.x)));

        if ((fabs(d) > fabs(n)) && (d * n >= 0.0) && (fnx > n0.x) && (fnx < n1.x))
            spx[scnt] = fnx, spt[scnt++] = 0;

        //Nice hack to avoid full sort later :)
        if ((scnt >= 2) && (spx[scnt-1] < spx[scnt-2]))
        {
            swapfloat(&spx[scnt-1], &spx[scnt-2]);
            swaplong(&spt[scnt-1], &spt[scnt-2]);
        }

        //Test if right edge requires split
        if ((dm1.x > n0.x) && (dm1.x < n1.x))
        {
            double const t = (double(dm1.x)- double(n0.x))*cv - (double(dm1.y)- double(cy))*dx;
            if (((!dir) && (t <= 0.0)) || ((dir) && (t >= 0.0)))
                { spx[scnt] = dm1.x; spt[scnt] = -1; scnt++; }
        }

        yax_vsp[yaxbunch][i].tag = yax_vsp[yaxbunch][newi].tag = -1;

        float const rdx = 1.f/dx;

        for (bssize_t z=0, vcnt=0; z<=scnt; z++,i=vcnt)
        {
            float t;

            if (z == scnt)
                goto skip;

            t = (spx[z]-n0.x)*rdx;
            vcnt = yax_vsinsaft(yaxbunch, i);
            yax_vsp[yaxbunch][i].cy[1] = t*cv + cy;
            yax_vsp[yaxbunch][vcnt].x = spx[z];
            yax_vsp[yaxbunch][vcnt].cy[0] = yax_vsp[yaxbunch][i].cy[1];
            yax_vsp[yaxbunch][vcnt].tag = spt[z];

skip: ;
            int32_t const ni = yax_vsp[yaxbunch][i].n; if (!ni) continue; //this 'if' fixes many bugs!
            float const dx0 = yax_vsp[yaxbunch][i].x; if (dm0.x > dx0) continue;
            float const dx1 = yax_vsp[yaxbunch][ni].x; if (dm1.x < dx1) continue;
            n0.y = (dx0-dm0.x)*slop + dm0.y;
            n1.y = (dx1-dm0.x)*slop + dm0.y;

            //      dx0           dx1
            //       ~             ~
            //----------------------------
            //     t0+=0         t1+=0
            //   vsp[i].cy[0]  vsp[i].cy[1]
            //============================
            //     t0+=1         t1+=3
            //============================
            //   vsp[i].fy[0]    vsp[i].fy[1]
            //     t0+=2         t1+=6
            //
            //     ny0 ?         ny1 ?

            int k = 4;

            if (!dir)
            {
                if ((yax_vsp[yaxbunch][i].tag == 0) || (n0.y <= yax_vsp[yaxbunch][i].cy[0]+DOMOST_OFFSET)) k--;
                if ((yax_vsp[yaxbunch][ni].tag == 0) || (n1.y <= yax_vsp[yaxbunch][i].cy[1]+DOMOST_OFFSET)) k -= 3;
                switch (k)
                {
                    case 4:
                    {
                        yax_vsp[yaxbunch][i].cy[0] = n0.y;
                        yax_vsp[yaxbunch][i].cy[1] = n1.y;
                        yax_vsp[yaxbunch][i].ctag = gtag;
                    }
                    break;
                    case 1:
                    case 2:
                    {
                        yax_vsp[yaxbunch][i].cy[0] = n0.y;
                        yax_vsp[yaxbunch][i].ctag = gtag;
                    }
                    break;
                    case 3:
                    {
                        yax_vsp[yaxbunch][i].cy[1] = n1.y;
                        yax_vsp[yaxbunch][i].ctag = gtag;
                    }
                    break;
                    default: break;
                }
            }
            else
            {
                if ((yax_vsp[yaxbunch][i].tag == 0) || (n0.y >= yax_vsp[yaxbunch][i].cy[0]-DOMOST_OFFSET)) k++;
                if ((yax_vsp[yaxbunch][ni].tag == 0) || (n1.y >= yax_vsp[yaxbunch][i].cy[1]-DOMOST_OFFSET)) k += 3;
                switch (k)
                {
                case 4:
                {
                    yax_vsp[yaxbunch][i].cy[0] = n0.y;
                    yax_vsp[yaxbunch][i].cy[1] = n1.y;
                    yax_vsp[yaxbunch][i].ctag = gtag;
                }
                    break;
                case 7:
                case 6:
                {
                    yax_vsp[yaxbunch][i].cy[0] = n0.y;
                    yax_vsp[yaxbunch][i].ctag = gtag;
                }
                    break;
                case 5:
                {
                    yax_vsp[yaxbunch][i].cy[1] = n1.y;
                    yax_vsp[yaxbunch][i].ctag = gtag;
                }
                    break;
                default:
                    break;
                }
            }
        }
    }

    gtag++;

    //Combine neighboring vertical strips with matching collinear top&bottom edges
    //This prevents x-splits from propagating through the entire scan
#ifdef COMBINE_STRIPS
    int i = yax_vsp[yaxbunch][0].n;

    do
    {
        int const ni = yax_vsp[yaxbunch][i].n;

        if ((yax_vsp[yaxbunch][i].ctag == yax_vsp[yaxbunch][ni].ctag))
        {
            yax_vsp[yaxbunch][i].cy[1] = yax_vsp[yaxbunch][ni].cy[1];
            yax_vsdel(yaxbunch, ni);
        }
        else i = ni;
    }
    while (i);
#endif
}

static int32_t should_clip_cfwall(float x0, float y0, float x1, float y1)
{
    int const dir = (x0 < x1);

    if (dir && yax_globallev >= YAX_MAXDRAWS)
        return 1;

    if (!dir && yax_globallev <= YAX_MAXDRAWS)
        return 1;

    if (dir) //clip dmost (floor)
    {
        y0 -= DOMOST_OFFSET;
        y1 -= DOMOST_OFFSET;
    }
    else //clip umost (ceiling)
    {
        if (x0 == x1) return 1;
        swapfloat(&x0, &x1);
        swapfloat(&y0, &y1);
        y0 += DOMOST_OFFSET;
        y1 += DOMOST_OFFSET; //necessary?
    }

    x0 -= DOMOST_OFFSET;
    x1 += DOMOST_OFFSET;

    // Test if span is outside screen bounds
    if (x1 < xbl || x0 > xbr)
        return 1;

    vec2f_t dm0 = { x0, y0 };
    vec2f_t dm1 = { x1, y1 };

    float const slop = (dm1.y - dm0.y) / (dm1.x - dm0.x);

    if (dm0.x < xbl)
    {
        dm0.y += slop*(xbl-dm0.x);
        dm0.x = xbl;
    }

    if (dm1.x > xbr)
    {
        dm1.y += slop*(xbr-dm1.x);
        dm1.x = xbr;
    }

    vec2f_t n0, n1;
    float spx[6], spcy[6], spfy[6];
    int32_t spt[6];

    for (bssize_t newi, i=vsp[0].n; i; i=newi)
    {
        newi = vsp[i].n; n0.x = vsp[i].x; n1.x = vsp[newi].x;

        if ((dm0.x >= n1.x) || (n0.x >= dm1.x) || (vsp[i].ctag <= 0)) continue;

        float const dx = n1.x-n0.x;
        float const cy[2] = { vsp[i].cy[0], vsp[i].fy[0] },
                    cv[2] = { vsp[i].cy[1]-cy[0], vsp[i].fy[1]-cy[1] };

        int scnt = 0;

        spx[scnt] = n0.x; spt[scnt] = -1; scnt++;

        //Test if left edge requires split (dm0.x,dm0.y) (nx0,cy(0)),<dx,cv(0)>
        if ((dm0.x > n0.x) && (dm0.x < n1.x))
        {
            float const t = (dm0.x-n0.x)*cv[dir] - (dm0.y-cy[dir])*dx;
            if (((!dir) && (t < 0.f)) || ((dir) && (t > 0.f)))
                { spx[scnt] = dm0.x; spt[scnt] = -1; scnt++; }
        }

        //Test for intersection on umost (0) and dmost (1)

        float const d[2] = { ((dm0.y - dm1.y) * dx) - ((dm0.x - dm1.x) * cv[0]),
                             ((dm0.y - dm1.y) * dx) - ((dm0.x - dm1.x) * cv[1]) };

        float const n[2] = { ((dm0.y - cy[0]) * dx) - ((dm0.x - n0.x) * cv[0]),
                             ((dm0.y - cy[1]) * dx) - ((dm0.x - n0.x) * cv[1]) };

        float const fnx[2] = { dm0.x + ((n[0] / d[0]) * (dm1.x - dm0.x)),
                               dm0.x + ((n[1] / d[1]) * (dm1.x - dm0.x)) };

        if ((Bfabsf(d[0]) > Bfabsf(n[0])) && (d[0] * n[0] >= 0.f) && (fnx[0] > n0.x) && (fnx[0] < n1.x))
            spx[scnt] = fnx[0], spt[scnt++] = 0;

        if ((Bfabsf(d[1]) > Bfabsf(n[1])) && (d[1] * n[1] >= 0.f) && (fnx[1] > n0.x) && (fnx[1] < n1.x))
            spx[scnt] = fnx[1], spt[scnt++] = 1;

        //Nice hack to avoid full sort later :)
        if ((scnt >= 2) && (spx[scnt-1] < spx[scnt-2]))
        {
            swapfloat(&spx[scnt-1], &spx[scnt-2]);
            swaplong(&spx[scnt-1], &spx[scnt-2]);
        }

        //Test if right edge requires split
        if ((dm1.x > n0.x) && (dm1.x < n1.x))
        {
            float const t = (dm1.x-n0.x)*cv[dir] - (dm1.y-cy[dir])*dx;
            if (((!dir) && (t < 0.f)) || ((dir) && (t > 0.f)))
                { spx[scnt] = dm1.x; spt[scnt] = -1; scnt++; }
        }

        spx[scnt] = n1.x; spt[scnt] = -1; scnt++;

        float const rdx = 1.f/dx;
        for (bssize_t z=0; z<scnt; z++)
        {
            float const t = (spx[z]-n0.x)*rdx;
            spcy[z] = t*cv[0]+cy[0];
            spfy[z] = t*cv[1]+cy[1];
        }

        for (bssize_t z=0; z<scnt-1; z++)
        {
            float const dx0 = spx[z];
            float const dx1 = spx[z+1];
            n0.y = (dx0-dm0.x)*slop + dm0.y;
            n1.y = (dx1-dm0.x)*slop + dm0.y;

            //      dx0           dx1
            //       ~             ~
            //----------------------------
            //     t0+=0         t1+=0
            //   vsp[i].cy[0]  vsp[i].cy[1]
            //============================
            //     t0+=1         t1+=3
            //============================
            //   vsp[i].fy[0]    vsp[i].fy[1]
            //     t0+=2         t1+=6
            //
            //     ny0 ?         ny1 ?

            int k = 4;
            if (dir)
            {
                if ((spt[z] == 0) || (n0.y <= spcy[z]+DOMOST_OFFSET)) k--;
                if ((spt[z+1] == 0) || (n1.y <= spcy[z+1]+DOMOST_OFFSET)) k -= 3;
                if (k != 0)
                    return 1;
            }
            else
            {
                if ((spt[z] == 1) || (n0.y >= spfy[z]-DOMOST_OFFSET)) k++;
                if ((spt[z+1] == 1) || (n1.y >= spfy[z+1]-DOMOST_OFFSET)) k += 3;
                if (k != 8)
                    return 1;
            }
        }
    }
    return 0;
}

#endif

void polymost_editorfunc(void)
{
    const float ratio = r_usenewaspect ? (fxdim / fydim) / (320.f / 240.f) : 1.f;

    vec3f_t tvect = { 1.f,
                      (fsearchx-ghalfx)/ghalfx*ratio,
                      ((fsearchy-ghoriz)*16.f*(240.f/320.f))/ghoriz };

    //Standard Left/right rotation
    vec3_t v = { Blrintf(tvect.x * fcosglobalang - tvect.y * fsinglobalang),
                 Blrintf(tvect.x * fsinglobalang + tvect.y * fcosglobalang), Blrintf(tvect.z * 16384.f) };

    vec3_t vect = { globalposx, globalposy, globalposz };

    hitdata_t *hit = &polymost_hitdata;

    hitallsprites = 1;

    hitscan((const vec3_t *) &vect, globalcursectnum, //Start position
        v.x, v.y, v.z, hit, spriteinsertmode ? 0xffff0030 | (CSTAT_SPRITE_BLOCK << 16) : 0xffff0030);

    hitallsprites = 0;
}


// variables that are set to ceiling- or floor-members, depending
// on which one is processed right now
static int32_t global_cf_z;
static float global_cf_xpanning, global_cf_ypanning, global_cf_heinum;
static int32_t global_cf_shade, global_cf_pal, global_cf_fogpal;
static float (*global_getzofslope_func)(usectorptr_t, float, float);

static void polymost_internal_nonparallaxed(vec2f_t n0, vec2f_t n1, float ryp0, float ryp1, float x0, float x1,
                                            float y0, float y1, int32_t sectnum)
{
    int const have_floor = sectnum & MAXSECTORS;
    sectnum &= ~MAXSECTORS;
    auto const sec = (usectorptr_t)&sector[sectnum];

    // comments from floor code:
            //(singlobalang/-16384*(sx-ghalfx) + 0*(sy-ghoriz) + (cosviewingrangeglobalang/16384)*ghalfx)*d + globalposx    = u*16
            //(cosglobalang/ 16384*(sx-ghalfx) + 0*(sy-ghoriz) + (sinviewingrangeglobalang/16384)*ghalfx)*d + globalposy    = v*16
            //(                  0*(sx-ghalfx) + 1*(sy-ghoriz) + (                             0)*ghalfx)*d + globalposz/16 = (sec->floorz/16)

    float ft[4] = { fglobalposx, fglobalposy, fcosglobalang, fsinglobalang };

    buildgl_outputDebugMessage(3, "polymost_internal_nonparallaxed(n0:{x:%f, y:%f}, n1:{x:%f, y:%f}, ryp0:%f, ryp1:%f, x0:%f, x1:%f, y0:%f, y1:%f, sectnum:%d)",
                                  n0.x, n0.y, n1.x, n1.y, ryp0, ryp1, x0, x1, y0, y1, sectnum);

    if (globalorientation & 64)
    {
        //relative alignment
        vec2_t const xy = { wall[wall[sec->wallptr].point2].x - wall[sec->wallptr].x,
                            wall[wall[sec->wallptr].point2].y - wall[sec->wallptr].y };
        float r;

        if (globalorientation & 2)
        {
            int i = krecipasm(nsqrtasm(uhypsq(xy.x,xy.y)));
            r = i * (1.f/1073741824.f);
        }
        else
        {
            int i = nsqrtasm(uhypsq(xy.x,xy.y)); if (i == 0) i = 1024; else i = tabledivide32(1048576, i);
            r = i * (1.f/1048576.f);
        }

        vec2f_t const fxy = { xy.x*r, xy.y*r };

        ft[0] = ((float)(globalposx - wall[sec->wallptr].x)) * fxy.x + ((float)(globalposy - wall[sec->wallptr].y)) * fxy.y;
        ft[1] = ((float)(globalposy - wall[sec->wallptr].y)) * fxy.x - ((float)(globalposx - wall[sec->wallptr].x)) * fxy.y;
        ft[2] = fcosglobalang * fxy.x + fsinglobalang * fxy.y;
        ft[3] = fsinglobalang * fxy.x - fcosglobalang * fxy.y;

        globalorientation ^= (!(globalorientation & 4)) ? 32 : 16;
    }

    xtex.d = 0;
    ytex.d = gxyaspect;

    if (!(globalorientation&2) && global_cf_z-globalposz)  // PK 2012: don't allow div by zero
            ytex.d /= (double)(global_cf_z-globalposz);

    otex.d = -ghoriz * ytex.d;

    if (globalorientation & 8)
    {
        ft[0] *=  (1.f / 8.f);
        ft[1] *= -(1.f / 8.f);
        ft[2] *=  (1.f / 2097152.f);
        ft[3] *=  (1.f / 2097152.f);
    }
    else
    {
        ft[0] *=  (1.f / 16.f);
        ft[1] *= -(1.f / 16.f);
        ft[2] *=  (1.f / 4194304.f);
        ft[3] *=  (1.f / 4194304.f);
    }

    xtex.u = ft[3] * -(1.f / 65536.f) * (double)viewingrange;
    xtex.v = ft[2] * -(1.f / 65536.f) * (double)viewingrange;
    ytex.u = ft[0] * ytex.d;
    ytex.v = ft[1] * ytex.d;
    otex.u = ft[0] * otex.d;
    otex.v = ft[1] * otex.d;
    otex.u += (ft[2] - xtex.u) * ghalfx;
    otex.v -= (ft[3] + xtex.v) * ghalfx;

    //Texture flipping
    if (globalorientation&4)
    {
        swapdouble(&xtex.u, &xtex.v);
        swapdouble(&ytex.u, &ytex.v);
        swapdouble(&otex.u, &otex.v);
    }

    if (globalorientation&16) { xtex.u = -xtex.u; ytex.u = -ytex.u; otex.u = -otex.u; }
    if (globalorientation&32) { xtex.v = -xtex.v; ytex.v = -ytex.v; otex.v = -otex.v; }

    //Texture panning
    vec2f_t fxy = { global_cf_xpanning * ((float)(1 << (picsiz[globalpicnum] & 15))) * (1.0f / 256.f),
                    global_cf_ypanning * ((float)(1 << (picsiz[globalpicnum] >> 4))) * (1.0f / 256.f) };

    if ((globalorientation&(2+64)) == (2+64)) //Hack for panning for slopes w/ relative alignment
    {
        float r = global_cf_heinum * (1.0f / 4096.f);
        r = 1.f/ Bsqrtf(r * r + 1);

        if (!(globalorientation & 4))
            fxy.y *= r;
        else
            fxy.x *= r;
    }
    ytex.u += ytex.d*fxy.x; otex.u += otex.d*fxy.x;
    ytex.v += ytex.d*fxy.y; otex.v += otex.d*fxy.y;

    if (globalorientation&2) //slopes
    {
        //Pick some point guaranteed to be not collinear to the 1st two points
        vec2f_t dxy = { n1.y - n0.y, n0.x - n1.x };

        float const dxyr = 1.f / Bsqrtf(dxy.x * dxy.x + dxy.y * dxy.y);

        dxy.x *= dxyr * 4096.f;
        dxy.y *= dxyr * 4096.f;

        vec2f_t const oxy = { n0.x + dxy.x, n0.y + dxy.y };

        float const ox2 = (oxy.y - fglobalposy) * gcosang - (oxy.x - fglobalposx) * gsinang;
        float oy2 = 1.f / ((oxy.x - fglobalposx) * gcosang2 + (oxy.y - fglobalposy) * gsinang2);

        double const px[3] = { x0, x1, (double)ghalfx * ox2 * oy2 + ghalfx };

        oy2 *= gyxscale;

        double py[3] = { ryp0 + (double)ghoriz, ryp1 + (double)ghoriz, oy2 + (double)ghoriz };

        vec3d_t const duv[3] = {
            { (px[0] * xtex.d + py[0] * ytex.d + otex.d),
              (px[0] * xtex.u + py[0] * ytex.u + otex.u),
              (px[0] * xtex.v + py[0] * ytex.v + otex.v)
            },
            { (px[1] * xtex.d + py[1] * ytex.d + otex.d),
              (px[1] * xtex.u + py[1] * ytex.u + otex.u),
              (px[1] * xtex.v + py[1] * ytex.v + otex.v)
            },
            { (px[2] * xtex.d + py[2] * ytex.d + otex.d),
              (px[2] * xtex.u + py[2] * ytex.u + otex.u),
              (px[2] * xtex.v + py[2] * ytex.v + otex.v)
            }
        };

        py[0] = y0;
        py[1] = y1;
        py[2] = double(global_getzofslope_func((usectorptr_t)&sector[sectnum], oxy.x, oxy.y) - globalposz) * oy2 + ghoriz;

        vec3f_t oxyz[2] = { { (float)(py[1] - py[2]), (float)(py[2] - py[0]), (float)(py[0] - py[1]) },
                            { (float)(px[2] - px[1]), (float)(px[0] - px[2]), (float)(px[1] - px[0]) } };

        float const r = 1.f / (oxyz[0].x * px[0] + oxyz[0].y * px[1] + oxyz[0].z * px[2]);

        xtex.d = (oxyz[0].x * duv[0].d + oxyz[0].y * duv[1].d + oxyz[0].z * duv[2].d) * r;
        xtex.u = (oxyz[0].x * duv[0].u + oxyz[0].y * duv[1].u + oxyz[0].z * duv[2].u) * r;
        xtex.v = (oxyz[0].x * duv[0].v + oxyz[0].y * duv[1].v + oxyz[0].z * duv[2].v) * r;

        ytex.d = (oxyz[1].x * duv[0].d + oxyz[1].y * duv[1].d + oxyz[1].z * duv[2].d) * r;
        ytex.u = (oxyz[1].x * duv[0].u + oxyz[1].y * duv[1].u + oxyz[1].z * duv[2].u) * r;
        ytex.v = (oxyz[1].x * duv[0].v + oxyz[1].y * duv[1].v + oxyz[1].z * duv[2].v) * r;

        otex.d = duv[0].d - px[0] * xtex.d - py[0] * ytex.d;
        otex.u = duv[0].u - px[0] * xtex.u - py[0] * ytex.u;
        otex.v = duv[0].v - px[0] * xtex.v - py[0] * ytex.v;

        if (globalorientation&64) //Hack for relative alignment on slopes
        {
            float r = global_cf_heinum * (1.0f / 4096.f);
            r = Bsqrtf(r*r+1);
            if (!(globalorientation&4)) { xtex.v *= r; ytex.v *= r; otex.v *= r; }
            else { xtex.u *= r; ytex.u *= r; otex.u *= r; }
        }
    }

    domostpolymethod = (globalorientation>>7) & DAMETH_MASKPROPS;

    pow2xsplit = 0;
    drawpoly_alpha = 0.f;
    drawpoly_blend = 0;

    if (polymost_usetileshades() != TS_SHADETABLE || (usehightile && hicfindsubst(globalpicnum, globalpal, hictinting[globalpal].f & HICTINT_ALWAYSUSEART)))
        calc_and_apply_fog(fogshade(global_cf_shade, global_cf_pal), sec->visibility, POLYMOST_CHOOSE_FOG_PAL(global_cf_fogpal, global_cf_pal));

    if (have_floor)
    {
        if (globalposz > getflorzofslope(sectnum, globalposx, globalposy))
            domostpolymethod = DAMETH_BACKFACECULL; //Back-face culling

        if (domostpolymethod & DAMETH_MASKPROPS)
            buildgl_setEnabled(GL_BLEND);

        polymost_domost(x0, y0, x1, y1); //flor
    }
    else
    {
        if (globalposz < getceilzofslope(sectnum, globalposx, globalposy))
            domostpolymethod = DAMETH_BACKFACECULL; //Back-face culling

        if (domostpolymethod & DAMETH_MASKPROPS)
            buildgl_setEnabled(GL_BLEND);

        polymost_domost(x1, y1, x0, y0); //ceil
    }

    if (domostpolymethod & DAMETH_MASKPROPS)
        buildgl_setDisabled(GL_BLEND);

    domostpolymethod = DAMETH_NOMASK;
}

static void calc_ypanning(int32_t refposz, float ryp0, float ryp1,
                          float x0, float x1, uint8_t ypan, uint8_t yrepeat,
                          int32_t dopancor)
{
    float const t0 = ((float)(refposz-globalposz))*ryp0 + ghoriz;
    float const t1 = ((float)(refposz-globalposz))*ryp1 + ghoriz;
    float t = (float(xtex.d*x0 + otex.d) * (float)yrepeat) / ((x1-x0) * ryp0 * 2048.f);
    int i = (1<<(picsiz[globalpicnum]>>4));
    if (i < tilesiz[globalpicnum].y) i <<= 1;

#ifdef NEW_MAP_FORMAT
    if (g_loadedMapVersion >= 10)
        i = tilesiz[globalpicnum].y;
    else
#endif
    if (picanm[globalpicnum].tileflags & TILEFLAGS_TRUENPOT)
    {
        i = tilesiz[globalpicnum].y;
    }
    else if (polymost_is_npotmode())
    {
        t *= (float)tilesiz[globalpicnum].y / i;
        i = tilesiz[globalpicnum].y;
    }
    else if (!(glinfo.texnpot && r_npotwallmode == 2) && dopancor)
    {
        // Carry out panning "correction" to make it look like classic in some
        // cases, but failing in the general case.
        int32_t yoffs = Blrintf((i-tilesiz[globalpicnum].y)*(255.f/i));

        if (ypan > 256-yoffs)
            ypan -= yoffs;
    }

    float const fy = (float)(ypan * i) * (1.f / 256.f);

    xtex.v = double(t0 - t1) * t;
    ytex.v = double(x1 - x0) * t;
    otex.v = -xtex.v * x0 - ytex.v * t0 + fy * otex.d;
    xtex.v += fy * xtex.d;
    ytex.v += fy * ytex.d;
}

static inline int32_t testvisiblemost(float const x0, float const x1)
{
    for (bssize_t i=vsp[0].n, newi; i; i=newi)
    {
        newi = vsp[i].n;
        if ((x0 < vsp[newi].x) && (vsp[i].x < x1) && (vsp[i].ctag >= 0))
            return 1;
    }
    return 0;
}

static inline int polymost_getclosestpointonwall(vec2_t const pos, int32_t dawall, vec2_t * const n)
{
    vec2_t const w = { wall[dawall].x, wall[dawall].y };
    vec2_t const d = { POINT2(dawall).x - w.x, POINT2(dawall).y - w.y };
    int64_t i = d.x * ((int64_t)pos.x - w.x) + d.y * ((int64_t)pos.y - w.y);

    if (i < 0)
        return 1;

    int64_t const j = (int64_t)d.x * d.x + (int64_t)d.y * d.y;

    if (i > j)
        return 1;

    i = tabledivide64((i << 15), j) << 15;

    n->x = w.x + ((d.x * i) >> 30);
    n->y = w.y + ((d.y * i) >> 30);

    return 0;
}

float fgetceilzofslope(usectorptr_t sec, float dax, float day)
{
    if (!(sec->ceilingstat&2))
        return float(sec->ceilingz);

    auto const wal  = (uwallptr_t)&wall[sec->wallptr];
    auto const wal2 = (uwallptr_t)&wall[wal->point2];

    vec2_t const w = wal->xy;
    vec2_t const d = { wal2->x - w.x, wal2->y - w.y };

    int const i = nsqrtasm(uhypsq(d.x,d.y))<<5;
    if (i == 0) return sec->ceilingz;

    float const j = (d.x*(day-w.y)-d.y*(dax-w.x))*(1.f/8.f);
    return float(sec->ceilingz) + (sec->ceilingheinum*j)/i;
}

float fgetflorzofslope(usectorptr_t sec, float dax, float day)
{
    if (!(sec->floorstat&2))
        return float(sec->floorz);

    auto const wal  = (uwallptr_t)&wall[sec->wallptr];
    auto const wal2 = (uwallptr_t)&wall[wal->point2];

    vec2_t const w = wal->xy;
    vec2_t const d = { wal2->x - w.x, wal2->y - w.y };

    int const i = nsqrtasm(uhypsq(d.x,d.y))<<5;
    if (i == 0) return sec->floorz;

    float const j = (d.x*(day-w.y)-d.y*(dax-w.x))*(1.f/8.f);
    return float(sec->floorz) + (sec->floorheinum*j)/i;
}

void fgetzsofslope(usectorptr_t sec, float dax, float day, float* ceilz, float *florz)
{
    *ceilz = float(sec->ceilingz); *florz = float(sec->floorz);

    if (((sec->ceilingstat|sec->floorstat)&2) != 2)
        return;

    auto const wal  = (uwallptr_t)&wall[sec->wallptr];
    auto const wal2 = (uwallptr_t)&wall[wal->point2];

    vec2_t const d = { wal2->x - wal->x, wal2->y - wal->y };

    int const i = nsqrtasm(uhypsq(d.x,d.y))<<5;
    if (i == 0) return;

    float const j = (d.x*(day-wal->y)-d.y*(dax-wal->x))*(1.f/8.f);
    if (sec->ceilingstat&2)
        *ceilz += (sec->ceilingheinum*j)/i;
    if (sec->floorstat&2)
        *florz += (sec->floorheinum*j)/i;
}

#ifdef USE_OPENXR
// Test hook (EDUKE32_XR_TEST_SKY_PATTERN): a sky panel's pixels become 4x4 blocks of bright random
// colours, keeping the tile's size and layout, so dark or plain skies can be measured too.
static void xrPatternSkyTile(int tile)
{
    static std::vector<bool> done(MAXTILES);
    if ((unsigned)tile>=MAXTILES || done[tile] || !tileLoad(tile) || !waloff[tile]) return;
    done[tile]=true;
    static uint8_t const colours[8][3]={{255,40,40},{40,255,40},{60,90,255},{255,255,40},{255,40,255},{40,255,255},{255,255,255},{255,140,0}};
    uint8_t indices[8];
    for (int i=0;i<8;i++) indices[i]=paletteGetClosestColorUpToIndex(colours[i][0],colours[i][1],colours[i][2],254);
    auto const pixels=(uint8_t *)waloff[tile];
    int const w=tilesiz[tile].x, h=tilesiz[tile].y;
    for (int x=0;x<w;x++)
        for (int y=0;y<h;y++)
        {
            uint32_t hash=uint32_t(x/4)*73856093u ^ uint32_t(y/4)*19349663u;   // same in every frame of an animated sky
            hash^=hash>>13; hash*=0x5bd1e995u; hash^=hash>>15;
            pixels[x*h+y]=indices[hash&7];
        }
    tileInvalidate(tile,-1,-1);
}
#endif

static void polymost_flatskyrender(vec2f_t const* const dpxy, int32_t const n, int32_t method)
{
#ifdef USE_OPENXR
    static bool const xrSkyPattern = Bgetenv("EDUKE32_XR_TEST_SKY_PATTERN") != nullptr;
    if (xrSkyPattern && xrProjection.active) globalshade = 0;
#endif
    flatskyrender = 0;
    vec2f_t xys[8];

#ifdef USE_OPENXR
    // Headset: map the sky in Polymost's own un-pitched view space and let the view rotation (the
    // GL rotation matrix) pitch it like every wall. Native Build maps it in screen space instead
    // (the rotation below is the screen projection's), which pins the sky's rows to the screen: in
    // a headset the sky then follows the head whenever it looks up or down.
    float const skyChang = xrProjection.active ? 1.f : gchang, skyShang = xrProjection.active ? 0.f : gshang;
#else
    float const skyChang = gchang, skyShang = gshang;
#endif

    // Transform polygon to sky coordinates
    for (int i = 0; i < n; i++)
    {
        vec3f_t const o = { dpxy[i].x-ghalfx, dpxy[i].y-ghalfy, ghalfx / gvrcorrection };

        //Up/down rotation
        vec3d_t v = { o.x, o.y * skyChang - o.z * skyShang, o.z * skyChang + o.y * skyShang };
        float const r = (ghalfx / gvrcorrection) / v.z;
        xys[i].x = v.x * r + ghalfx;
        xys[i].y = v.y * r + ghalfy;
    }

    float const fglobalang = fix16_to_float(qglobalang);
    int32_t dapyscale, dapskybits, dapyoffs, daptileyscale;
    int8_t const * dapskyoff = getpsky(globalpicnum, &dapyscale, &dapskybits, &dapyoffs, &daptileyscale);
    ghoriz = (qglobalhoriz*(1.f/65536.f)-float(ydimen>>1))*dapyscale*(1.f/65536.f)+float(ydimen>>1)+ghorizcorrect;
#ifdef USE_OPENXR
    // Headset: the sky is mapped in the un-pitched view space (above), whose horizon is its centre
    // row. Native Build also shifts the horizon by the view's horizon (scaled by the sky's parallax
    // factor); here that horizon carries the head pitch, which the view rotation already applies.
    if (xrProjection.active) ghoriz = float(ydimen>>1);
#endif

    float const dd = fxdimen*.0000001f; //Adjust sky depth based on screen size!
    float vv[2];
    float t = (float)((1<<(picsiz[globalpicnum]&15))<<dapskybits);
    vv[1] = dd*((float)xdimscale*fviewingrange) * (1.f/(daptileyscale*65536.f));
    vv[0] = dd*((float)((tilesiz[globalpicnum].y>>1)+dapyoffs)) - vv[1]*ghoriz;
    int ti = (1<<(picsiz[globalpicnum]>>4)); if (ti != tilesiz[globalpicnum].y) ti += ti;
    vec3f_t o;

    skyclamphack = 0;

    xtex.d = xtex.v = 0;
    ytex.d = ytex.u = 0;
    otex.d = dd;
    xtex.u = otex.d * (t * double(((uint64_t)xdimscale * yxaspect) * viewingrange)) *
                        (1.0 / (16384.0 * 65536.0 * 65536.0 * 5.0 * 1024.0));

    ytex.v = vv[1];
    otex.v = r_parallaxskypanning ? vv[0] + dd*(float)global_cf_ypanning*(float)ti*(1.f/256.f) : vv[0];
#ifdef USE_OPENXR
    // The back pass of a split full-pitch view (yaw+pi, gchang < 0) only covers the region past
    // straight up/down, which is above/below the sky band: hold the band's edge row there.
    if (xrProjection.active && xrProjection.pitchOverride && xrProjection.pitchCos < 0.f)
    {
        ytex.v = 0.f;
        otex.v = xrProjection.pitchSin < 0.f ? dd*0.5f : dd*(float(tilesiz[globalpicnum].y)-0.5f);
    }
#endif

    float x0 = xys[0].x, x1 = xys[0].x;

    for (bssize_t i=n-1; i>=1; i--)
    {
        if (xys[i].x < x0) x0 = xys[i].x;
        if (xys[i].x > x1) x1 = xys[i].x;
    }

    int const npot = (1<<(picsiz[globalpicnum]&15)) != tilesiz[globalpicnum].x;
    int const xpanning = (r_parallaxskypanning?global_cf_xpanning:0);

    int const skyClamp = (npot || xpanning != 0) ? 0 : 2;
#ifdef USE_OPENXR
    // A headset can look far above the horizon band: hold the top/bottom rows instead of tiling.
    polymost_setClamp(xrProjection.active ? (skyClamp | 2) : skyClamp);
#else
    polymost_setClamp(skyClamp);
#endif

    picnum32_t picnumbak = globalpicnum;
    int32_t const ogclipdist = globalclipdist;
    globalclipdist = 0;
    ti = globalpicnum;
    o.y = fviewingrange/(ghalfx*256.f); o.z = 1.f/o.y;

#ifdef USE_OPENXR
    // Headset: Build lays the sky panels out linearly in angle at a flat 90-degree screen's scale,
    // so in a perspective view the sky turns faster than the world (4/pi at the centre) and lags at
    // the edges; it reads as the sky moving with the head. Each panel is instead a flat facet of a
    // prism around the viewer, placed and textured in perspective (projective texture mapping), so
    // every view direction keeps its texel (like a sky dome). Polymost's focal length for the level
    // view is ghalfx/gvrcorrection (the walls' own).
    static bool const xrNativeSky = Bgetenv("EDUKE32_XR_TEST_NATIVE_SKY_RATE") != nullptr;   // A/B test hook
    static bool const xrSkyCheck = Bgetenv("EDUKE32_XR_TEST_SKY") != nullptr;
    bool const xrFacets = xrProjection.active && !npot && dapskybits >= 2 && !xrNativeSky;
    if (xrSkyCheck && xrProjection.active)
    {
        static uint32_t calls;
        if (calls++%500==0)
            LOG_F(INFO, "XR sky camera: pic=%d bits=%d yscale=%d yoffs=%d ghalfx=%.2f ghalfy=%.2f ghoriz=%.2f horiz=%.3f gvr=%.4f "
                  "pitch=%.4f,%.4f ang=%.2f xpan=%d ypan=%d tile=%dx%d xdimen=%d ydimen=%d vrange=%d",
                  globalpicnum, dapskybits, dapyscale, dapyoffs, ghalfx, ghalfy, ghoriz, qglobalhoriz/65536.f, gvrcorrection,
                  gshang, gchang, fglobalang, int(xpanning), int(global_cf_ypanning), tilesiz[globalpicnum].x, tilesiz[globalpicnum].y,
                  xdimen, ydimen, viewingrange);
    }
    float const xrFocal = ghalfx / gvrcorrection;
    float const xrUnitsToRadians = 2.f*fPI/2048.f;
    auto const xrAngleAt = [&](float x) { return fglobalang + atanf((x-ghalfx)/xrFocal) / xrUnitsToRadians; };
    auto const xrScreenAt = [&](float angle) {
        float const d = (angle - fglobalang) * xrUnitsToRadians;
        return d >= fPI*0.5f - 1e-3f ? FLT_MAX : d <= -fPI*0.5f + 1e-3f ? -FLT_MAX : ghalfx + xrFocal*tanf(d);
    };
    int y = xrFacets ? ((int32_t)floorf(xrAngleAt(x0)) >> (11-dapskybits))
                     : ((int32_t)(((x0-ghalfx)*o.y)+fglobalang)>>(11-dapskybits));
#else
    int y = ((int32_t)(((x0-ghalfx)*o.y)+fglobalang)>>(11-dapskybits));
#endif
    float fx = x0;

    do
    {
        globalpicnum = dapskyoff[y&((1<<dapskybits)-1)]+ti;
#ifdef USE_OPENXR
        if (xrSkyPattern && xrProjection.active) xrPatternSkyTile(globalpicnum);
#endif
        if (npot)
        {
            float fx = ((float)((y<<(11-dapskybits))-fglobalang))*o.z+ghalfx;
            int tang = (y<<(11-dapskybits))&2047;
            otex.u = otex.d*(t*((float)(tang)) * (1.f/2048.f) + xpanning) - xtex.u*fx;
        }
        else
            otex.u = otex.d*(t*((float)(fglobalang-(y<<(11-dapskybits)))) * (1.f/2048.f) + xpanning) - xtex.u*ghalfx;
        y++;
#ifdef USE_OPENXR
        o.x = fx; fx = xrFacets ? xrScreenAt((float)(y<<(11-dapskybits))) : ((float)((y<<(11-dapskybits))-fglobalang))*o.z+ghalfx;
#else
        o.x = fx; fx = ((float)((y<<(11-dapskybits))-fglobalang))*o.z+ghalfx;
#endif

        if (fx > x1) { fx = x1; ti = -1; }

        vec3d_t otexbak = otex, xtexbak = xtex, ytexbak = ytex;
        float columnLeft = o.x, columnRight = fx;

        // One band of this tile column, between level rows yLo and yHi; a constant band repeats
        // one texture row (vertical edge clamp done geometrically: the shader clamps after NPOT
        // wrapping, so a 300-texel sky tile would otherwise tile upward).
        auto const drawBand = [&](float const yLo, float const yHi, bool const constant, float const row,
                                  float const slopeLo = 0.f, float const slopeHi = 0.f)
        {
        otex = otexbak, xtex = xtexbak, ytex = ytexbak;
        // a constant texel row: v = row wherever the (possibly projective) depth term is
        if (constant) { ytex.v = 0; xtex.v = xtex.d*row; otex.v = otex.d*row; }
        // Transform texture mapping factors
        vec2f_t fxy[3] = { { ghalfx * (1.f - 0.25f), ghalfy * (1.f - 0.25f) },
                          { ghalfx, ghalfy * (1.f + 0.25f) },
                          { ghalfx * (1.f + 0.25f), ghalfy * (1.f - 0.25f) } };

        vec3d_t duv[3] = {
            { (fxy[0].x * xtex.d + fxy[0].y * ytex.d + otex.d),
              (fxy[0].x * xtex.u + fxy[0].y * ytex.u + otex.u),
              (fxy[0].x * xtex.v + fxy[0].y * ytex.v + otex.v)
            },
            { (fxy[1].x * xtex.d + fxy[1].y * ytex.d + otex.d),
              (fxy[1].x * xtex.u + fxy[1].y * ytex.u + otex.u),
              (fxy[1].x * xtex.v + fxy[1].y * ytex.v + otex.v)
            },
            { (fxy[2].x * xtex.d + fxy[2].y * ytex.d + otex.d),
              (fxy[2].x * xtex.u + fxy[2].y * ytex.u + otex.u),
              (fxy[2].x * xtex.v + fxy[2].y * ytex.v + otex.v)
            }
        };
        vec2f_t fxyt[3];
        vec3d_t duvt[3];

        for (int i = 0; i < 3; i++)
        {
            vec2f_t const o = { fxy[i].x-ghalfx, fxy[i].y-ghalfy };
            vec3f_t const o2 = { o.x, o.y, ghalfx / gvrcorrection };

            //Up/down rotation (backwards)
            vec3d_t v = { o2.x, o2.y * skyChang + o2.z * skyShang, o2.z * skyChang - o2.y * skyShang };
            float const r = (ghalfx / gvrcorrection) / v.z;
            fxyt[i].x = v.x * r + ghalfx;
            fxyt[i].y = v.y * r + ghalfy;
            duvt[i].d = duv[i].d*r;
            duvt[i].u = duv[i].u*r;
            duvt[i].v = duv[i].v*r;
        }

        vec3f_t oxyz[2] = { { (float)(fxyt[1].y - fxyt[2].y), (float)(fxyt[2].y - fxyt[0].y), (float)(fxyt[0].y - fxyt[1].y) },
                            { (float)(fxyt[2].x - fxyt[1].x), (float)(fxyt[0].x - fxyt[2].x), (float)(fxyt[1].x - fxyt[0].x) } };

        float const rr = 1.f / (oxyz[0].x * fxyt[0].x + oxyz[0].y * fxyt[1].x + oxyz[0].z * fxyt[2].x);

        xtex.d = (oxyz[0].x * duvt[0].d + oxyz[0].y * duvt[1].d + oxyz[0].z * duvt[2].d) * rr;
        xtex.u = (oxyz[0].x * duvt[0].u + oxyz[0].y * duvt[1].u + oxyz[0].z * duvt[2].u) * rr;
        xtex.v = (oxyz[0].x * duvt[0].v + oxyz[0].y * duvt[1].v + oxyz[0].z * duvt[2].v) * rr;

        ytex.d = (oxyz[1].x * duvt[0].d + oxyz[1].y * duvt[1].d + oxyz[1].z * duvt[2].d) * rr;
        ytex.u = (oxyz[1].x * duvt[0].u + oxyz[1].y * duvt[1].u + oxyz[1].z * duvt[2].u) * rr;
        ytex.v = (oxyz[1].x * duvt[0].v + oxyz[1].y * duvt[1].v + oxyz[1].z * duvt[2].v) * rr;

        otex.d = duvt[0].d - fxyt[0].x * xtex.d - fxyt[0].y * ytex.d;
        otex.u = duvt[0].u - fxyt[0].x * xtex.u - fxyt[0].y * ytex.u;
        otex.v = duvt[0].v - fxyt[0].x * xtex.v - fxyt[0].y * ytex.v;

        vec2f_t cxy[8], cxy2[8];
        int n2 = 0, n3 = 0;

        // Clip to the column's left edge
        for (bssize_t i=0; i<n; i++)
        {
            int const j = i < n-1 ? i + 1 : 0;

            if (xys[i].x >= columnLeft)
                cxy[n2++] = xys[i];

            if ((xys[i].x >= columnLeft) != (xys[j].x >= columnLeft))
            {
                float const r = (columnLeft - xys[i].x) / (xys[j].x - xys[i].x);
                cxy[n2++] = { columnLeft, (xys[j].y - xys[i].y) * r + xys[i].y };
            }
        }

        // Clip to the column's right edge
        for (bssize_t i=0; i<n2; i++)
        {
            int const j = i < n2-1 ? i + 1 : 0;

            if (cxy[i].x <= columnRight)
                cxy2[n3++] = cxy[i];

            if ((cxy[i].x <= columnRight) != (cxy[j].x <= columnRight))
            {
                float const r = (columnRight - cxy[i].x) / (cxy[j].x - cxy[i].x);
                cxy2[n3++] = { columnRight, (cxy[j].y - cxy[i].y) * r + cxy[i].y };
            }
        }

        // Clip to the band's rows
        // Clip to the band's rows: the line y = limit + slope*x (sloped where the facet's depth varies)
        auto const clipRows = [&](float const limit, float const slope, bool const below)
        {
            vec2f_t in[8];
            int const count = n3;
            Bmemcpy(in, cxy2, sizeof(vec2f_t)*count);
            n3 = 0;
            auto const side = [&](vec2f_t const &p) { return p.y - (limit + slope*p.x); };
            for (int i=0; i<count; i++)
            {
                int const j = i < count-1 ? i + 1 : 0;
                float const si = side(in[i]), sj = side(in[j]);
                bool const inside = below ? si <= 0.f : si >= 0.f;
                if (inside && n3 < 8) cxy2[n3++] = in[i];
                if (inside != (below ? sj <= 0.f : sj >= 0.f) && n3 < 8)
                {
                    float const r = si / (si - sj);
                    cxy2[n3++] = { (in[j].x - in[i].x) * r + in[i].x, (in[j].y - in[i].y) * r + in[i].y };
                }
            }
        };
        if (yLo > -FLT_MAX) clipRows(yLo, slopeLo, false);
        if (yHi < FLT_MAX && n3 >= 3) clipRows(yHi, slopeHi, true);
        if (n3 < 3) return;

        // Transform back to polymost coordinates
        for (int i = 0; i < n3; i++)
        {
            vec3f_t const o = { cxy2[i].x-ghalfx, cxy2[i].y-ghalfy, ghalfx / gvrcorrection };

            //Up/down rotation
            vec3d_t v = { o.x, o.y * skyChang + o.z * skyShang, o.z * skyChang - o.y * skyShang };
            float const r = (ghalfx / gvrcorrection) / v.z;
            cxy[i].x = v.x * r + ghalfx;
            cxy[i].y = v.y * r + ghalfy;
        }

        polymost_drawpoly(cxy, n3, method|DAMETH_WALL);
        };

        auto const drawColumn = [&]()
        {
#ifdef USE_OPENXR
        // Level-space rows where the tile's first and last texel rows fall.
        if (xrProjection.active && ytexbak.v > 0.0)
        {
            // v = (otex.v + xtex.v*x + ytex.v*y)/(otex.d + xtex.d*x): both lines slope with a facet's depth
            float const height = float(tilesiz[globalpicnum].y);
            float const yTop = float(-otexbak.v / ytexbak.v), topSlope = float(-xtexbak.v / ytexbak.v);
            float const yBottom = float((otexbak.d*height - otexbak.v) / ytexbak.v);
            float const bottomSlope = float((xtexbak.d*height - xtexbak.v) / ytexbak.v);
            drawBand(-FLT_MAX, yTop, true, 0.5f, 0.f, topSlope);
            drawBand(yTop, yBottom, false, 0.f, topSlope, bottomSlope);
            drawBand(yBottom, FLT_MAX, true, height-0.5f, bottomSlope, 0.f);
        }
        else
#endif
            drawBand(-FLT_MAX, FLT_MAX, false, 0.f);

        otex = otexbak, xtex = xtexbak, ytex = ytexbak;
        };

#ifdef USE_OPENXR
        if (xrFacets)
        {
            // The panel as narrow flat facets (<= ~11 degrees each, so their seams do not show), each at
            // unit distance facing its own centre angle a: a screen ray X = (x-ghalfx)/f meets it at
            // depth 1/(X sin a + cos a), at tangent offset s = (X cos a - sin a)/(X sin a + cos a), and the
            // texel there is u = uc + uh/tan(h) * s (uc, uh: centre and half width of its slice of the
            // tile, h: its half angle). Projective in x, so Polymost's texgen maps it exactly; the rows
            // (v) stay the cylinder's: height over the facet's distance.
            vec3d_t const base_o = otex, base_x = xtex, base_y = ytex;
            float const panel = float(1<<(11-dapskybits));
            float const panelStart = (float)((y-1)<<(11-dapskybits));
            int const slices = max(1, (int)ceilf(panel/64.f));
            float const tw = t / float(1<<dapskybits);
            float const h = panel*0.5f/slices*xrUnitsToRadians;
            float const left = columnLeft, right = columnRight;
            for (int k = 0; k < slices; k++)
            {
                float const a0 = panelStart + panel*k/slices, a1 = panelStart + panel*(k+1)/slices;
                columnLeft = max(left, xrScreenAt(a0));
                columnRight = min(right, xrScreenAt(a1));
                if (!(columnRight > columnLeft))
                    continue;
                float const a = ((a0 + a1)*0.5f - fglobalang) * xrUnitsToRadians;
                float const sa = sinf(a), ca = cosf(a);
                float const uc = tw*(k + 0.5f)/slices + xpanning, B = tw*0.5f/slices/tanf(h);
                otex = base_o; xtex = base_x; ytex = base_y;
                xtex.d = dd*sa/xrFocal;
                otex.d = dd*(ca - ghalfx*sa/xrFocal);
                xtex.u = dd*(uc*sa + B*ca)/xrFocal;
                otex.u = dd*(uc*ca - B*sa) - xtex.u*ghalfx;
                // Rows: the horizon texel row stays put and only the height above it scales with
                // the facet's depth: v = vh + base_y.v*(y - ghoriz)/d.
                double const vh = (base_o.v + base_y.v*ghoriz) / base_o.d;
                otex.v = vh*otex.d - base_y.v*ghoriz;
                xtex.v = vh*xtex.d;
                ytex.v = base_y.v;
                otexbak = otex; xtexbak = xtex; ytexbak = ytex;
                if (xrSkyCheck)
                {
                    // Self-check: the sky angle the texture gives across this slice vs the view ray's.
                    static float worst; static uint32_t checks;
                    for (int q = 0; q <= 4; q++)
                    {
                        float const x = columnLeft + (columnRight - columnLeft)*q/4.f;
                        float const uu = float((xtex.u*x + otex.u) / (xtex.d*x + otex.d)) - xpanning;
                        float const skyAngle = panelStart + uu/tw*panel;
                        worst = max(worst, fabsf(skyAngle - xrAngleAt(x)));
                    }
                    if (checks++%2000==0) LOG_F(INFO, "XR sky facets: worst angle error %.3f units over %u slices.", worst, checks);
                }
                drawColumn();
            }
            otex = base_o; xtex = base_x; ytex = base_y;
        }
        else
#endif
            drawColumn();
    }
    while (ti >= 0);

    globalpicnum = picnumbak;
    globalclipdist = ogclipdist;

    polymost_setClamp(0);

    flatskyrender = 1;
}

static void polymost_drawalls(int32_t const bunch)
{
    drawpoly_alpha = 0.f;
    drawpoly_blend = 0;

    int32_t const sectnum = thesector[bunchfirst[bunch]];
    auto const sec = (usectorptr_t)&sector[sectnum];
    float const fglobalang = fix16_to_float(qglobalang);

    buildgl_outputDebugMessage(3, "polymost_drawalls(bunch:%d)", bunch);

    //DRAW WALLS SECTION!
    for (bssize_t z=bunchfirst[bunch]; z>=0; z=bunchp2[z])
    {
        int32_t const wallnum = thewall[z];

        auto const wal = (uwallptr_t)&wall[wallnum];
        auto const wal2 = (uwallptr_t)&wall[wal->point2];
        int32_t const nextsectnum = wal->nextsector;
        auto const nextsec = nextsectnum>=0 ? (usectorptr_t)&sector[nextsectnum] : NULL;

        //Offset&Rotate 3D coordinates to screen 3D space
        vec2f_t walpos = { (float)(wal->x-globalposx), (float)(wal->y-globalposy) };

        vec2f_t p0 = { walpos.y * gcosang - walpos.x * gsinang, walpos.x * gcosang2 + walpos.y * gsinang2 };
        vec2f_t const op0 = p0;

        walpos = { (float)(wal2->x - globalposx),
                   (float)(wal2->y - globalposy) };

        vec2f_t p1 = { walpos.y * gcosang - walpos.x * gsinang, walpos.x * gcosang2 + walpos.y * gsinang2 };

        //Clip to close parallel-screen plane

        vec2f_t n0, n1;
        float t0, t1;

        if (p0.y < SCISDIST)
        {
            if (p1.y < SCISDIST) continue;
            t0 = (SCISDIST-p0.y)/(p1.y-p0.y);
            p0 = { (p1.x-p0.x)*t0+p0.x, SCISDIST };
            n0 = { (wal2->x-wal->x)*t0+wal->x,
                   (wal2->y-wal->y)*t0+wal->y };
        }
        else
        {
            t0 = 0.f;
            n0 = { (float)wal->x, (float)wal->y };
        }

        if (p1.y < SCISDIST)
        {
            t1 = (SCISDIST-op0.y)/(p1.y-op0.y);
            p1 = { (p1.x-op0.x)*t1+op0.x, SCISDIST };
            n1 = { (wal2->x-wal->x)*t1+wal->x,
                   (wal2->y-wal->y)*t1+wal->y };
        }
        else
        {
            t1 = 1.f;
            n1 = { (float)wal2->x, (float)wal2->y };
        }

        float ryp0 = 1.f/p0.y, ryp1 = 1.f/p1.y;

        //Generate screen coordinates for front side of wall
        float const x0 = ghalfx*p0.x*ryp0 + ghalfx, x1 = ghalfx*p1.x*ryp1 + ghalfx;

        if (x1 <= x0) continue;

        if (bitmap_test(didwall, wallnum))
        {
            LOG_F(WARNING, "Tried to draw wall %d twice in a frame", wallnum);
            continue;
        }

        bitmap_set(didwall, wallnum);

        ryp0 *= gyxscale; ryp1 *= gyxscale;

        float cz, fz;

        fgetzsofslope((usectorptr_t)&sector[sectnum],n0.x,n0.y,&cz,&fz);
        float const cy0 = (cz-globalposz)*ryp0 + ghoriz, fy0 = (fz-globalposz)*ryp0 + ghoriz;

        fgetzsofslope((usectorptr_t)&sector[sectnum],n1.x,n1.y,&cz,&fz);
        float const cy1 = (cz-globalposz)*ryp1 + ghoriz, fy1 = (fz-globalposz)*ryp1 + ghoriz;

        xtex2.d = (ryp0 - ryp1)*gxyaspect / (x0 - x1);
        ytex2.d = 0;
        otex2.d = ryp0 * gxyaspect - xtex2.d*x0;

        xtex2.u = ytex2.u = otex2.u = 0;
        xtex2.v = ytex2.v = otex2.v = 0;

        // Floor

        if (searchit == 2
#ifdef YAX_ENABLE
            && (yax_getbunch(sectnum, YAX_FLOOR) < 0 || showinvisibility || (sec->floorstat&(256+128)) || klabs(yax_globallev-YAX_MAXDRAWS)==YAX_MAXDRAWS)
#endif
            )
        {
            psectnum = sectnum;
            pwallnum = wallnum;
            psearchstat = 2;
            doeditorcheck = 1;
        }

#ifdef YAX_ENABLE

        int32_t checkcf = 0;
        int16_t bn[2] = {};

        if (g_nodraw)
        {
            int32_t baselevp;
            baselevp = (yax_globallev == YAX_MAXDRAWS);

            yax_getbunches(sectnum, &bn[0], &bn[1]);
            checkcf = (bn[0]>=0) + ((bn[1]>=0)<<1);
            if (!baselevp)
                checkcf &= (1<<yax_globalcf);
        }
        yax_holencf[YAX_FLOOR] = 0;
        yax_drawcf = YAX_FLOOR;
#endif

        globalpicnum = sec->floorpicnum;
        globalshade = sec->floorshade;
        globalpal = sec->floorpal;
        globalorientation = sec->floorstat;
        globalclipdist = 0;
        globvis = (sector[sectnum].visibility != 0) ?
                  mulscale4(globalcisibility, (uint8_t)(sector[sectnum].visibility + 16)) :
                  globalcisibility;
        globvis2 = (sector[sectnum].visibility != 0) ?
                  mulscale4(globalcisibility2, (uint8_t)(sector[sectnum].visibility + 16)) :
                  globalcisibility2;
        polymost_setVisibility(globvis2);

        tileUpdatePicnum(&globalpicnum, sectnum);

        int32_t dapyscale, dapskybits, dapyoffs, daptileyscale;
        int8_t const * dapskyoff = getpsky(globalpicnum, &dapyscale, &dapskybits, &dapyoffs, &daptileyscale);

        global_cf_fogpal = sec->fogpal;
        global_cf_shade = sec->floorshade, global_cf_pal = sec->floorpal; global_cf_z = sec->floorz;  // REFACT
        global_cf_xpanning = sec->floorxpanning; global_cf_ypanning = sec->floorypanning, global_cf_heinum = sec->floorheinum;
        global_getzofslope_func = &fgetflorzofslope;

#ifdef YAX_ENABLE
        // this is to prevent double-drawing of translucent masked floors
        if (g_nodraw || r_tror_nomaskpass==0 || yax_globallev==YAX_MAXDRAWS || (sec->floorstat&256)==0 ||
            yax_nomaskpass==1 || !bitmap_test(yax_gotsector, sectnum))
        {
#endif
        if (!(globalorientation&1))
        {
            int32_t fz = getflorzofslope(sectnum, globalposx, globalposy);
            if (globalposz <= fz)
                polymost_internal_nonparallaxed(n0, n1, ryp0, ryp1, x0, x1, fy0, fy1, sectnum | MAXSECTORS);
#ifdef YAX_ENABLE
            else if (g_nodraw && (checkcf & 2) != 0)
                polymost_domost(x0, fy0, x1, fy1);
#endif
        }
        else if ((nextsectnum < 0) || (!(sector[nextsectnum].floorstat&1)))
        {
            //Parallaxing sky... hacked for Ken's mountain texture
            if (polymost_usetileshades() != TS_SHADETABLE || (usehightile && hicfindsubst(globalpicnum, globalpal, hictinting[globalpal].f & HICTINT_ALWAYSUSEART)))
                calc_and_apply_fog_factor(sec->floorshade, sec->visibility, sec->floorpal, 0.005f);

            globvis2 = globalpisibility;
            if (sec->visibility != 0)
                globvis2 = mulscale4(globvis2, (uint8_t)(sec->visibility + 16));
            float viscale = xdimscale*fxdimen*(.0000001f/256.f);
            polymost_setVisibility(globvis2*viscale);

            //Use clamping for tiled sky textures
            //(don't wrap around edges if the sky use multiple panels)
            for (bssize_t i=(1<<dapskybits)-1; i>0; i--)
                if (dapskyoff[i] != dapskyoff[i-1])
                    { skyclamphack = r_parallaxskyclamping; break; }

            skyzbufferhack = 1;

            if (!usehightile || !hicfindskybox(globalpicnum, globalpal))
            {
                float const ghorizbak = ghoriz;
                if (r_flatsky && ! r_yshearing)
                {
                    pow2xsplit = 0;
                    skyclamphack = 0;
                    flatskyrender = 1;
                    globalshade += globvis2*xdimscale*fviewingrange*(1.f / (64.f * 65536.f * 256.f * 1024.f));
                    polymost_setVisibility(0.f);
                    polymost_domost(x0,fy0,x1,fy1);
                    flatskyrender = 0;
                }
                else
                {
                    if (r_yshearing)
                        ghoriz = (qglobalhoriz*(1.f/65536.f)-float(ydimen>>1))*(dapyscale-65536.f)*(1.f/65536.f)+float(ydimen>>1);

                    float const dd = fxdimen*.0000001f; //Adjust sky depth based on screen size!
                    float vv[2];
                    float t = (float)((1<<(picsiz[globalpicnum]&15))<<dapskybits);
                    vv[1] = dd*((float)xdimscale*fviewingrange) * (1.f/(daptileyscale*65536.f));
                    vv[0] = dd*((float)((tilesiz[globalpicnum].y>>1)+dapyoffs)) - vv[1]*ghoriz;
                    int i = (1<<(picsiz[globalpicnum]>>4)); if (i != tilesiz[globalpicnum].y) i += i;
                    vec3f_t o;

                    if ((tilesiz[globalpicnum].y * daptileyscale * (1.f/65536.f)) > 256)
                    {
                        //Hack to draw black rectangle below sky when looking down...
                        xtex.d = xtex.u = xtex.v = 0;

                        ytex.d = gxyaspect * (1.0 / 262144.0);
                        ytex.u = 0;
                        ytex.v = double(tilesiz[globalpicnum].y - 1) * ytex.d;

                        otex.d = -ghoriz * ytex.d;
                        otex.u = 0;
                        otex.v = double(tilesiz[globalpicnum].y - 1) * otex.d;

                        o.y = ((float)tilesiz[globalpicnum].y*dd-vv[0])/vv[1];

                        if ((o.y > fy0) && (o.y > fy1))
                            polymost_domost(x0,o.y,x1,o.y);
                        else if ((o.y > fy0) != (o.y > fy1))
                        {
                            //  fy0                      fy1
                            //     \                    /
                            //oy----------      oy----------
                            //        \              /
                            //         fy1        fy0
                            o.x = (o.y-fy0)*(x1-x0)/(fy1-fy0) + x0;
                            if (o.y > fy0)
                            {
                                polymost_domost(x0,o.y,o.x,o.y);
                                polymost_domost(o.x,o.y,x1,fy1);
                            }
                            else
                            {
                                polymost_domost(x0,fy0,o.x,o.y);
                                polymost_domost(o.x,o.y,x1,o.y);
                            }
                        }
                        else
                            polymost_domost(x0,fy0,x1,fy1);

#if 0
                        //Hack to draw color rectangle above sky when looking up...
                        xtex.d = xtex.u = xtex.v = 0;

                        ytex.d = gxyaspect * (1.f / -262144.f);
                        ytex.u = 0;
                        ytex.v = 0;

                        otex.d = -ghoriz * ytex.d;
                        otex.u = 0;
                        otex.v = 0;

                        o.y = -vv[0]/vv[1];

                        if ((o.y < fy0) && (o.y < fy1))
                            polymost_domost(x1,o.y,x0,o.y);
                        else if ((o.y < fy0) != (o.y < fy1))
                        {
                            o.x = (o.y-fy0)*(x1-x0)/(fy1-fy0) + x0;
                            if (o.y < fy0)
                            {
                                polymost_domost(o.x,o.y,x0,o.y);
                                polymost_domost(x1,fy1,o.x,o.y);
                            }
                            else
                            {
                                polymost_domost(o.x,o.y,x0,fy0);
                                polymost_domost(x1,o.y,o.x,o.y);
                            }
                        }
                        else
                            polymost_domost(x1,fy1,x0,fy0);
#endif
                    }
                    else
                        skyclamphack = 0;

                    xtex.d = xtex.v = 0;
                    ytex.d = ytex.u = 0;
                    otex.d = dd;
                    xtex.u = otex.d * (t * double(((uint64_t)xdimscale * yxaspect) * viewingrange)) *
                                      (1.0 / (16384.0 * 65536.0 * 65536.0 * 5.0 * 1024.0));
                    ytex.v = vv[1];
                    otex.v = r_parallaxskypanning ? vv[0] + dd*(float)sec->floorypanning*(float)i*(1.f/256.f) : vv[0];

                    int const npot = (1<<(picsiz[globalpicnum]&15)) != tilesiz[globalpicnum].x;
                    int const xpanning = (r_parallaxskypanning?sec->floorxpanning:0);

                    i = globalpicnum;
                    float const r = (fy1-fy0)/(x1-x0); //slope of line
                    o.y = fviewingrange/(ghalfx*256.f); o.z = 1.f/o.y;

                    int y = ((int32_t)(((x0-ghalfx)*o.y)+fglobalang)>>(11-dapskybits));
                    float fx = x0;
                    do
                    {
                        globalpicnum = dapskyoff[y&((1<<dapskybits)-1)]+i;
                        if (npot)
                        {
                            float fx = ((float)((y<<(11-dapskybits))-fglobalang))*o.z+ghalfx;
                            int tang = (y<<(11-dapskybits))&2047;
                            otex.u = otex.d*(t*((float)(tang)) * (1.f/2048.f) + xpanning) - xtex.u*fx;
                        }
                        else
                            otex.u = otex.d*(t*((float)(fglobalang-(y<<(11-dapskybits)))) * (1.f/2048.f) + xpanning) - xtex.u*ghalfx;
                        y++;
                        o.x = fx; fx = ((float)((y<<(11-dapskybits))-fglobalang))*o.z+ghalfx;
                        if (fx > x1) { fx = x1; i = -1; }

                        pow2xsplit = 0; polymost_domost(o.x,(o.x-x0)*r+fy0,fx,(fx-x0)*r+fy0); //flor
                    }
                    while (i >= 0);
                }
                ghoriz = ghorizbak;
            }
            else  //NOTE: code copied from ceiling code... lots of duplicated stuff :/
            {
                //Skybox code for parallax floor!
                float sky_t0, sky_t1; // _nx0, _ny0, _nx1, _ny1;
                float sky_ryp0, sky_ryp1, sky_x0, sky_x1, sky_cy0, sky_fy0, sky_cy1, sky_fy1, sky_ox0, sky_ox1;
                static vec2f_t const skywal[4] = { { -512, -512 }, { 512, -512 }, { 512, 512 }, { -512, 512 } };

                pow2xsplit = 0;
                skyclamphack = 1;

                for (bssize_t i=0; i<4; i++)
                {
                    walpos = skywal[i&3];
                    vec2f_t skyp0 = { walpos.y * gcosang - walpos.x * gsinang,
                                      walpos.x * gcosang2 + walpos.y * gsinang2 };

                    walpos = skywal[(i + 1) & 3];
                    vec2f_t skyp1 = { walpos.y * gcosang - walpos.x * gsinang,
                                      walpos.x * gcosang2 + walpos.y * gsinang2 };

                    vec2f_t const oskyp0 = skyp0;

                    //Clip to close parallel-screen plane
                    if (skyp0.y < SCISDIST)
                    {
                        if (skyp1.y < SCISDIST) continue;
                        sky_t0 = (SCISDIST - skyp0.y) / (skyp1.y - skyp0.y);
                        skyp0  = { (skyp1.x - skyp0.x) * sky_t0 + skyp0.x, SCISDIST };
                    }
                    else { sky_t0 = 0.f; }

                    if (skyp1.y < SCISDIST)
                    {
                        sky_t1  = (SCISDIST - oskyp0.y) / (skyp1.y - oskyp0.y);
                        skyp1 = { (skyp1.x - oskyp0.x) * sky_t1 + oskyp0.x, SCISDIST };
                    }
                    else { sky_t1 = 1.f; }

                    sky_ryp0 = 1.f/skyp0.y; sky_ryp1 = 1.f/skyp1.y;

                    //Generate screen coordinates for front side of wall
                    sky_x0 = ghalfx*skyp0.x*sky_ryp0 + ghalfx;
                    sky_x1 = ghalfx*skyp1.x*sky_ryp1 + ghalfx;
                    if ((sky_x1 <= sky_x0) || (sky_x0 >= x1) || (x0 >= sky_x1)) continue;

                    sky_ryp0 *= gyxscale; sky_ryp1 *= gyxscale;

                    sky_cy0 = -8192.f*sky_ryp0 + ghoriz;
                    sky_fy0 =  8192.f*sky_ryp0 + ghoriz;
                    sky_cy1 = -8192.f*sky_ryp1 + ghoriz;
                    sky_fy1 =  8192.f*sky_ryp1 + ghoriz;

                    sky_ox0 = sky_x0; sky_ox1 = sky_x1;

                    //Make sure: x0<=_x0<_x1<=x1
                    float nfy[2] = { fy0, fy1 };

                    if (sky_x0 < x0)
                    {
                        float const t = (x0-sky_x0)/(sky_x1-sky_x0);
                        sky_cy0 += (sky_cy1-sky_cy0)*t;
                        sky_fy0 += (sky_fy1-sky_fy0)*t;
                        sky_x0 = x0;
                    }
                    else if (sky_x0 > x0) nfy[0] += (sky_x0-x0)*(fy1-fy0)/(x1-x0);

                    if (sky_x1 > x1)
                    {
                        float const t = (x1-sky_x1)/(sky_x1-sky_x0);
                        sky_cy1 += (sky_cy1-sky_cy0)*t;
                        sky_fy1 += (sky_fy1-sky_fy0)*t;
                        sky_x1 = x1;
                    }
                    else if (sky_x1 < x1) nfy[1] += (sky_x1-x1)*(fy1-fy0)/(x1-x0);

                    //   (skybox floor)
                    //(_x0,_fy0)-(_x1,_fy1)
                    //   (skybox wall)
                    //(_x0,_cy0)-(_x1,_cy1)
                    //   (skybox ceiling)
                    //(_x0,nfy0)-(_x1,nfy1)

                    //floor of skybox
                    drawingskybox = 6; //floor/6th texture/index 5 of skybox
                    float const ft[4] = { 512 / 16, 512 / -16, fcosglobalang * (1.f / 2147483648.f),
                                          fsinglobalang * (1.f / 2147483648.f) };

                    xtex.d = 0;
                    ytex.d = gxyaspect*(1.0/4194304.0);
                    otex.d = -ghoriz*ytex.d;
                    xtex.u = ft[3]*fviewingrange*(-1.0/65536.0);
                    xtex.v = ft[2]*fviewingrange*(-1.0/65536.0);
                    ytex.u = ft[0]*ytex.d; ytex.v = ft[1]*ytex.d;
                    otex.u = ft[0]*otex.d; otex.v = ft[1]*otex.d;
                    otex.u += (ft[2]-xtex.u)*ghalfx;
                    otex.v -= (ft[3]+xtex.v)*ghalfx;
                    xtex.v = -xtex.v; ytex.v = -ytex.v; otex.v = -otex.v; //y-flip skybox floor

                    if ((sky_fy0 > nfy[0]) && (sky_fy1 > nfy[1]))
                        polymost_domost(sky_x0,sky_fy0,sky_x1,sky_fy1);
                    else if ((sky_fy0 > nfy[0]) != (sky_fy1 > nfy[1]))
                    {
                        //(ox,oy) is intersection of: (_x0,_fy0)-(_x1,_fy1)
                        //                            (_x0,nfy0)-(_x1,nfy1)
                        float const t = (sky_fy0-nfy[0])/(nfy[1]-nfy[0]-sky_fy1+sky_fy0);
                        vec2f_t const o = { sky_x0 + (sky_x1-sky_x0)*t, sky_fy0 + (sky_fy1-sky_fy0)*t };
                        if (nfy[0] > sky_fy0)
                        {
                            polymost_domost(sky_x0,nfy[0],o.x,o.y);
                            polymost_domost(o.x,o.y,sky_x1,sky_fy1);
                        }
                        else
                        {
                            polymost_domost(sky_x0,sky_fy0,o.x,o.y);
                            polymost_domost(o.x,o.y,sky_x1,nfy[1]);
                        }
                    }
                    else
                        polymost_domost(sky_x0,nfy[0],sky_x1,nfy[1]);

                    //wall of skybox
                    drawingskybox = i+1; //i+1th texture/index i of skybox
                    xtex.d = (sky_ryp0-sky_ryp1)*gxyaspect*(1.0/512.0) / (sky_ox0-sky_ox1);
                    ytex.d = 0;
                    otex.d = sky_ryp0*gxyaspect*(1.0/512.0) - xtex.d*sky_ox0;
                    xtex.u = (sky_t0*sky_ryp0 - sky_t1*sky_ryp1)*gxyaspect*(64.0/512.0) / (sky_ox0-sky_ox1);
                    otex.u = sky_t0*sky_ryp0*gxyaspect*(64.0/512.0) - xtex.u*sky_ox0;
                    ytex.u = 0;
                    sky_t0 = -8192.f*sky_ryp0 + ghoriz;
                    sky_t1 = -8192.f*sky_ryp1 + ghoriz;
                    float const t = ((xtex.d*sky_ox0 + otex.d)*8.f) / ((sky_ox1-sky_ox0) * sky_ryp0 * 2048.f);
                    xtex.v = (sky_t0-sky_t1)*t;
                    ytex.v = (sky_ox1-sky_ox0)*t;
                    otex.v = -xtex.v*sky_ox0 - ytex.v*sky_t0;

                    if ((sky_cy0 > nfy[0]) && (sky_cy1 > nfy[1]))
                        polymost_domost(sky_x0,sky_cy0,sky_x1,sky_cy1);
                    else if ((sky_cy0 > nfy[0]) != (sky_cy1 > nfy[1]))
                    {
                        //(ox,oy) is intersection of: (_x0,_fy0)-(_x1,_fy1)
                        //                            (_x0,nfy0)-(_x1,nfy1)
                        float const t = (sky_cy0-nfy[0])/(nfy[1]-nfy[0]-sky_cy1+sky_cy0);
                        vec2f_t const o = { sky_x0 + (sky_x1 - sky_x0) * t, sky_cy0 + (sky_cy1 - sky_cy0) * t };
                        if (nfy[0] > sky_cy0)
                        {
                            polymost_domost(sky_x0,nfy[0],o.x,o.y);
                            polymost_domost(o.x,o.y,sky_x1,sky_cy1);
                        }
                        else
                        {
                            polymost_domost(sky_x0,sky_cy0,o.x,o.y);
                            polymost_domost(o.x,o.y,sky_x1,nfy[1]);
                        }
                    }
                    else
                        polymost_domost(sky_x0,nfy[0],sky_x1,nfy[1]);
                }

                //Ceiling of skybox
                drawingskybox = 5; //ceiling/5th texture/index 4 of skybox
                float const ft[4] = { 512 / 16, -512 / -16, fcosglobalang * (1.f / 2147483648.f),
                                      fsinglobalang * (1.f / 2147483648.f) };

                xtex.d = 0;
                ytex.d = gxyaspect*(-1.0/4194304.0);
                otex.d = -ghoriz*ytex.d;
                xtex.u = ft[3]*fviewingrange*(-1.0/65536.0);
                xtex.v = ft[2]*fviewingrange*(-1.0/65536.0);
                ytex.u = ft[0]*ytex.d; ytex.v = ft[1]*ytex.d;
                otex.u = ft[0]*otex.d; otex.v = ft[1]*otex.d;
                otex.u += (ft[2]-xtex.u)*ghalfx;
                otex.v -= (ft[3]+xtex.v)*ghalfx;

                polymost_domost(x0,fy0,x1,fy1);

                skyclamphack = 0;
                drawingskybox = 0;
            }

            skyclamphack = 0;
            skyzbufferhack = 0;
            if (!nofog)
                polymost_setFogEnabled(true);
        }
#ifdef YAX_ENABLE
        }
        else
        {
            int32_t fz = getflorzofslope(sectnum, globalposx, globalposy);
            if (globalposz <= fz)
            {
                g_nodraw = 1;
                yax_drawcf = -1;
                polymost_domost(x0, fy0, x1, fy1);
                g_nodraw = 0;
            }
        }
#endif

        doeditorcheck = 0;

        // Ceiling

        if (searchit == 2
#ifdef YAX_ENABLE
            && (yax_getbunch(sectnum, YAX_CEILING) < 0 || showinvisibility || (sec->floorstat&(256+128)) || klabs(yax_globallev-YAX_MAXDRAWS)==YAX_MAXDRAWS)
#endif
            )
        {
            psectnum = sectnum;
            pwallnum = wallnum;
            psearchstat = 1;
            doeditorcheck = 1;
        }

#ifdef YAX_ENABLE
        yax_holencf[YAX_CEILING] = 0;
        yax_drawcf = YAX_CEILING;
#endif

        globalpicnum = sec->ceilingpicnum;
        globalshade = sec->ceilingshade;
        globalpal = sec->ceilingpal;
        globalorientation = sec->ceilingstat;
        globalclipdist = 0;
        globvis = (sector[sectnum].visibility != 0) ?
                  mulscale4(globalcisibility, (uint8_t)(sector[sectnum].visibility + 16)) :
                  globalcisibility;
        globvis2 = (sector[sectnum].visibility != 0) ?
                  mulscale4(globalcisibility2, (uint8_t)(sector[sectnum].visibility + 16)) :
                  globalcisibility2;
        polymost_setVisibility(globvis2);

        tileUpdatePicnum(&globalpicnum, sectnum);


        dapskyoff = getpsky(globalpicnum, &dapyscale, &dapskybits, &dapyoffs, &daptileyscale);

        global_cf_fogpal = sec->fogpal;
        global_cf_shade = sec->ceilingshade, global_cf_pal = sec->ceilingpal; global_cf_z = sec->ceilingz;  // REFACT
        global_cf_xpanning = sec->ceilingxpanning; global_cf_ypanning = sec->ceilingypanning, global_cf_heinum = sec->ceilingheinum;
        global_getzofslope_func = &fgetceilzofslope;

#ifdef YAX_ENABLE
        // this is to prevent double-drawing of translucent masked ceilings
        if (g_nodraw || r_tror_nomaskpass==0 || yax_globallev==YAX_MAXDRAWS || (sec->ceilingstat&256)==0 ||
            yax_nomaskpass==1 || !bitmap_test(yax_gotsector, sectnum))
        {
#endif
        if (!(globalorientation&1))
        {
            int32_t cz = getceilzofslope(sectnum, globalposx, globalposy);
            if (globalposz >= cz)
                polymost_internal_nonparallaxed(n0, n1, ryp0, ryp1, x0, x1, cy0, cy1, sectnum);
#ifdef YAX_ENABLE
            else if (g_nodraw && (checkcf & 1) != 0)
                polymost_domost(x1, cy1, x0, cy0);
#endif
        }
        else if ((nextsectnum < 0) || (!(sector[nextsectnum].ceilingstat&1)))
        {
            //Parallaxing sky... hacked for Ken's mountain texture
            if (polymost_usetileshades() != TS_SHADETABLE || (usehightile && hicfindsubst(globalpicnum, globalpal, hictinting[globalpal].f & HICTINT_ALWAYSUSEART)))
                calc_and_apply_fog_factor(sec->ceilingshade, sec->visibility, sec->ceilingpal, 0.005f);

            globvis2 = globalpisibility;
            if (sec->visibility != 0)
                globvis2 = mulscale4(globvis2, (uint8_t)(sec->visibility + 16));
            float viscale = xdimscale*fxdimen*(.0000001f/256.f);
            polymost_setVisibility(globvis2*viscale);

            //Use clamping for tiled sky textures
            //(don't wrap around edges if the sky use multiple panels)
            for (bssize_t i=(1<<dapskybits)-1; i>0; i--)
                if (dapskyoff[i] != dapskyoff[i-1])
                    { skyclamphack = r_parallaxskyclamping; break; }

            skyzbufferhack = 1;

            if (!usehightile || !hicfindskybox(globalpicnum, globalpal))
            {
                float const ghorizbak = ghoriz;
                if (r_flatsky && ! r_yshearing)
                {
                    pow2xsplit = 0;
                    skyclamphack = 0;
                    flatskyrender = 1;
                    globalshade += globvis2*xdimscale*fviewingrange*(1.f / (64.f * 65536.f * 256.f * 1024.f));
                    polymost_setVisibility(0.f);
                    polymost_domost(x1,cy1,x0,cy0);
                    flatskyrender = 0;
                }
                else
                {
                    if (r_yshearing)
                        ghoriz = (qglobalhoriz*(1.f/65536.f)-float(ydimen>>1))*(dapyscale-65536.f)*(1.f/65536.f)+float(ydimen>>1);

                    float const dd = fxdimen*.0000001f; //Adjust sky depth based on screen size!
                    float vv[2];
                    float t = (float)((1<<(picsiz[globalpicnum]&15))<<dapskybits);
                    vv[1] = dd*((float)xdimscale*fviewingrange) * (1.f/(daptileyscale*65536.f));
                    vv[0] = dd*((float)((tilesiz[globalpicnum].y>>1)+dapyoffs)) - vv[1]*ghoriz;
                    int i = (1<<(picsiz[globalpicnum]>>4)); if (i != tilesiz[globalpicnum].y) i += i;
                    vec3f_t o;

                    if ((tilesiz[globalpicnum].y * daptileyscale * (1.f/65536.f)) > 256 && !r_yshearing)
                    {
#if 0
                        //Hack to draw black rectangle below sky when looking down...
                        xtex.d = xtex.u = xtex.v = 0;

                        ytex.d = gxyaspect * (1.f / 262144.f);
                        ytex.u = 0;
                        ytex.v = (float)(tilesiz[globalpicnum].y - 1) * ytex.d;

                        otex.d = -ghoriz * ytex.d;
                        otex.u = 0;
                        otex.v = (float)(tilesiz[globalpicnum].y - 1) * otex.d;

                        o.y = ((float)tilesiz[globalpicnum].y*dd-vv[0])/vv[1];

                        if ((o.y > cy0) && (o.y > cy1))
                            polymost_domost(x0,o.y,x1,o.y);
                        else if ((o.y > cy0) != (o.y > cy1))
                        {
                            o.x = (o.y-cy0)*(x1-x0)/(cy1-cy0) + x0;
                            if (o.y > cy0)
                            {
                                polymost_domost(x0,o.y,o.x,o.y);
                                polymost_domost(o.x,o.y,x1,cy1);
                            }
                            else
                            {
                                polymost_domost(x0,cy0,o.x,o.y);
                                polymost_domost(o.x,o.y,x1,o.y);
                            }
                        }
                        else
                            polymost_domost(x0,cy0,x1,cy1);
#endif

                        //Hack to draw color rectangle above sky when looking up...
                        xtex.d = xtex.u = xtex.v = 0;

                        ytex.d = gxyaspect * (1.0 / -262144.0);
                        ytex.u = 0;
                        ytex.v = 0;

                        otex.d = -ghoriz * ytex.d;
                        otex.u = 0;
                        otex.v = 0;

                        o.y = -vv[0]/vv[1];

                        if ((o.y < cy0) && (o.y < cy1))
                            polymost_domost(x1,o.y,x0,o.y);
                        else if ((o.y < cy0) != (o.y < cy1))
                        {
                            /*         cy1        cy0
                            //        /              \
                            //oy----------      oy---------
                            //    /                   \
                            //  cy0                     cy1 */
                            o.x = (o.y-cy0)*(x1-x0)/(cy1-cy0) + x0;
                            if (o.y < cy0)
                            {
                                polymost_domost(o.x,o.y,x0,o.y);
                                polymost_domost(x1,cy1,o.x,o.y);
                            }
                            else
                            {
                                polymost_domost(o.x,o.y,x0,cy0);
                                polymost_domost(x1,o.y,o.x,o.y);
                            }
                        }
                        else
                            polymost_domost(x1,cy1,x0,cy0);
                    }
                    else
                        skyclamphack = 0;

                    xtex.d = xtex.v = 0;
                    ytex.d = ytex.u = 0;
                    otex.d = dd;
                    xtex.u = otex.d * (t * double(((uint64_t)xdimscale * yxaspect) * viewingrange)) *
                                      (1.0 / (16384.0 * 65536.0 * 65536.0 * 5.0 * 1024.0));
                    ytex.v = vv[1];
                    otex.v = r_parallaxskypanning ? vv[0] + dd*(float)sec->ceilingypanning*(float)i*(1.f/256.f) : vv[0];

                    int const npot = (1<<(picsiz[globalpicnum]&15)) != tilesiz[globalpicnum].x;
                    int const xpanning = (r_parallaxskypanning?sec->ceilingxpanning:0);

                    i = globalpicnum;
                    float const r = (cy1-cy0)/(x1-x0); //slope of line
                    o.y = fviewingrange/(ghalfx*256.f); o.z = 1.f/o.y;

                    int y = ((int32_t)(((x0-ghalfx)*o.y)+fglobalang)>>(11-dapskybits));
                    float fx = x0;
                    do
                    {
                        globalpicnum = dapskyoff[y&((1<<dapskybits)-1)]+i;
                        if (npot)
                        {
                            float fx = ((float)((y<<(11-dapskybits))-fglobalang))*o.z+ghalfx;
                            int tang = (y<<(11-dapskybits))&2047;
                            otex.u = otex.d*(t*((float)(tang)) * (1.f/2048.f) + xpanning) - xtex.u*fx;
                        }
                        else
                            otex.u = otex.d*(t*((float)(fglobalang-(y<<(11-dapskybits)))) * (1.f/2048.f) + xpanning) - xtex.u*ghalfx;
                        y++;
                        o.x = fx; fx = (((float) (y<<(11-dapskybits))-fglobalang))*o.z+ghalfx;
                        if (fx > x1) { fx = x1; i = -1; }

                        pow2xsplit = 0; polymost_domost(fx,(fx-x0)*r+cy0,o.x,(o.x-x0)*r+cy0); //ceil
                    }
                    while (i >= 0);

                }
                ghoriz = ghorizbak;
            }
            else
            {
                //Skybox code for parallax ceiling!
                float sky_t0, sky_t1; // _nx0, _ny0, _nx1, _ny1;
                float sky_ryp0, sky_ryp1, sky_x0, sky_x1, sky_cy0, sky_fy0, sky_cy1, sky_fy1, sky_ox0, sky_ox1;
                static vec2f_t const skywal[4] = { { -512, -512 }, { 512, -512 }, { 512, 512 }, { -512, 512 } };

                pow2xsplit = 0;
                skyclamphack = 1;

                for (bssize_t i=0; i<4; i++)
                {
                    walpos = skywal[i&3];
                    vec2f_t skyp0 = { walpos.y * gcosang - walpos.x * gsinang,
                                      walpos.x * gcosang2 + walpos.y * gsinang2 };

                    walpos = skywal[(i + 1) & 3];
                    vec2f_t skyp1 = { walpos.y * gcosang - walpos.x * gsinang,
                                      walpos.x * gcosang2 + walpos.y * gsinang2 };

                    vec2f_t const oskyp0 = skyp0;

                    //Clip to close parallel-screen plane
                    if (skyp0.y < SCISDIST)
                    {
                        if (skyp1.y < SCISDIST) continue;
                        sky_t0 = (SCISDIST - skyp0.y) / (skyp1.y - skyp0.y);
                        skyp0  = { (skyp1.x - skyp0.x) * sky_t0 + skyp0.x, SCISDIST };
                    }
                    else { sky_t0 = 0.f; }

                    if (skyp1.y < SCISDIST)
                    {
                        sky_t1 = (SCISDIST - oskyp0.y) / (skyp1.y - oskyp0.y);
                        skyp1  = { (skyp1.x - oskyp0.x) * sky_t1 + oskyp0.x, SCISDIST };
                    }
                    else { sky_t1 = 1.f; }

                    sky_ryp0 = 1.f/skyp0.y; sky_ryp1 = 1.f/skyp1.y;

                    //Generate screen coordinates for front side of wall
                    sky_x0 = ghalfx*skyp0.x*sky_ryp0 + ghalfx;
                    sky_x1 = ghalfx*skyp1.x*sky_ryp1 + ghalfx;
                    if ((sky_x1 <= sky_x0) || (sky_x0 >= x1) || (x0 >= sky_x1)) continue;

                    sky_ryp0 *= gyxscale; sky_ryp1 *= gyxscale;

                    sky_cy0 = -8192.f*sky_ryp0 + ghoriz;
                    sky_fy0 =  8192.f*sky_ryp0 + ghoriz;
                    sky_cy1 = -8192.f*sky_ryp1 + ghoriz;
                    sky_fy1 =  8192.f*sky_ryp1 + ghoriz;

                    sky_ox0 = sky_x0; sky_ox1 = sky_x1;

                    //Make sure: x0<=_x0<_x1<=x1
                    float ncy[2] = { cy0, cy1 };

                    if (sky_x0 < x0)
                    {
                        float const t = (x0-sky_x0)/(sky_x1-sky_x0);
                        sky_cy0 += (sky_cy1-sky_cy0)*t;
                        sky_fy0 += (sky_fy1-sky_fy0)*t;
                        sky_x0 = x0;
                    }
                    else if (sky_x0 > x0) ncy[0] += (sky_x0-x0)*(cy1-cy0)/(x1-x0);

                    if (sky_x1 > x1)
                    {
                        float const t = (x1-sky_x1)/(sky_x1-sky_x0);
                        sky_cy1 += (sky_cy1-sky_cy0)*t;
                        sky_fy1 += (sky_fy1-sky_fy0)*t;
                        sky_x1 = x1;
                    }
                    else if (sky_x1 < x1) ncy[1] += (sky_x1-x1)*(cy1-cy0)/(x1-x0);

                    //   (skybox ceiling)
                    //(_x0,_cy0)-(_x1,_cy1)
                    //   (skybox wall)
                    //(_x0,_fy0)-(_x1,_fy1)
                    //   (skybox floor)
                    //(_x0,ncy0)-(_x1,ncy1)

                    //ceiling of skybox
                    drawingskybox = 5; //ceiling/5th texture/index 4 of skybox
                    float const ft[4] = { 512 / 16, -512 / -16, fcosglobalang * (1.f / 2147483648.f),
                                          fsinglobalang * (1.f / 2147483648.f) };

                    xtex.d = 0;
                    ytex.d = gxyaspect*(-1.0/4194304.0);
                    otex.d = -ghoriz*ytex.d;
                    xtex.u = ft[3]*fviewingrange*(-1.0/65536.0);
                    xtex.v = ft[2]*fviewingrange*(-1.0/65536.0);
                    ytex.u = ft[0]*ytex.d; ytex.v = ft[1]*ytex.d;
                    otex.u = ft[0]*otex.d; otex.v = ft[1]*otex.d;
                    otex.u += (ft[2]-xtex.u)*ghalfx;
                    otex.v -= (ft[3]+xtex.v)*ghalfx;


                    if ((sky_cy0 < ncy[0]) && (sky_cy1 < ncy[1]))
                        polymost_domost(sky_x1,sky_cy1,sky_x0,sky_cy0);
                    else if ((sky_cy0 < ncy[0]) != (sky_cy1 < ncy[1]))
                    {
                        //(ox,oy) is intersection of: (_x0,_cy0)-(_x1,_cy1)
                        //                            (_x0,ncy0)-(_x1,ncy1)
                        float const t = (sky_cy0-ncy[0])/(ncy[1]-ncy[0]-sky_cy1+sky_cy0);
                        vec2f_t const o = { sky_x0 + (sky_x1-sky_x0)*t, sky_cy0 + (sky_cy1-sky_cy0)*t };
                        if (ncy[0] < sky_cy0)
                        {
                            polymost_domost(o.x,o.y,sky_x0,ncy[0]);
                            polymost_domost(sky_x1,sky_cy1,o.x,o.y);
                        }
                        else
                        {
                            polymost_domost(o.x,o.y,sky_x0,sky_cy0);
                            polymost_domost(sky_x1,ncy[1],o.x,o.y);
                        }
                    }
                    else
                        polymost_domost(sky_x1,ncy[1],sky_x0,ncy[0]);

                    //wall of skybox
                    drawingskybox = i+1; //i+1th texture/index i of skybox
                    xtex.d = (sky_ryp0-sky_ryp1)*gxyaspect*(1.0/512.0) / (sky_ox0-sky_ox1);
                    ytex.d = 0;
                    otex.d = sky_ryp0*gxyaspect*(1.0/512.0) - xtex.d*sky_ox0;
                    xtex.u = (sky_t0*sky_ryp0 - sky_t1*sky_ryp1)*gxyaspect*(64.0/512.0) / (sky_ox0-sky_ox1);
                    otex.u = sky_t0*sky_ryp0*gxyaspect*(64.0/512.0) - xtex.u*sky_ox0;
                    ytex.u = 0;
                    sky_t0 = -8192.f*sky_ryp0 + ghoriz;
                    sky_t1 = -8192.f*sky_ryp1 + ghoriz;
                    float const t = ((xtex.d*sky_ox0 + otex.d)*8.f) / ((sky_ox1-sky_ox0) * sky_ryp0 * 2048.f);
                    xtex.v = (sky_t0-sky_t1)*t;
                    ytex.v = (sky_ox1-sky_ox0)*t;
                    otex.v = -xtex.v*sky_ox0 - ytex.v*sky_t0;

                    if ((sky_fy0 < ncy[0]) && (sky_fy1 < ncy[1]))
                        polymost_domost(sky_x1,sky_fy1,sky_x0,sky_fy0);
                    else if ((sky_fy0 < ncy[0]) != (sky_fy1 < ncy[1]))
                    {
                        //(ox,oy) is intersection of: (_x0,_fy0)-(_x1,_fy1)
                        //                            (_x0,ncy0)-(_x1,ncy1)
                        float const t = (sky_fy0-ncy[0])/(ncy[1]-ncy[0]-sky_fy1+sky_fy0);
                        vec2f_t const o = { sky_x0 + (sky_x1 - sky_x0) * t, sky_fy0 + (sky_fy1 - sky_fy0) * t };
                        if (ncy[0] < sky_fy0)
                        {
                            polymost_domost(o.x,o.y,sky_x0,ncy[0]);
                            polymost_domost(sky_x1,sky_fy1,o.x,o.y);
                        }
                        else
                        {
                            polymost_domost(o.x,o.y,sky_x0,sky_fy0);
                            polymost_domost(sky_x1,ncy[1],o.x,o.y);
                        }
                    }
                    else
                        polymost_domost(sky_x1,ncy[1],sky_x0,ncy[0]);
                }

                //Floor of skybox
                drawingskybox = 6; //floor/6th texture/index 5 of skybox
                float const ft[4] = { 512 / 16, 512 / -16, fcosglobalang * (1.f / 2147483648.f),
                                      fsinglobalang * (1.f / 2147483648.f) };

                xtex.d = 0;
                ytex.d = gxyaspect*(1.0/4194304.0);
                otex.d = -ghoriz*ytex.d;
                xtex.u = ft[3]*fviewingrange*(-1.0/65536.0);
                xtex.v = ft[2]*fviewingrange*(-1.0/65536.0);
                ytex.u = ft[0]*ytex.d; ytex.v = ft[1]*ytex.d;
                otex.u = ft[0]*otex.d; otex.v = ft[1]*otex.d;
                otex.u += (ft[2]-xtex.u)*ghalfx;
                otex.v -= (ft[3]+xtex.v)*ghalfx;
                xtex.v = -xtex.v; ytex.v = -ytex.v; otex.v = -otex.v; //y-flip skybox floor
                polymost_domost(x1,cy1,x0,cy0);

                skyclamphack = 0;
                drawingskybox = 0;
            }

            skyclamphack = 0;
            skyzbufferhack = 0;
            if (!nofog)
                polymost_setFogEnabled(true);
        }
#ifdef YAX_ENABLE
        }
        else
        {
            int32_t cz = getceilzofslope(sectnum, globalposx, globalposy);
            if (globalposz >= cz)
            {
                g_nodraw = 1;
                yax_drawcf = -1;
                polymost_domost(x1, cy1, x0, cy0);
                g_nodraw = 0;
            }
        }
#endif

        doeditorcheck = 0;

#ifdef YAX_ENABLE
        if (g_nodraw)
        {
            int32_t i, j;
            for (i=0; i<2; i++)
                if (checkcf&(1<<i))
                {
                    if (!bitmap_test(haveymost, bn[i]))
                    {
                        // init yax *most arrays for that bunch
                        bitmap_set(haveymost, bn[i]);
                        yax_vsp[bn[i]*2][1].x = xbl;
                        yax_vsp[bn[i]*2][2].x = xbr;
                        yax_vsp[bn[i]*2][1].cy[0] = xbb;
                        yax_vsp[bn[i]*2][2].cy[0] = xbb;
                        yax_vsp_finalize_init(bn[i]*2, 3);
                        yax_vsp[bn[i]*2+1][1].x = xbl;
                        yax_vsp[bn[i]*2+1][2].x = xbr;
                        yax_vsp[bn[i]*2+1][1].cy[0] = xbt;
                        yax_vsp[bn[i]*2+1][2].cy[0] = xbt;
                        yax_vsp_finalize_init(bn[i]*2+1, 3);
                    }

                    for (j = 0; j < yax_holencf[i]; j++)
                    {
                        yax_hole_t *hole = &yax_holecf[i][j];
                        yax_polymost_domost(bn[i]*2, hole->x0, hole->cy[0], hole->x1, hole->cy[1]);
                        yax_polymost_domost(bn[i]*2+1, hole->x1, hole->fy[1], hole->x0, hole->fy[0]);
                    }
                }
        }
#endif

        // Wall

#ifdef YAX_ENABLE
        yax_drawcf = -1;
#endif

        xtex.d = (ryp0-ryp1)*gxyaspect / (x0-x1);
        ytex.d = 0;
        otex.d = ryp0*gxyaspect - xtex.d*x0;

        xtex.u = (t0*ryp0 - t1*ryp1)*gxyaspect*(float)wal->xrepeat*8.f / (x0-x1);
        otex.u = t0*ryp0*gxyaspect*wal->xrepeat*8.0 - xtex.u*x0;
        otex.u += (float)wal->xpanning*otex.d;
        xtex.u += (float)wal->xpanning*xtex.d;
        ytex.u = 0;

        float const ogux = xtex.u, oguy = ytex.u, oguo = otex.u;

        Bassert(domostpolymethod == DAMETH_NOMASK);
        domostpolymethod = DAMETH_WALL;

#ifdef YAX_ENABLE
        if (yax_nomaskpass==0 || !yax_isislandwall(wallnum, !yax_globalcf) || (yax_nomaskdidit=1, 0))
#endif
        if (nextsectnum >= 0)
        {
            fgetzsofslope((usectorptr_t)&sector[nextsectnum],n0.x,n0.y,&cz,&fz);
            float const ocy0 = (cz-globalposz)*ryp0 + ghoriz;
            float const ofy0 = (fz-globalposz)*ryp0 + ghoriz;
            fgetzsofslope((usectorptr_t)&sector[nextsectnum],n1.x,n1.y,&cz,&fz);
            float const ocy1 = (cz-globalposz)*ryp1 + ghoriz;
            float const ofy1 = (fz-globalposz)*ryp1 + ghoriz;

            if ((wal->cstat&48) == 16) maskwall[maskwallcnt++] = z;

            if (((cy0 < ocy0) || (cy1 < ocy1)) && (!((sec->ceilingstat&sector[nextsectnum].ceilingstat)&1)))
            {
                if (searchit == 2)
                {
                    psectnum = sectnum;
                    pbottomwall = pwallnum = wallnum;
                    pisbottomwall = 0;
                    psearchstat = 0;
                    doeditorcheck = 1;
                }
                globalpicnum = wal->picnum; globalshade = wal->shade; globalpal = (int32_t)((uint8_t)wal->pal);
                globalclipdist = 0;
                globvis = globalvisibility;
                if (sector[sectnum].visibility != 0) globvis = mulscale4(globvis, (uint8_t)(sector[sectnum].visibility+16));
                globvis2 = globalvisibility2;
                if (sector[sectnum].visibility != 0) globvis2 = mulscale4(globvis2, (uint8_t)(sector[sectnum].visibility+16));
                polymost_setVisibility(globvis2);
                globalorientation = wal->cstat;
                tileUpdatePicnum(&globalpicnum, wallnum+16384);

                int i = (!(wal->cstat&4)) ? sector[nextsectnum].ceilingz : sec->ceilingz;

                // over
                calc_ypanning(i, ryp0, ryp1, x0, x1, wal->ypanning, wal->yrepeat, wal->cstat&4);

                if (wal->cstat&8) //xflip
                {
                    float const t = (float)(wal->xrepeat*8 + wal->xpanning*2);
                    xtex.u = xtex.d*t - xtex.u;
                    ytex.u = ytex.d*t - ytex.u;
                    otex.u = otex.d*t - otex.u;
                }
                if (wal->cstat&256) { xtex.v = -xtex.v; ytex.v = -ytex.v; otex.v = -otex.v; } //yflip

                if (polymost_usetileshades() != TS_SHADETABLE || (usehightile && hicfindsubst(globalpicnum, globalpal, hictinting[globalpal].f & HICTINT_ALWAYSUSEART)))
                    calc_and_apply_fog(fogshade(wal->shade, wal->pal), sec->visibility, get_floor_fogpal(sec));

                pow2xsplit = 1;
#ifdef YAX_ENABLE
                if (should_clip_cfwall(x1,cy1,x0,cy0))
#endif
                polymost_domost(x1,ocy1,x0,ocy0,cy1,ocy1,cy0,ocy0);
                if (wal->cstat&8) { xtex.u = ogux; ytex.u = oguy; otex.u = oguo; }

                doeditorcheck = 0;
            }
            if (((ofy0 < fy0) || (ofy1 < fy1)) && (!((sec->floorstat&sector[nextsectnum].floorstat)&1)))
            {
                uwallptr_t nwal;

                if (searchit == 2)
                {
                    psectnum = sectnum;
                    pbottomwall = pwallnum = wallnum;
                    pisbottomwall = 1;
                    if ((wal->cstat&2) > 0) pbottomwall = wal->nextwall;
                    psearchstat = 0;
                    doeditorcheck = 1;
                }
                if (!(wal->cstat&2)) nwal = wal;
                else
                {
                    nwal = (uwallptr_t)&wall[wal->nextwall];
                    otex.u += (float)(nwal->xpanning - wal->xpanning) * otex.d;
                    xtex.u += (float)(nwal->xpanning - wal->xpanning) * xtex.d;
                    ytex.u += (float)(nwal->xpanning - wal->xpanning) * ytex.d;
                }
                globalpicnum = nwal->picnum; globalshade = nwal->shade; globalpal = (int32_t)((uint8_t)nwal->pal);
                globalclipdist = 0;
                globvis = globalvisibility;
                if (sector[sectnum].visibility != 0) globvis = mulscale4(globvis, (uint8_t)(sector[sectnum].visibility+16));
                globvis2 = globalvisibility2;
                if (sector[sectnum].visibility != 0) globvis2 = mulscale4(globvis2, (uint8_t)(sector[sectnum].visibility+16));
                polymost_setVisibility(globvis2);
                globalorientation = nwal->cstat;
                tileUpdatePicnum(&globalpicnum, wallnum+16384);

                int i = (!(nwal->cstat&4)) ? sector[nextsectnum].floorz : sec->ceilingz;

                // under
                calc_ypanning(i, ryp0, ryp1, x0, x1, nwal->ypanning, wal->yrepeat, !(nwal->cstat&4));

                if (wal->cstat&8) //xflip
                {
                    float const t = (float)(wal->xrepeat*8 + nwal->xpanning*2);
                    xtex.u = xtex.d*t - xtex.u;
                    ytex.u = ytex.d*t - ytex.u;
                    otex.u = otex.d*t - otex.u;
                }
                if (nwal->cstat&256) { xtex.v = -xtex.v; ytex.v = -ytex.v; otex.v = -otex.v; } //yflip

                if (polymost_usetileshades() != TS_SHADETABLE || (usehightile && hicfindsubst(globalpicnum, globalpal, hictinting[globalpal].f & HICTINT_ALWAYSUSEART)))
                    calc_and_apply_fog(fogshade(nwal->shade, nwal->pal), sec->visibility, get_floor_fogpal(sec));

                pow2xsplit = 1;
#ifdef YAX_ENABLE
                if (should_clip_cfwall(x0,fy0,x1,fy1))
#endif
                polymost_domost(x0,ofy0,x1,ofy1,ofy0,fy0,ofy1,fy1);
                if (wal->cstat&(2+8)) { otex.u = oguo; xtex.u = ogux; ytex.u = oguy; }

                doeditorcheck = 0;
            }
        }

        if ((nextsectnum < 0) || (wal->cstat&32))   //White/1-way wall
        {
            do
            {
                const int maskingOneWay = (nextsectnum >= 0 && (wal->cstat&32));

                if (searchit == 2)
                {
                    psectnum = sectnum;
                    pbottomwall = pwallnum = wallnum;
                    psearchstat = (nextsectnum < 0) ? 0 : 4;
                    doeditorcheck = 1;
                }
                // HOM prevention
                if (maskingOneWay)
                {
                    vec2_t n, pos = { globalposx, globalposy };
                    if (!polymost_getclosestpointonwall(pos, wallnum, &n) && klabs(pos.x - n.x) + klabs(pos.y - n.y) <= 128)
                        break;
                }

                globalpicnum = (nextsectnum < 0) ? wal->picnum : wal->overpicnum;

                globalshade = wal->shade;
                globalpal = wal->pal;
                globalclipdist = 0;
                globvis = (sector[sectnum].visibility != 0) ?
                          mulscale4(globalvisibility, (uint8_t)(sector[sectnum].visibility + 16)) :
                          globalvisibility;
                globvis2 = (sector[sectnum].visibility != 0) ?
                          mulscale4(globalvisibility2, (uint8_t)(sector[sectnum].visibility + 16)) :
                          globalvisibility2;
                polymost_setVisibility(globvis2);
                globalorientation = wal->cstat;
                tileUpdatePicnum(&globalpicnum, wallnum+16384);

                int i;
                int const nwcs4 = !(wal->cstat & 4);

                if (nextsectnum >= 0) { i = nwcs4 ? nextsec->ceilingz : sec->ceilingz; }
                else { i = nwcs4 ? sec->ceilingz : sec->floorz; }

                // white / 1-way
                calc_ypanning(i, ryp0, ryp1, x0, x1, wal->ypanning, wal->yrepeat, nwcs4 && !maskingOneWay);

                if (wal->cstat&8) //xflip
                {
                    float const t = (float) (wal->xrepeat*8 + wal->xpanning*2);
                    xtex.u = xtex.d*t - xtex.u;
                    ytex.u = ytex.d*t - ytex.u;
                    otex.u = otex.d*t - otex.u;
                }
                if (wal->cstat&256) { xtex.v = -xtex.v; ytex.v = -ytex.v; otex.v = -otex.v; } //yflip

                if (polymost_usetileshades() != TS_SHADETABLE || (usehightile && hicfindsubst(globalpicnum, globalpal, hictinting[globalpal].f & HICTINT_ALWAYSUSEART)))
                    calc_and_apply_fog(fogshade(wal->shade, wal->pal), sec->visibility, get_floor_fogpal(sec));

                pow2xsplit = 1;

#ifdef YAX_ENABLE
                // TODO: slopes?

                if (globalposz > sec->floorz && yax_isislandwall(wallnum, YAX_FLOOR))
                    polymost_domost(x1, fy1, x0, fy0, cy1, fy1, cy0, fy0);
                else
#endif
                    polymost_domost(x0, cy0, x1, cy1, cy0, fy0, cy1, fy1);
                doeditorcheck = 0;
            } while (0);
        }

        domostpolymethod = DAMETH_NOMASK;

        if (nextsectnum >= 0)
            if (!bitmap_test(gotsector, nextsectnum) && testvisiblemost(x0,x1))
                polymost_scansector(nextsectnum);
    }
}

static int32_t polymost_bunchfront(const int32_t b1, const int32_t b2)
{
    int b1f = bunchfirst[b1];
    const float x2b2 = dxb2[bunchlast[b2]];
    const float x1b1 = dxb1[b1f];

    if (x1b1 >= x2b2)
        return -1;

    int b2f = bunchfirst[b2];
    const float x1b2 = dxb1[b2f];

    if (x1b2 >= dxb2[bunchlast[b1]])
        return -1;

    if (x1b1 > x1b2)
    {
        while (dxb2[b2f] <= x1b1) b2f=bunchp2[b2f];
        return wallfront(b1f, b2f);
    }

    while (dxb2[b1f] <= x1b2) b1f=bunchp2[b1f];
    return wallfront(b1f, b2f);
}

void polymost_scansector(int32_t sectnum)
{
    if (sectnum < 0) return;

    if (automapping)
        bitmap_set(show2dsector, sectnum);

    sectorborder[0] = sectnum;
    int sectorbordercnt = 1;
    do
    {
        sectnum = sectorborder[--sectorbordercnt];

#ifdef YAX_ENABLE
        if (scansector_collectsprites)
#endif
        for (bssize_t z=headspritesect[sectnum]; z>=0; z=nextspritesect[z])
        {
            auto const spr = (uspriteptr_t)&sprite[z];

            if ((spr->cstat & 0x8000 && !showinvisibility) || spr->xrepeat == 0 || spr->yrepeat == 0)
                continue;

            vec2_t const s = { spr->x-globalposx, spr->y-globalposy };

            if ((spr->cstat & CSTAT_SPRITE_ALIGNMENT) ||
                (usemodels && tile2model[spr->picnum].modelid>=0) ||
                ((s.x * gcosang) + (s.y * gsinang) > 0))
            {
                if ((spr->cstat & (CSTAT_SPRITE_ONE_SIDED|CSTAT_SPRITE_ALIGNMENT)) != (CSTAT_SPRITE_ONE_SIDED|CSTAT_SPRITE_ALIGNMENT_WALL) ||
                    (usevoxels && tiletovox[spr->picnum] >= 0 && voxmodels[tiletovox[spr->picnum]]) ||
                    dmulscale6(sintable[(spr->ang+512)&2047],-s.x, sintable[spr->ang&2047],-s.y) > 0)
                {
                    if (renderAddTsprite(z, sectnum))
                        break;
                }
            }
        }

        bitmap_set(gotsector, sectnum);

        int const bunchfrst = numbunches;
        int const onumscans = numscans;
        int const startwall = sector[sectnum].wallptr;
        int const endwall   = sector[sectnum].wallnum + startwall;

        int scanfirst = numscans;

        vec2d_t p2 = { 0, 0 };

        uwallptr_t wal;
        int z;

        for (z=startwall,wal=(uwallptr_t)&wall[z]; z<endwall; z++,wal++)
        {
            auto const wal2 = (uwallptr_t)&wall[wal->point2];

            vec2d_t const fp1 = { double(wal->x - globalposx), double(wal->y - globalposy) };
            vec2d_t const fp2 = { double(wal2->x - globalposx), double(wal2->y - globalposy) };

            int const nextsectnum = wal->nextsector; //Scan close sectors

            if (nextsectnum >= 0 && !(wal->cstat&32) && sectorbordercnt < ARRAY_SSIZE(sectorborder))
#ifdef YAX_ENABLE
            if (yax_nomaskpass==0 || !yax_isislandwall(z, !yax_globalcf) || (yax_nomaskdidit=1, 0))
#endif
            if (!bitmap_test(gotsector, nextsectnum))
            {
                double const d = fp1.x*fp2.y - fp2.x*fp1.y;
                vec2d_t const p1 = { fp2.x-fp1.x, fp2.y-fp1.y };

                // this said (SCISDIST*SCISDIST*260.f), but SCISDIST is 1 and the significance of 260 isn't obvious to me
                // is 260 fudged to solve a problem, and does the problem still apply to our version of the renderer?
                if (d*d < (p1.x*p1.x + p1.y*p1.y) * 256.f
#ifdef YAX_ENABLE
                    && yax_globallev == YAX_MAXDRAWS
#endif
                    )
                {
                    sectorborder[sectorbordercnt++] = nextsectnum;
                    bitmap_set(gotsector, nextsectnum);
                }
            }

            vec2d_t p1;

            if ((z == startwall) || (wall[z-1].point2 != z))
            {
                p1 = { (((fp1.y * fcosglobalang) - (fp1.x * fsinglobalang)) * (1.0/64.0)),
                       (((fp1.x * cosviewingrangeglobalang) + (fp1.y * sinviewingrangeglobalang)) * (1.0/64.0)) };
            }
            else { p1 = p2; }

            p2 = { (((fp2.y * fcosglobalang) - (fp2.x * fsinglobalang)) * (1.0/64.0)),
                   (((fp2.x * cosviewingrangeglobalang) + (fp2.y * sinviewingrangeglobalang)) * (1.0/64.0)) };

            if (numscans >= MAXWALLSB-1)
            {
                LOG_F(ERROR, "!!numscans");
                return;
            }

            //if wall is facing you...
            if ((p1.y >= SCISDIST || p2.y >= SCISDIST) && (p1.x*p2.y < p2.x*p1.y))
            {
                dxb1[numscans] = (p1.y >= SCISDIST) ? float(p1.x*ghalfx/p1.y + ghalfx) : -1e32f;
                dxb2[numscans] = (p2.y >= SCISDIST) ? float(p2.x*ghalfx/p2.y + ghalfx) : 1e32f;

                if (dxb1[numscans] < xbl)
                    dxb1[numscans] = xbl;
                else if (dxb1[numscans] > xbr)
                    dxb1[numscans] = xbr;
                if (dxb2[numscans] < xbl)
                    dxb2[numscans] = xbl;
                else if (dxb2[numscans] > xbr)
                    dxb2[numscans] = xbr;

                if (dxb1[numscans] < dxb2[numscans])
                {
                    thesector[numscans] = sectnum;
                    thewall[numscans] = z;
                    bunchp2[numscans] = numscans + 1;
                    numscans++;
                }
            }

            if ((wall[z].point2 < z) && (scanfirst < numscans))
            {
                bunchp2[numscans-1] = scanfirst;
                scanfirst = numscans;
            }
        }

        for (bssize_t z=onumscans; z<numscans; z++)
        {
            if ((wall[thewall[z]].point2 != thewall[bunchp2[z]]) || (dxb2[z] > dxb1[bunchp2[z]]))
            {
                bunchfirst[numbunches++] = bunchp2[z];
                bunchp2[z] = -1;
#ifdef YAX_ENABLE
                if (scansector_retfast)
                    return;
#endif
            }
        }

        for (bssize_t z=bunchfrst; z<numbunches; z++)
        {
            int zz;
            for (zz=bunchfirst[z]; bunchp2[zz]>=0; zz=bunchp2[zz]) { }
            bunchlast[z] = zz;
        }
    }
    while (sectorbordercnt > 0);
}

/*Init viewport boundary (must be 4 point convex loop):
//      (px[0],py[0]).----.(px[1],py[1])
//                  /      \
//                /          \
// (px[3],py[3]).--------------.(px[2],py[2])
*/

static void polymost_initmosts(const float * px, const float * py, int const n)
{
    if (n < 3) return;

    int32_t imin = (px[1] < px[0]);

    for (bssize_t i=n-1; i>=2; i--)
        if (px[i] < px[imin]) imin = i;

    int32_t vcnt = 1; //0 is dummy solid node

    vsp[vcnt].x = px[imin];
    vsp[vcnt].cy[0] = vsp[vcnt].fy[0] = py[imin];
    vcnt++;

    int i = imin+1, j = imin-1;
    if (i >= n) i = 0;
    if (j < 0) j = n-1;

    do
    {
        if (px[i] < px[j])
        {
            if (px[i] <= vsp[vcnt-1].x) vcnt--;
            vsp[vcnt].x = px[i];
            vsp[vcnt].cy[0] = py[i];
            int k = j+1; if (k >= n) k = 0;
            //(px[k],py[k])
            //(px[i],?)
            //(px[j],py[j])
            vsp[vcnt].fy[0] = (px[i]-px[k])*(py[j]-py[k])/(px[j]-px[k]) + py[k];
            vcnt++;
            i++; if (i >= n) i = 0;
        }
        else if (px[j] < px[i])
        {
            if (px[j] <= vsp[vcnt-1].x) vcnt--;
            vsp[vcnt].x = px[j];
            vsp[vcnt].fy[0] = py[j];
            int k = i-1; if (k < 0) k = n-1;
            //(px[k],py[k])
            //(px[j],?)
            //(px[i],py[i])
            vsp[vcnt].cy[0] = (px[j]-px[k])*(py[i]-py[k])/(px[i]-px[k]) + py[k];
            vcnt++;
            j--; if (j < 0) j = n-1;
        }
        else
        {
            if (px[i] <= vsp[vcnt-1].x) vcnt--;
            vsp[vcnt].x = px[i];
            vsp[vcnt].cy[0] = py[i];
            vsp[vcnt].fy[0] = py[j];
            vcnt++;
            i++; if (i >= n) i = 0; if (i == j) break;
            j--; if (j < 0) j = n-1;
        }
    } while (i != j);

    if (px[i] > vsp[vcnt-1].x)
    {
        vsp[vcnt].x = px[i];
        vsp[vcnt].cy[0] = vsp[vcnt].fy[0] = py[i];
        vcnt++;
    }

    domost_rejectcount = 0;

    vsp_finalize_init(vcnt);

    xbl = px[0];
    xbr = px[0];
    xbt = py[0];
    xbb = py[0];

    for (bssize_t i=n-1; i>=1; i--)
    {
        if (xbl > px[i]) xbl = px[i];
        if (xbr < px[i]) xbr = px[i];
        if (xbt > py[i]) xbt = py[i];
        if (xbb < py[i]) xbb = py[i];
    }

    gtag = vcnt;
    viewportNodeCount = vcnt;

#ifdef YAX_ENABLE
    // shit like this would be a good use for a frame memory allocator...
    // each one of these things is like 50k memory...
    if (numyaxbunchesallocated != numyaxbunches*2+1)
    {
        while (numyaxbunchesallocated < numyaxbunches*2+1)
            yax_vsp[numyaxbunchesallocated++] = (yax_vsptyp *)Xcalloc(1, sizeof(yax_vsptyp) * VSPMAX);

        while (numyaxbunchesallocated > numyaxbunches*2+1)
            DO_FREE_AND_NULL(yax_vsp[--numyaxbunchesallocated]);
    }
#endif
}

static float polymost_prepareCamera(bool clearDebugBuffers = true)
{
    gvrcorrection = viewingrange*(1.f/65536.f);
    if (glprojectionhacks == 2
#ifdef USE_OPENXR
        && !xrProjection.active
#endif
        )
    {
        // calculates the extend of the zenith glitch
        float verticalfovtan = (fviewingrange * (windowxy2.y-windowxy1.y) * 5.f) / ((float)yxaspect * (windowxy2.x-windowxy1.x) * 4.f);
        float verticalfov = atanf(verticalfovtan) * (2.f / fPI);
        static constexpr float const maxhorizangle = 0.6361136f; // horiz of 199 in degrees
        float zenglitch = verticalfov + maxhorizangle - 0.95f; // less than 1 because the zenith glitch extends a bit
        if (zenglitch > 0.f)
            gvrcorrection /= (zenglitch * 2.5f) + 1.f;
    }

    //Polymost supports true look up/down :) Here, we convert horizon to angle.
    //gchang&gshang are cos&sin of this angle (respectively)
    gyxscale = ((float)xdimenscale)*(1.0f/131072.f);
    gxyaspect = ((double)xyaspect*fviewingrange)*(5.0/(65536.0*262144.0));
    gviewxrange = fviewingrange * fxdimen * (1.f/(32768.f*1024.f));
    gcosang = fcosglobalang*(1.0f/262144.f);
    gsinang = fsinglobalang*(1.0f/262144.f);
    gcosang2 = gcosang * (fviewingrange * (1.0f/65536.f));
    gsinang2 = gsinang * (fviewingrange * (1.0f/65536.f));
    ghalfx = (float)(xdimen>>1);
    ghalfy = (float)(ydimen>>1);
    grhalfxdown10 = 1.f/(ghalfx*1024.f);
    ghoriz = fix16_to_float(qglobalhoriz);
    ghorizcorrect = fix16_to_float((100-polymostcenterhoriz)*divscale16(xdimenscale, viewingrange));
#ifdef USE_OPENXR
    if (xrProjection.active)
        ghorizcorrect = 0.f;
#endif

    gvisibility = ((float)globalvisibility)*FOGSCALE;

    polymost_shadeInterpolate(r_shadeinterpolate);

    //global cos/sin height angle
    if (r_yshearing
#ifdef USE_OPENXR
        && !xrProjection.active
#endif
        )
    {
        gshang  = 0.f;
        gchang  = 1.f;
        ghoriz2 = (float)(ydimen >> 1) - (ghoriz + ghorizcorrect);
    }
    else
    {
        float r = (float)(ydimen >> 1) - (ghoriz + ghorizcorrect);
        gshang  = r / Bsqrtf(r * r + ghalfx * ghalfx / (gvrcorrection * gvrcorrection));
        gchang  = Bsqrtf(1.f - gshang * gshang);
        ghoriz2 = 0.f;
#ifdef USE_OPENXR
        if (xrProjection.active && xrProjection.pitchOverride)
        {
            gshang = xrProjection.pitchSin;
            gchang = xrProjection.pitchCos;
        }
#endif
    }

#ifdef USE_OPENXR
    polymost_scisdist = xrProjection.active && xrProjection.pitchOverride ? xrProjection.nearClip : 1.f;
#endif
    ghoriz = (float)(ydimen>>1);

    resizeglcheck(clearDebugBuffers);
    float const ratio = 1.f/get_projhack_ratio();

    //global cos/sin tilt angle
    gctang = cosf(gtang);
    gstang = sinf(gtang);

    if (Bfabsf(gstang) < .001f)  // This hack avoids nasty precision bugs in domost()
    {
        gstang = 0.f;
        gctang = (gctang > 0.f) ? 1.f : -1.f;
    }

    // A mirror pass reflects the tilt. XR views hand in the reflected camera's own roll already,
    // and their viewport coverage below must use the same roll as the view rotation, or the
    // reflection leaves wedges of the mirror unfilled when the head tilts.
    if (inpreparemirror
#ifdef USE_OPENXR
        && !xrProjection.active
#endif
        )
        gstang = -gstang;

    return ratio;
}

#ifdef USE_OPENXR
void polymost_xrProjection(float leftTan, float rightTan, float downTan, float upTan)
{
    if (!(leftTan < rightTan) || !(downTan < upTan))
    {
        polymost_xrProjectionReset();
        return;
    }

    xrProjection = { leftTan, rightTan, downTan, upTan, true, false, 0.f, 1.f, 1.f, 1.f };
}

void polymost_xrViewPitch(float upSin, float upCos, float viewportClip, float nearClip)
{
    if (!xrProjection.active)
        return;
    // Native gshang is the negated sine of the upward pitch.
    xrProjection.pitchOverride = true;
    xrProjection.pitchSin = -upSin;
    xrProjection.pitchCos = upCos;
    xrProjection.viewportClip = viewportClip;
    xrProjection.nearClip = nearClip;
}

void polymost_xrProjectionReset()
{
    xrProjection.active = false;
}

// Reuse native 320x200/viewport scaling to anchor a spatial UI segment exactly
// at the returned ART draw origin, including native/custom draw offsets.
vec2f_t polymost_xrRotateSpriteAnchor(vec2_t position, int32_t scale, int32_t flags, vec2_t clipSum)
{
    int32_t aspect, inverseAspect;
    if (g_rotatespriteNoWidescreen) { flags|=RS_STRETCH; flags&=~RS_ALIGN_MASK; }
    dorotspr_handle_bit2(&position.x,&position.y,&scale,flags,clipSum.x,clipSum.y,&aspect,&inverseAspect);
    return {float(position.x)/65536.f,float(position.y)/65536.f};
}

// Same world-relative vertex construction as native face sprites/drawpoly,
// followed by the actual native shader rotation and GL projection. Keeping the
// native depth convention is essential for depth-tested world-space overlays.
void polymost_xrRelativeWorldToEye(float *matrix)
{
    float const scale=1.f/(gviewxrange*1024.f);
    float const coordinates[16]={-gsinang*scale,0,gcosang2*scale,0,
                                gcosang*scale,0,gsinang2*scale,0,
                                0,-gyxscale*grhalfxdown10/gviewxrange,0,0,
                                0,0,0,1};
    for (int column=0;column<4;++column)
    {
        for (int row=0;row<4;++row)
        {
            matrix[column*4+row]=0;
            for (int k=0;k<4;++k) matrix[column*4+row]+=polymost1RotMatrix[k*4+row]*coordinates[column*4+k];
        }
    }
}

bool polymost_xrSpriteWorldToEye(float *matrix)
{
    // Native sprite models draw with the shader rotation reset to identity and
    // fold pitch into a matrix built in Polymost's screen-derived space, which
    // shears models under explicit XR view pitch. XR views instead map
    // camera-relative Build units through the world pass's own rotation.
    if (!xrProjection.active)
        return false;
    float rotation[16];
    polymost_worldrotmat(rotation);
    float const scale=1.f/(gviewxrange*1024.f);
    // Mirror passes flip x like the walls do: before the view rotation (flip and roll do not
    // commute; flipped after it, reflected models rolled the wrong way when the head tilted).
    float const flip=grhalfxdown10x<0 ? -1.f : 1.f;
    float const coordinates[16]={-gsinang*scale*flip,0,gcosang2*scale,0,
                                gcosang*scale*flip,0,gsinang2*scale,0,
                                0,-gyxscale*grhalfxdown10/gviewxrange,0,0,
                                0,0,0,1};
    for (int column=0;column<4;++column)
        for (int row=0;row<4;++row)
        {
            matrix[column*4+row]=0;
            for (int k=0;k<4;++k) matrix[column*4+row]+=rotation[k*4+row]*coordinates[column*4+k];
        }
    // This matrix already holds the view's pitch and roll: the shader must not apply them again.
    // (Flat sprites set the shader rotation before they draw; voxels inherited whatever the
    // previous draw left, so after a flat sprite they pitched and rolled twice with the head.)
    polymost_identityrotmat();
    return true;
}

void polymost_xrRelativeWorldToClip(float *matrix)
{
    float projection[16], eye[16]; glGetFloatv(GL_PROJECTION_MATRIX,projection);
    polymost_xrRelativeWorldToEye(eye);
    for (int column=0;column<4;++column)
        for (int row=0;row<4;++row)
        {
            matrix[column*4+row]=0;
            for (int k=0;k<4;++k) matrix[column*4+row]+=projection[k*4+row]*eye[column*4+k];
        }
}

bool polymost_xrBeginModelDraw(int32_t shade, int32_t palette, int32_t sectorNum)
{
    // This is native emission between world phases, never a collector callback
    // or a UI-to-world state handoff. The supplied model-to-eye matrix already
    // includes this camera's rotation; do not rotate the source vertices twice.
    if ((xrOpaque.active && xrOpaque.phase!=POLYMOST_XR_MODELS)
        || (unsigned)sectorNum>=(unsigned)numsectors || (unsigned)palette>=MAXPALOOKUPS
        || videoGetRenderMode()!=REND_POLYMOST
        || gl.currentShaderProgramID!=polymost1CurrentShaderProgramID) return false;
    auto const sec=(usectorptr_t)&sector[sectorNum];
    // Native sprite callers establish model fog before polymost_mddraw. An
    // explicit instance must not inherit the last opaque wall's appearance.
    calc_and_apply_fog(fogshade(shade,palette),sec->visibility,get_floor_fogpal(sec));
    polymost_identityrotmat();
    return true;
}

void polymost_xrEndModelDraw() { polymost_updaterotmat(); }

void polymost_prepareMasksView()
{
    if (videoGetRenderMode() != REND_POLYMOST)
        return;

    videoBeginDrawing();
    buildgl_setDisabled(GL_BLEND);
    buildgl_setDisabled(GL_ALPHA_TEST);
    buildgl_setEnabled(GL_DEPTH_TEST);
    buildgl_setDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);

    // Rebuilding camera state must preserve both opaque eye layers, including
    // wireframe/point mode where ordinary setup deliberately clears buffers.
    polymost_prepareCamera(false);
    grhalfxdown10x = grhalfxdown10;
    polymost_updaterotmat();
}
#endif

void polymost_drawrooms()
{
    MICROPROFILE_SCOPEI("Engine", EDUKE32_FUNCTION, MP_AUTO);

    if (videoGetRenderMode() == REND_CLASSIC) return;

    buildgl_outputDebugMessage(3, "polymost_drawrooms()");

    Bmemset(didwall, 0, sizeof(didwall));

    videoBeginDrawing();
    frameoffset = frameplace + windowxy1.y*bytesperline + windowxy1.x;

#ifdef YAX_ENABLE
    if (numyaxbunches==0)
#endif
    if (editstatus)
        glClear(GL_COLOR_BUFFER_BIT);

#ifdef YAX_ENABLE
    if (yax_polymostclearzbuffer)
#endif
    glClear(GL_DEPTH_BUFFER_BIT);

    buildgl_setDisabled(GL_BLEND);
    buildgl_setDisabled(GL_ALPHA_TEST);
    buildgl_setEnabled(GL_DEPTH_TEST);
    buildgl_setDepthFunc(GL_ALWAYS); //NEVER,LESS,(,L)EQUAL,GREATER,(NOT,G)EQUAL,ALWAYS
//        glDepthRange(0.0, 1.0); //<- this is more widely supported than glPolygonOffset

    float const ratio = polymost_prepareCamera();

    //Generate viewport trapezoid (for handling screen up/down)
    vec3f_t p[4] = {  { 0-1,                                        0-1+ghorizcorrect,                                  0 },
                      { (float)(windowxy2.x + 1 - windowxy1.x + 2), 0-1+ghorizcorrect,                                  0 },
                      { (float)(windowxy2.x + 1 - windowxy1.x + 2), (float)(windowxy2.y + 1 - windowxy1.y + 2)+ghorizcorrect, 0 },
                      { 0-1,                                        (float)(windowxy2.y + 1 - windowxy1.y + 2)+ghorizcorrect, 0 } };

    for (auto & v : p)
    {
        //Tilt rotation (backwards)
        vec2f_t const o = { (v.x-ghalfx)*ratio, (v.y-ghoriz)*ratio };
        vec3f_t const o2 = { o.x*gctang + o.y*gstang, o.y*gctang - o.x*gstang + ghoriz2, ghalfx / gvrcorrection };

        //Up/down rotation (backwards)
        v = { o2.x, o2.y * gchang + o2.z * gshang, o2.z * gchang - o2.y * gshang };
    }

#if !SOFTROTMAT
    if (inpreparemirror
# ifdef USE_OPENXR
        && !xrProjection.active
# endif
        )
        gstang = -gstang;
#endif

    //Clip to SCISDIST plane
    int n = 0;

    vec3f_t p2[6];
    float viewportClip = SCISDIST;
#ifdef USE_OPENXR
    // Full-pitch XR passes meet at the yaw plane; clip view directions there
    // tightly. Wall geometry keeps the native SCISDIST near plane.
    if (xrProjection.active && xrProjection.pitchOverride)
        viewportClip = xrProjection.viewportClip;
#endif

    for (bssize_t i=0; i<4; i++)
    {
        int const j = i < 3 ? i + 1 : 0;

        if (p[i].z >= viewportClip)
            p2[n++] = p[i];

        if ((p[i].z >= viewportClip) != (p[j].z >= viewportClip))
        {
            float const r = (viewportClip - p[i].z) / (p[j].z - p[i].z);
            p2[n++] = { (p[j].x - p[i].x) * r + p[i].x, (p[j].y - p[i].y) * r + p[i].y, viewportClip };
        }
    }

    if (n < 3) { buildgl_setDepthFunc(GL_LEQUAL); videoEndDrawing(); return; }

    float sx[6], sy[6];

    for (bssize_t i = 0; i < n; i++)
    {
        float const r = (ghalfx / gvrcorrection) / p2[i].z;
        sx[i] = p2[i].x * r + ghalfx;
        sy[i] = p2[i].y * r + ghoriz;
    }

    polymost_initmosts(sx, sy, n);

#ifdef YAX_ENABLE
    if (yax_globallev != YAX_MAXDRAWS)
    {
        int i, newi;
        int32_t nodrawbak = g_nodraw;
        g_nodraw = 1;
        for (i = yax_vsp[yax_globalbunch*2][0].n; i; i=newi)
        {
            newi = yax_vsp[yax_globalbunch*2][i].n;
            if (!newi)
                break;
            polymost_domost(yax_vsp[yax_globalbunch*2][newi].x, yax_vsp[yax_globalbunch*2][i].cy[1]-DOMOST_OFFSET, yax_vsp[yax_globalbunch*2][i].x, yax_vsp[yax_globalbunch*2][i].cy[0]-DOMOST_OFFSET);
        }
        for (i = yax_vsp[yax_globalbunch*2+1][0].n; i; i=newi)
        {
            newi = yax_vsp[yax_globalbunch*2+1][i].n;
            if (!newi)
                break;
            polymost_domost(yax_vsp[yax_globalbunch*2+1][i].x, yax_vsp[yax_globalbunch*2+1][i].cy[0]+DOMOST_OFFSET, yax_vsp[yax_globalbunch*2+1][newi].x, yax_vsp[yax_globalbunch*2+1][i].cy[1]+DOMOST_OFFSET);
        }
        g_nodraw = nodrawbak;

#ifdef COMBINE_STRIPS
        i = vsp[0].n;

        do
        {
            int const ni = vsp[i].n;

            //POGO: specially treat the viewport nodes so that we will never end up in a situation where we accidentally access the sentinel node
            if (ni >= viewportNodeCount)
            {
                if (Bfabsf(vsp[i].cy[1]-vsp[ni].cy[0]) < 0.1f && Bfabsf(vsp[i].fy[1]-vsp[ni].fy[0]) < 0.1f)
                {
                    float const dx = 1.f/(vsp[ni].x-vsp[i].x);
                    float const dx2 = 1.f/(vsp[vsp[ni].n].x-vsp[i].x);
                    float const cslop[2] = { vsp[i].cy[1]-vsp[i].cy[0], vsp[ni].cy[1]-vsp[i].cy[0] };
                    float const fslop[2] = { vsp[i].fy[1]-vsp[i].fy[0], vsp[ni].fy[1]-vsp[i].fy[0] };

                    if (Bfabsf(cslop[0]*dx-cslop[1]*dx2) < 0.001f && Bfabsf(fslop[0]*dx-fslop[1]*dx2) < 0.001f)
                    {
                        vsmerge(i, ni);
                        continue;
                    }
                }
            }
            i = ni;
        }
        while (i);
#endif
    }
    //else if (!g_nodraw) { videoEndDrawing(); return; }
#endif

    doeditorcheck = 0;

    if (searchit >= 1)
    {
        vec2f_t const o = { (searchx-ghalfx)*ratio, (searchy-ghoriz)*ratio };
        vec3f_t const o2 = { o.x*gctang + o.y*gstang, o.y*gctang - o.x*gstang + ghoriz2, (ghalfx / gvrcorrection) };
        vec3f_t const v = { o2.x, o2.y * gchang + o2.z * gshang, o2.z * gchang - o2.y * gshang };
        float const r = (ghalfx / gvrcorrection) / v.z;
        fsearchx = v.x * r + ghalfx;
        fsearchy = v.y * r + ghoriz;
        if (searchit == 2)
            fsearchz = 0.f;
        polymost_editorfunc();
    }

    polymost_updaterotmat();

    numscans = numbunches = 0;

    // MASKWALL_BAD_ACCESS
    // Fixes access of stale maskwall[maskwallcnt] (a "scan" index, in BUILD lingo):
    maskwallcnt = 0;

    // NOTE: globalcursectnum has been already adjusted in ADJUST_GLOBALCURSECTNUM.
    Bassert((unsigned)globalcursectnum < MAXSECTORS);
#ifdef YAX_ENABLE
    if (yax_globallev != YAX_MAXDRAWS)
    {
        int k;
        for (SECTORS_OF_BUNCH(yax_globalbunch, !yax_globalcf, k))
        {
            polymost_scansector(k);
        }
    }
    else
#endif
    polymost_scansector(globalcursectnum);

#ifdef YAX_ENABLE
    int startbunches = numbunches;
    if (yax_globallev != YAX_MAXDRAWS)
    {
        for (bssize_t i = 0; i < startbunches; i++)
        {
            bunchfirst[MAXWALLSB-1-i] = bunchfirst[i];
            bunchlast[MAXWALLSB-1-i] = bunchlast[i];
        }
    }
#endif

    grhalfxdown10x = grhalfxdown10;

    if (inpreparemirror)
    {
        // see engine.c: INPREPAREMIRROR_NO_BUNCHES
        if (numbunches > 0)
        {
            grhalfxdown10x = -grhalfxdown10;
            polymost_drawalls(0);
            numbunches--;
            bunchfirst[0] = bunchfirst[numbunches];
            bunchlast[0] = bunchlast[numbunches];
        } else
        {
            inpreparemirror = 0;
        }
    }

    while (numbunches > 0)
    {
        Bmemset(ptempbuf,0,numbunches+3); ptempbuf[0] = 1;

        int32_t closest = 0;              //Almost works, but not quite :(

        for (bssize_t i=1; i<numbunches; ++i)
        {
            int const bnch = polymost_bunchfront(i,closest); if (bnch < 0) continue;
            ptempbuf[i] = 1;
            if (!bnch) { ptempbuf[closest] = 1; closest = i; }
        }
        for (bssize_t i=0; i<numbunches; ++i) //Double-check
        {
            if (ptempbuf[i]) continue;
            int const bnch = polymost_bunchfront(i,closest); if (bnch < 0) continue;
            ptempbuf[i] = 1;
            if (!bnch) { ptempbuf[closest] = 1; closest = i; i = 0; }
        }

#ifdef YAX_ENABLE
        int bunchnodraw = 0;

        if (yax_globallev != YAX_MAXDRAWS)
        {
            bunchnodraw = 1;
            for (bssize_t i = 0; i < startbunches; i++)
            {
                int const sbunch = MAXWALLSB-1-i;
                if (bunchfirst[closest] == bunchfirst[sbunch])
                {
                    bunchnodraw = 0;
                    break;
                }
                int const bnch = polymost_bunchfront(sbunch,closest); if (bnch < 0) continue;
                if (!bnch)
                {
                    bunchnodraw = 0;
                    break;
                }
            }
        }

        if (!bunchnodraw)
#endif
        polymost_drawalls(closest);

        if (automapping)
        {
            for (int z=bunchfirst[closest]; z>=0; z=bunchp2[z])
                bitmap_set(show2dwall, thewall[z]);
        }

        numbunches--;
        bunchfirst[closest] = bunchfirst[numbunches];
        bunchlast[closest] = bunchlast[numbunches];
    }

    buildgl_setDepthFunc(GL_LEQUAL); //NEVER,LESS,(,L)EQUAL,GREATER,(NOT,G)EQUAL,ALWAYS
//        glDepthRange(0.0, 1.0); //<- this is more widely supported than glPolygonOffset
    polymost_identityrotmat();

    videoEndDrawing();
}

static void polymost_drawmaskwallinternal(int32_t wallIndex)
{
    auto const wal = (uwallptr_t)&wall[wallIndex];
    auto const wal2 = (uwallptr_t)&wall[wal->point2];
    int32_t const sectnum = wall[wal->nextwall].nextsector;
    auto const sec = (usectorptr_t)&sector[sectnum];

//    if (wal->nextsector < 0) return;
    // Without MASKWALL_BAD_ACCESS fix:
    // wal->nextsector is -1, WGR2 SVN Lochwood Hollow (Til' Death L1)  (or trueror1.map)

    auto const nsec = (usectorptr_t)&sector[wal->nextsector];

    buildgl_outputDebugMessage(3, "polymost_drawmaskwallinternal(wallIndex:%d)", wallIndex);

    globalclipdist = 0;
    globalpicnum = wal->overpicnum;
    if ((uint32_t)globalpicnum >= MAXTILES)
        globalpicnum = 0;

    globalorientation = (int32_t)wal->cstat;
    tileUpdatePicnum(&globalpicnum, (int16_t)wallIndex+16384);

    globvis = globalvisibility;
    globvis = (sector[sectnum].visibility != 0) ? mulscale4(globvis, (uint8_t)(sector[sectnum].visibility + 16)) : globalvisibility;

    globvis2 = globalvisibility2;
    globvis2 = (sector[sectnum].visibility != 0) ? mulscale4(globvis2, (uint8_t)(sector[sectnum].visibility + 16)) : globalvisibility2;
    polymost_setVisibility(globvis2);

    globalshade = (int32_t)wal->shade;
    globalpal = (int32_t)((uint8_t)wal->pal);

    vec2f_t s0 = { (float)(wal->x-globalposx), (float)(wal->y-globalposy) };
    vec2f_t p0 = { s0.y*gcosang - s0.x*gsinang, s0.x*gcosang2 + s0.y*gsinang2 };

    vec2f_t s1 = { (float)(wal2->x-globalposx), (float)(wal2->y-globalposy) };
    vec2f_t p1 = { s1.y*gcosang - s1.x*gsinang, s1.x*gcosang2 + s1.y*gsinang2 };

    if ((p0.y < SCISDIST) && (p1.y < SCISDIST)) return;

    //Clip to close parallel-screen plane
    vec2f_t const op0 = p0;

    float t0 = 0.f;

    if (p0.y < SCISDIST)
    {
        t0 = (SCISDIST - p0.y) / (p1.y - p0.y);
        p0 = { (p1.x - p0.x) * t0 + p0.x, SCISDIST };
    }

    float t1 = 1.f;

    if (p1.y < SCISDIST)
    {
        t1 = (SCISDIST - op0.y) / (p1.y - op0.y);
        p1 = { (p1.x - op0.x) * t1 + op0.x, SCISDIST };
    }

    int32_t m0 = (int32_t)((wal2->x - wal->x) * t0 + wal->x);
    int32_t m1 = (int32_t)((wal2->y - wal->y) * t0 + wal->y);
    int32_t cz[4], fz[4];
    getzsofslope(sectnum, m0, m1, &cz[0], &fz[0]);
    getzsofslope(wal->nextsector, m0, m1, &cz[1], &fz[1]);
    m0 = (int32_t)((wal2->x - wal->x) * t1 + wal->x);
    m1 = (int32_t)((wal2->y - wal->y) * t1 + wal->y);
    getzsofslope(sectnum, m0, m1, &cz[2], &fz[2]);
    getzsofslope(wal->nextsector, m0, m1, &cz[3], &fz[3]);

    float ryp0 = 1.f/p0.y;
    float ryp1 = 1.f/p1.y;

    //Generate screen coordinates for front side of wall
    float const x0 = ghalfx*p0.x*ryp0 + ghalfx;
    float const x1 = ghalfx*p1.x*ryp1 + ghalfx;
    if (x1 <= x0) return;

    ryp0 *= gyxscale; ryp1 *= gyxscale;

    xtex.d = (ryp0-ryp1)*gxyaspect / (x0-x1);
    ytex.d = 0;
    otex.d = ryp0*gxyaspect - xtex.d*x0;

    //gux*x0 + guo = t0*wal->xrepeat*8*yp0
    //gux*x1 + guo = t1*wal->xrepeat*8*yp1
    xtex.u = (t0*ryp0 - t1*ryp1)*gxyaspect*(float)wal->xrepeat*8.f / (x0-x1);
    otex.u = t0*ryp0*gxyaspect*(float)wal->xrepeat*8.f - xtex.u*x0;
    otex.u += (float)wal->xpanning*otex.d;
    xtex.u += (float)wal->xpanning*xtex.d;
    ytex.u = 0;

    // mask
    calc_ypanning((!(wal->cstat & 4)) ? max(nsec->ceilingz, sec->ceilingz) : min(nsec->floorz, sec->floorz), ryp0, ryp1,
                  x0, x1, wal->ypanning, wal->yrepeat, 0);

    if (wal->cstat&8) //xflip
    {
        float const t = (float)(wal->xrepeat*8 + wal->xpanning*2);
        xtex.u = xtex.d*t - xtex.u;
        ytex.u = ytex.d*t - ytex.u;
        otex.u = otex.d*t - otex.u;
    }
    if (wal->cstat&256) { xtex.v = -xtex.v; ytex.v = -ytex.v; otex.v = -otex.v; } //yflip

    int method = DAMETH_MASK | DAMETH_WALL;

    if (wal->cstat & 128)
        method = DAMETH_WALL | (((wal->cstat & 512)) ? DAMETH_TRANS2 : DAMETH_TRANS1);

#ifdef NEW_MAP_FORMAT
    uint8_t const blend = wal->blend;
#else
    uint8_t const blend = wallext[wallIndex].blend;
#endif
    handle_blend(!!(wal->cstat & 128), blend, !!(wal->cstat & 512));

    drawpoly_alpha = 0.f;
    drawpoly_blend = blend;

    if (polymost_usetileshades() != TS_SHADETABLE || (usehightile && hicfindsubst(globalpicnum, globalpal, hictinting[globalpal].f & HICTINT_ALWAYSUSEART)))
        calc_and_apply_fog(fogshade(wal->shade, wal->pal), sec->visibility, get_floor_fogpal(sec));

    float const csy[4] = { ((float)(cz[0] - globalposz)) * ryp0 + ghoriz,
                           ((float)(cz[1] - globalposz)) * ryp0 + ghoriz,
                           ((float)(cz[2] - globalposz)) * ryp1 + ghoriz,
                           ((float)(cz[3] - globalposz)) * ryp1 + ghoriz };

    float const fsy[4] = { ((float)(fz[0] - globalposz)) * ryp0 + ghoriz,
                           ((float)(fz[1] - globalposz)) * ryp0 + ghoriz,
                           ((float)(fz[2] - globalposz)) * ryp1 + ghoriz,
                           ((float)(fz[3] - globalposz)) * ryp1 + ghoriz };

    //Clip 2 quadrilaterals
    //               /csy3
    //             /   |
    // csy0------/----csy2
    //   |     /xxxxxxx|
    //   |   /xxxxxxxxx|
    // csy1/xxxxxxxxxxx|
    //   |xxxxxxxxxxx/fsy3
    //   |xxxxxxxxx/   |
    //   |xxxxxxx/     |
    // fsy0----/------fsy2
    //   |   /
    // fsy1/

    vec2f_t dpxy[8] = { { x0, csy[1] }, { x1, csy[3] }, { x1, fsy[3] }, { x0, fsy[1] } };

    //Clip to (x0,csy[0])-(x1,csy[2])

    vec2f_t dp2[8];

    int n2 = 0;
    t1 = -((dpxy[0].x - x0) * (csy[2] - csy[0]) - (dpxy[0].y - csy[0]) * (x1 - x0));

    for (bssize_t i=0; i<4; i++)
    {
        int j = i + 1;

        if (j >= 4)
            j = 0;

        t0 = t1;
        t1 = -((dpxy[j].x - x0) * (csy[2] - csy[0]) - (dpxy[j].y - csy[0]) * (x1 - x0));

        if (t0 >= 0)
            dp2[n2++] = dpxy[i];

        if ((t0 >= 0) != (t1 >= 0) && (t0 <= 0) != (t1 <= 0))
        {
            float const r = t0 / (t0 - t1);
            dp2[n2++] = { (dpxy[j].x - dpxy[i].x) * r + dpxy[i].x, (dpxy[j].y - dpxy[i].y) * r + dpxy[i].y };
        }
    }

    if (n2 < 3)
        return;

    //Clip to (x1,fsy[2])-(x0,fsy[0])
    t1 = -((dp2[0].x - x1) * (fsy[0] - fsy[2]) - (dp2[0].y - fsy[2]) * (x0 - x1));
    int n = 0;

    for (bssize_t i = 0, j = 1; i < n2; j = ++i + 1)
    {
        if (j >= n2)
            j = 0;

        t0 = t1;
        t1 = -((dp2[j].x - x1) * (fsy[0] - fsy[2]) - (dp2[j].y - fsy[2]) * (x0 - x1));

        if (t0 >= 0)
            dpxy[n++] = dp2[i];

        if ((t0 >= 0) != (t1 >= 0) && (t0 <= 0) != (t1 <= 0))
        {
            float const r = t0 / (t0 - t1);
            dpxy[n++] = { (dp2[j].x - dp2[i].x) * r + dp2[i].x, (dp2[j].y - dp2[i].y) * r + dp2[i].y };
        }
    }

    if (n < 3)
        return;

    pow2xsplit = 0;
    skyclamphack = 0;

    polymost_updaterotmat();
    if (searchit >= 1)
    {
        psectnum = sectnum;
        pbottomwall = pwallnum = wallIndex;
        psearchstat = 4;
        doeditorcheck = 1;
    }
    polymost_drawpoly(dpxy, n, method);
    doeditorcheck = 0;
    polymost_identityrotmat();
}

void polymost_drawmaskwall(int32_t damaskwallcnt)
{
    int const z = maskwall[damaskwallcnt];
    polymost_drawmaskwallinternal(thewall[z]);
}

void polymost_prepareMirror(int32_t dax, int32_t day, int32_t daz, fix16_t daang, fix16_t dahoriz, int16_t mirrorWall)
{
    buildgl_outputDebugMessage(3, "polymost_prepareMirror(%u)", mirrorWall);

#ifdef USE_OPENXR
    if (xrProjection.active)
    {
        // Same camera setup as the eye's own pass (asymmetric XR frustum, explicit pitch): the
        // stencil hole must match the mirror wall exactly, or the reflection gets a black frame.
        set_globalpos(dax, day, daz);
        set_globalang(daang);
        globalhoriz = mulscale16(fix16_to_int(dahoriz)-100,divscale16(xdimenscale,viewingrange))+(ydimen>>1);
        qglobalhoriz = mulscale16(dahoriz-F16(100), divscale16(xdimenscale, viewingrange))+fix16_from_int(ydimen>>1);
        polymost_prepareCamera(false);
        grhalfxdown10x = grhalfxdown10;
    }
    else
#endif
    {
    //POGO: prepare necessary globals for drawing, as we intend to call this outside of drawrooms
    gvrcorrection = viewingrange*(1.f/65536.f);
    if (glprojectionhacks == 2)
    {
        // calculates the extend of the zenith glitch
        float verticalfovtan = (fviewingrange * (windowxy2.y-windowxy1.y) * 5.f) / ((float)yxaspect * (windowxy2.x-windowxy1.x) * 4.f);
        float verticalfov = atanf(verticalfovtan) * (2.f / fPI);
        static constexpr float const maxhorizangle = 0.6361136f; // horiz of 199 in degrees
        float zenglitch = verticalfov + maxhorizangle - 0.95f; // less than 1 because the zenith glitch extends a bit
        if (zenglitch > 0.f)
            gvrcorrection /= (zenglitch * 2.5f) + 1.f;
    }

    set_globalpos(dax, day, daz);
    set_globalang(daang);
    globalhoriz = mulscale16(fix16_to_int(dahoriz)-100,divscale16(xdimenscale,viewingrange))+(ydimen>>1);
    qglobalhoriz = mulscale16(dahoriz-F16(100), divscale16(xdimenscale, viewingrange))+fix16_from_int(ydimen>>1);
    gyxscale = ((float)xdimenscale)*(1.0f/131072.f);
    gxyaspect = ((double)xyaspect*fviewingrange)*(5.0/(65536.0*262144.0));
    gviewxrange = fviewingrange * fxdimen * (1.f/(32768.f*1024.f));
    gcosang = fcosglobalang*(1.0f/262144.f);
    gsinang = fsinglobalang*(1.0f/262144.f);
    gcosang2 = gcosang * (fviewingrange * (1.0f/65536.f));
    gsinang2 = gsinang * (fviewingrange * (1.0f/65536.f));
    ghalfx = (float)(xdimen>>1);
    ghalfy = (float)(ydimen>>1);
    grhalfxdown10 = 1.f/(ghalfx*1024.f);
    ghoriz = fix16_to_float(qglobalhoriz);
    ghorizcorrect = fix16_to_float((100-polymostcenterhoriz)*divscale16(xdimenscale, viewingrange));
    gvisibility = ((float)globalvisibility)*FOGSCALE;
    resizeglcheck();
    if (r_yshearing)
    {
        gshang  = 0.f;
        gchang  = 1.f;
        ghoriz2 = (float)(ydimen >> 1) - (ghoriz+ghorizcorrect);
    }
    else
    {
        float r = (float)(ydimen >> 1) - (ghoriz+ghorizcorrect);
        gshang  = r / Bsqrtf(r * r + ghalfx * ghalfx / (gvrcorrection * gvrcorrection));
        gchang  = Bsqrtf(1.f - gshang * gshang);
        ghoriz2 = 0.f;
    }
    ghoriz = (float)(ydimen>>1);
    gctang = cosf(gtang);
    gstang = sinf(gtang);
    if (Bfabsf(gstang) < .001f)
    {
        gstang = 0.f;
        gctang = (gctang > 0.f) ? 1.f : -1.f;
    }
    grhalfxdown10x = grhalfxdown10;
    }

    //POGO: write the mirror region to the stencil buffer to allow showing mirrors & skyboxes at the same time
    buildgl_setEnabled(GL_STENCIL_TEST);
    glClear(GL_STENCIL_BUFFER_BIT);
    glStencilOp(GL_REPLACE, GL_REPLACE, GL_REPLACE);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    buildgl_setDisabled(GL_ALPHA_TEST);
    buildgl_setDisabled(GL_DEPTH_TEST);
    polymost_drawmaskwallinternal(mirrorWall);
    buildgl_setEnabled(GL_ALPHA_TEST);
    buildgl_setEnabled(GL_DEPTH_TEST);

    //POGO: render only to the mirror region
    glStencilFunc(GL_EQUAL, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
}

void polymost_completeMirror()
{
    buildgl_outputDebugMessage(3, "polymost_completeMirror()");
    buildgl_setDisabled(GL_STENCIL_TEST);
}

wallspriteinfo_t ornament[MAXSPRITES];

void polymost_clearOrnamentSprites(void) { Bmemset(ornament, 0, sizeof(ornament)); }
void Polymost_prepare_loadboard(void) { polymost_clearOrnamentSprites(); }

int32_t polymost_findintersectingwall(tspritetype const &tspr)
{
    int32_t dist = MAXINTERSECTIONLINEDIST, closest = -1;
    auto const sect = (usectortype  * )&sector[tspr.sectnum];
    vec2_t n;

    for (int i=sect->wallptr; i<sect->wallptr + sect->wallnum; i++)
    {
        if ((wall[i].nextsector == -1 || wall[i].cstat & CSTAT_WALL_1WAY
            || ((sector[wall[i].nextsector].ceilingz > (tspr.z - ((tilesiz[tspr.picnum].y * tspr.yrepeat) << 2))) || sector[wall[i].nextsector].floorz < tspr.z))
            && !polymost_getclosestpointonwall(tspr.xy, i, &n))
        {
            int const dst = klabs(tspr.x - n.x) + klabs(tspr.y - n.y);

            if (dst <= dist)
            {
                dist = dst;
                closest = i;
            }
        }
    }

    return closest;
}

int32_t polymost_lintersect(int32_t x1, int32_t y1, int32_t x2, int32_t y2,
                            int32_t x3, int32_t y3, int32_t x4, int32_t y4)
{
    // p1 to p2 is a line segment
    int32_t const x21 = x2 - x1, x34 = x3 - x4;
    int32_t const y21 = y2 - y1, y34 = y3 - y4;
    int32_t const bot = x21 * y34 - y21 * x34;

    if (!bot)
        return 0;

    int32_t const x31 = x3 - x1, y31 = y3 - y1;
    int32_t const topt = x31 * y34 - y31 * x34;

    int rv = 1;

    if (bot > 0)
    {
        if ((unsigned)topt >= (unsigned)bot)
            rv = 0;

        int32_t topu = x21 * y31 - y21 * x31;

        if ((unsigned)topu >= (unsigned)bot)
            rv = 0;
    }
    else
    {
        if ((unsigned)topt <= (unsigned)bot)
            rv = 0;

        int32_t topu = x21 * y31 - y21 * x31;

        if ((unsigned)topu <= (unsigned)bot)
            rv = 0;
    }

    return rv;
}

// it looks like the TSPR_DEPTH_OFFSET_[WALL, FLOOR] stuff might
// be enough on its own, but it needs testing
#define TSPR_OFFSET_FACTOR (1.f)//(1.f - (1.f/8192.f))
#define TSPR_OFFSET_FACTOR2 (1.f - (1.f/2048.f))
#define TSPR_DEPTH_OFFSET_WALL(x) (x * r_spritedepthmul)
#define TSPR_DEPTH_OFFSET_FLOOR(x) (x * r_spritedepthmul)
#define TSPR_BASE_DEPTH (1.0001f)

float r_spritedepth = TSPR_BASE_DEPTH;
float r_spritedepthmul = (1.f/8.f);

#ifdef POLYMOST2
void polymost2_drawsprite(int32_t snum)
{
    auto const tspr = tspriteptr[snum];

    if (EDUKE32_PREDICT_FALSE(bad_tspr(tspr)))
        return;

    usectorptr_t sec;

    int32_t spritenum = tspr->owner;
    auto const tsprflags = tspr->clipdist;

    tileUpdatePicnum(&tspr->picnum, spritenum + 32768);

    globalpicnum = tspr->picnum;
    globalshade = tspr->shade;
    globalpal = tspr->pal;
    globalorientation = tspr->cstat;
    globalclipdist = tspr->clipdist;
    globvis = globalvisibility;

    if (sector[tspr->sectnum].visibility != 0)
        globvis = mulscale4(globvis, (uint8_t)(sector[tspr->sectnum].visibility + 16));

    vec2f_t off = { 0.f, 0.f };

    if (!(tsprflags & TSPR_FLAGS_SLAB))  // only non-voxel sprites should do this
    {
        int const flag = usehightile && h_xsize[globalpicnum];
        off.x = (float)((int32_t)tspr->xoffset + (flag ? h_xoffs[globalpicnum] : picanm[globalpicnum].xofs));
        off.y = (float)((int32_t)tspr->yoffset + (flag ? h_yoffs[globalpicnum] : picanm[globalpicnum].yofs));
    }

    int32_t method = DAMETH_MASK | DAMETH_CLAMPED;

    if (tspr->cstat & CSTAT_SPRITE_TRANSLUCENT)
        method = DAMETH_CLAMPED | ((tspr->cstat & CSTAT_SPRITE_TRANSLUCENT_INVERT) ? DAMETH_TRANS2 : DAMETH_TRANS1);

    handle_blend(!!(tspr->cstat & CSTAT_SPRITE_TRANSLUCENT), tspr->blend, !!(tspr->cstat & CSTAT_SPRITE_TRANSLUCENT_INVERT));

    drawpoly_alpha = spriteext[spritenum].alpha;
    drawpoly_blend = tspr->blend;

    sec = (usectorptr_t)&sector[tspr->sectnum];

    polymost2_calc_fog(fogshade(globalshade, globalpal), sec->visibility, get_floor_fogpal(sec));

    //POGOTODO: this while is an if statement
    while (!(spriteext[spritenum].flags & SPREXT_NOTMD))
    {
    	//POGOTODO: switch these to if/else for readability and rearrange for performance
        if (usemodels && tile2model[Ptile2tile(tspr->picnum, tspr->pal)].modelid >= 0 &&
            tile2model[Ptile2tile(tspr->picnum, tspr->pal)].framenum >= 0)
        {
            if (polymost_mddraw(tspr)) return;
            break;  // else, render as flat sprite
        }

        if (polymost_spriteIsModernVoxel(tspr))
        {
            if (polymost_voxdraw(voxmodels[tiletovox[tspr->picnum]], tspr)) return;
            break;  // else, render as flat sprite
        }

        if (polymost_spriteIsLegacyVoxel(tspr))
        {
            polymost_voxdraw(voxmodels[tspr->picnum], tspr);
            return;
        }

        break;
    }

    //POGO: some comments seem to indicate that spinning sprites were intended to be supported before the
    //      decision was made to implement that behaviour with voxels.
    //      Skip SLAB aligned sprites when not rendering as voxels.
    if (tsprflags & TSPR_FLAGS_SLAB)
    {
        return;
    }

    vec2_t pos = tspr->xy;

    if (spriteext[spritenum].flags & SPREXT_AWAY1)
    {
        pos.x += (sintable[(tspr->ang + 512) & 2047] >> 13);
        pos.y += (sintable[(tspr->ang) & 2047] >> 13);
    }
    else if (spriteext[spritenum].flags & SPREXT_AWAY2)
    {
        pos.x -= (sintable[(tspr->ang + 512) & 2047] >> 13);
        pos.y -= (sintable[(tspr->ang) & 2047] >> 13);
    }

    vec2_16_t const oldsiz = tilesiz[globalpicnum];
    vec2_t tsiz = { oldsiz.x, oldsiz.y };

    if (usehightile && h_xsize[globalpicnum])
    {
        tsiz.x = h_xsize[globalpicnum];
        tsiz.y = h_ysize[globalpicnum];
    }

    if (tsiz.x <= 0 || tsiz.y <= 0)
        return;

    vec2f_t const ftsiz = { (float) tsiz.x, (float) tsiz.y };

    //POGOTODO: some of these cases where we return could be done further up in order to skip doing throw away computation
    if ((globalorientation & CSTAT_SPRITE_ALIGNMENT_FLOOR) &&
        (globalorientation & CSTAT_SPRITE_ONE_SIDED) != 0 &&
        (globalposz > tspr->z) == (!(globalorientation & CSTAT_SPRITE_YFLIP)))
    {
        return;
    }

    //POGOTODO: in polymost1 any sprites that are too close are pre-clipped here before any calculation

    tilesiz[globalpicnum].x = tsiz.x;
    tilesiz[globalpicnum].y = tsiz.y;

    float texScale[2] = {1.0f, -1.0f};
    float texOffset[2] = {((float) (spriteext[spritenum].xpanning) * (1.0f / 255.f)),
                          ((float) (spriteext[spritenum].ypanning) * (1.0f / 255.f))};

    float transformMatrix[4*4] =
        {
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        };

    float modelViewMatrix[4*4] =
        {
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        };

    float f = (65536.f*512.f) / (fxdimen*viewingrange);
    float g = 32.f / (fxdimen*gxyaspect);

    float horzScale = ftsiz.x*(1.f/64.f);
    float vertScale = ftsiz.y*(1.f/64.f);

    horzScale *= ((float)tspr->xrepeat) * (1.f/64.f);
    vertScale *= ((float)tspr->yrepeat) * (1.f/64.f);

    if ((globalorientation & CSTAT_SPRITE_ALIGNMENT)==CSTAT_SPRITE_ALIGNMENT_FACING)
    {
        horzScale *= 256.f/320.f;
    }
    else if (globalorientation & CSTAT_SPRITE_ALIGNMENT_FLOOR)
    {
        //POGOTODO: fix floor sprites to be scaled up slightly by the right amount, and note their tex is slightly clipped on the leading edges
        vertScale += 1.f/320.f;
    }

    horzScale *= f;
    vertScale *= g;

    //handle sprite flipping
    horzScale *= -2.f*((globalorientation & CSTAT_SPRITE_XFLIP) != 0) + 1.f;
    vertScale *= -2.f*(!(globalorientation & CSTAT_SPRITE_ALIGNMENT_FLOOR) &
                       ((globalorientation & CSTAT_SPRITE_YFLIP) != 0)) + 1.f;

    //POGOTODO: replace this with simply using off.x and a different float for z offsets
    //          switching that over should fix floor sprite offsets so that they flip properly when yflip/xflip is applied
    //handle orientation offsets
    vec2f_t orientationOffset = {0.f, 0.f};
    vec3f_t offs = { 0.f, 0.f, 0.f };

    off.x = 0.2f * ((float)tspr->xrepeat) * (((float) off.x) + (tsiz.x & 1)*0.5f*(((globalorientation & CSTAT_SPRITE_XFLIP) == 0)*-2.f + 1.f));
    off.y = 4.f * ((float)tspr->yrepeat) * (((float) off.y) + (((globalorientation & CSTAT_SPRITE_YCENTER) != 0) & tsiz.y & 1)*0.5f);

    int16_t angle = globalang;
    float combinedClipScale = 1.f;
    if ((globalorientation & CSTAT_SPRITE_ALIGNMENT)==CSTAT_SPRITE_ALIGNMENT_FACING)
    {
        int const ang = (getangle(tspr->x - globalposx, tspr->y - globalposy) + 1024) & 2047;
        float const foffs = TSPR_OFFSET(tspr);
        offs = { (float) (sintable[(ang + 512) & 2047] >> 6) * foffs,
                 (float) (sintable[(ang) & 2047] >> 6) * foffs,
                 0.f};
    }
    else if ((globalorientation & CSTAT_SPRITE_ALIGNMENT)==CSTAT_SPRITE_ALIGNMENT_WALL)
    {
        angle = (tspr->ang+1024)&2047;
        /*float const foffs = TSPR_OFFSET(tspr);
        offs = { (float) (sintable[(tspr->ang + 512) & 2047] >> 6) * foffs,
                 (float) (sintable[(tspr->ang) & 2047] >> 6) * foffs};*/

        //POGOTODO: For now, just handle this exactly the same way as in polymost1.
        //          Eventually, I should change how all sprites avoid z-fighting by offsetting the z-buffer depth
        //          rather than offsetting the entire object in space.
        vec2f_t const extent = { (float)tspr->xrepeat * (float)sintable[(tspr->ang) & 2047] * (1.0f / 65536.f),
                                 (float)tspr->xrepeat * (float)sintable[(tspr->ang + 1536) & 2047] * (1.0f / 65536.f) };
        //POGOTODO: this needs to be calculated before I make my adjustments to off.x above!
        float f = (float)(tsiz.x >> 1) + (float)off.x;
        vec2f_t const vf = { extent.x * f, extent.y * f };

        int32_t const s = tspr->owner;
        int32_t walldist = 1;
        int32_t w = (s == -1) ? -1 : ornament[s].wall;

        // find the wall most likely to be what the sprite is supposed to be ornamented against
        // this is really slow, so cache the result
        if (s == -1 || !ornament[s].wall || (spritechanged[s] != ornament[s].srev) ||
            (w != -1 && wallchanged[w] != ornament[s].wrev))
        {
            w = polymost_findintersectingwall(tspr, &tsiz);

            if (s != -1)
            {
                wallspriteinfo_t *ws = &ornament[s];
                ws->wall = w;

                if (w != -1)
                {
                    ws->dist = walldist;
                    ws->wrev = wallchanged[w];
                    ws->srev = spritechanged[s];
                }
            }
        }
        else if (s != -1)
            walldist = ornament[s].dist;

        // detect if the sprite is either on the wall line or the wall line and sprite intersect
        if (w != -1)
        {
            vec2_t v = { /*Blrintf(vf.x)*/(int)vf.x, /*Blrintf(vf.y)*/(int)vf.y };

            if (walldist <= 2 || ((pos.x - v.x) + (pos.x + v.x)) == (wall[w].x + POINT2(w).x) ||
                ((pos.y - v.y) + (pos.y + v.y)) == (wall[w].y + POINT2(w).y) ||
                polymost_lintersect(pos.x - v.x, pos.y - v.y, pos.x + v.x, pos.y + v.y, wall[w].x, wall[w].y,
                                    POINT2(w).x, POINT2(w).y))
            {
                int32_t const ang = getangle(wall[w].x - POINT2(w).x, wall[w].y - POINT2(w).y);
                float const foffs = TSPR_OFFSET(tspr);
                offs = { -(float)(sintable[(ang + 1024) & 2047] >> 6) * foffs,
                         -(float)(sintable[(ang + 512) & 2047] >> 6) * foffs,
                         0.f};
            }
        }

        //POGO: for full compatibility, facing sprites should also clip similarly (see polymost_drawsprite())
        // Clip sprites to ceilings/floors when no parallaxing
        float fullCenterYOff = off.y + (((globalorientation & CSTAT_SPRITE_YCENTER) != 0) * 2.f)
                                            * ftsiz.y * ((float)tspr->yrepeat);
        if ((!(sector[tspr->sectnum].ceilingstat & 1)) &&
            sector[tspr->sectnum].ceilingz > tspr->z + fullCenterYOff - ((tspr->yrepeat * tsiz.y) << 2))
        {
            float clipScale = ((float) (tspr->z + fullCenterYOff - sector[tspr->sectnum].ceilingz))/((float)((tspr->yrepeat * tsiz.y) << 2));
            if (clipScale <= 0.f)
            {
                //don't draw sprites fully clipped by the ceiling
                return;
            }

            texScale[1] *= clipScale;
            texOffset[1] += (1.f-clipScale)*(-1.f*((globalorientation & CSTAT_SPRITE_YFLIP) == CSTAT_SPRITE_YFLIP));
            vertScale *= clipScale;
            combinedClipScale *= clipScale;
        }
        if ((!(sector[tspr->sectnum].floorstat & 1)) &&
            sector[tspr->sectnum].floorz < tspr->z + fullCenterYOff)
        {
            float span = ((tspr->yrepeat * tsiz.y) << 2) - (tspr->z + fullCenterYOff - sector[tspr->sectnum].floorz);
            float clipScale = span/((float)((tspr->yrepeat * tsiz.y) << 2));
            if (clipScale <= 0.f)
            {
                //don't draw sprites fully clipped by the floor
                return;
            }

            texScale[1] *= clipScale;
            texOffset[1] += (1.f-clipScale)*(-1.f*((globalorientation & CSTAT_SPRITE_YFLIP) != CSTAT_SPRITE_YFLIP));
            vertScale *= clipScale;
            combinedClipScale *= clipScale;
            off.y += (float) (((tspr->yrepeat * tsiz.y) << 2) - span);
        }
        if (globalorientation & CSTAT_SPRITE_YCENTER)
        {
            combinedClipScale = 1.f;
        }
    }

    off.x *= ((float) ((globalorientation & CSTAT_SPRITE_XFLIP) != 0))*-2.f + 1.f;
    off.y *= ((float) (((globalorientation & CSTAT_SPRITE_ALIGNMENT) != CSTAT_SPRITE_ALIGNMENT_FACING) &
                       ((globalorientation & CSTAT_SPRITE_YFLIP) != 0)))*-2.f + 1.f;

    if (globalorientation & CSTAT_SPRITE_ALIGNMENT_FLOOR)
    {
        vertScale = -vertScale;
        orientationOffset.x += ftsiz.y*((float) tspr->yrepeat)*(1.f/8.f);

        // unfortunately, offsetting by only 1 isn't enough on most Android devices
        if (tspr->z == sec->ceilingz || tspr->z == sec->ceilingz + 1)
            tspr->z = sec->ceilingz + 2, orientationOffset.y += (tspr->owner & 31);

        if (tspr->z == sec->floorz || tspr->z == sec->floorz - 1)
            tspr->z = sec->floorz - 2, orientationOffset.y -= ((tspr->owner & 31));

        angle = tspr->ang;
    }
    else
    {
        off.y -= (((globalorientation & CSTAT_SPRITE_YCENTER) != 0) * 2.f +
                  ((globalorientation & CSTAT_SPRITE_YFLIP) != 0)*-4.f)
                      * combinedClipScale * ftsiz.y * ((float)tspr->yrepeat);
    }

    vec3f_t a0;
    a0.x = ((float)(pos.y-globalposy)+offs.y) * -(1.f/1024.f)*-f;
    a0.y = ((float)(pos.x-globalposx)+offs.x) * (1.f/1024.f)*f;
    a0.z = ((float)(tspr->z-globalposz)+offs.z) * -(1.f/16384.f)*g;
    orientationOffset.x *= -(1.f/1024.f)*-f;
    orientationOffset.y *= -(1.f/16384.f)*g;
    calcmat(a0, &orientationOffset, f, modelViewMatrix, angle);

    if (globalorientation & CSTAT_SPRITE_ALIGNMENT_FLOOR)
    {
        float temp = modelViewMatrix[4]; modelViewMatrix[4] = modelViewMatrix[8]*16.f; modelViewMatrix[8] = -temp*(1.f/16.f);
        temp = modelViewMatrix[5]; modelViewMatrix[5] = modelViewMatrix[9]*16.f; modelViewMatrix[9] = -temp*(1.f/16.f);
        temp = modelViewMatrix[6]; modelViewMatrix[6] = modelViewMatrix[10]*16.f; modelViewMatrix[10] = -temp*(1.f/16.f);
    }

    // mirrors
    if (grhalfxdown10x < 0)
    {
        modelViewMatrix[0] = -modelViewMatrix[0]; modelViewMatrix[4] = -modelViewMatrix[4]; modelViewMatrix[8] = -modelViewMatrix[8]; modelViewMatrix[12] = -modelViewMatrix[12];
    }

    float ratio = 1.0f/get_projhack_ratio();
    float projectionMatrix[4*4] =
        {
            fydimen * ratio,    0.0f,  1.0f,            0.0f,
                       0.0f, fxdimen,  1.0f,            0.0f,
                       0.0f,    0.0f,  1.0f, fydimen * ratio,
                       0.0f,    0.0f, -1.0f,            0.0f
        };

    float scaleMatrix[4*4] =
        {
            horzScale,      0.0f,  0.0f, 0.0f,
                 0.0f, vertScale,  0.0f, 0.0f,
                 0.0f,      0.0f,  1.0f, 0.0f,
                 0.0f,      0.0f,  0.0f, 1.0f
        };
    float offsetMatrix[4*4] =
        {
                             1.0f,                         0.0f,  0.0f, 0.0f,
                             0.0f,                         1.0f,  0.0f, 0.0f,
                             0.0f,                         0.0f,  1.0f, 0.0f,
            -off.x*(1.f/1024.f)*f,      off.y * (1.f/16384.f)*g,  0.0f, 1.0f
        };

    multiplyMatrix4f(transformMatrix, scaleMatrix);
    multiplyMatrix4f(transformMatrix, offsetMatrix);
    //POGOTODO: for later optimization purposes (batching/caching), I need to split the modelViewMatrix into modelMatrix and viewMatrix
    multiplyMatrix4f(transformMatrix, modelViewMatrix);

    //POGOTODO: I should instead implement one-sided sprites & culling by switching the xflip/yflip from flipping scale to instead flipping texScale
    //          Doing that will allow me to simplify a lot of this code, but it will require a lot of changes
    polymost2_drawVBO(GL_TRIANGLE_STRIP,
                      quadVertsID,
                      0,
                      4,
                      projectionMatrix,
                      transformMatrix,
                      method,
                      texScale,
                      texOffset,
                      ((globalorientation & CSTAT_SPRITE_ONE_SIDED) != 0)*3 &
                       ((((globalorientation & CSTAT_SPRITE_XFLIP) != 0) ^
                         ((globalorientation & CSTAT_SPRITE_YFLIP) != 0))+1));

    drawpoly_srepeat = 0;
    drawpoly_trepeat = 0;

    tilesiz[globalpicnum] = oldsiz;
}
#endif // POLYMOST2

void polymost_mdeditorfunc(tspriteptr_t const tspr)
{
    if (searchit == 0)
        return;

    // Project 3D to 2D
    vec3f_t xyz = { (float)tspr->x, (float)tspr->y, (float)tspr->z };
    vec2_t off = { tspr->xoffset, tspr->yoffset };

    if (tspr->cstat&CSTAT_SPRITE_XFLIP) off.x = -off.x;
    if ((tspr->cstat & CSTAT_SPRITE_ALIGNMENT) != CSTAT_SPRITE_ALIGNMENT_FACING
        && tspr->cstat&CSTAT_SPRITE_YFLIP) off.y = -off.y;

    vec2f_t s0 = { (float)(xyz.x - globalposx),
                    (float)(xyz.y - globalposy)};

    vec2f_t p0 = { s0.y * gcosang - s0.x * gsinang, s0.x * gcosang2 + s0.y * gsinang2 };

    if (p0.y <= SCISDIST)
        return;

    float const ryp0 = 1.f / p0.y;
    s0 = { ghalfx * p0.x * ryp0 + ghalfx, ((float)(xyz.z - globalposz)) * gyxscale * ryp0 + ghoriz };

    float const f = ryp0 * fxdimen * (1.0f / 160.f);

    vec2_16_t const oldsiz = tilesiz[globalpicnum];
    vec2_t tsiz = { oldsiz.x, oldsiz.y };

    vec2f_t const ftsiz = { (float)tsiz.x, (float)tsiz.y };

    vec2f_t ff = { ((float)tspr->xrepeat) * f,
                    ((float)tspr->yrepeat) * f * ((float)yxaspect * (1.0f / 65536.f)) };

    if (tsiz.x & 1)
        s0.x += ff.x * 0.5f;
    if (globalorientation & 128 && tsiz.y & 1)
        s0.y += ff.y * 0.5f;

    s0.x -= ff.x * (float) off.x;
    s0.y -= ff.y * (float) off.y;

    ff.x *= ftsiz.x;
    ff.y *= ftsiz.y;

    vec2f_t pxy[4];

    pxy[0].x = pxy[3].x = s0.x - ff.x * 0.5f;
    pxy[1].x = pxy[2].x = s0.x + ff.x * 0.5f;

    if (!(globalorientation & 128))
    {
        pxy[0].y = pxy[1].y = s0.y - ff.y;
        pxy[2].y = pxy[3].y = s0.y;
    }
    else
    {
        pxy[0].y = pxy[1].y = s0.y - ff.y * 0.5f;
        pxy[2].y = pxy[3].y = s0.y + ff.y * 0.5f;
    }

#ifdef YAX_ENABLE
    if (yax_globallev == YAX_MAXDRAWS || searchit == 2)
#endif
    if (searchit >= 1)
    {
        otex.d = ryp0 * gviewxrange;
        xtex.d = ytex.d = 0;
        psectnum = tspr->sectnum;
        pwallnum = tspr->owner;
        psearchstat = 3;
        doeditorcheck = 1;
        polymost_polyeditorfunc(pxy, 4);
    }
}

void polymost_voxeditorfunc(voxmodel_t *m, tspriteptr_t const tspr)
{
    if (searchit == 0)
        return;

    // Project 3D to 2D
    vec3f_t xyz = { (float)tspr->x, (float)tspr->y, (float)tspr->z };
    vec2_t off = { tspr->xoffset, tspr->yoffset };

    if (!(tspr->cstat&CSTAT_SPRITE_YCENTER))
    {
        if (tspr->cstat&CSTAT_SPRITE_YFLIP)
            xyz.z += m->piv.z*tspr->yrepeat*m->scale*(1.f/256.f);
        else
            xyz.z -= m->piv.z*tspr->yrepeat*m->scale*(1.f/256.f);
    }

    if (tspr->cstat&CSTAT_SPRITE_XFLIP) off.x = -off.x;
    if (tspr->cstat&CSTAT_SPRITE_YFLIP) off.y = -off.y;

    if ((tspr->cstat & CSTAT_SPRITE_ALIGNMENT) == CSTAT_SPRITE_ALIGNMENT_WALL)
    {
        const int32_t xv = tspr->xrepeat * sintable[(tspr->ang + 2560 + 1536) & 2047];
        const int32_t yv = tspr->xrepeat * sintable[(tspr->ang + 2048 + 1536) & 2047];


        xyz.x -= xv*off.x*(1.f/65536.f);
        xyz.y -= yv*off.x*(1.f/65536.f);
    }

    off.x = 0;

    vec2f_t s0 = { (float)(xyz.x - globalposx),
                    (float)(xyz.y - globalposy)};

    vec2f_t p0 = { s0.y * gcosang - s0.x * gsinang, s0.x * gcosang2 + s0.y * gsinang2 };

    if (p0.y <= SCISDIST)
        return;

    float const ryp0 = 1.f / p0.y;
    s0 = { ghalfx * p0.x * ryp0 + ghalfx, ((float)(xyz.z - globalposz)) * gyxscale * ryp0 + ghoriz };

    float const f = ryp0 * fxdimen * (1.0f / 160.f) * m->scale;

    vec2_t tsiz = { (m->siz.x+m->siz.y)>>1, m->siz.z };

    vec2f_t const ftsiz = { (float)tsiz.x, (float)tsiz.y };

    vec2f_t ff = { ((float)tspr->xrepeat) * f,
                    ((float)tspr->yrepeat) * f * ((float)yxaspect * (1.0f / 65536.f)) };

    if (tsiz.x & 1)
        s0.x += ff.x * 0.5f;
    if (globalorientation & 128 && tsiz.y & 1)
        s0.y += ff.y * 0.5f;

    s0.x -= ff.x * (float) off.x;
    s0.y -= ff.y * (float) off.y;

    ff.x *= ftsiz.x;
    ff.y *= ftsiz.y;

    vec2f_t pxy[4];

    pxy[0].x = pxy[3].x = s0.x - ff.x * 0.5f;
    pxy[1].x = pxy[2].x = s0.x + ff.x * 0.5f;

    if (!(globalorientation & 128))
    {
        pxy[0].y = pxy[1].y = s0.y - ff.y;
        pxy[2].y = pxy[3].y = s0.y;
    }
    else
    {
        pxy[0].y = pxy[1].y = s0.y - ff.y * 0.5f;
        pxy[2].y = pxy[3].y = s0.y + ff.y * 0.5f;
    }

#ifdef YAX_ENABLE
    if (yax_globallev == YAX_MAXDRAWS || searchit == 2)
#endif
    if (searchit >= 1)
    {
        otex.d = ryp0 * gviewxrange;
        xtex.d = ytex.d = 0;
        psectnum = tspr->sectnum;
        pwallnum = tspr->owner;
        psearchstat = 3;
        doeditorcheck = 1;
        polymost_polyeditorfunc(pxy, 4);
    }
}

void polymost_checkornamentedsprite(tspriteptr_t tspr, int16_t *wallnum, wallspriteinfo_t* ws)
{
    // finds the wall most likely to be what the sprite is supposed to be ornamented against
    // this is really slow, so the result is cached in a wallspriteinfo_t struct if one is passed in

    if (tspr->owner == -1 || !ornament[tspr->owner].wall || ((unsigned) *wallnum < (unsigned) numwalls && (unsigned) tspr->owner < MAXSPRITES
        && (wallchanged[*wallnum] ^ spritechanged[tspr->owner]) != ornament[tspr->owner].rev))
    {
        *wallnum = polymost_findintersectingwall(*tspr);

        if (ws != nullptr && (ws->wall = *wallnum) != -1)
        {
            ws->rev = wallchanged[*wallnum] ^ spritechanged[tspr->owner];
            ws->invalid = 1;
        }
    }
}

void polymost_drawsprite(int32_t snum)
{
#ifdef POLYMOST2
    if (r_enablepolymost2)
    {
#ifdef USE_OPENXR
        // Polymost2 has its own direct submission path.  During MASK capture
        // it must not touch the eye target, even after a prior rejection.
        if (polymost_xrCollectingMasks())
        {
            polymost_xrRejectOpaque("unsupported Polymost2 mask sprite");
            return;
        }
#endif
        polymost2_drawsprite(snum);
        return;
    }
#endif // POLYMOST2

    auto const tspr = tspriteptr[snum];

    if (EDUKE32_PREDICT_FALSE(bad_tspr(tspr)))
        return;

    usectorptr_t sec;

    int32_t spritenum = tspr->owner;

    buildgl_outputDebugMessage(3, "polymost_drawsprite(snum:%d)", snum);

    auto const tsprflags = tspr->clipdist;

    if (!(tsprflags & TSPR_FLAGS_SLAB))
        tileUpdatePicnum(&tspr->picnum, spritenum + 32768);

#ifdef USE_OPENXR
    // tileUpdatePicnum can select a model or voxel dynamically, so this
    // guard is deliberately after it and before their CPU/GPU entry points.
    static bool injectedVoxelCold;
    if (polymost_xrCollectingMasks() && !injectedVoxelCold
        && polymost_xrMaskFaultArmed("mask-voxel-cold") && polymost_xrCanCollectVoxel(tspr))
    {
        auto *model=voxmodels[tiletovox[tspr->picnum]];
        // Fixture-only cache eviction. Unbind through native accounting before
        // deletion so GL name reuse cannot leave a stale cached binding.
        GLint active; glGetIntegerv(GL_ACTIVE_TEXTURE,&active);
        buildgl_activeTexture(GL_TEXTURE0); buildgl_bindTexture(GL_TEXTURE_2D,0);
        glDeleteTextures(1,&model->texid8bit); model->texid8bit=0;
        buildgl_activeTexture(active);
        injectedVoxelCold=true;
        LOG_F(INFO,"OpenXR voxel atlas evicted for injected mask-voxel-cold.");
    }
    if (polymost_xrCollectingMasks() && !(spriteext[spritenum].flags & SPREXT_NOTMD) &&
        ((usemodels && tile2model[Ptile2tile(tspr->picnum, tspr->pal)].modelid >= 0 &&
                      tile2model[Ptile2tile(tspr->picnum, tspr->pal)].framenum >= 0) ||
         polymost_spriteIsModernVoxel(tspr) || polymost_spriteIsLegacyVoxel(tspr))
        && !polymost_xrCanCollectVoxel(tspr))
    {
        // Keep this beside the rejection it describes: tileUpdatePicnum may
        // have changed the mapping, and a prior collection failure means this
        // guard is no longer the reason native fallback was selected.
        static unsigned int reports;
        static char const * const diagnostics = Bgetenv("EDUKE32_XR_TEST_MASK_REJECTIONS");
        bool const collectionAlreadyRejected = xrOpaque.rejected;
        if (!collectionAlreadyRejected && diagnostics && diagnostics[0] == '1' && diagnostics[1] == '\0' && reports < 16)
        {
            auto const &mapping = tile2model[Ptile2tile(tspr->picnum, tspr->pal)];
            int const modelType = mapping.modelid >= 0 && (unsigned)mapping.modelid < (unsigned)nextmodelid && models && models[mapping.modelid]
                ? models[mapping.modelid]->mdnum : -1;
            bool const modernVoxel = polymost_spriteIsModernVoxel(tspr);
            bool const legacyVoxel = polymost_spriteIsLegacyVoxel(tspr);
            int const modernVoxelId = modernVoxel ? tiletovox[tspr->picnum] : -1;
            int const legacyVoxelId = legacyVoxel ? tspr->picnum : -1;
            ++reports;
            LOG_F(INFO, "OpenXR MASK model/voxel rejection %u/16: owner=%d pic=%d pal=%d cstat=0x%x clipdist=0x%x sector=%d eye=%u model=%d frame=%d skin=%d type=%d modernVoxel=%d legacyVoxel=%d collectionAlreadyRejected=%d.",
                  reports, spritenum, tspr->picnum, tspr->pal, unsigned(tspr->cstat), unsigned(tspr->clipdist), tspr->sectnum,
                  xrOpaque.eye, mapping.modelid, mapping.framenum, mapping.skinnum, modelType, modernVoxelId, legacyVoxelId,
                  int(collectionAlreadyRejected));
        }
        polymost_xrRejectOpaque(polymost_xrCanCollectVoxel(tspr,false)
            ? (polymost_xrMaskFaultArmed("mask-voxel-cold")
                ? "injected mask-voxel-cold: cold indexed voxel atlas" : "cold indexed voxel atlas")
            : "unsupported model or voxel mask sprite");
        return;
    }
#endif

    globalpicnum = tspr->picnum;
    globalshade = tspr->shade;
    globalpal = tspr->pal;
    globalorientation = tspr->cstat;
    globalclipdist = tspr->clipdist;
    globvis = globalvisibility;

    if (sector[tspr->sectnum].visibility != 0)
        globvis = mulscale4(globvis, (uint8_t)(sector[tspr->sectnum].visibility + 16));

    globvis2 = globalvisibility2;
    if (sector[tspr->sectnum].visibility != 0)
        globvis2 = mulscale4(globvis2, (uint8_t)(sector[tspr->sectnum].visibility + 16));
    polymost_setVisibility(globvis2);

    vec2_t off = { 0, 0 };

    if (!(tsprflags & TSPR_FLAGS_SLAB))  // only non-voxel sprites should do this
    {
        int const flag = usehightile && h_xsize[globalpicnum];
        off = { flag ? h_xoffs[globalpicnum] : picanm[globalpicnum].xofs,
                flag ? h_yoffs[globalpicnum] : picanm[globalpicnum].yofs };
        if ((tspr->cstat & CSTAT_SPRITE_ALIGNMENT) != CSTAT_SPRITE_ALIGNMENT_SLOPE)
        {
            off.x += tspr->xoffset;
            off.y += tspr->yoffset;
        }
    }

    sec = (usectorptr_t)&sector[tspr->sectnum];

    if (polymost_usetileshades() != TS_SHADETABLE || (usehightile && hicfindsubst(globalpicnum, globalpal, hictinting[globalpal].f & HICTINT_ALWAYSUSEART))
        || (usemodels && md_tilehasmodel(globalpicnum, globalpal) >= 0))
        calc_and_apply_fog(fogshade(globalshade, globalpal), sec->visibility, get_floor_fogpal(sec));

    while (!(spriteext[spritenum].flags & SPREXT_NOTMD))
    {
        if (usemodels && tile2model[Ptile2tile(tspr->picnum, tspr->pal)].modelid >= 0 &&
            tile2model[Ptile2tile(tspr->picnum, tspr->pal)].framenum >= 0)
        {
            if (polymost_mddraw(tspr))
            {
                if (editstatus)
                    polymost_mdeditorfunc(tspr);

                return;
            }
            break;  // else, render as flat sprite
        }

        if (polymost_spriteIsModernVoxel(tspr))
        {
            if (polymost_voxdraw(voxmodels[tiletovox[tspr->picnum]], tspr))
            {
                if (editstatus)
                    polymost_voxeditorfunc(voxmodels[tiletovox[tspr->picnum]], tspr);

                return;
            }
            break;  // else, render as flat sprite
        }

        if (polymost_spriteIsLegacyVoxel(tspr))
        {
            polymost_voxdraw(voxmodels[tspr->picnum], tspr);

            if (editstatus)
                polymost_voxeditorfunc(voxmodels[tspr->picnum], tspr);

            return;
        }

        break;
    }

    handle_blend(!!(tspr->cstat & CSTAT_SPRITE_TRANSLUCENT), tspr->blend, !!(tspr->cstat & CSTAT_SPRITE_TRANSLUCENT_INVERT));

    drawpoly_alpha = spriteext[spritenum].alpha;
    drawpoly_blend = tspr->blend;

    int32_t method = DAMETH_MASK | DAMETH_CLAMPED;

    if (tspr->cstat & CSTAT_SPRITE_TRANSLUCENT)
        method = DAMETH_CLAMPED | ((tspr->cstat & CSTAT_SPRITE_TRANSLUCENT_INVERT) ? DAMETH_TRANS2 : DAMETH_TRANS1);

    vec3_t pos = tspr->xyz;

    if (spriteext[spritenum].flags & SPREXT_AWAY1)
    {
        pos.x += (sintable[(tspr->ang + 512) & 2047] >> 13);
        pos.y += (sintable[(tspr->ang) & 2047] >> 13);
    }
    else if (spriteext[spritenum].flags & SPREXT_AWAY2)
    {
        pos.x -= (sintable[(tspr->ang + 512) & 2047] >> 13);
        pos.y -= (sintable[(tspr->ang) & 2047] >> 13);
    }

    vec2_16_t const oldsiz = tilesiz[globalpicnum];
    vec2_t tsiz = { oldsiz.x, oldsiz.y };

    if (usehightile && h_xsize[globalpicnum])
        tsiz = { h_xsize[globalpicnum], h_ysize[globalpicnum] };

    if (tsiz.x <= 0 || tsiz.y <= 0)
        return;

    polymost_updaterotmat();

    vec2f_t const ftsiz = { (float) tsiz.x, (float) tsiz.y };

#ifdef USE_OPENXR
    // Headset: a screen-aligned face sprite turns with each eye's view axis, so its depth slant
    // changes as you look around (it swims in stereo). Draw it as an upright world-space card
    // turned toward the head's centre instead, the same for both eyes (wall-sprite path).
    int16_t const xrSavedAng = tspr->ang;
    bool const xrBillboard = polymost_xrBillboard.active && xrProjection.active
        && (globalorientation & CSTAT_SPRITE_ALIGNMENT) == CSTAT_SPRITE_ALIGNMENT_FACING;
    if (xrBillboard)
    {
        globalorientation = (globalorientation & ~(CSTAT_SPRITE_ALIGNMENT | CSTAT_SPRITE_ONE_SIDED)) | CSTAT_SPRITE_ALIGNMENT_WALL;
        tspr->ang = getangle(polymost_xrBillboard.x - tspr->x, polymost_xrBillboard.y - tspr->y);
    }
#endif

    switch (globalorientation & CSTAT_SPRITE_ALIGNMENT)
    {
        case CSTAT_SPRITE_ALIGNMENT_FACING:  // Face sprite
        {
            // Project 3D to 2D
            if (globalorientation & 4)
                off.x = -off.x;
            // NOTE: yoff not negated not for y flipping, unlike wall and floor
            // aligned sprites.

            vec2f_t s0 = { (float)(tspr->x - globalposx), (float)(tspr->y - globalposy)};
            vec2f_t p0 = { (s0.y * gcosang - s0.x * gsinang) * TSPR_OFFSET_FACTOR, (s0.x * gcosang2 + s0.y * gsinang2) * TSPR_OFFSET_FACTOR };

            if (p0.y <= SCISDIST)
                goto _drawsprite_return;

            float const ryp0 = 1.f / p0.y;
            s0 = { ghalfx * p0.x * ryp0 + ghalfx, (((float)(pos.z - globalposz)) * gyxscale * ryp0 + ghoriz) /** TSPR_OFFSET_FACTOR */};

            float const f = ryp0 * fxdimen * (1.0f / 160.f);

            vec2f_t ff = { ((float)tspr->xrepeat) * f,
                           ((float)tspr->yrepeat) * f * ((float)yxaspect * (1.0f / 65536.f)) };

            if (tsiz.x & 1)
                s0.x += ff.x * 0.5f;
            if (globalorientation & 128 && tsiz.y & 1)
                s0.y += ff.y * 0.5f;

            s0.x -= ff.x * (float) off.x;
            s0.y -= ff.y * (float) off.y;

            ff.x *= ftsiz.x;
            ff.y *= ftsiz.y;

            vec2f_t pxy[4];

            pxy[0].x = pxy[3].x = s0.x - ff.x * 0.5f;
            pxy[1].x = pxy[2].x = s0.x + ff.x * 0.5f;
            if (!(globalorientation & 128))
            {
                pxy[0].y = pxy[1].y = s0.y - ff.y;
                pxy[2].y = pxy[3].y = s0.y;
            }
            else
            {
                pxy[0].y = pxy[1].y = s0.y - ff.y * 0.5f;
                pxy[2].y = pxy[3].y = s0.y + ff.y * 0.5f;
            }

            xtex.d = ytex.d = ytex.u = xtex.v = 0;
            otex.d = ryp0 * gviewxrange;

            if (!(globalorientation & 4))
            {
                xtex.u = ftsiz.x * otex.d / (pxy[1].x - pxy[0].x + .002f);
                otex.u = -xtex.u * (pxy[0].x - .001f);
            }
            else
            {
                xtex.u = ftsiz.x * otex.d / (pxy[0].x - pxy[1].x - .002f);
                otex.u = -xtex.u * (pxy[1].x + .001f);
            }

            if (!(globalorientation & 8))
            {
                ytex.v = ftsiz.y * otex.d / (pxy[3].y - pxy[0].y + .002f);
                otex.v = -ytex.v * (pxy[0].y - .001f);
            }
            else
            {
                ytex.v = ftsiz.y * otex.d / (pxy[0].y - pxy[3].y - .002f);
                otex.v = -ytex.v * (pxy[3].y + .001f);
            }

            // sprite panning
            if (spriteext[spritenum].xpanning)
            {
                ytex.u -= ytex.d * ((float) (spriteext[spritenum].xpanning) * (1.0f / 255.f)) * ftsiz.x;
                otex.u -= otex.d * ((float) (spriteext[spritenum].xpanning) * (1.0f / 255.f)) * ftsiz.x;
                drawpoly_srepeat = 1;
            }

            if (spriteext[spritenum].ypanning)
            {
                ytex.v -= ytex.d * ((float) (spriteext[spritenum].ypanning) * (1.0f / 255.f)) * ftsiz.y;
                otex.v -= otex.d * ((float) (spriteext[spritenum].ypanning) * (1.0f / 255.f)) * ftsiz.y;
                drawpoly_trepeat = 1;
            }

            // Clip sprites to ceilings/floors when no parallaxing and not sloped
            if (!(sector[tspr->sectnum].ceilingstat & 3))
            {
                s0.y = ((float) (sector[tspr->sectnum].ceilingz - globalposz)) * gyxscale * ryp0 + ghoriz;
                if (pxy[0].y < s0.y)
                    pxy[0].y = pxy[1].y = s0.y;
            }

            if (!(sector[tspr->sectnum].floorstat & 3))
            {
                s0.y = ((float) (sector[tspr->sectnum].floorz - globalposz)) * gyxscale * ryp0 + ghoriz;
                if (pxy[2].y > s0.y)
                    pxy[2].y = pxy[3].y = s0.y;
            }

            tilesiz[globalpicnum] = { (int16_t)tsiz.x, (int16_t)tsiz.y };
            pow2xsplit = 0;
#ifdef YAX_ENABLE
            if (yax_globallev == YAX_MAXDRAWS || searchit == 2)
#endif
            if (searchit >= 1)
            {
                psectnum = tspr->sectnum;
                pwallnum = spritenum;
                psearchstat = 3;
                doeditorcheck = 1;
            }
            polymost_drawpoly(pxy, 4, method);
            doeditorcheck = 0;

            drawpoly_srepeat = 0;
            drawpoly_trepeat = 0;
        }
        break;

        case CSTAT_SPRITE_ALIGNMENT_WALL:  // Wall sprite
        {
            // Project 3D to 2D
            if (globalorientation & 4)
                off.x = -off.x;

            if (globalorientation & 8)
                off.y = -off.y;

            vec2f_t extent = { (float)tspr->xrepeat * (float)sintable[(tspr->ang) & 2047] * (1.0f / 65536.f),
                               (float)tspr->xrepeat * (float)sintable[(tspr->ang + 1536) & 2047] * (1.0f / 65536.f) };

            float f = (float)(tsiz.x >> 1) + (float)off.x;

            vec2f_t const vf = { extent.x * f, extent.y * f };

            vec2f_t vec0 = { (float)(pos.x - globalposx) - vf.x,
                             (float)(pos.y - globalposy) - vf.y };

            vec0.x *= TSPR_OFFSET_FACTOR;
            vec0.y *= TSPR_OFFSET_FACTOR;

            int16_t const tsprowner = tspr->owner;
            int16_t wallnum = ((unsigned)tsprowner >= MAXSPRITES) ? -1 : ornament[tsprowner].wall;
            wallspriteinfo_t *ws = ((unsigned)tsprowner >= MAXSPRITES) ? nullptr : &ornament[tsprowner];

            polymost_checkornamentedsprite(tspr, &wallnum, ws);
#ifdef USE_OPENXR
            if (xrBillboard) wallnum = -1;   // a billboard is never a wall ornament
#endif

            // detect if the sprite is either on the wall line or the wall line and sprite intersect
            if (wallnum != -1 && ((ws != nullptr && !ws->invalid) || polymost_testintersection(pos, { (int)vf.x, (int)vf.y }, wallnum)))
            {
                fix16_t const ang16 = (gethiq16angle(wall[wallnum].x - POINT2(wallnum).x,
                                                     wall[wallnum].y - POINT2(wallnum).y) + F16(1536)) & 0x7FFFFFF;

                if (fix16_to_float(fix16_abs(getq16angledelta(fix16_from_int(tspr->ang), ang16))) <= MAXINTERSECTIONANGDIFF)
                {
                    vec2f_t fsin = (ws != nullptr && !ws->invalid)
                                    ? ws->fsin
                                    : vec2f_t { sinf(fix16_to_float(ang16) * BANG2RAD),
                                                sinf(fix16_to_float((ang16 + F16(1536)) & 0x7FFFFFF) * BANG2RAD) };

                    extent = { (float)tspr->xrepeat * fsin.x * (1.f/4.f), (float)tspr->xrepeat * fsin.y * (1.f/4.f) };

                    if (ws != nullptr)
                    {
                        ws->fsin = fsin;
                        ws->invalid = 0;
                    }

                    vec0 = { (float)((pos.x - globalposx) - (extent.x * f)) * TSPR_OFFSET_FACTOR2 - fsin.x,
                             (float)((pos.y - globalposy) - (extent.y * f)) * TSPR_OFFSET_FACTOR2 - fsin.y };
                }
            }

            vec2f_t const vec1 = { extent.x * ftsiz.x + vec0.x,
                                   extent.y * ftsiz.x + vec0.y };

            vec2f_t p0 = { vec0.y * gcosang - vec0.x * gsinang,
                           vec0.x * gcosang2 + vec0.y * gsinang2 };

            vec2f_t p1 = { vec1.y * gcosang - vec1.x * gsinang,
                           vec1.x * gcosang2 + vec1.y * gsinang2 };

            if ((p0.y <= SCISDIST) && (p1.y <= SCISDIST))
                goto _drawsprite_return;

            // Clip to close parallel-screen plane
            vec2f_t const op0 = p0;

            float t0 = 0.f, t1 = 1.f;

            if (p0.y < SCISDIST)
            {
                t0 = (SCISDIST - p0.y) / (p1.y - p0.y);
                p0 = { (p1.x - p0.x) * t0 + p0.x, SCISDIST };
            }

            if (p1.y < SCISDIST)
            {
                t1 = (SCISDIST - op0.y) / (p1.y - op0.y);
                p1 = { (p1.x - op0.x) * t1 + op0.x, SCISDIST };
            }

            f = 1.f / p0.y;
            const float ryp0 = f * gyxscale;
            float sx0 = ghalfx * p0.x * f + ghalfx;

            f = 1.f / p1.y;
            const float ryp1 = f * gyxscale;
            float sx1 = ghalfx * p1.x * f + ghalfx;

            float const foffs = TSPR_DEPTH_OFFSET_WALL((1.f / (1.f + (float)(tspr - tsprite))));
            float const dist  = sepdist(globalposx - tspr->x, globalposy - tspr->y, globalposz - tspr->z);

            //if (sx0 < sx1)
            float depthadjust = r_spritedepth + foffs / dist;
            //
            //else
            //    depthadjust = 1.f - foffs / dist;

            //depthadjust = clamp(depthadjust, 0.999f, 1.001f);

            pos.z -= ((off.y * tspr->yrepeat) << 2);

            if (globalorientation & 128)
            {
                pos.z += ((tsiz.y * tspr->yrepeat) << 1);

                if (tsiz.y & 1)
                    pos.z += (tspr->yrepeat << 1);  // Odd yspans
            }

            xtex.d = (ryp0 - ryp1) * gxyaspect / (sx0 - sx1);
            ytex.d = 0;
            otex.d = ryp0 * gxyaspect - xtex.d * sx0;

            if (globalorientation & 4)
            {
                t0 = 1.f - t0;
                t1 = 1.f - t1;
            }

            // sprite panning
            if (spriteext[spritenum].xpanning)
            {
                float const xpan = ((float)(spriteext[spritenum].xpanning) * (1.0f / 255.f));
                t0 -= xpan;
                t1 -= xpan;
                drawpoly_srepeat = 1;
            }

            xtex.u = (t0 * ryp0 - t1 * ryp1) * gxyaspect * ftsiz.x / (sx0 - sx1);
            ytex.u = 0;
            otex.u = t0 * ryp0 * gxyaspect * ftsiz.x - xtex.u * sx0;

            f = ((float) tspr->yrepeat) * ftsiz.y * 4;

            float sc0 = ((float) (pos.z - globalposz - f)/* * TSPR_OFFSET_FACTOR*/) * ryp0 + ghoriz;
            float sc1 = ((float) (pos.z - globalposz - f)/* * TSPR_OFFSET_FACTOR*/) * ryp1 + ghoriz;
            float sf0 = ((float) (pos.z - globalposz)/* * TSPR_OFFSET_FACTOR*/) * ryp0 + ghoriz;
            float sf1 = ((float) (pos.z - globalposz)/* * TSPR_OFFSET_FACTOR*/) * ryp1 + ghoriz;

            // gvx*sx0 + gvy*sc0 + gvo = 0
            // gvx*sx1 + gvy*sc1 + gvo = 0
            // gvx*sx0 + gvy*sf0 + gvo = tsizy*(gdx*sx0 + gdo)
            f = ftsiz.y * (xtex.d * sx0 + otex.d) / ((sx0 - sx1) * (sc0 - sf0));

            if (!(globalorientation & 8))
            {
                xtex.v = (sc0 - sc1) * f;
                ytex.v = (sx1 - sx0) * f;
                otex.v = -xtex.v * sx0 - ytex.v * sc0;
            }
            else
            {
                xtex.v = (sf1 - sf0) * f;
                ytex.v = (sx0 - sx1) * f;
                otex.v = -xtex.v * sx0 - ytex.v * sf0;
            }

            // sprite panning
            if (spriteext[spritenum].ypanning)
            {
                float const ypan = ((float)(spriteext[spritenum].ypanning) * (1.0f / 255.f)) * ftsiz.y;
                xtex.v -= xtex.d * ypan;
                ytex.v -= ytex.d * ypan;
                otex.v -= otex.d * ypan;
                drawpoly_trepeat = 1;
            }

            xtex.u *= depthadjust;
            xtex.v *= depthadjust;
            xtex.d *= depthadjust;
            ytex.u *= depthadjust;
            ytex.v *= depthadjust;
            ytex.d *= depthadjust;
            otex.u *= depthadjust;
            otex.v *= depthadjust;
            otex.d *= depthadjust;

            // A head-facing card must use the same slope rules as the original
            // face sprite. The sector base Z can be above the entire actor.
            int const skipClip =
#ifdef USE_OPENXR
                xrBillboard ? 3 :
#endif
                1;
            if (!(sector[tspr->sectnum].ceilingstat & skipClip))
            {
                if (sector[tspr->sectnum].ceilingz > pos.z - (float)((tspr->yrepeat * tsiz.y) << 2))
                {
                    sc0 = (float)(sector[tspr->sectnum].ceilingz - globalposz) * ryp0 + ghoriz;
                    sc1 = (float)(sector[tspr->sectnum].ceilingz - globalposz) * ryp1 + ghoriz;
                }
            }
            if (!(sector[tspr->sectnum].floorstat & skipClip))
            {
                if (sector[tspr->sectnum].floorz < pos.z)
                {
                    sf0 = (float)(sector[tspr->sectnum].floorz - globalposz) * ryp0 + ghoriz;
                    sf1 = (float)(sector[tspr->sectnum].floorz - globalposz) * ryp1 + ghoriz;
                }
            }

            if (sx0 > sx1)
            {
                if (globalorientation & 64)
                    goto _drawsprite_return;  // 1-sided sprite

                swapfloat(&sx0, &sx1);
                swapfloat(&sc0, &sc1);
                swapfloat(&sf0, &sf1);
            }

            vec2f_t const pxy[4] = { { sx0, sc0 }, { sx1, sc1 }, { sx1, sf1 }, { sx0, sf0 } };

            tilesiz[globalpicnum] = { (int16_t)tsiz.x, (int16_t)tsiz.y };
            pow2xsplit = 0;
#ifdef YAX_ENABLE
            if (yax_globallev == YAX_MAXDRAWS || searchit == 2)
#endif
            if (searchit >= 1)
            {
                psectnum = tspr->sectnum;
                pwallnum = spritenum;
                psearchstat = 3;
                doeditorcheck = 1;
            }
            polymost_drawpoly(pxy, 4, method);
            doeditorcheck = 0;

            drawpoly_srepeat = 0;
            drawpoly_trepeat = 0;
        }
        break;

        case CSTAT_SPRITE_ALIGNMENT_FLOOR:  // Floor sprite
        case CSTAT_SPRITE_ALIGNMENT_SLOPE:  // Sloped sprite
            if (r_floorspritelift > 0)
            {
                // tsprite is this pass's copy: lift it off the floor plane toward the camera.
                int64_t const dx = tspr->x - globalposx, dy = tspr->y - globalposy;
                int32_t const lift = 1 + int32_t(Bsqrtf(float(dx*dx + dy*dy)) / r_floorspritelift);
                tspr->z += (globalposz < tspr->z) ? -lift : lift;
            }
            globvis2 = globalhisibility2;
            if (sector[tspr->sectnum].visibility != 0)
                globvis2 = mulscale4(globvis2, (uint8_t)(sector[tspr->sectnum].visibility + 16));
            polymost_setVisibility(globvis2);

            if ((globalorientation & 64) != 0
             && (globalposz > tspriteGetZOfSlope(tspr, globalposx, globalposy)) == (!(globalorientation & 8)))
                goto _drawsprite_return;
            else
            {
                int16_t const heinum = tspriteGetSlope(tspr);
                float const fheinum = heinum * (1.f / 4096.f);
                float ratio = 1.f / Bsqrtf(fheinum * fheinum + 1.f);

                if ((globalorientation & 4) > 0)
                    off.x = -off.x;
                if ((globalorientation & 8) > 0)
                    off.y = -off.y;

                vec2f_t const p0 = { (float)(((tsiz.x + 1) >> 1) - off.x) * tspr->xrepeat,
                                     (float)(((tsiz.y + 1) >> 1) - off.y) * tspr->yrepeat * ratio },
                              p1 = { (float)((tsiz.x >> 1) + off.x) * tspr->xrepeat,
                                     (float)((tsiz.y >> 1) + off.y) * tspr->yrepeat * ratio };

                float const c = sintable[(tspr->ang + 512) & 2047] * (1.0f / 65536.f);
                float const s = sintable[tspr->ang & 2047] * (1.0f / 65536.f);

                vec3f_t pxy[6];

                // Project 3D to 2D
                for (bssize_t j = 0; j < 4; j++)
                {
                    vec2f_t s0 = { (float)(tspr->x - globalposx), (float)(tspr->y - globalposy) };

                    if ((j + 0) & 2)
                    {
                        s0.y -= s * p0.y;
                        s0.x -= c * p0.y;
                    }
                    else
                    {
                        s0.y += s * p1.y;
                        s0.x += c * p1.y;
                    }
                    if ((j + 1) & 2)
                    {
                        s0.x -= s * p0.x;
                        s0.y += c * p0.x;
                    }
                    else
                    {
                        s0.x += s * p1.x;
                        s0.y -= c * p1.x;
                    }

                    pxy[j] = { s0.y * gcosang - s0.x * gsinang, s0.x * gcosang2 + s0.y * gsinang2, float(tspriteGetZOfSlopeFloat(tspr, s0.x+globalposx, s0.y+globalposy))};
                }

                if (tspriteGetZOfSlope(tspr, globalposx, globalposy) < globalposz)  // if floor sprite is above you, reverse order of points
                {
                    vec3f_t t = pxy[0];
                    pxy[0] = pxy[1];
                    pxy[1] = t;

                    t = pxy[2];
                    pxy[2] = pxy[3];
                    pxy[3] = t;
                }

                // Clip to SCISDIST plane
                int32_t npoints = 0;
                vec3f_t p2[6];

                for (bssize_t i = 0, j = 1; i < 4; j = ((++i + 1) & 3))
                {
                    if (pxy[i].y >= SCISDIST)
                        p2[npoints++] = pxy[i];

                    if ((pxy[i].y >= SCISDIST) != (pxy[j].y >= SCISDIST))
                    {
                        float const f = (SCISDIST - pxy[i].y) / (pxy[j].y - pxy[i].y);
                        vec3f_t const t = { (pxy[j].x - pxy[i].x) * f + pxy[i].x,
                                            (pxy[j].y - pxy[i].y) * f + pxy[i].y,
                                            (pxy[j].z - pxy[i].z) * f + pxy[i].z };
                        p2[npoints++] = t;
                    }
                }

                if (npoints < 3)
                    goto _drawsprite_return;

                // Project rotated 3D points to screen

                vec2f_t pxy2[6];
                double pfy[6];

                for (bssize_t j = 0; j < npoints; j++)
                {
                    float const ryp0 = 1.f / p2[j].y;
                    float const fs = (float)(p2[j].z - globalposz) * TSPR_OFFSET_FACTOR * gyxscale;
                    pxy2[j] = { ghalfx * p2[j].x * ryp0 + ghalfx, fs * ryp0 + ghoriz };
                    pfy[j] = double(gyxscale * ryp0) + ghoriz;
                }

                // gd? Copied from floor rendering code

                xtex.d = 0;
                ytex.d = gxyaspect;
                if (heinum == 0)
                    ytex.d /= (double)(pos.z - globalposz) * TSPR_OFFSET_FACTOR;
                otex.d = -ghoriz * ytex.d;

                // copied&modified from relative alignment
                vec2f_t const vv = { (float)tspr->x + s * p1.x + c * p1.y, (float)tspr->y + s * p1.y - c * p1.x };
                vec2f_t ff = { -(p0.x + p1.x) * s, (p0.x + p1.x) * c };

                float f = 1.f / Bsqrtf(ff.x * ff.x + ff.y * ff.y);

                ff.x *= f;
                ff.y *= f;

                float const ft[4] = { ((float)(globalposy - vv.y)) * ff.y + ((float)(globalposx - vv.x)) * ff.x,
                                      ((float)(globalposx - vv.x)) * ff.y - ((float)(globalposy - vv.y)) * ff.x,
                                      fsinglobalang * ff.y + fcosglobalang * ff.x,
                                      fsinglobalang * ff.x - fcosglobalang * ff.y };

                f = fviewingrange * -(1.f / (65536.f * 262144.f));
                xtex.u = (float)ft[3] * f;
                xtex.v = (float)ft[2] * f;
                ytex.u = ft[0] * ytex.d;
                ytex.v = ft[1] * ytex.d;
                otex.u = ft[0] * otex.d;
                otex.v = ft[1] * otex.d;
                otex.u += (ft[2] * (1.0f / 262144.f) - xtex.u) * ghalfx;
                otex.v -= (ft[3] * (1.0f / 262144.f) + xtex.v) * ghalfx;

                f = 4.f / (float)tspr->xrepeat;
                xtex.u *= f;
                ytex.u *= f;
                otex.u *= f;

                f = -4.f / (float)tspr->yrepeat;
                xtex.v *= f;
                ytex.v *= f;
                otex.v *= f;

                if (globalorientation & 4)
                {
                    xtex.u = ftsiz.x * xtex.d - xtex.u;
                    ytex.u = ftsiz.x * ytex.d - ytex.u;
                    otex.u = ftsiz.x * otex.d - otex.u;
                }

                // sprite panning
                if (spriteext[spritenum].xpanning)
                {
                    float const f = ((float)(spriteext[spritenum].xpanning) * (1.0f / 255.f)) * ftsiz.x;
                    ytex.u -= ytex.d * f;
                    otex.u -= otex.d * f;
                    drawpoly_srepeat = 1;
                }

                if (spriteext[spritenum].ypanning)
                {
                    float const f = ((float)(spriteext[spritenum].ypanning) * (1.0f / 255.f)) * ftsiz.y * ratio;
                    ytex.v -= ytex.d * f;
                    otex.v -= otex.d * f;
                    drawpoly_trepeat = 1;
                }

                if (heinum != 0)
                {
                    vec3d_t const duv[3] = {
                        { (pxy2[0].x * xtex.d + pfy[0] * ytex.d + otex.d),
                          (pxy2[0].x * xtex.u + pfy[0] * ytex.u + otex.u),
                          (pxy2[0].x * xtex.v + pfy[0] * ytex.v + otex.v)
                        },
                        { (pxy2[1].x * xtex.d + pfy[1] * ytex.d + otex.d),
                          (pxy2[1].x * xtex.u + pfy[1] * ytex.u + otex.u),
                          (pxy2[1].x * xtex.v + pfy[1] * ytex.v + otex.v)
                        },
                        { (pxy2[2].x * xtex.d + pfy[2] * ytex.d + otex.d),
                          (pxy2[2].x * xtex.u + pfy[2] * ytex.u + otex.u),
                          (pxy2[2].x * xtex.v + pfy[2] * ytex.v + otex.v)
                        }
                    };

                    vec3f_t oxyz[2] = { { (float)(pxy2[1].y - pxy2[2].y), (float)(pxy2[2].y - pxy2[0].y), (float)(pxy2[0].y - pxy2[1].y) },
                                        { (float)(pxy2[2].x - pxy2[1].x), (float)(pxy2[0].x - pxy2[2].x), (float)(pxy2[1].x - pxy2[0].x) } };

                    float const r = 1.f / (oxyz[0].x * pxy2[0].x + oxyz[0].y * pxy2[1].x + oxyz[0].z * pxy2[2].x);

                    xtex.d = (oxyz[0].x * duv[0].d + oxyz[0].y * duv[1].d + oxyz[0].z * duv[2].d) * r;
                    xtex.u = (oxyz[0].x * duv[0].u + oxyz[0].y * duv[1].u + oxyz[0].z * duv[2].u) * r;
                    xtex.v = (oxyz[0].x * duv[0].v + oxyz[0].y * duv[1].v + oxyz[0].z * duv[2].v) * r;

                    ytex.d = (oxyz[1].x * duv[0].d + oxyz[1].y * duv[1].d + oxyz[1].z * duv[2].d) * r;
                    ytex.u = (oxyz[1].x * duv[0].u + oxyz[1].y * duv[1].u + oxyz[1].z * duv[2].u) * r;
                    ytex.v = (oxyz[1].x * duv[0].v + oxyz[1].y * duv[1].v + oxyz[1].z * duv[2].v) * r;

                    otex.d = duv[0].d - pxy2[0].x * xtex.d - pxy2[0].y * ytex.d;
                    otex.u = duv[0].u - pxy2[0].x * xtex.u - pxy2[0].y * ytex.u;
                    otex.v = duv[0].v - pxy2[0].x * xtex.v - pxy2[0].y * ytex.v;

                    float const rr = Bsqrtf(fheinum * fheinum + 1.f);
                    xtex.v *= rr; ytex.v *= rr; otex.v *= rr;
                }

                float const foffs = TSPR_DEPTH_OFFSET_FLOOR((1.f / (1.f + (float)(tspr - tsprite))));
                float const dist  = sepdist(globalposx - tspr->x, globalposy - tspr->y, globalposz - tspr->z);

                float depthadjust = r_spritedepth + foffs / dist;

                xtex.u *= depthadjust;
                xtex.v *= depthadjust;
                xtex.d *= depthadjust;
                ytex.u *= depthadjust;
                ytex.v *= depthadjust;
                ytex.d *= depthadjust;
                otex.u *= depthadjust;
                otex.v *= depthadjust;
                otex.d *= depthadjust;

                tilesiz[globalpicnum] = { (int16_t)tsiz.x, (int16_t)tsiz.y };
                pow2xsplit = 0;

#ifdef YAX_ENABLE
                if (yax_globallev == YAX_MAXDRAWS || searchit == 2)
#endif
                if (searchit >= 1)
                {
                    psectnum = tspr->sectnum;
                    pwallnum = spritenum;
                    psearchstat = 3;
                    doeditorcheck = 1;
                }
                polymost_drawpoly(pxy2, npoints, method);
                doeditorcheck = 0;

                drawpoly_srepeat = 0;
                drawpoly_trepeat = 0;
            }

            break;
    }

    if (automapping == 1 && (unsigned)spritenum < MAXSPRITES)
        bitmap_set(show2dsprite, spritenum);

_drawsprite_return:
#ifdef USE_OPENXR
    tspr->ang = xrSavedAng;
#endif
    polymost_identityrotmat();
    tilesiz[globalpicnum] = oldsiz;
}

EDUKE32_STATIC_ASSERT((int)RS_YFLIP == (int)HUDFLAG_FLIPPED);

//sx,sy       center of sprite; screen coords*65536
//z           zoom*65536. > is zoomed in
//a           angle (0 is default)
//dastat&1    1:translucence
//dastat&2    1:auto-scale mode (use 320*200 coordinates)
//dastat&4    1:y-flip
//dastat&8    1:don't clip to startumost/startdmost
//dastat&16   1:force point passed to be top-left corner, 0:Editart center
//dastat&32   1:reverse translucence
//dastat&64   1:non-masked, 0:masked
//dastat&128  1:draw all pages (permanent)
//cx1,...     clip window (actual screen coords)

void polymost_dorotatespritemodel(int32_t sx, int32_t sy, int32_t z, int16_t a, picnum16_t picnum,
    int8_t dashade, char dapalnum, int32_t dastat, uint8_t daalpha, uint8_t dablend, int32_t uniqid)
{
    float d, cosang, sinang, cosang2, sinang2;
    float m[4][4];

    const picnum32_t tilenum = Ptile2tile(picnum, dapalnum);

    if (tile2model[tilenum].modelid == -1 || tile2model[tilenum].framenum == -1)
        return;

    vec3f_t vec1;

    tspritetype tspr{};

    hudtyp const * const hud = tile2model[tilenum].hudmem[(dastat&4)>>2];

    if (!hud || hud->flags & HUDFLAG_HIDE)
        return;

    buildgl_outputDebugMessage(3, "polymost_dorotatespritemodel(sx:%d, sy:%d, z:%d, a:%hd, picnum:%hd, dashade:%hhd, dapalnum:%hhu, dastat:%d, daalpha:%hhu, dablend:%hhu, uniqid:%d)",
                                  sx, sy, z, a, picnum, dashade, dapalnum, dastat, daalpha, dablend, uniqid);

    float const ogchang = gchang; gchang = 1.f;
    float const ogshang = gshang; gshang = 0.f; d = (float) z*(1.0f/(65536.f*16384.f));
    float const ogctang = gctang; gctang = (float) sintable[(a+512)&2047]*d;
    float const ogstang = gstang; gstang = (float) sintable[a&2047]*d;
    int const ogshade  = globalshade;  globalshade  = dashade;
    int const ogpal    = globalpal;    globalpal    = (int32_t) ((uint8_t) dapalnum);
    double const ogxyaspect = gxyaspect; gxyaspect = 1.f;
    int const oldviewingrange = viewingrange; viewingrange = 65536;
    float const oldfviewingrange = fviewingrange; fviewingrange = 65536.f;
    float const ogvrcorrection = gvrcorrection; gvrcorrection = 1.f;

    vec1 = hud->add;

#ifdef POLYMER
    if (pr_overridehud) {
        vec1.x = pr_hudxadd;
        vec1.y = pr_hudyadd;
        vec1.z = pr_hudzadd;
    }
#endif
    if (!(hud->flags & HUDFLAG_NOBOB))
    {
        vec2f_t f = { (float)sx * (1.f / 65536.f), (float)sy * (1.f / 65536.f) };

        if (dastat & RS_TOPLEFT)
        {
            vec2_16_t siz = tilesiz[picnum];
            vec2_16_t off = { (int16_t)((siz.x >> 1) + picanm[picnum].xofs), (int16_t)((siz.y >> 1) + picanm[picnum].yofs) };

            d = (float)z * (1.0f / (65536.f * 16384.f));
            cosang2 = cosang = (float)sintable[(a + 512) & 2047] * d;
            sinang2 = sinang = (float)sintable[a & 2047] * d;

            if ((dastat & RS_AUTO) || (!(dastat & RS_NOCLIP)))  // Don't aspect unscaled perms
            {
                d = (float)xyaspect * (1.0f / 65536.f);
                cosang2 *= d;
                sinang2 *= d;
            }

            vec2f_t const foff = { (float)off.x, (float)off.y };
            f.x += -foff.x * cosang2 + foff.y * sinang2;
            f.y += -foff.x * sinang  - foff.y * cosang;
        }

        if (!(dastat & RS_AUTO))
        {
            vec1.x += f.x / ((float)(xdim << 15)) - 1.f;  //-1: left of screen, +1: right of screen
            vec1.y += f.y / ((float)(ydim << 15)) - 1.f;  //-1: top of screen, +1: bottom of screen
        }
        else
        {
            vec1.x += f.x * (1.0f / 160.f) - 1.f;  //-1: left of screen, +1: right of screen
            vec1.y += f.y * (1.0f / 100.f) - 1.f;  //-1: top of screen, +1: bottom of screen
        }
    }
    tspr.ang = hud->angadd+globalang;

#ifdef POLYMER
    if (pr_overridehud) {
        tspr.ang = pr_hudangadd + globalang;
    }
#endif

    if (dastat & RS_YFLIP) { vec1.x = -vec1.x; vec1.y = -vec1.y; }

    // In Polymost, we don't care if the model is very big
#ifdef POLYMER
    if (videoGetRenderMode() == REND_POLYMER)
    {
        vec3f_t const vec2 = { fglobalposx + (gcosang * vec1.z - gsinang * vec1.x) * 2560.f,
                               fglobalposy + (gsinang * vec1.z + gcosang * vec1.x) * 2560.f,
                               fglobalposz + (vec1.y * (2560.f * 0.8f)) };
        // XXX.....
        *(vec3f_t *)&tspr.xyz = vec2;
        tspr.xrepeat = tspr.yrepeat = 5;
    }
    else
#endif
    {
        tspr.xrepeat = tspr.yrepeat = 32;

        tspr.x = globalposx + Blrintf((gcosang*vec1.z - gsinang*vec1.x)*16384.f);
        tspr.y = globalposy + Blrintf((gsinang*vec1.z + gcosang*vec1.x)*16384.f);
        tspr.z = globalposz + Blrintf(vec1.y * (16384.f * 0.8f));
    }

    tspr.picnum = picnum;
    tspr.shade = dashade;
    tspr.pal = dapalnum;
    tspr.owner = uniqid+MAXSPRITES;
    // 1 -> 1
    // 32 -> 32*16 = 512
    // 4 -> 8
    tspr.cstat = globalorientation = (dastat&RS_TRANS1) | ((dastat&RS_TRANS2)<<4) | ((dastat&RS_YFLIP)<<1);

    if ((dastat&(RS_AUTO|RS_NOCLIP)) == RS_AUTO)
        buildgl_setViewport(windowxy1.x, ydim-(windowxy2.y+1), windowxy2.x-windowxy1.x+1, windowxy2.y-windowxy1.y+1);
    else
        buildgl_setViewport(0, 0, xdim, ydim);

    if (videoGetRenderMode() < REND_POLYMER)
    {
        glMatrixMode(GL_PROJECTION);
        Bmemset(m, 0, sizeof(m));

        if ((dastat&(RS_AUTO|RS_NOCLIP)) == RS_AUTO)
        {
            float f = 1.f;
            int32_t fov = hud->fov;
#ifdef POLYMER
            if (pr_overridehud)
                fov = pr_hudfov;
#endif
            if (fov != -1)
                f = 1.f/tanf(((float)fov * 2.56f) * ((.5f * fPI) * (1.0f/2048.f)));

            m[0][0] = f*fydimen; m[0][2] = 1.f;
            m[1][1] = f*fxdimen; m[1][2] = 1.f;
            m[2][2] = 1.f; m[2][3] = fydimen;
            m[3][2] =-1.f;
        }
        else
        {
            m[0][0] = m[2][3] = 1.f;
            m[1][1] = fxdim/fydim;
            m[2][2] = 1.0001f;
            m[3][2] = 1-m[2][2];
        }

        glLoadMatrixf(&m[0][0]);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
    }

    if (hud->flags & HUDFLAG_NODEPTH)
        buildgl_setDisabled(GL_DEPTH_TEST);
    else
    {
        static int32_t onumframes = 0;

        buildgl_setEnabled(GL_DEPTH_TEST);

        if (onumframes != numframes)
        {
            onumframes = numframes;
            glClear(GL_DEPTH_BUFFER_BIT);
        }
    }

    spriteext[tspr.owner].alpha = daalpha * (1.0f / 255.0f);
    tspr.blend = dablend;

    polymost_setFogEnabled(false);

    tspriteptr[maxspritesonscreen] = &tspr;

    if (videoGetRenderMode() == REND_POLYMOST)
        polymost_mddraw(&tspr);
# ifdef POLYMER
    else
    {
        int32_t fov;


        buildgl_setEnabled(GL_ALPHA_TEST);
        buildgl_setEnabled(GL_BLEND);

        spriteext[tspr.owner].mdroll = a;
        spriteext[tspr.owner].mdpivot_offset.z = z;

        fov = hud->fov;

        if (fov == -1)
            fov = pr_fov;

        if (pr_overridehud)
            fov = pr_hudfov;

        polymer_setaspect(fov);

        polymer_drawsprite(maxspritesonscreen);

        polymer_setaspect(pr_fov);

        spriteext[tspr.owner].mdpivot_offset.z = 0;
        spriteext[tspr.owner].mdroll = 0;

        buildgl_setDisabled(GL_ALPHA_TEST);
        buildgl_setDisabled(GL_BLEND);
    }
# endif

    tspriteptr[maxspritesonscreen] = nullptr;

    if (!nofog) polymost_setFogEnabled(true);

    gvrcorrection = ogvrcorrection;
    viewingrange = oldviewingrange;
    fviewingrange = oldfviewingrange;
    gxyaspect = ogxyaspect;
    globalshade  = ogshade;
    globalpal    = ogpal;
    gchang = ogchang;
    gshang = ogshang;
    gctang = ogctang;
    gstang = ogstang;
}

#ifdef USE_OPENXR
bool (*polymost_xrWeaponTileConsumer)(int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t)=nullptr;
polymost_xrbillboard_t polymost_xrBillboard;
void (*polymost_xrSpriteBounds)(float,float,float,float)=nullptr;
bool polymost_xrBoundsOnly;
bool polymost_xrSpriteBoundsOpaque;
// Opaque ART pixel rectangle of a tile (u0, v0, u1, v1, exclusive ends; all -1 when unknown / none), cached per tile.
static bool polymost_xrOpaqueRect(int32_t picnum, int16_t rect[4])
{
    static int16_t (*cache)[4] = nullptr;
    if (!cache)
    {
        cache = (int16_t (*)[4])Xmalloc(sizeof(int16_t[4]) * MAXTILES);
        for (int i = 0; i < MAXTILES; i++) cache[i][0] = -2;
    }
    if ((unsigned)picnum >= MAXTILES) return false;
    if (cache[picnum][0] == -2)
    {
        cache[picnum][0] = cache[picnum][1] = cache[picnum][2] = cache[picnum][3] = -1;
        vec2_16_t const siz = tilesiz[picnum];
        if (siz.x > 0 && siz.y > 0 && tileLoad(picnum) && waloff[picnum])
        {
            auto const *const pixels = (uint8_t const *)waloff[picnum];   // column-major, 255 transparent
            int u0 = siz.x, v0 = siz.y, u1 = -1, v1 = -1;
            for (int u = 0; u < siz.x; u++)
                for (int v = 0; v < siz.y; v++)
                    if (pixels[u * siz.y + v] != 255)
                    {
                        u0 = min(u0, u); u1 = max(u1, u); v0 = min(v0, v); v1 = max(v1, v);
                    }
            if (u1 >= 0)
            {
                cache[picnum][0] = u0; cache[picnum][1] = v0; cache[picnum][2] = u1 + 1; cache[picnum][3] = v1 + 1;
            }
        }
    }
    if (cache[picnum][0] < 0) return false;
    memcpy(rect, cache[picnum], sizeof(int16_t[4]));
    return true;
}
bool (*polymost_xrRotateSpriteFilter)(int32_t,int32_t,int32_t,int16_t,int32_t,int8_t,char,int32_t,uint8_t,uint8_t,
                                      int32_t,int32_t,int32_t,int32_t,int32_t)=nullptr;
#endif

void polymost_dorotatesprite(int32_t sx, int32_t sy, int32_t z, int16_t a, picnum16_t picnum,
                             int8_t dashade, char dapalnum, int32_t dastat, uint8_t daalpha, uint8_t dablend,
                             int32_t cx1, int32_t cy1, int32_t cx2, int32_t cy2, int32_t uniqid)
{
#ifdef USE_OPENXR
    ++polymost_xr2DDraws;
#endif
#ifdef USE_OPENXR
    // A game profile's `crosshair` tiles are held back here and replayed in the VR crosshair segment.
    if (polymost_xrRotateSpriteFilter
        && polymost_xrRotateSpriteFilter(sx,sy,z,a,picnum,dashade,dapalnum,dastat,daalpha,dablend,cx1,cy1,cx2,cy2,uniqid)) return;
    if (polymost_xrWeaponTileConsumer
        && polymost_xrWeaponTileConsumer(picnum,uniqid,dashade,uint8_t(dapalnum),dastat,a,daalpha,dablend)) return;
#endif
    if (usemodels && tile2model[picnum].hudmem[(dastat&4)>>2])
    {
#ifdef USE_OPENXR
        if (polymost_xrBoundsOnly) return;
        if (sdlayer_xr_overlayTargetBound()) sdlayer_xr_cancelMenuPresentation();
#endif
        polymost_dorotatespritemodel(sx, sy, z, a, picnum, dashade, dapalnum, dastat, daalpha, dablend, uniqid);
        return;
    }

    buildgl_outputDebugMessage(3, "polymost_dorotatesprite(sx:%d, sy:%d, z:%d, a:%hd, picnum:%hd, dashade:%hhd, dapalnum:%hhu, dastat:%d, daalpha:%hhu, dablend:%hhu, cx1:%d, cy1:%d, cx2:%d, cy2:%d, uniqid:%d)",
                                  sx, sy, z, a, picnum, dashade, dapalnum, dastat, daalpha, dablend, cx1, cy1, cx2, cy2, uniqid);

    buildgl_setViewport(0,0,xdim,ydim);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();

    globvis = 0;
    globvis2 = 0;
    polymost_setClamp(1+2);
    polymost_setVisibility(globvis2);

    picnum16_t const ogpicnum = globalpicnum;
    globalpicnum = picnum;
    int32_t const  ogshade = globalshade;
    globalshade = dashade;
    int32_t const  ogclipdist = globalclipdist;
    globalclipdist = 0;
    int32_t const  ogpal = globalpal;
    globalpal = (int32_t)((uint8_t)dapalnum);
    float const  oghalfx = ghalfx;
    ghalfx = fxdim * .5f;
    float const  oghalfy = ghalfy;
    ghalfy = fydim * .5f;
    float const  ogrhalfxdown10 = grhalfxdown10;
    grhalfxdown10 = 1.f / (ghalfx * 1024.f);
    float const  ogrhalfxdown10x = grhalfxdown10x;
    grhalfxdown10x = grhalfxdown10;
    float const  oghoriz = ghoriz;
    ghoriz = fydim * .5f;
    int32_t const  ofoffset = frameoffset;
    frameoffset = frameplace;
    float const  ogchang = gchang;
    gchang = 1.f;
    float const  ogshang = gshang;
    gshang = 0.f;
    float const  ogctang = gctang;
    gctang = 1.f;
    float const  ogstang = gstang;
    gstang = 0.f;
    float const  ogvrcorrection = gvrcorrection;
    gvrcorrection = 1.f;

    polymost_updaterotmat();

    float m[4][4];

    Bmemset(m,0,sizeof(m));
    m[0][0] = m[2][3] = 1.0f;
    m[1][1] = fxdim / fydim;
    m[2][2] = 1.0001f;
    m[3][2] = 1 - m[2][2];

    glLoadMatrixf(&m[0][0]);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    buildgl_setDisabled(GL_DEPTH_TEST);

#if defined(POLYMER)
# ifdef USE_GLEXT
    const int32_t olddetailmapping = r_detailmapping, oldglowmapping = r_glowmapping;
# endif
    const int32_t oldnormalmapping = pr_normalmapping;
#endif

    int32_t method = DAMETH_CLAMPED; //Use OpenGL clamping - dorotatesprite never repeats

    if (!(dastat & RS_NOMASK))
    {
        buildgl_setEnabled(GL_ALPHA_TEST);
        buildgl_setEnabled(GL_BLEND);

        if (dastat & RS_TRANS1)
            method |= (dastat & RS_TRANS2) ? DAMETH_TRANS2 : DAMETH_TRANS1;
        else
            method |= DAMETH_MASK;
    }
    else
    {
        buildgl_setDisabled(GL_ALPHA_TEST);
        buildgl_setDisabled(GL_BLEND);
    }

    handle_blend(!!(dastat & RS_TRANS1), dablend, !!(dastat & RS_TRANS2));

#ifdef POLYMER
    if (videoGetRenderMode() == REND_POLYMER)
    {
        pr_normalmapping = 0;
        polymer_inb4rotatesprite(picnum, dapalnum, dashade, method);
# ifdef USE_GLEXT
        r_detailmapping = 0;
        r_glowmapping = 0;
# endif
    }
#endif

    drawpoly_alpha = daalpha * (1.0f / 255.0f);
    drawpoly_blend = dablend;

    vec2_16_t const siz = tilesiz[globalpicnum];
    vec2_16_t ofs = { 0, 0 };

    if (!(dastat & RS_TOPLEFT))
    {
        ofs = { int16_t(picanm[globalpicnum].xofs + (siz.x>>1)),
                int16_t(picanm[globalpicnum].yofs + (siz.y>>1)) };
    }

    if (dastat & RS_YFLIP)
        ofs.y = siz.y - ofs.y;

    int32_t ourxyaspect, ouryxaspect;
    dorotspr_handle_bit2(&sx, &sy, &z, dastat, cx1 + cx2, cy1 + cy2, &ouryxaspect, &ourxyaspect);

    int32_t cosang = mulscale14(sintable[(a + 512) & 2047], z);
    int32_t cosang2 = cosang;
    int32_t sinang = mulscale14(sintable[a & 2047], z);
    int32_t sinang2 = sinang;

    if ((dastat & RS_AUTO) || (!(dastat & RS_NOCLIP)))  // Don't aspect unscaled perms
    {
        cosang2 = mulscale16(cosang2,ourxyaspect);
        sinang2 = mulscale16(sinang2,ourxyaspect);
    }

    int32_t const cx = sx - ofs.x * cosang2 + ofs.y * sinang2;
    int32_t const cy = sy - ofs.x * sinang  - ofs.y * cosang;

    vec2_t pxy[8] = { { cx, cy },
                      { cx + siz.x * cosang2, cy + siz.x * sinang },
                      { 0, 0 },
                      { cx - siz.y * sinang2, cy + siz.y * cosang } };

    pxy[2]= { pxy[1].x + pxy[3].x - pxy[0].x,
              pxy[1].y + pxy[3].y - pxy[0].y };

    vec2_t const gxy = pxy[0];

    //Clippoly4

    int32_t n = 4, nn = 0, nz = 0;
    int32_t px2[8], py2[8];

    cx2++;
    cy2++;

    cx1 <<= 16;
    cy1 <<= 16;
    cx2 <<= 16;
    cy2 <<= 16;

    do
    {
        int32_t zz = nz+1; if (zz == n) zz = 0;
        int32_t const x1 = pxy[nz].x, x2 = pxy[zz].x-x1;
        if ((cx1 <= x1) && (x1 <= cx2)) { px2[nn] = x1; py2[nn] = pxy[nz].y; nn++; }
        int32_t fx = (x2 <= 0 ? cx2 : cx1), t = fx-x1;
        if ((t < x2) != (t < 0)) { px2[nn] = fx; py2[nn] = scale(pxy[zz].y-pxy[nz].y,t,x2) + pxy[nz].y; nn++; }
        fx = (x2 <= 0 ? cx1 : cx2); t = fx-x1;
        if ((t < x2) != (t < 0)) { px2[nn] = fx; py2[nn] = scale(pxy[zz].y-pxy[nz].y,t,x2) + pxy[nz].y; nn++; }
        nz = zz;
    }
    while (nz);

    n = 0;

    if (nn >= 3)
    {
        nz = 0;
        do
        {
            int32_t zz = nz+1; if (zz == nn) zz = 0;
            int32_t const y1 = py2[nz], y2 = py2[zz]-y1;
            if ((cy1 <= y1) && (y1 <= cy2)) { pxy[n].y = y1; pxy[n].x = px2[nz]; n++; }
            int32_t fy = (y2 <= 0 ? cy2 : cy1), t = fy - y1;
            if ((t < y2) != (t < 0)) { pxy[n].y = fy; pxy[n].x = scale(px2[zz]-px2[nz],t,y2) + px2[nz]; n++; }
            fy = (y2 <= 0 ? cy1 : cy2); t = fy - y1;
            if ((t < y2) != (t < 0)) { pxy[n].y = fy; pxy[n].x = scale(px2[zz]-px2[nz],t,y2) + px2[nz]; n++; }
            nz = zz;
        }
        while (nz);
    }

#ifdef USE_OPENXR
    if (n >= 3 && polymost_xrSpriteBounds)
    {
        float x0=FLT_MAX, y0=FLT_MAX, x1=-FLT_MAX, y1=-FLT_MAX;
        for (int v=0; v<n; v++)
        {
            float const x=pxy[v].x*(1.f/65536.f), y=pxy[v].y*(1.f/65536.f);
            x0=min(x0,x); y0=min(y0,y); x1=max(x1,x); y1=max(y1,y);
        }
        int16_t opaque[4];
        bool empty=false;
        if (polymost_xrSpriteBoundsOpaque && !polymost_xrBoundsOnly && polymost_xrOpaqueRect(globalpicnum, opaque))
        {
            // The opaque part's corners (tile pixel u, v -> screen as the quad above; a y-flipped tile's v runs from
            // the bottom), intersected with the clipped quad's rectangle.
            float ox0=FLT_MAX, oy0=FLT_MAX, ox1=-FLT_MAX, oy1=-FLT_MAX;
            for (int corner=0; corner<4; corner++)
            {
                float const u=opaque[(corner&1) ? 2 : 0];
                float v=opaque[(corner&2) ? 3 : 1];
                if (dastat & RS_YFLIP) v=siz.y-v;
                float const x=(cx+u*cosang2-v*sinang2)*(1.f/65536.f), y=(cy+u*sinang+v*cosang)*(1.f/65536.f);
                ox0=min(ox0,x); oy0=min(oy0,y); ox1=max(ox1,x); oy1=max(oy1,y);
            }
            x0=max(x0,ox0); y0=max(y0,oy0); x1=min(x1,ox1); y1=min(y1,oy1);
            empty=!(x1>x0 && y1>y0);
        }
        if (!empty)
            polymost_xrSpriteBounds(x0,y0,x1,y1);
    }
    // Measuring only (VR akimbo cards: where a HUD sprite lands, before it is drawn into its hand's card).
    if (polymost_xrBoundsOnly) n = 0;
#endif
    if (n >= 3)
    {
        int32_t i = divscale32(1,z);
        int32_t xv = mulscale14(sintable[a&2047],i);
        int32_t yv = mulscale14(sintable[(a+512)&2047],i);
        int32_t xv2, yv2;
        if ((dastat&RS_AUTO) || (dastat&RS_NOCLIP)==0) //Don't aspect unscaled perms
        {
            yv2 = mulscale16(-xv,ouryxaspect);
            xv2 = mulscale16(yv,ouryxaspect);
        }
        else
        {
            yv2 = -xv;
            xv2 = yv;
        }

        int32_t lx = pxy[0].x;
        for (int v=n-1; v>0; v--)
            if (pxy[v].x < lx) lx = pxy[v].x;

        vec2_t oxy = { (lx>>16), 0 };
        int32_t x = (oxy.x<<16)-1-gxy.x;
        int32_t y = (oxy.y<<16)+65535-gxy.y;
        int32_t bx = dmulscale16(x,xv2,y,xv);
        int32_t by = dmulscale16(x,yv2,y,yv);

        if (dastat & RS_YFLIP)
        {
            yv = -yv;
            yv2 = -yv2;
            by = (siz.y<<16)-1-by;
        }

        vec2f_t fpxy[8];
        for (int v=0; v<n; v++)
            fpxy[v] = { float((pxy[v].x+8192)>>16), float((pxy[v].y+8192)>>16) };

        xtex.d = 0; ytex.d = 0; otex.d = 1.0;
        otex.u = (bx-(oxy.x-1+0.7)*xv2-(oxy.y+0.7)*xv)*(1.0/65536.0);
        xtex.u = xv2*(1.0/65536.0);
        ytex.u = xv*(1.0/65536.0);
        otex.v = (by-(oxy.x-1+0.7)*yv2-(oxy.y+0.7)*yv)*(1.0/65536.0);
        xtex.v = yv2*(1.0/65536.0);
        ytex.v = yv*(1.0/65536.0);

        polymost_setFogEnabled(false);
        pow2xsplit = 0; polymost_drawpoly(fpxy,n,method);
        if (!nofog) polymost_setFogEnabled(true);
    }

    buildgl_setDisabled(GL_ALPHA_TEST);
    buildgl_setDisabled(GL_BLEND);
    polymost_setClamp(0);

#ifdef POLYMER
    if (videoGetRenderMode() == REND_POLYMER)
    {
# ifdef USE_GLEXT
        r_detailmapping = olddetailmapping;
        r_glowmapping = oldglowmapping;
# endif
        polymer_postrotatesprite();
        pr_normalmapping = oldnormalmapping;
    }
#endif
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    globalpicnum = ogpicnum;
    globalshade  = ogshade;
    globalpal    = ogpal;
    globalclipdist = ogclipdist;
    ghalfx       = oghalfx;
    ghalfy       = oghalfy;
    grhalfxdown10 = ogrhalfxdown10;
    grhalfxdown10x = ogrhalfxdown10x;
    ghoriz       = oghoriz;
    frameoffset  = ofoffset;
    gchang = ogchang;
    gshang = ogshang;
    gctang = ogctang;
    gstang = ogstang;
    gvrcorrection = ogvrcorrection;

    polymost_identityrotmat();
}

static float trapextx[2];
static void drawtrap(float x0, float x1, float y0, float x2, float x3, float y1)
{
    if (y0 == y1) return;

    float px[4], py[4];
    int32_t n = 3;

    px[0] = x0; py[0] = y0;  py[2] = y1;
    if (x0 == x1) { px[1] = x3; py[1] = y1; px[2] = x2; }
    else if (x2 == x3) { px[1] = x1; py[1] = y0; px[2] = x3; }
    else               { px[1] = x1; py[1] = y0; px[2] = x3; px[3] = x2; py[3] = y1; n = 4; }

    glBegin(GL_TRIANGLE_FAN);
    for (bssize_t i=0; i<n; i++)
    {
        px[i] = min(max(px[i],trapextx[0]),trapextx[1]);
        glTexCoord2f(px[i]*xtex.u + py[i]*ytex.u + otex.u,
                      px[i]*xtex.v + py[i]*ytex.v + otex.v);
        glVertex2f(px[i],py[i]);
    }
    glEnd();
}

static void tessectrap(const float *px, const float *py, const int32_t *point2, int32_t numpoints)
{
    float x0, x1, m0, m1;
    int32_t i, j, k, z, i0, i1, i2, i3, npoints, gap, numrst;

    static int32_t allocpoints = 0, *slist = 0, *npoint2 = 0;
    typedef struct { float x, y, xi; int32_t i; } raster;
    static raster *rst = 0;
    if (numpoints+16 > allocpoints) //16 for safety
    {
        allocpoints = numpoints+16;
        rst = (raster *)Xrealloc(rst,allocpoints*sizeof(raster));
        slist = (int32_t *)Xrealloc(slist,allocpoints*sizeof(int32_t));
        npoint2 = (int32_t *)Xrealloc(npoint2,allocpoints*sizeof(int32_t));
    }

    //Remove unnecessary collinear points:
    for (i=0; i<numpoints; i++) npoint2[i] = point2[i];
    npoints = numpoints; z = 0;
    for (i=0; i<numpoints; i++)
    {
        j = npoint2[i]; if ((i < numpoints-1) && (point2[i] < i)) z = 3;
        if (j < 0) continue;
        k = npoint2[j];
        m0 = (px[j]-px[i])*(py[k]-py[j]);
        m1 = (py[j]-py[i])*(px[k]-px[j]);
        if (m0 < m1) { z |= 1; continue; }
        if (m0 > m1) { z |= 2; continue; }
        npoint2[i] = k; npoint2[j] = -1; npoints--; i--; //collinear
    }
    if (!z) return;
    trapextx[0] = trapextx[1] = px[0];
    for (i=j=0; i<numpoints; i++)
    {
        if (npoint2[i] < 0) continue;
        if (px[i] < trapextx[0]) trapextx[0] = px[i];
        if (px[i] > trapextx[1]) trapextx[1] = px[i];
        slist[j++] = i;
    }
    if (z != 3) //Simple polygon... early out
    {
        glBegin(GL_TRIANGLE_FAN);
        for (i=0; i<npoints; i++)
        {
            j = slist[i];
            glTexCoord2f(px[j]*xtex.u + py[j]*ytex.u + otex.u,
                          px[j]*xtex.v + py[j]*ytex.v + otex.v);
            glVertex2f(px[j],py[j]);
        }
        glEnd();
        return;
    }

    //Sort points by y's
    for (gap=(npoints>>1); gap; gap>>=1)
        for (i=0; i<npoints-gap; i++)
            for (j=i; j>=0; j-=gap)
            {
                if (py[npoint2[slist[j]]] <= py[npoint2[slist[j+gap]]]) break;
                k = slist[j]; slist[j] = slist[j+gap]; slist[j+gap] = k;
            }

    numrst = 0;
    for (z=0; z<npoints; z++)
    {
        i0 = slist[z]; i1 = npoint2[i0]; if (py[i0] == py[i1]) continue;
        i2 = i1; i3 = npoint2[i1];
        if (py[i1] == py[i3]) { i2 = i3; i3 = npoint2[i3]; }

        //i0        i3
        //  \      /
        //   i1--i2
        //  /      \ ~
        //i0        i3

        if ((py[i1] < py[i0]) && (py[i2] < py[i3])) //Insert raster
        {
            for (i=numrst; i>0; i--)
            {
                if (rst[i-1].xi*(py[i1]-rst[i-1].y) + rst[i-1].x < px[i1]) break;
                rst[i+1] = rst[i-1];
            }
            numrst += 2;

            if (i&1) //split inside area
            {
                j = i-1;

                x0 = (py[i1] - rst[j  ].y)*rst[j  ].xi + rst[j  ].x;
                x1 = (py[i1] - rst[j+1].y)*rst[j+1].xi + rst[j+1].x;
                drawtrap(rst[j].x,rst[j+1].x,rst[j].y,x0,x1,py[i1]);
                rst[j  ].x = x0; rst[j  ].y = py[i1];
                rst[j+3].x = x1; rst[j+3].y = py[i1];
            }

            m0 = (px[i0]-px[i1]) / (py[i0]-py[i1]);
            m1 = (px[i3]-px[i2]) / (py[i3]-py[i2]);
            j = ((px[i1] > px[i2]) || ((i1 == i2) && (m0 >= m1))) + i;
            k = (i<<1)+1 - j;
            rst[j].i = i0; rst[j].xi = m0; rst[j].x = px[i1]; rst[j].y = py[i1];
            rst[k].i = i3; rst[k].xi = m1; rst[k].x = px[i2]; rst[k].y = py[i2];
        }
        else
        {
            //NOTE:don't count backwards!
            if (i1 == i2) { for (i=0; i<numrst; i++) if (rst[i].i == i1) break; }
            else { for (i=0; i<numrst; i++) if ((rst[i].i == i1) || (rst[i].i == i2)) break; }
            j = i&~1;

            if ((py[i1] > py[i0]) && (py[i2] > py[i3])) //Delete raster
            {
                for (; j<=i+1; j+=2)
                {
                    x0 = (py[i1] - rst[j  ].y)*rst[j  ].xi + rst[j  ].x;
                    if ((i == j) && (i1 == i2)) x1 = x0; else x1 = (py[i1] - rst[j+1].y)*rst[j+1].xi + rst[j+1].x;
                    drawtrap(rst[j].x,rst[j+1].x,rst[j].y,x0,x1,py[i1]);
                    rst[j  ].x = x0; rst[j  ].y = py[i1];
                    rst[j+1].x = x1; rst[j+1].y = py[i1];
                }
                numrst -= 2; for (; i<numrst; i++) rst[i] = rst[i+2];
            }
            else
            {
                x0 = (py[i1] - rst[j  ].y)*rst[j  ].xi + rst[j  ].x;
                x1 = (py[i1] - rst[j+1].y)*rst[j+1].xi + rst[j+1].x;
                drawtrap(rst[j].x,rst[j+1].x,rst[j].y,x0,x1,py[i1]);
                rst[j  ].x = x0; rst[j  ].y = py[i1];
                rst[j+1].x = x1; rst[j+1].y = py[i1];

                if (py[i0] < py[i3]) { rst[i].x = px[i2]; rst[i].y = py[i2]; rst[i].i = i3; }
                else { rst[i].x = px[i1]; rst[i].y = py[i1]; rst[i].i = i0; }
                rst[i].xi = (px[rst[i].i] - rst[i].x) / (py[rst[i].i] - py[i1]);
            }
        }
    }
}

void polymost_fillpolygon(int32_t npoints)
{
#ifdef USE_OPENXR
    ++polymost_xr2DDraws;
#endif
    buildgl_outputDebugMessage(3, "polymost_fillpolygon(npoints:%d)", npoints);

    globvis2 = 0;
    polymost_setVisibility(globvis2);

    globalx1 = mulscale16(globalx1,xyaspect);
    globaly2 = mulscale16(globaly2,xyaspect);
    xtex.u = ((float)asm1) * (1.f / 4294967296.f);
    xtex.v = ((float)asm2) * (1.f / 4294967296.f);
    ytex.u = ((float)globalx1) * (1.f / 4294967296.f);
    ytex.v = ((float)globaly2) * (-1.f / 4294967296.f);
    otex.u = (fxdim * xtex.u + fydim * ytex.u) * -0.5f + fglobalposx * (1.f / 4294967296.f);
    otex.v = (fxdim * xtex.v + fydim * ytex.v) * -0.5f - fglobalposy * (1.f / 4294967296.f);

    //Convert int32_t to float (in-place)
    for (bssize_t i=0; i<npoints; ++i)
    {
        ((float *)rx1)[i] = ((float)rx1[i])*(1.0f/4096.f);
        ((float *)ry1)[i] = ((float)ry1[i])*(1.0f/4096.f);
    }

    if (!polymost2d) polymostSet2dView(); //disables blending, texturing, and depth testing
    buildgl_setEnabled(GL_ALPHA_TEST);
    pthtyp const * const pth = our_texcache_fetch(DAMETH_NOMASK | (videoGetRenderMode() == REND_POLYMOST && polymost_useindexedtextures() ? DAMETH_INDEXED : 0));

    if (pth)
    {
        polymost_bindPth(pth);

        if (!(pth->flags & PTH_INDEXED))
            polymost_usePaletteIndexing(false);

        buildgl_bindSamplerObject(0, pth->flags);
    }

    polymost_updatePalette();
    float const f = getshadefactor(globalshade);

    uint8_t const maskprops = (globalorientation>>7)&DAMETH_MASKPROPS;
    handle_blend(maskprops > DAMETH_MASK, 0, maskprops == DAMETH_TRANS2);
    if (maskprops > DAMETH_MASK)
    {
        buildgl_setEnabled(GL_BLEND);
        glColor4f(f, f, f, float_trans(maskprops, 0));
    }
    else
    {
        buildgl_setDisabled(GL_BLEND);
        glColor3f(f, f, f);
    }

    {
#ifdef USE_OPENXR
        XROpaqueUICoverage coverage;
#endif
        tessectrap((float *)rx1,(float *)ry1,xb1,npoints);
    }

    if (pth && !(pth->flags & PTH_INDEXED))
    {
        // restore palette usage if we were just rendering a non-indexed color texture
        polymost_usePaletteIndexing(true);
    }
}

int32_t polymost_drawtilescreen(int32_t tilex, int32_t tiley, picnum32_t tilenum, int32_t dimen, int32_t tilezoom,
                                int32_t usehitile, uint8_t *loadedhitile)
{
    float xdime, ydime, xdimepad, ydimepad, scx, scy, ratio = 1.f;
    int32_t i;
    pthtyp *pth;

    if (videoGetRenderMode() < REND_POLYMOST || !in3dmode())
        return -1;

    buildgl_outputDebugMessage(3, "polymost_drawtilescreen(tilex:%d, tiley:%d, tilenum:%d, dimen:%d, tilezoom:%d, usehitile:%d, loadedhitile:%p)",
                                  tilex, tiley, tilenum, dimen, tilezoom, usehitile, loadedhitile);

    if (!glinfo.texnpot)
    {
        i = (1<<(picsiz[tilenum]&15)); if (i < tilesiz[tilenum].x) i += i; xdimepad = (float)i;
        i = (1<<(picsiz[tilenum]>>4)); if (i < tilesiz[tilenum].y) i += i; ydimepad = (float)i;
    }
    else
    {
        xdimepad = (float)tilesiz[tilenum].x;
        ydimepad = (float)tilesiz[tilenum].y;
    }
    xdime = (float)tilesiz[tilenum].x; xdimepad = xdime/xdimepad;
    ydime = (float)tilesiz[tilenum].y; ydimepad = ydime/ydimepad;

    if ((xdime <= dimen) && (ydime <= dimen))
    {
        scx = xdime;
        scy = ydime;
    }
    else
    {
        scx = (float)dimen;
        scy = (float)dimen;
        if (xdime < ydime)
            scx *= xdime/ydime;
        else
            scy *= ydime/xdime;
    }

    int32_t const ousehightile = usehightile;
    usehightile = usehitile && usehightile;
    pth = texcache_fetch(tilenum, 0, 0, DAMETH_CLAMPED | (videoGetRenderMode() == REND_POLYMOST && polymost_useindexedtextures() ? DAMETH_INDEXED : 0));
    if (usehightile)
        bitmap_set(loadedhitile, tilenum);
    usehightile = ousehightile;

    if (pth)
    {
        polymost_bindPth(pth);

        if (!(pth->flags & PTH_INDEXED))
            polymost_usePaletteIndexing(false);
    }

    globalshade = 0;
    polymost_updatePalette();

    buildgl_setDisabled(GL_ALPHA_TEST);
    buildgl_setDisabled(GL_BLEND);

    if (tilezoom)
    {
        if (scx > scy) ratio = dimen/scx;
        else ratio = dimen/scy;
    }

#ifdef POLYMER
    if (videoGetRenderMode() == REND_POLYMER)
        buildgl_setEnabled(GL_TEXTURE_2D);
#endif

    glColor3f(1,1,1);
#ifdef USE_OPENXR
    XROpaqueUICoverage coverage;
#endif
    glBegin(GL_TRIANGLE_FAN);
    glTexCoord2f(0,              0); glVertex2f((float)tilex            ,(float)tiley);
    glTexCoord2f(xdimepad,       0); glVertex2f((float)tilex+(scx*ratio),(float)tiley);
    glTexCoord2f(xdimepad,ydimepad); glVertex2f((float)tilex+(scx*ratio),(float)tiley+(scy*ratio));
    glTexCoord2f(0,       ydimepad); glVertex2f((float)tilex            ,(float)tiley+(scy*ratio));
    glEnd();

#ifdef POLYMER
    if (videoGetRenderMode() == REND_POLYMER)
        buildgl_setDisabled(GL_TEXTURE_2D);
#endif

    if (pth && !(pth->flags & PTH_INDEXED))
    {
        // restore palette usage if we were just rendering a non-indexed color texture
        polymost_usePaletteIndexing(true);
    }

    return 0;
}

static int32_t gen_font_glyph_tex(void)
{
    // construct a 256x128 texture for the font glyph matrix

    glGenTextures(1,&polymosttext);

    if (!polymosttext) return -1;

    char * const tbuf = (char *)Xmalloc(256*128*4);

    Bmemset(tbuf, 0, 256*128*4);

    char * cptr = (char *)textfont;

    for (bssize_t h=0; h<256; h++)
    {
        char *tptr = tbuf + (h%32)*8*4 + (h/32)*256*8*4;
        for (bssize_t i=0; i<8; i++)
        {
            for (bssize_t j=0; j<8; j++)
            {
                if (cptr[h*8+i] & pow2char[7-j])
                {
                    Bmemset(tptr+4*j, 255, 4);
                }
            }
            tptr += 256*4;
        }
    }

    cptr = (char *)smalltextfont;

    for (bssize_t h=0; h<256; h++)
    {
        char *tptr = tbuf + 256*64*4 + (h%32)*8*4 + (h/32)*256*8*4;
        for (bssize_t i=1; i<7; i++)
        {
            for (bssize_t j=2; j<6; j++)
            {
                if (cptr[h*8+i] & pow2char[7-j])
                {
                    Bmemset(tptr+4*(j-2), 255, 4);
                }
            }
            tptr += 256*4;
        }
    }

    buildgl_bindTexture(GL_TEXTURE_2D, polymosttext);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,256,128,0,GL_RGBA,GL_UNSIGNED_BYTE,(GLvoid *)tbuf);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    Xfree(tbuf);

    return 0;
}

int32_t polymost_printtext256(int32_t xpos, int32_t ypos, int16_t col, int16_t backcol, const char *name, char fontsize)
{
    int const arbackcol = (unsigned)backcol < 256 ? backcol : 0;

    buildgl_outputDebugMessage(3, "polymost_printtext256(xpos:%d, ypos:%d, col:%hd, backcol:%hd, name:%p, fontsize:%hhu)",
                                      xpos, ypos, col, backcol, name, fontsize);

    // FIXME?
    if (col < 0)
        col = 0;

    palette_t p, b;

    bricolor(&p, col);
    bricolor(&b, arbackcol);

    if (videoGetRenderMode() < REND_POLYMOST || !in3dmode() || (!polymosttext && gen_font_glyph_tex() < 0))
        return -1;

    buildgl_bindTexture(GL_TEXTURE_2D, polymosttext);
    polymost_setTexturePosSize({0, 0, 1, 1});

    polymost_usePaletteIndexing(false);

    polymostSet2dView();	// disables blending, texturing, and depth testing

    buildgl_bindSamplerObject(0, 0);
    glDepthMask(GL_FALSE);	// disable writing to the z-buffer

//    glPushAttrib(GL_POLYGON_BIT|GL_ENABLE_BIT);
    // XXX: Don't fogify the OSD text in Mapster32 with r_usenewshading >= 2.
    polymost_setFogEnabled(false);
    // We want to have readable text in wireframe mode, too:
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
#ifndef EDUKE32_GLES
    lastglpolygonmode = 0;
#endif

    if (backcol >= 0)
    {
        int const c = Bstrlen(name);

        glColor4ub(b.r,b.g,b.b,255);
#ifdef USE_OPENXR
        XROpaqueUICoverage coverage;
#endif
        glBegin(GL_QUADS);

        glVertex2i(xpos,ypos);
        glVertex2i(xpos,ypos+(fontsize?6:8));
        glVertex2i(xpos+(c<<(3-fontsize)), ypos+(fontsize ? 6 : 8));
        glVertex2i(xpos+(c<<(3-fontsize)), ypos);

        glEnd();
    }

    buildgl_setEnabled(GL_ALPHA_TEST);
    buildgl_setEnabled(GL_BLEND);
    glColor4ub(p.r,p.g,p.b,255);

    vec2f_t const tc = { fontsize ? (4.f / 256.f) : (8.f / 256.f),
                         fontsize ? (6.f / 128.f) : (8.f / 128.f) };

    glBegin(GL_QUADS);

    for (bssize_t c=0; name[c]; ++c)
    {
        if (name[c] == '^' && isdigit(name[c + 1]))
        {
            char smallbuf[8];
            int bi = 0;

            while (isdigit(name[c + 1]) && bi < 3)
            {
                smallbuf[bi++] = name[c + 1];
                c++;
            }

            smallbuf[bi++] = 0;

            if (col)
            {
                col = Batol(smallbuf);

                if ((unsigned)col >= 256)
                    col = 0;
            }

            bricolor(&p, col);

            glColor4ub(p.r, p.g, p.b, 255);

            continue;
        }

        vec2f_t const t = { (float)(name[c] % 32) * (1.0f / 32.f),
                            (float)((name[c] / 32) + (fontsize * 8)) * (1.0f / 16.f) };

        glTexCoord2f(t.x, t.y);
        glVertex2i(xpos, ypos);

        glTexCoord2f(t.x + tc.x, t.y);
        glVertex2i(xpos + (8 >> fontsize), ypos);

        glTexCoord2f(t.x + tc.x, t.y + tc.y);
        glVertex2i(xpos + (8 >> fontsize), ypos + (fontsize ? 6 : 8));

        glTexCoord2f(t.x, t.y + tc.y);
        glVertex2i(xpos, ypos + (fontsize ? 6 : 8));

        xpos += (8>>fontsize);
    }

    glEnd();

    glDepthMask(GL_TRUE);	// re-enable writing to the z-buffer

//    glPopAttrib();

    if (!nofog) polymost_setFogEnabled(true);

    polymost_usePaletteIndexing(true);

    return 0;
}

// Console commands by JBF
static int32_t gltexturemode(osdcmdptr_t parm)
{
    int32_t m;
    char *p;

    if (parm->numparms != 1)
    {
        LOG_F(INFO, "Current texturing mode is %s", glfiltermodes[gltexfiltermode].name);
        LOG_F(INFO, "  Vaild modes are:");
        for (m = 0; m < NUMGLFILTERMODES; m++)
            LOG_F(INFO, "     %d - %s", m, glfiltermodes[m].name);

        return OSDCMD_OK;
    }

    m = Bstrtoul(parm->parms[0], &p, 10);
    if (p == parm->parms[0])
    {
        // string
        for (m = 0; m < NUMGLFILTERMODES; m++)
        {
            if (!Bstrcasecmp(parm->parms[0], glfiltermodes[m].name))
                break;
        }

        if (m == NUMGLFILTERMODES)
            m = gltexfiltermode;   // no change
    }
    else
    {
        m = clamp(m, 0, NUMGLFILTERMODES-1);
    }

    gltexfiltermode = m;
    gltexapplyprops();

    LOG_F(INFO, "Texture filtering mode changed to %s", glfiltermodes[gltexfiltermode].name);

    return OSDCMD_OK;
}

static int osdcmd_cvar_set_polymost(osdcmdptr_t parm)
{
    int32_t r = osdcmd_cvar_set(parm);

    if (qsetmode == 0) // video not set up yet
    {
        if (r == OSDCMD_OK)
        {
#ifdef POLYMER
            if (!Bstrcasecmp(parm->name, "r_pr_maxlightpasses"))
                pr_maxlightpasses = r_pr_maxlightpasses;
#endif
        }

        return r;
    }

    if (r == OSDCMD_OK)
    {
        if (!Bstrcasecmp(parm->name, "r_vsync"))
            vsync = videoSetVsync(vsync);
        else if (!Bstrcasecmp(parm->name, "r_downsize"))
        {
            if (r_downsizevar == -1)
                r_downsizevar = r_downsize;

            if (in3dmode() && r_downsize != r_downsizevar)
            {
                texcache_invalidate();
                videoResetMode();
                if (videoSetGameMode(fullscreen,xres,yres,bpp,upscalefactor))
                    LOG_F(ERROR, "Unable to set video mode!");
            }

            r_downsizevar = r_downsize;
        }
        else if (!Bstrcasecmp(parm->name, "r_anisotropy") || !Bstrcasecmp(parm->name, "r_usesamplerobjects"))
            gltexapplyprops();
        else if (!Bstrcasecmp(parm->name, "r_texfilter"))
            gltexturemode(parm);
        else if (!Bstrcasecmp(parm->name, "r_usenewshading"))
            glFogi(GL_FOG_MODE, (r_usenewshading < 2) ? GL_EXP2 : GL_LINEAR);
#ifdef POLYMER
        else if (!Bstrcasecmp(parm->name, "r_pr_maxlightpasses"))
        {
            if (pr_maxlightpasses != r_pr_maxlightpasses)
            {
                polymer_invalidatelights();
                pr_maxlightpasses = r_pr_maxlightpasses;
            }
        }
#endif
    }

    return r;
}

void polymost_initosdfuncs(void)
{
    uint32_t i;

    static osdcvardata_t cvars_polymost[] =
    {
#ifdef POLYMOST2
        { "r_enablepolymost2","enable/disable polymost2",(void *) &r_enablepolymost2, CVAR_BOOL, 0, 0 }, //POGO: temporarily disable this variable
        { "r_pogoDebug","",(void *) &r_pogoDebug, CVAR_BOOL | CVAR_NOSAVE, 0, 1 },
#endif // POLYMOST2

        { "r_texfilter", "changes the texture filtering settings (overrides r_useindexedcolortextures)", (void *) &gltexfiltermode, CVAR_INT|CVAR_FUNCPTR|CVAR_RESTARTVID|CVAR_INVALIDATEART, 0, 5 },
        { "r_polymostDebug","Set the verbosity of Polymost GL debug messages",(void *) &r_polymostDebug, CVAR_INT, 0, 3 },
#ifdef USE_GLEXT
        { "r_detailmapping","enable/disable detail mapping",(void *) &r_detailmapping, CVAR_BOOL, 0, 1 },
        { "r_glowmapping","enable/disable glow mapping",(void *) &r_glowmapping, CVAR_BOOL, 0, 1 },
#endif
#ifndef EDUKE32_GLES
        { "r_memcache","enable/disable texture cache memory cache",(void *) &glusememcache, CVAR_BOOL, 0, 1 },
        { "r_polygonmode","debugging feature",(void *) &r_polygonmode, CVAR_INT | CVAR_NOSAVE, 0, 3 },
        { "r_texcache","enable/disable OpenGL compressed texture cache",(void *) &glusetexcache, CVAR_INT, 0, 2 },
#endif
        { "r_animsmoothing","enable/disable model animation smoothing",(void *) &r_animsmoothing, CVAR_BOOL, 0, 1 },
        { "r_anisotropy", "changes the OpenGL texture anisotropy setting (requires r_useindexedcolortextures to be off)", (void *) &glanisotropy, CVAR_INT|CVAR_FUNCPTR|CVAR_RESTARTVID, 1, 16 },
        { "r_downsize","controls downsizing factor (quality) for hires textures",(void *) &r_downsize, CVAR_INT|CVAR_FUNCPTR, 0, 5 },
        { "r_finishbeforeswap", "run glFinish() before swapping when 'r_glfinish' is 1 and when not using KMT vsync", (void *) &r_finishbeforeswap, CVAR_BOOL, 0, 1 },
        { "r_fullbrights","enable/disable fullbright textures",(void *) &r_fullbrights, CVAR_BOOL, 0, 1 },
        { "r_glfinish", "run glFinish() after swapping buffers when not using KMT vsync", (void *) &r_glfinish, CVAR_BOOL, 0, 1 },
        { "r_models", "enable/disable model rendering", (void *)&usemodels, CVAR_BOOL, 0, 1 },
        { "r_nofog", "enable/disable GL fog", (void *)&nofog, CVAR_BOOL, 0, 1},
        { "r_npotwallmode", "enable/disable emulation of walls with non-power-of-two height textures (Polymost, r_hightile 0)",
          (void *) &r_npotwallmode, CVAR_INT | CVAR_NOSAVE, 0, 2 },
        { "r_parallaxskyclamping","enable/disable parallaxed floor/ceiling sky texture clamping", (void *) &r_parallaxskyclamping, CVAR_BOOL, 0, 1 },
        { "r_parallaxskypanning","enable/disable parallaxed floor/ceiling panning when drawing a parallaxing sky", (void *) &r_parallaxskypanning, CVAR_BOOL, 0, 1 },
        { "r_projectionhack", "enable/disable projection hack", (void *) &glprojectionhacks, CVAR_INT, 0, 2 },
        { "r_shadeinterpolate", "enable/disable shade interpolation", (void *) &r_shadeinterpolate, CVAR_BOOL, 0, 1 },
        { "r_shadescale","multiplier for shading",(void *) &shadescale, CVAR_FLOAT, 0, 10 },
        { "r_shadescale_unbounded","enable/disable allowance of complete blackness",(void *) &shadescale_unbounded, CVAR_BOOL, 0, 1 },
        { "r_spritedepth","depth offset for sprites",(void*)&r_spritedepth, CVAR_FLOAT|CVAR_NOSAVE, 1, 10 },
        { "r_spritedepthmul","depth offset multiplier for sprites",(void*)&r_spritedepthmul, CVAR_FLOAT|CVAR_NOSAVE, 0, 1 },
        { "r_texcompr","enable/disable OpenGL texture compression: 0: off  1: hightile only  2: ART and hightile",(void *) &glusetexcompr, CVAR_INT, 0, 2 },
        { "r_texturemaxsize","changes the maximum OpenGL texture size limit",(void *) &gltexmaxsize, CVAR_INT | CVAR_NOSAVE, 0, 4096 },
        { "r_texturemiplevel","changes the highest OpenGL mipmap level used",(void *) &gltexmiplevel, CVAR_INT, 0, 6 },
        { "r_useindexedcolortextures", "enable/disable indexed color texture rendering (disabled by r_texfilter, disables r_anisotropy)", (void *) &r_useindexedcolortextures, CVAR_BOOL|CVAR_RESTARTVID|CVAR_INVALIDATEART, 0, 1 },
        { "r_usenewshading", "visibility/fog code: 0: orig. Polymost   1: 07/2011   2: linear 12/2012   3: no neg. start 03/2014   4: base constant on shade table 11/2017",
          (void *) &r_usenewshading, CVAR_INT|CVAR_FUNCPTR, 0, 4 },
        { "r_usesamplerobjects", "enable/disable OpenGL sampler objects", (void *) &r_usesamplerobjects, CVAR_BOOL|CVAR_FUNCPTR|CVAR_RESTARTVID|CVAR_INVALIDATEART, 0, 1 },
        { "r_usetileshades", "enable/disable apply shade tables to art tiles", (void *) &r_usetileshades, CVAR_BOOL, 0, 1 },

        { "r_vsync",
          "VSync mode:\n"
          "  -1: adaptive (video driver)\n"
          "   0: disabled\n"
          "   1: enabled (video driver)\n"
#if defined _WIN32 && defined RENDERTYPESDL
          "   2: KMT\n"
#endif
          ,
          (void *)&vsync, CVAR_INT | CVAR_FUNCPTR, -1, 2 },

        { "r_vertexarrays","enable/disable using vertex arrays when drawing models",(void *) &r_vertexarrays, CVAR_BOOL, 0, 1 },
        { "r_yshearing", "enable/disable y-shearing", (void*) &r_yshearing, CVAR_BOOL, 0, 1 },
        { "r_flatsky", "enable/disable flat skies", (void*)& r_flatsky, CVAR_BOOL, 0, 1 },
        { "r_skyzbufferhack", "enable/disable polymost sky z-buffer hack", (void*)& r_skyzbufferhack, CVAR_BOOL, 0, 1 },
#ifdef USE_GLEXT
        { "r_vbocount","sets the number of Vertex Buffer Objects to use when drawing models",(void *) &r_vbocount, CVAR_INT, 1, 256 },
        { "r_persistentStreamBuffer","enable/disable persistent stream buffering (requires renderer restart)",(void *) &r_persistentStreamBuffer, CVAR_BOOL | CVAR_RESTARTVID, 0, 1 },
        { "r_drawpolyVertsBufferLength","sets the size of the vertex buffer for polymost's streaming VBO rendering (requires renderer restart)",(void *) &r_drawpolyVertsBufferLength, CVAR_INT, MAX_DRAWPOLY_VERTS, 1000000 },
#endif
#ifdef POLYMER
        { "r_pr_artmapping", "enable/disable art mapping", (void *) &pr_artmapping, CVAR_BOOL | CVAR_INVALIDATEART, 0, 1 },
        { "r_pr_ati_fboworkaround", "enable this to workaround an ATI driver bug that causes sprite shadows to be square - you need to restart the renderer for it to take effect", (void *) &pr_ati_fboworkaround, CVAR_BOOL | CVAR_NOSAVE, 0, 1 },
        { "r_pr_ati_nodepthoffset", "enable this to workaround an ATI driver bug that causes sprite drawing to freeze the game on Radeon X1x00 hardware - you need to restart the renderer for it to take effect", (void *) &pr_ati_nodepthoffset, CVAR_BOOL | CVAR_NOSAVE, 0, 1 },
        { "r_pr_billboardingmode", "face sprite display method. 0: classic mode; 1: polymost mode", (void *) &pr_billboardingmode, CVAR_BOOL, 0, 1 },
        { "r_pr_buckets", "controls batching of primitives. 0: no batching. 1: buckets of materials.", (void *)&pr_buckets, CVAR_BOOL | CVAR_NOSAVE | CVAR_RESTARTVID, 0, 1 },
        { "r_pr_constrained", "tessellation mode. 0: normal. 1: constrained Delaunay triangulation.", (void *)&r_pr_constrained, CVAR_BOOL | CVAR_RESTARTVID, 0, 1 },
        { "r_pr_customaspect", "if non-zero, forces the 3D view aspect ratio", (void *) &pr_customaspect, CVAR_DOUBLE, 0, 3 },
        { "r_pr_gpusmoothing", "toggles model animation interpolation", (void *)&pr_gpusmoothing, CVAR_BOOL, 0, 1 },
        { "r_pr_highpalookups", "enable/disable highpalookups", (void *) &pr_highpalookups, CVAR_BOOL, 0, 1 },
        { "r_pr_hudangadd", "overriden HUD angadd; see r_pr_overridehud", (void *) &pr_hudangadd, CVAR_INT | CVAR_NOSAVE, -1024, 1024 },
        { "r_pr_hudfov", "overriden HUD fov; see r_pr_overridehud", (void *) &pr_hudfov, CVAR_INT | CVAR_NOSAVE, 0, 1023 },
        { "r_pr_hudxadd", "overriden HUD xadd; see r_pr_overridehud", (void *) &pr_hudxadd, CVAR_FLOAT | CVAR_NOSAVE, -100, 100 },
        { "r_pr_hudyadd", "overriden HUD yadd; see r_pr_overridehud", (void *) &pr_hudyadd, CVAR_FLOAT | CVAR_NOSAVE, -100, 100 },
        { "r_pr_hudzadd", "overriden HUD zadd; see r_pr_overridehud", (void *) &pr_hudzadd, CVAR_FLOAT | CVAR_NOSAVE, -100, 100 },
        { "r_pr_lighting", "enable/disable dynamic lights - restarts renderer", (void *) &pr_lighting, CVAR_INT | CVAR_RESTARTVID, 0, 2 },
        { "r_pr_maxlightpasses", "the maximal amount of lights a single object can by affected by", (void *) &r_pr_maxlightpasses, CVAR_INT|CVAR_FUNCPTR, 0, PR_MAXPLANELIGHTS },
        { "r_pr_maxlightpriority", "lowering that value removes less meaningful lights from the scene", (void *) &pr_maxlightpriority, CVAR_INT, 0, PR_MAXLIGHTPRIORITY },
        { "r_pr_normalmapping", "enable/disable virtual displacement mapping", (void *) &pr_normalmapping, CVAR_BOOL, 0, 1 },
        { "r_pr_nullrender", "disable all draws when enabled, 2: disables updates too", (void *)&pr_nullrender, CVAR_INT | CVAR_NOSAVE, 0, 3 },
        { "r_pr_overridehud", "overrides hud model parameters with values from the pr_hud* cvars; use it to fine-tune DEF tokens", (void *) &pr_overridehud, CVAR_BOOL | CVAR_NOSAVE, 0, 1 },
        { "r_pr_overridemodelscale", "overrides model scale if non-zero; use it to fine-tune DEF tokens", (void *) &pr_overridemodelscale, CVAR_FLOAT | CVAR_NOSAVE, 0, 500 },
        { "r_pr_overrideparallax", "overrides parallax mapping scale and bias values with values from the pr_parallaxscale and pr_parallaxbias cvars; use it to fine-tune DEF tokens", (void *) &pr_overrideparallax, CVAR_BOOL | CVAR_NOSAVE, 0, 1 },
        { "r_pr_overridespecular", "overrides specular material power and factor values with values from the pr_specularpower and pr_specularfactor cvars; use it to fine-tune DEF tokens", (void *) &pr_overridespecular, CVAR_BOOL | CVAR_NOSAVE, 0, 1 },
        { "r_pr_parallaxbias", "overriden parallax mapping offset bias", (void *) &pr_parallaxbias, CVAR_FLOAT | CVAR_NOSAVE, -10, 10 },
        { "r_pr_parallaxscale", "overriden parallax mapping offset scale", (void *) &pr_parallaxscale, CVAR_FLOAT | CVAR_NOSAVE, -10, 10 },
        { "r_pr_shadowcount", "maximal amount of shadow emitting lights on screen - you need to restart the renderer for it to take effect", (void *) &pr_shadowcount, CVAR_INT | CVAR_RESTARTVID, 0, 64 },
        { "r_pr_shadowdetail", "sets the shadow map resolution - you need to restart the renderer for it to take effect", (void *) &pr_shadowdetail, CVAR_INT | CVAR_RESTARTVID, 0, 5 },
        { "r_pr_shadowfiltering", "enable/disable shadow edges filtering - you need to restart the renderer for it to take effect", (void *) &pr_shadowfiltering, CVAR_BOOL | CVAR_RESTARTVID, 0, 1 },
        { "r_pr_shadows", "enable/disable dynamic shadows", (void *) &pr_shadows, CVAR_BOOL, 0, 1 },
        { "r_pr_specularfactor", "overriden specular material factor", (void *) &pr_specularfactor, CVAR_FLOAT | CVAR_NOSAVE, -10, 1000 },
        { "r_pr_specularmapping", "enable/disable specular mapping", (void *) &pr_specularmapping, CVAR_BOOL, 0, 1 },
        { "r_pr_specularpower", "overriden specular material power", (void *) &pr_specularpower, CVAR_FLOAT | CVAR_NOSAVE, -10, 1000 },
        { "r_pr_verbosity", "verbosity level of the polymer renderer", (void *) &pr_verbosity, CVAR_INT, 0, 3 },
        { "r_pr_wireframe", "toggles wireframe mode", (void *) &pr_wireframe, CVAR_BOOL | CVAR_NOSAVE, 0, 1 },
#endif
    };

    for (i=0; i<ARRAY_SIZE(cvars_polymost); i++)
        OSD_RegisterCvar(&cvars_polymost[i], (cvars_polymost[i].flags & CVAR_FUNCPTR) ? osdcmd_cvar_set_polymost : osdcmd_cvar_set);
}

void polymost_precache(picnum32_t dapicnum, int32_t dapalnum, int32_t datype)
{
    // dapicnum and dapalnum are like you'd expect
    // datype is 0 for a wall/floor/ceiling and 1 for a sprite
    //    basically this just means walls are repeating
    //    while sprites are clamped

    if (videoGetRenderMode() < REND_POLYMOST) return;
    if ((dapalnum < (MAXPALOOKUPS - RESERVEDPALS)) && (palookup[dapalnum] == NULL)) return;//dapalnum = 0;

    //OSD_Printf("precached %d %d type %d\n", dapicnum, dapalnum, datype);
    hicprecaching = 1;
    texcache_fetch(dapicnum, dapalnum, 0, (datype & 1)*(DAMETH_CLAMPED|DAMETH_MASK));
    hicprecaching = 0;

    if (datype == 0 || !usemodels) return;

    int const mid = md_tilehasmodel(dapicnum, dapalnum);

    if (mid < 0 || models[mid]->mdnum < 2) return;

    int const surfaces = (models[mid]->mdnum == 3) ? ((md3model_t *)models[mid])->head.numsurfs : 0;

    for (int i = 0; i <= surfaces; i++)
        mdloadskin((md2model_t *)models[mid], 0, dapalnum, i);
}

#else /* if !defined USE_OPENGL */

#include "compat.h"

int32_t polymost_drawtilescreen(int32_t tilex, int32_t tiley, picnum32_t tilenum, int32_t dimen,
                                int32_t usehitile, uint8_t *loadedhitile)
{
    UNREFERENCED_PARAMETER(tilex);
    UNREFERENCED_PARAMETER(tiley);
    UNREFERENCED_PARAMETER(tilenum);
    UNREFERENCED_PARAMETER(dimen);
    UNREFERENCED_PARAMETER(usehitile);
    UNREFERENCED_PARAMETER(loadedhitile);
    return -1;
}

#endif

// vim:ts=4:sw=4:
