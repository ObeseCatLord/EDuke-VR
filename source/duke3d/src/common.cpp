//
// Common non-engine code/data for EDuke32 and Mapster32
//

#include "common.h"

#include "baselayer.h"
#include "build.h"
#include "common_game.h"
#include "compat.h"
#include "grpscan.h"
#include "palette.h"
#include "texcache.h"
#include "vfs.h"

#ifdef _WIN32
# include "windows_inc.h"
# include "winbits.h"
#elif defined __APPLE__
# include "osxbits.h"
#endif

struct grpfile_t const *g_selectedGrp;

int32_t g_gameType = GAMEFLAG_DUKE;
int     g_addonNum = 0;

// g_gameNamePtr can point to one of: grpfiles[].name (string literal), string
// literal, malloc'd block (XXX: possible leak)
const char *g_gameNamePtr = NULL;

// grp/con handling

#ifdef AMC_BUILD
static const char *defaultconfilename                = "CODE/AMC_MAIN.CON";
#else
static const char *defaultconfilename                = "GAME.CON";
#endif

#if !defined(AMC_BUILD) && !defined(EDUKE32_STANDALONE)
static const char *defaultgamegrp[GAMECOUNT]         = { "DUKE3D.GRP", "NAM.GRP", "NAPALM.GRP", "WW2GI.GRP" };
static const char *defaultdeffilename[GAMECOUNT]     = { "duke3d.def", "nam.def", "napalm.def", "ww2gi.def" };
static const char *defaultgameconfilename[GAMECOUNT] = { "EDUKE.CON", "NAM.CON", "NAPALM.CON", "WW2GI.CON" };
#endif

// g_grpNamePtr can ONLY point to a Xmalloc'd block (length BMAX_PATH)
char *g_grpNamePtr = NULL;
// g_scriptNamePtr can ONLY point to a Xmalloc'd block (length BMAX_PATH)
char *g_scriptNamePtr = NULL;
// g_rtsNamePtr can ONLY point to a Xmalloc'd block (length BMAX_PATH)
char *g_rtsNamePtr = NULL;

void clearGrpNamePtr(void)
{
    Xfree(g_grpNamePtr);
    // g_grpNamePtr assumed to be assigned to right after
}

void clearScriptNamePtr(void)
{
    Xfree(g_scriptNamePtr);
    // g_scriptNamePtr assumed to be assigned to right after
}

const char *G_DefaultGrpFile(void)
{
#if !defined(AMC_BUILD) && !defined(EDUKE32_STANDALONE)
    if (DUKE)
        return defaultgamegrp[GAME_DUKE];
    else if (NAPALM)
        return defaultgamegrp[GAME_NAPALM];
    else if (WW2GI)
        return defaultgamegrp[GAME_WW2GI];
    else if (NAM)
        return defaultgamegrp[GAME_NAM];

    return defaultgamegrp[0];
#else
    return "(none)";
#endif
}
const char *G_DefaultDefFile(void)
{
#if !defined(AMC_BUILD) && !defined(EDUKE32_STANDALONE)
    if (DUKE)
        return defaultdeffilename[GAME_DUKE];
    else if (WW2GI)
        return defaultdeffilename[GAME_WW2GI];
    else if (NAPALM)
    {
        if (!testkopen(defaultdeffilename[GAME_NAPALM],0) && testkopen(defaultdeffilename[GAME_NAM],0))
            return defaultdeffilename[GAME_NAM]; // NAM/NAPALM Sharing
        else
            return defaultdeffilename[GAME_NAPALM];
    }
    else if (NAM)
    {
        if (!testkopen(defaultdeffilename[GAME_NAM],0) && testkopen(defaultdeffilename[GAME_NAPALM],0))
            return defaultdeffilename[GAME_NAPALM]; // NAM/NAPALM Sharing
        else
            return defaultdeffilename[GAME_NAM];
    }

    return defaultdeffilename[0];
#else
    return "(none)";
#endif
}
const char *G_DefaultConFile(void)
{
#if !defined(AMC_BUILD) && !defined(EDUKE32_STANDALONE)
    if (DUKE && testkopen(defaultgameconfilename[GAME_DUKE],0))
        return defaultgameconfilename[GAME_DUKE];
    else if (WW2GI && testkopen(defaultgameconfilename[GAME_WW2GI],0))
        return defaultgameconfilename[GAME_WW2GI];
    else if (NAPALM)
    {
        if (!testkopen(defaultgameconfilename[GAME_NAPALM],0))
        {
            if (testkopen(defaultgameconfilename[GAME_NAM],0))
                return defaultgameconfilename[GAME_NAM]; // NAM/NAPALM Sharing
        }
        else
            return defaultgameconfilename[GAME_NAPALM];
    }
    else if (NAM)
    {
        if (!testkopen(defaultgameconfilename[GAME_NAM],0))
        {
            if (testkopen(defaultgameconfilename[GAME_NAPALM],0))
                return defaultgameconfilename[GAME_NAPALM]; // NAM/NAPALM Sharing
        }
        else
            return defaultgameconfilename[GAME_NAM];
    }
#endif
    return defaultconfilename;
}

const char *G_GrpFile(void)
{
    return (g_grpNamePtr == NULL) ? G_DefaultGrpFile() : g_grpNamePtr;
}

int G_IsAwol(void)
{
    if (g_selectedGrp && g_selectedGrp->type && (uint32_t)g_selectedGrp->type->crcval == 0xDA99945Fu)
        return 1;
    char const *con = G_ConFile();
    if (!con)
        return 0;
    char const *base = con;
    for (char const *p = con; *p; ++p)
        if (*p == '/' || *p == '\\')
            base = p+1;
    return !Bstrcasecmp(base, "awol.con");
}

const char *G_DefFile(void)
{
    return (g_defNamePtr == NULL) ? G_DefaultDefFile() : g_defNamePtr;
}

const char *G_ConFile(void)
{
    return (g_scriptNamePtr == NULL) ? G_DefaultConFile() : g_scriptNamePtr;
}

//////////

// Set up new-style multi-psky handling.
void G_InitMultiPsky(int CLOUDYOCEAN__DYN, int MOONSKY1__DYN, int BIGORBIT1__DYN, int LA__DYN)
{
    // When adding other multi-skies, take care that the tileofs[] values are
    // <= PSKYOFF_MAX. (It can be increased up to MAXPSKYTILES, but should be
    // set as tight as possible.)

    // The default sky properties (all others are implicitly zero):
    psky_t *sky      = tileSetupSky(DEFAULTPSKY);
    sky->lognumtiles = 3;
    sky->horizfrac   = 32768;

    // CLOUDYOCEAN
    // Aligns with the drawn scene horizon because it has one itself.
    sky              = tileSetupSky(CLOUDYOCEAN__DYN);
    sky->lognumtiles = 3;
    sky->horizfrac   = 65536;

    // MOONSKY1
    //        earth          mountain   mountain         sun
    sky              = tileSetupSky(MOONSKY1__DYN);
    sky->lognumtiles = 3;
    sky->horizfrac   = 32768;
    sky->tileofs[6]  = 1;
    sky->tileofs[1]  = 2;
    sky->tileofs[4]  = 2;
    sky->tileofs[2]  = 3;

    // BIGORBIT1   // orbit
    //       earth1         2           3           moon/sun
    sky              = tileSetupSky(BIGORBIT1__DYN);
    sky->lognumtiles = 3;
    sky->horizfrac   = 32768;
    sky->tileofs[5]  = 1;
    sky->tileofs[6]  = 2;
    sky->tileofs[7]  = 3;
    sky->tileofs[2]  = 4;

    // LA // la city
    //       earth1         2           3           moon/sun
    sky              = tileSetupSky(LA__DYN);
    sky->lognumtiles = 3;
    sky->horizfrac   = 16384 + 1024;
    sky->tileofs[0]  = 1;
    sky->tileofs[1]  = 2;
    sky->tileofs[2]  = 1;
    sky->tileofs[3]  = 3;
    sky->tileofs[4]  = 4;
    sky->tileofs[5]  = 0;
    sky->tileofs[6]  = 2;
    sky->tileofs[7]  = 3;

#if 0
    // This assertion should hold. See note above.
    for (bssize_t i=0; i<pskynummultis; ++i)
        for (bssize_t j=0; j<(1<<multipsky[i].lognumtiles); ++j)
            Bassert(multipsky[i].tileofs[j] <= PSKYOFF_MAX);
#endif
}

void G_SetupGlobalPsky(void)
{
    int skyIdx = 0;

    // NOTE: Loop must be running backwards for the same behavior as the game
    // (greatest sector index with matching parallaxed sky takes precedence).
    for (int i = numsectors - 1; i >= 0; i--)
    {
        if (sector[i].ceilingstat & 1)
        {
            skyIdx = getpskyidx(sector[i].ceilingpicnum);
            if (skyIdx > 0)
                break;
        }
    }

    g_pskyidx = skyIdx;
}

//////////

static char g_rootDir[BMAX_PATH];

int g_useCwd;
static void G_LoadAddon(void);
int32_t g_groupFileHandle;

static struct strllist *CommandPaths, *CommandGrps;

void G_ExtPreInit(int32_t argc,char const * const * argv)
{
    g_useCwd = G_CheckCmdSwitch(argc, argv, "-usecwd");

#ifdef _WIN32
    GetModuleFileName(NULL,g_rootDir,BMAX_PATH);
    Bcorrectfilename(g_rootDir,1);
    //buildvfs_chdir(g_rootDir);
#else
    buildvfs_getcwd(g_rootDir,BMAX_PATH);
    strcat(g_rootDir,"/");
#endif
    char cwd[BMAX_PATH];

#ifdef USE_PHYSFS
    strncpy(cwd, PHYSFS_getBaseDir(), ARRAY_SIZE(cwd));
    cwd[ARRAY_SIZE(cwd)-1] = '\0';
#else
    if (buildvfs_getcwd(cwd, ARRAY_SIZE(cwd)) && Bstrcmp(cwd, "/") != 0)
#endif
        addsearchpath(cwd);

#if defined(AMC_BUILD) || (defined(_WIN32) && !defined(EDUKE32_STANDALONE))
    if (buildvfs_exists("user_profiles_enabled"))
#else
    if (g_useCwd == 0 && !buildvfs_exists("user_profiles_disabled"))
#endif
    {
        char *homedir;
        int32_t asperr;

        if ((homedir = Bgethomedir()))
        {
            Bsnprintf(cwd, ARRAY_SIZE(cwd), "%s/"
#if defined(_WIN32)
                APPNAME
#elif defined(GEKKO)
                "apps/" APPBASENAME
#else
                ".config/" APPBASENAME
#endif
                ,homedir);
            asperr = addsearchpath(cwd);
            if (asperr == -2)
            {
                if (buildvfs_mkdir(cwd,S_IRWXU) == 0) asperr = addsearchpath(cwd);
                else asperr = -1;
            }
            if (asperr == 0)
                buildvfs_chdir(cwd);
            Xfree(homedir);
        }
    }
}

void G_ExtInit(void)
{
#ifdef EDUKE32_OSX
    char *appdir = Bgetappdir();
    addsearchpath(appdir);
    Xfree(appdir);
#endif

    if (CommandPaths)
    {
        int32_t i;
        struct strllist *s;
        while (CommandPaths)
        {
            s = CommandPaths->next;
            i = addsearchpath(CommandPaths->str);
            if (i < 0)
            {
                LOG_F(ERROR, "Unable to add data directory %s: %s", CommandPaths->str,
                           i==-1 ? "not a directory" : "no such directory");
            }

            Xfree(CommandPaths->str);
            Xfree(CommandPaths);
            CommandPaths = s;
        }
    }

    // JBF 20031220: Because it's annoying renaming GRP files whenever I want to test different game data
#if !defined(AMC_BUILD) && !defined(EDUKE32_STANDALONE)
    if (g_grpNamePtr == NULL)
    {
        const char *cp = getenv("DUKE3DGRP");
        if (cp)
        {
            clearGrpNamePtr();
            g_grpNamePtr = dup_filename(cp);
            LOG_F(INFO, "Using %s as main data file (DUKE3DGRP env var override).", g_grpNamePtr);
        }
    }
#endif
}

void G_ScanGroups(void)
{
    ScanGroups();

    g_selectedGrp = NULL;

    char const * const currentGrp = G_GrpFile();

    for (grpfile_t const *fg = foundgrps; fg; fg=fg->next)
    {
        if (!Bstrcasecmp(fg->filename, currentGrp))
        {
            g_selectedGrp = fg;
            break;
        }
    }

    if (g_selectedGrp == NULL)
        g_selectedGrp = foundgrps;
}

static int32_t G_TryLoadingGrp(char const * const grpfile)
{
    int32_t i;

    if ((i = initgroupfile(grpfile)) == -1)
        LOG_F(WARNING, "Unable to open %s.", grpfile);
    else
        LOG_F(INFO, "Using %s as main data file.", grpfile);

    return i;
}

static int32_t G_LoadGrpDependencyChain(grpfile_t const * const grp)
{
    if (!grp)
        return -1;

    if (grp->type->dependency && grp->type->dependency != grp->type->crcval)
        G_LoadGrpDependencyChain(FindGroup(grp->type->dependency));

    int32_t const i = G_TryLoadingGrp(grp->filename);

    if (grp->type->postprocessing)
        grp->type->postprocessing(i);

    return i;
}

// ---- VR model packs. A pack is an ordinary mod: a folder or zip holding vrpack.def (its models),
// vrpack/pack.txt (name, title, filter) and the VR rig files under vrpack/. Packs live in
// "vrpacks/" folders anywhere on the search path; the chosen one (config [Setup] VRModelPack,
// -vrpack NAME for one run) loads with the game data. A pack added like any other mod (-g, -j,
// autoload) is used as it is.
char g_vrModelPack[64], g_vrModelPackOverride[64], g_vrLoadedPack[64];
int g_vrPackOverlay, g_vrPackSuppressed;
int g_dukeConversion;

// Total conversions on Duke's own GRP (it stays the main data file, so the game type is Duke): each by a file only it
// has. Called once the game's search paths and groups are in place (the dedicated server too: shots depend on it).
void G_DetectDukeConversion(void)
{
    static struct { int id; char const *signature; char const *name; } const conversions[] = {
        { DUKECONVERSION_SERIOUSTC, "DATA/SS3DCONS/SS3DVARS.CON", "Serious Sam: The Build Engine Encounter" },
    };
    g_dukeConversion = DUKECONVERSION_NONE;
    if (!(g_gameType & GAMEFLAG_DUKE))
        return;
    for (auto const &conversion : conversions)
        if (testkopen(conversion.signature, 0))
        {
            g_dukeConversion = conversion.id;
            LOG_F(INFO, "Total conversion on Duke's data: %s (%s found).", conversion.name, conversion.signature);
            return;
        }
}

static void G_ReadVRPackInfo(char const *path, char *name, size_t nameSize, char *filter, size_t filterSize,
                             char *games, size_t gamesSize)
{
    buildvfs_kfd const fd = kopen4load(path, 0);
    if (fd == buildvfs_kfd_invalid)
        return;
    int32_t const length = kfilelength(fd);
    char *text = (char *)Xcalloc(1, length + 1);
    kread(fd, text, length);
    kclose(fd);
    for (char *line = strtok(text, "\r\n"); line; line = strtok(NULL, "\r\n"))
    {
        if (name && !Bstrncmp(line, "name=", 5))
            Bstrncpyz(name, line + 5, nameSize);
        else if (filter && !Bstrncmp(line, "filter=", 7))
            Bstrncpyz(filter, line + 7, filterSize);
        else if (games && !Bstrncmp(line, "autoload_games=", 15))
            Bstrncpyz(games, line + 15, gamesSize);
    }
    Xfree(text);
}

#ifdef USE_OPENXR
// Mounts a group (zip/grp/pk3) found through the game filesystem. A group can only be mounted from a
// real file, so one inside a zipped pack is copied once to the user's cache (kept while its size
// matches) and mounted from there.
static bool G_MountVRPackGroup(char const *path, char const *name)
{
    LOG_F(INFO, "Using group file %s", path);
    if (initgroupfile(path) != -1)
        return true;
    char const *base = getenv("XDG_CACHE_HOME");
    char dir[BMAX_PATH];
    if (base && *base)
        Bsnprintf(dir, sizeof(dir), "%s/eduke32-vr", base);
    else if ((base = getenv("HOME")) || (base = getenv("LOCALAPPDATA")) || (base = getenv("TEMP")))
        Bsnprintf(dir, sizeof(dir), "%s/%s", base, getenv("HOME") ? ".cache/eduke32-vr" : "eduke32-vr");
    else
        return false;
    char cached[BMAX_PATH];
    Bsnprintf(cached, sizeof(cached), "%s/vrpack-%s-%s", dir, g_vrLoadedPack, name);
    buildvfs_kfd const fd = kopen4load(path, 0);
    if (fd == buildvfs_kfd_invalid)
        return false;
    int32_t const length = kfilelength(fd);
    struct Bstat st;
    bool fresh = Bstat(cached, &st) != 0 || st.st_size != length;
    if (!fresh && length > 0)
    {
        // Same size: a rebuilt set (e.g. Ion Fury's, made again from a new fury.grp) can still differ. A zip ends
        // with its central directory, every member's CRC: compare the last 64 KiB.
        int32_t const tail = min<int32_t>(length, 65536);
        char *ours = (char *)Xmalloc(tail), *theirs = (char *)Xmalloc(tail);
        FILE *in = Bfopen(cached, "rb");
        bool const same = in && klseek(fd, length - tail, SEEK_SET) == length - tail && kread(fd, ours, tail) == tail
                          && fseek(in, length - tail, SEEK_SET) == 0 && fread(theirs, 1, tail, in) == size_t(tail)
                          && !memcmp(ours, theirs, tail);
        if (in) Bfclose(in);
        Xfree(ours);
        Xfree(theirs);
        fresh = !same;
        klseek(fd, 0, SEEK_SET);
    }
    if (fresh)
    {
        // Create the cache folder level by level (~/.cache may not exist yet).
        for (char *slash = Bstrchr(dir + 1, '/'); ; slash = Bstrchr(slash + 1, '/'))
        {
            if (slash) *slash = 0;
            Bmkdir(dir, 0755);
            if (!slash) break;
            *slash = '/';
        }
        FILE *out = Bfopen(cached, "wb");
        char *data = out ? (char *)Xmalloc(length) : nullptr;
        bool const good = data && kread(fd, data, length) == length && fwrite(data, 1, length, out) == size_t(length);
        Xfree(data);
        if (out) Bfclose(out);
        if (!good)
        {
            LOG_F(WARNING, "VR model pack: could not copy %s to %s.", path, cached);
            remove(cached);
            kclose(fd);
            return false;
        }
    }
    kclose(fd);
    // An absolute path: the default search mode would look for it under the search paths.
    int32_t const searchMode = pathsearchmode;
    pathsearchmode = 1;
    int const mounted = initgroupfile(cached);
    pathsearchmode = searchMode;
    if (mounted == -1)
        LOG_F(WARNING, "VR model pack: could not load %s.", cached);
    else
        LOG_F(INFO, "VR model pack: %s mounted from %s%s.", path, cached, fresh ? " (copied)" : "");
    return mounted != -1;
}

// The pack's vrpack/autoload groups.
static void G_LoadVRPackAutoload(void)
{
    static char const *const extensions[] = { "*.grp", "*.zip", "*.pk3" };
    for (auto extension : extensions)
    {
        fnlist_t fnlist = FNLIST_INITIALIZER;
        fnlist_getnames(&fnlist, "vrpack/autoload", extension, -1, 0);
        for (BUILDVFS_FIND_REC *rec = fnlist.findfiles; rec; rec = rec->next)
        {
            char path[BMAX_PATH];
            Bsnprintf(path, sizeof(path), "vrpack/autoload/%s", rec->name);
            G_MountVRPackGroup(path, rec->name);
        }
        fnlist_clearnames(&fnlist);
    }
}

// Add-on overlays. An official add-on reskins weapons by replacing the art of the stock tiles, so the
// game cannot tell a reskin from the base weapon by tile number. A pack may therefore carry, per
// add-on, an overlay with its own vrpack.def and vrpack/hand-rig.txt (the reskins' models and holds on
// the stock weapon tiles): "addon=NAME FILE" lines in vrpack/pack.txt name the overlay and a file only
// that add-on has (e.g. "addon=vacation VACA1.MAP"). When FILE is in the loaded game data the overlay
// is put in front of the pack: the folder vrpack/addons/NAME of a folder pack (a search path, which
// wins over the pack's own files), or the group vrpack/addons/NAME.zip of a zipped pack (mounted
// after it, so its files win).
static void G_LoadVRPackAddons(void)
{
    buildvfs_kfd const fd = kopen4load("vrpack/pack.txt", 0);
    if (fd == buildvfs_kfd_invalid)
        return;
    int32_t const length = kfilelength(fd);
    char *text = (char *)Xcalloc(1, length + 1);
    kread(fd, text, length);
    kclose(fd);
    for (char *line = strtok(text, "\r\n"); line; line = strtok(NULL, "\r\n"))
    {
        char name[32], signature[64];
        if (Bstrncmp(line, "addon=", 6) || sscanf(line + 6, "%31[A-Za-z0-9_-] %63[A-Za-z0-9_./-]", name, signature) != 2
            || !testkopen(signature, 0))
            continue;
        char path[BMAX_PATH];
        char *where = nullptr;
        Bsnprintf(path, sizeof(path), "vrpack/addons/%s", name);
        if (findfrompath(path, &where) == 0 && where && addsearchpath(where) == 0)
        {
            LOG_F(INFO, "VR model pack: add-on overlay %s (%s found).", where, signature);
            g_vrPackOverlay = 1;
        }
        else
        {
            char zip[40];
            Bsnprintf(zip, sizeof(zip), "%s.zip", name);
            Bsnprintf(path, sizeof(path), "vrpack/addons/%s.zip", name);
            if (testkopen(path, 0) && G_MountVRPackGroup(path, zip))
            {
                LOG_F(INFO, "VR model pack: add-on overlay %s (%s found).", path, signature);
                g_vrPackOverlay = 1;
            }
        }
        Xfree(where);
    }
    Xfree(text);
}
#endif

#ifdef USE_OPENXR
// Ion Fury's weapon models are never shipped: the play scripts build "voxel-fury" on the player's machine from
// their own fury.grp (package/vr/build_fury_pack.py). Says in the log / console which set Ion Fury got, and why
// none (EDUKE32_VR_FURY_MODELS: the play script's note, e.g. that the build failed).
static void G_LogFuryModels(void)
{
    if (!FURY)
        return;
    char const *const note = getenv("EDUKE32_VR_FURY_MODELS");
    if (g_vrLoadedPack[0] && testkopen("vrpack/hud-model-map.txt", 0))
        LOG_F(INFO, "Ion Fury VR weapon models: model set \"%s\"%s.", g_vrLoadedPack,
              !Bstrcasecmp(g_vrLoadedPack, "voxel-fury") ? " (built on this machine from your fury.grp)" : "");
    else
        LOG_F(INFO, "Ion Fury VR weapon models: none; the game's own 2D weapon sprites are drawn%s%s%s.",
              note && *note ? " (" : "", note && *note ? note : "", note && *note ? ")" : "");
}
#endif

static void G_LoadVRPack(void)
{
#ifdef USE_OPENXR
    if (!testkopen("vrpack.def", 0))
    {
        // The chosen pack, else the default: the port's own voxel set ("Voxel (original)", shipped), else
        // Voxel Duke when the player has built it from their copy of that mod (build_voxel_pack.py), else
        // the shipped low-res original set. Ion Fury: only its own set (Duke's sets have no Ion Fury weapons).
        char const *const fallback = getenv("EDUKE32_XR_DEFAULT_PACK");
        char const *const chosen = g_vrModelPackOverride[0] ? g_vrModelPackOverride
                                 : g_vrModelPack[0] ? g_vrModelPack : fallback && *fallback ? fallback : nullptr;
        if (chosen && !Bstrcasecmp(chosen, "none"))
        {
            G_LogFuryModels();
            return;
        }
        bool const fury = FURY;
        char const *const candidates[] = { chosen, fury ? "voxel-fury" : "voxel-original", fury ? nullptr : "voxel",
                                           fury ? nullptr : "original-lowres" };
        for (char const *name : candidates)
        {
            if (!name || !*name)
                continue;
            char path[BMAX_PATH];
            Bsnprintf(path, sizeof(path), "vrpacks/%s.zip", name);
            if (testkopen(path, 0) && initgroupfile(path) != -1)
            {
                LOG_F(INFO, "VR model pack: %s", path);
                break;
            }
            char *where = nullptr;
            Bsnprintf(path, sizeof(path), "vrpacks/%s", name);
            bool const found = findfrompath(path, &where) == 0 && where;
            if (found)
            {
                addsearchpath(where);
                LOG_F(INFO, "VR model pack: %s", where);
            }
            Xfree(where);
            if (found)
                break;
            if (name == chosen)
                LOG_F(WARNING, "VR model pack \"%s\" not found in vrpacks/; using the default.", name);
        }
        if (!testkopen("vrpack.def", 0))
        {
            G_LogFuryModels();
            return;
        }
    }
    char filter[32] = "", games[128] = "";
    Bstrncpyz(g_vrLoadedPack, "pack", sizeof(g_vrLoadedPack));
    G_ReadVRPackInfo("vrpack/pack.txt", g_vrLoadedPack, sizeof(g_vrLoadedPack), filter, sizeof(filter), games, sizeof(games));
    // Game data the pack brings (e.g. a voxel world), like an autoload folder of its own, for the
    // games it lists (Alien Armageddon runs through the eduke32_vr_aa566 compatibility CON).
    auto const contains = [](char const *text, char const *word) {   // case-insensitive (no strcasestr on Windows)
        for (size_t const n = strlen(word); *text; ++text)
            if (!Bstrncasecmp(text, word, n)) return true;
        return false;
    };
    bool const aa = g_scriptNamePtr && contains(g_scriptNamePtr, "aa566");
    // Another game built on EDuke32 (not Duke: Ion Fury, A.W.O.L., Demon Throne, AMC Squad) takes only the pack's
    // overlay for it; without one the pack is not used at all (Duke's models, rig and world data are on that
    // game's own tiles), as with no pack.
    // A total conversion on Duke's GRP (g_dukeConversion: Serious Sam TC) replaces Duke's art: another game too.
    bool const otherGame = (!(g_gameType & GAMEFLAG_DUKE) || g_dukeConversion) && !aa;   // (Alien Armageddon is a Duke add-on: its own set)
    if (!otherGame && (!games[0] || contains(games, aa ? "aa566" : "duke3d")))
        G_LoadVRPackAutoload();
    if (!aa)
        G_LoadVRPackAddons();
    if (otherGame && !g_vrPackOverlay)
    {
        g_vrPackSuppressed = 1;
        LOG_F(INFO, "VR model pack \"%s\" has no overlay for this game: not used (the game's own 2D weapons are drawn).",
              g_vrLoadedPack);
        G_LogFuryModels();
        return;
    }
    if (filter[0] && !SDL_getenv("EDUKE32_XR_MODEL_FILTER"))
        SDL_setenv("EDUKE32_XR_MODEL_FILTER", filter, 0);
    G_LogFuryModels();
#endif
}

void G_LoadGroups(int32_t autoload)
{
    if (g_modDir[0] != '/')
    {
        char cwd[BMAX_PATH];

        Bstrcat(g_rootDir, g_modDir);
        addsearchpath(g_rootDir);
        //        addsearchpath(mod_dir);

        char path[BMAX_PATH];

        if (buildvfs_getcwd(cwd, BMAX_PATH))
        {
            Bsnprintf(path, sizeof(path), "%s/%s", cwd, g_modDir);
            if (!Bstrcmp(g_rootDir, path))
            {
                if (addsearchpath(path) == -2)
                    if (buildvfs_mkdir(path, S_IRWXU) == 0)
                        addsearchpath(path);
            }
        }

#ifdef USE_OPENGL
        Bsnprintf(path, sizeof(path), "%s/%s", g_modDir, TEXCACHEFILE);
        Bstrcpy(TEXCACHEFILE, path);
#endif
    }

    if (g_addonNum)
        G_LoadAddon();

    const char *grpfile;
    int32_t i;

    if ((i = G_LoadGrpDependencyChain(g_selectedGrp)) != -1)
    {
        grpfile = g_selectedGrp->filename;

        clearGrpNamePtr();
        g_grpNamePtr = dup_filename(grpfile);

        grpinfo_t const * const type = g_selectedGrp->type;

        g_gameType = type->game;
        g_gameNamePtr = type->name;

        if (type->scriptname && g_scriptNamePtr == NULL)
            g_scriptNamePtr = dup_filename(type->scriptname);

        if (type->defname && g_defNamePtr == NULL)
            g_defNamePtr = dup_filename(type->defname);

        if (type->rtsname && g_rtsNamePtr == NULL)
            g_rtsNamePtr = dup_filename(type->rtsname);
    }
    else
    {
        grpfile = G_GrpFile();
        i = G_TryLoadingGrp(grpfile);
    }

    if (autoload)
    {
        G_LoadGroupsInDir("autoload");

        if (i != -1)
            G_DoAutoload(grpfile);
    }

    if (g_modDir[0] != '/')
        G_LoadGroupsInDir(g_modDir);

#if !defined(AMC_BUILD) && !defined(EDUKE32_STANDALONE)
    if (g_defNamePtr == NULL)
    {
        const char *tmpptr = getenv("DUKE3DDEF");
        if (tmpptr)
        {
            clearDefNamePtr();
            g_defNamePtr = dup_filename(tmpptr);
            LOG_F(INFO, "Using %s as definitions file (DUKE3DDEF env var override).", g_defNamePtr);
        }
    }
#endif

    loaddefinitions_game(G_DefFile(), TRUE);

    struct strllist *s;

    int const bakpathsearchmode = pathsearchmode;
    pathsearchmode = 1;

    while (CommandGrps)
    {
        int32_t j;

        s = CommandGrps->next;

        if ((j = initgroupfile(CommandGrps->str)) == -1)
            LOG_F(ERROR, "Unable to load %s: file not found.", CommandGrps->str);
        else
        {
            g_groupFileHandle = j;
            LOG_F(INFO, "Loaded %s", CommandGrps->str);
            if (autoload)
                G_DoAutoload(CommandGrps->str);
        }

        Xfree(CommandGrps->str);
        Xfree(CommandGrps);
        CommandGrps = s;
    }
    pathsearchmode = bakpathsearchmode;

    G_DetectDukeConversion();
    G_LoadVRPack();
}

static void G_LoadAddon(void)
{
#if !defined(AMC_BUILD) && !defined(EDUKE32_STANDALONE)
    uint32_t crc;

    switch (g_addonNum)
    {
    case ADDON_DUKEDC:
        crc = DUKEDC_CRC;
        break;
    case ADDON_NWINTER:
        crc = DUKENW_CRC;
        break;
    case ADDON_CARIBBEAN:
        crc = DUKECB_CRC;
        break;
    default:
        return;
    }

    grpfile_t const * const grp = FindGroup(crc);

    if (grp)
        g_selectedGrp = grp;
#endif
}

#if !defined(AMC_BUILD) && !defined(EDUKE32_STANDALONE)
#ifndef EDUKE32_TOUCH_DEVICES

#if defined __linux__ || defined EDUKE32_BSD
static void Duke_Add_GOG_Atomic_Linux(const char * path)
{
    char buf[BMAX_PATH];

    Bsnprintf(buf, sizeof(buf), "%s/data", path);
    addsearchpath_user(buf, SEARCHPATH_REMOVE);
}
static void Fury_Add_GOG_Linux(const char * path)
{
    char buf[BMAX_PATH];

    Bsnprintf(buf, sizeof(buf), "%s/game", path);
    addsearchpath(buf);
}
#endif

#if defined EDUKE32_OSX || defined __linux__ || defined EDUKE32_BSD
static void Duke_AddSteamPaths(const char *basepath)
{
    char buf[BMAX_PATH];

    // Duke Nukem 3D: Megaton Edition - Steam
    static char const s_Megaton_Steam[] = "steamapps/common/Duke Nukem 3D/gameroot";
    Bsnprintf(buf, sizeof(buf), "%s/%s", basepath, s_Megaton_Steam);
    addsearchpath(buf);
    Bsnprintf(buf, sizeof(buf), "%s/%s/addons/dc", basepath, s_Megaton_Steam);
    addsearchpath_user(buf, SEARCHPATH_REMOVE);
    Bsnprintf(buf, sizeof(buf), "%s/%s/addons/nw", basepath, s_Megaton_Steam);
    addsearchpath_user(buf, SEARCHPATH_REMOVE);
    Bsnprintf(buf, sizeof(buf), "%s/%s/addons/vacation", basepath, s_Megaton_Steam);
    addsearchpath_user(buf, SEARCHPATH_REMOVE);

    // Duke Nukem 3D - 3D Realms Anthology / Kill-A-Ton Collection 2015 - Steam
#if defined EDUKE32_OSX
    Bsnprintf(buf, sizeof(buf), "%s/steamapps/common/Duke Nukem 3D/Duke Nukem 3D.app/drive_c/Program Files/Duke Nukem 3D", basepath);
    addsearchpath_user(buf, SEARCHPATH_REMOVE);
#endif

    // NAM - Steam
#if defined EDUKE32_OSX
    Bsnprintf(buf, sizeof(buf), "%s/steamapps/common/Nam/Nam.app/Contents/Resources/Nam.boxer/C.harddisk/NAM", basepath);
#else
    Bsnprintf(buf, sizeof(buf), "%s/steamapps/common/Nam/NAM", basepath);
#endif
    addsearchpath_user(buf, SEARCHPATH_NAM);

    // WWII GI - Steam
    Bsnprintf(buf, sizeof(buf), "%s/steamapps/common/World War II GI/WW2GI", basepath);
    addsearchpath_user(buf, SEARCHPATH_WW2GI);

    // Ion Fury - Steam
    Bsnprintf(buf, sizeof(buf), "%s/steamapps/common/Ion Fury", basepath);
    addsearchpath_user(buf, SEARCHPATH_FURY);
}
#endif
#endif
#endif

void G_AddSearchPaths(void)
{
#if !defined(AMC_BUILD) && !defined(EDUKE32_STANDALONE)
#ifndef EDUKE32_TOUCH_DEVICES
#if defined __linux__ || defined EDUKE32_BSD
    char buf[BMAX_PATH];
    char *homepath = Bgethomedir();
    const char *xdg_docs_path = getenv("XDG_DOCUMENTS_DIR");
    const char *xdg_config_path = getenv("XDG_CONFIG_HOME");

    // Steam
    Bsnprintf(buf, sizeof(buf), "%s/.steam/steam", homepath);
    Duke_AddSteamPaths(buf);

    Bsnprintf(buf, sizeof(buf), "%s/.steam/steam/steamapps/libraryfolders.vdf", homepath);
    Paths_ParseSteamLibraryVDF(buf, Duke_AddSteamPaths);

    // Steam Flatpak
    Bsnprintf(buf, sizeof(buf), "%s/.var/app/com.valvesoftware.Steam/.steam/steam", homepath);
    Duke_AddSteamPaths(buf);

    Bsnprintf(buf, sizeof(buf), "%s/.var/app/com.valvesoftware.Steam/.steam/steam/steamapps/libraryfolders.vdf", homepath);
    Paths_ParseSteamLibraryVDF(buf, Duke_AddSteamPaths);

    // Duke Nukem 3D: Atomic Edition - GOG.com
    Bsnprintf(buf, sizeof(buf), "%s/GOG Games/Duke Nukem 3D Atomic Edition", homepath);
    Duke_Add_GOG_Atomic_Linux(buf);
    Paths_ParseXDGDesktopFilesFromGOG(homepath, "Duke_Nukem_3D_Atomic_Edition", Duke_Add_GOG_Atomic_Linux);

    // Ion Fury - GOG.com
    Bsnprintf(buf, sizeof(buf), "%s/GOG Games/ION Fury", homepath);
    Fury_Add_GOG_Linux(buf);
    Paths_ParseXDGDesktopFilesFromGOG(homepath, "ION_Fury", Fury_Add_GOG_Linux);

    if (xdg_config_path) {
        Bsnprintf(buf, sizeof(buf), "%s/" APPBASENAME, xdg_config_path);
        addsearchpath(buf);
    }

    if (xdg_docs_path) {
        Bsnprintf(buf, sizeof(buf), "%s/" APPNAME, xdg_docs_path);
        addsearchpath(buf);
    }
    else {
        Bsnprintf(buf, sizeof(buf), "%s/Documents/" APPNAME, homepath);
        addsearchpath(buf);
    }

    Xfree(homepath);

    addsearchpath("/usr/share/games/jfduke3d");
    addsearchpath("/usr/local/share/games/jfduke3d");
    addsearchpath("/usr/share/games/" APPBASENAME);
    addsearchpath("/usr/local/share/games/" APPBASENAME);
    addsearchpath("/app/extensions/extra");
#elif defined EDUKE32_OSX
    char buf[BMAX_PATH];
    int32_t i;
    char *applications[] = { osx_getapplicationsdir(0), osx_getapplicationsdir(1) };
    char *support[] = { osx_getsupportdir(0), osx_getsupportdir(1) };
    char *documents[] = { osx_getdocumentsdir(0), osx_getdocumentsdir(1) };

    for (i = 0; i < 2; i++)
    {
        Bsnprintf(buf, sizeof(buf), "%s/Steam", support[i]);
        Duke_AddSteamPaths(buf);

        Bsnprintf(buf, sizeof(buf), "%s/Steam/steamapps/libraryfolders.vdf", support[i]);
        Paths_ParseSteamLibraryVDF(buf, Duke_AddSteamPaths);

        // Duke Nukem 3D: Atomic Edition - GOG.com
        Bsnprintf(buf, sizeof(buf), "%s/Duke Nukem 3D.app/Contents/Resources/Duke Nukem 3D.boxer/C.harddisk", applications[i]);
        addsearchpath_user(buf, SEARCHPATH_REMOVE);
        Bsnprintf(buf, sizeof(buf), "%s/Duke Nukem 3D.app/Contents/Resources/game/Duke Nukem 3D.app/Contents/Resources/Duke Nukem 3D.boxer/C.harddisk", applications[i]);
        addsearchpath_user(buf, SEARCHPATH_REMOVE);

        // Duke Nukem 3D: Atomic Edition - ZOOM Platform
        Bsnprintf(buf, sizeof(buf), "%s/Duke Nukem 3D - Atomic Edition.app/Contents/MacOS/Duke3D - Atomic Edition", applications[i]);
        addsearchpath_user(buf, SEARCHPATH_REMOVE);

        // NAM - GOG.com
        Bsnprintf(buf, sizeof(buf), "%s/NAM.app/Contents/Resources/game", applications[i]);
        addsearchpath_user(buf, SEARCHPATH_NAM);
        Bsnprintf(buf, sizeof(buf), "%s/NAM.app/Contents/Resources/game/NAM.app/Contents/Resources/game", applications[i]);
        addsearchpath_user(buf, SEARCHPATH_NAM);
        Bsnprintf(buf, sizeof(buf), "%s/NAM.app/Contents/Resources/game", documents[i]);
        addsearchpath_user(buf, SEARCHPATH_NAM);
    }

    for (i = 0; i < 2; i++)
    {
        Bsnprintf(buf, sizeof(buf), "%s/JFDuke3D", support[i]);
        addsearchpath(buf);
        Bsnprintf(buf, sizeof(buf), "%s/" APPNAME, support[i]);
        addsearchpath(buf);
    }

    for (i = 0; i < 2; i++)
    {
        Xfree(applications[i]);
        Xfree(support[i]);
        Xfree(documents[i]);
    }
#elif defined (_WIN32)
    char buf[BMAX_PATH] = {0};
    DWORD bufsize;

    // Duke Nukem 3D: 20th Anniversary World Tour - Steam
    bufsize = sizeof(buf);
    if (Paths_ReadRegistryValue(R"(SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\Steam App 434050)", "InstallLocation", buf, &bufsize))
    {
        addsearchpath_user(buf, SEARCHPATH_REMOVE);
    }

    // Duke Nukem 3D: Megaton Edition - Steam
    bufsize = sizeof(buf);
    if (Paths_ReadRegistryValue(R"(SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\Steam App 225140)", "InstallLocation", buf, &bufsize))
    {
        char * const suffix = buf + bufsize - 1;
        DWORD const remaining = sizeof(buf) - bufsize;

        Bstrncpy(suffix, "/gameroot", remaining);
        addsearchpath(buf);
        Bstrncpy(suffix, "/gameroot/addons/dc", remaining);
        addsearchpath_user(buf, SEARCHPATH_REMOVE);
        Bstrncpy(suffix, "/gameroot/addons/nw", remaining);
        addsearchpath_user(buf, SEARCHPATH_REMOVE);
        Bstrncpy(suffix, "/gameroot/addons/vacation", remaining);
        addsearchpath_user(buf, SEARCHPATH_REMOVE);
    }

    // Duke Nukem 3D - 3D Realms Anthology / Kill-A-Ton Collection 2015 - Steam
    bufsize = sizeof(buf);
    if (Paths_ReadRegistryValue(R"(SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\Steam App 359850)", "InstallLocation", buf, &bufsize))
    {
        char * const suffix = buf + bufsize - 1;
        DWORD const remaining = sizeof(buf) - bufsize;

        Bstrncpy(suffix, "/Duke Nukem 3D", remaining);
        addsearchpath_user(buf, SEARCHPATH_REMOVE);
    }

    // Duke Nukem 3D: Atomic Edition - GOG.com
    bufsize = sizeof(buf);
    if (Paths_ReadRegistryValue(R"(SOFTWARE\GOG.com\Games\1207658730)", "path", buf, &bufsize))
    {
        addsearchpath_user(buf, SEARCHPATH_REMOVE);
    }
    bufsize = sizeof(buf);
    if (Paths_ReadRegistryValue("SOFTWARE\\GOG.com\\GOGDUKE3D", "PATH", buf, &bufsize))
    {
        addsearchpath_user(buf, SEARCHPATH_REMOVE);
    }

    // Duke Nukem 3D: Atomic Edition - ZOOM Platform
    bufsize = sizeof(buf);
    if (Paths_ReadRegistryValue(R"(SOFTWARE\ZOOM PLATFORM\Duke Nukem 3D - Atomic Edition)", "InstallPath", buf, &bufsize))
    {
        char * const suffix = buf + bufsize - 1;
        DWORD const remaining = sizeof(buf) - bufsize;

        addsearchpath_user(buf, SEARCHPATH_REMOVE);

        Bstrncpy(suffix, "/AddOns", remaining);
        addsearchpath_user(buf, SEARCHPATH_REMOVE);
    }

    // Duke Nukem 3D - 3D Realms Anthology
    bufsize = sizeof(buf);
    if (Paths_ReadRegistryValue("SOFTWARE\\3DRealms\\Duke Nukem 3D", NULL, buf, &bufsize))
    {
        char * const suffix = buf + bufsize - 1;
        DWORD const remaining = sizeof(buf) - bufsize;

        Bstrncpy(suffix, "/Duke Nukem 3D", remaining);
        addsearchpath_user(buf, SEARCHPATH_REMOVE);
    }

    // 3D Realms Anthology
    bufsize = sizeof(buf);
    if (Paths_ReadRegistryValue("SOFTWARE\\3DRealms\\Anthology", NULL, buf, &bufsize))
    {
        char * const suffix = buf + bufsize - 1;
        DWORD const remaining = sizeof(buf) - bufsize;

        Bstrncpy(suffix, "/Duke Nukem 3D", remaining);
        addsearchpath_user(buf, SEARCHPATH_REMOVE);
    }

    // NAM - Steam
    bufsize = sizeof(buf);
    if (Paths_ReadRegistryValue(R"(SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\Steam App 329650)", "InstallLocation", buf, &bufsize))
    {
        char * const suffix = buf + bufsize - 1;
        DWORD const remaining = sizeof(buf) - bufsize;

        Bstrncpy(suffix, "/NAM", remaining);
        addsearchpath_user(buf, SEARCHPATH_NAM);
    }

    // NAM - GOG.com
    bufsize = sizeof(buf);
    if (Paths_ReadRegistryValue(R"(SOFTWARE\GOG.com\Games\1575726518)", "path", buf, &bufsize))
    {
        addsearchpath_user(buf, SEARCHPATH_NAM);
    }

    // WWII GI - Steam
    bufsize = sizeof(buf);
    if (Paths_ReadRegistryValue(R"(SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\Steam App 376750)", "InstallLocation", buf, &bufsize))
    {
        char * const suffix = buf + bufsize - 1;
        DWORD const remaining = sizeof(buf) - bufsize;

        Bstrncpy(suffix, "/WW2GI", remaining);
        addsearchpath_user(buf, SEARCHPATH_WW2GI);
    }

    // WWII GI - GOG.com
    bufsize = sizeof(buf);
    if (Paths_ReadRegistryValue(R"(SOFTWARE\GOG.com\Games\1625778777)", "path", buf, &bufsize))
    {
        char * const suffix = buf + bufsize - 1;
        DWORD const remaining = sizeof(buf) - bufsize;

        Bstrncpy(suffix, "/WW2GI", remaining);
        addsearchpath_user(buf, SEARCHPATH_WW2GI);
    }

    // Ion Fury - Steam
    bufsize = sizeof(buf);
    if (Paths_ReadRegistryValue(R"(SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\Steam App 562860)", "InstallLocation", buf, &bufsize))
    {
        addsearchpath_user(buf, SEARCHPATH_FURY);
    }

    // Ion Fury - GOG.com
    bufsize = sizeof(buf);
    if (Paths_ReadRegistryValue(R"(SOFTWARE\GOG.com\Games\1740836875)", "path", buf, &bufsize))
    {
        addsearchpath_user(buf, SEARCHPATH_FURY);
    }
#endif
#endif
#endif
}

void G_CleanupSearchPaths(void)
{
    removesearchpaths_withuser(SEARCHPATH_REMOVE);

    if (!NAM)
        removesearchpaths_withuser(SEARCHPATH_NAM);

    if (!WW2GI)
        removesearchpaths_withuser(SEARCHPATH_WW2GI);

    if (!FURY)
        removesearchpaths_withuser(SEARCHPATH_FURY);
}

//////////

GrowArray<char *> g_scriptModules;

void G_AddGroup(const char *buffer)
{
    char buf[BMAX_PATH];

    struct strllist *s = (struct strllist *)Xcalloc(1,sizeof(struct strllist));

    Bstrcpy(buf, buffer);

    if (Bstrchr(buf,'.') == 0)
        Bstrcat(buf,".grp");

    s->str = Xstrdup(buf);

    if (CommandGrps)
    {
        struct strllist *t;
        for (t = CommandGrps; t->next; t=t->next) ;
        t->next = s;
        return;
    }
    CommandGrps = s;
}

void G_AddPath(const char *buffer)
{
    struct strllist *s = (struct strllist *)Xcalloc(1,sizeof(struct strllist));
    s->str = Xstrdup(buffer);

    if (CommandPaths)
    {
        struct strllist *t;
        for (t = CommandPaths; t->next; t=t->next) ;
        t->next = s;
        return;
    }
    CommandPaths = s;
}

void G_AddCon(const char *buffer)
{
    clearScriptNamePtr();
    g_scriptNamePtr = dup_filename(buffer);
    LOG_F(INFO, "Using CON file %s",g_scriptNamePtr);
}

void G_AddConModule(const char *buffer)
{
    g_scriptModules.append(Xstrdup(buffer));
}

//////////

// loads all group (grp, zip, pk3/4) files in the given directory
void G_LoadGroupsInDir(const char *dirname)
{
    static const char *extensions[] = { "*.grp", "*.zip", "*.ssi", "*.pk3", "*.pk4" };
    char buf[BMAX_PATH];
    fnlist_t fnlist = FNLIST_INITIALIZER;

    for (auto & extension : extensions)
    {
        BUILDVFS_FIND_REC *rec;

        fnlist_getnames(&fnlist, dirname, extension, -1, 0);

        for (rec=fnlist.findfiles; rec; rec=rec->next)
        {
            Bsnprintf(buf, sizeof(buf), "%s/%s", dirname, rec->name);
            LOG_F(INFO, "Using group file %s", buf);
            initgroupfile(buf);
        }

        fnlist_clearnames(&fnlist);
    }
}

void G_DoAutoload(const char *dirname)
{
    char buf[BMAX_PATH];

    Bsnprintf(buf, sizeof(buf), "autoload/%s", dirname);
    G_LoadGroupsInDir(buf);
}

//////////

void G_LoadLookups(void)
{
    int32_t j;
    buildvfs_kfd fp;

    if ((fp=kopen4loadfrommod("lookup.dat",0)) == buildvfs_kfd_invalid)
        if ((fp=kopen4loadfrommod("lookup.dat",1)) == buildvfs_kfd_invalid)
            return;

    j = paletteLoadLookupTable(fp);

    if (j < 0)
    {
        if (j == -1)
            LOG_F(ERROR, "Failed loading \"lookup.dat\": not enough data.");

        return kclose(fp);
    }

    uint8_t paldata[768];

    for (j=1; j<=5; j++)
    {
        // Account for TITLE and REALMS swap between basepal number and on-disk order.
        int32_t basepalnum = (j == 3 || j == 4) ? 4+3-j : j;

        if (kread_and_test(fp, paldata, 768))
            return kclose(fp);

        for (unsigned char & k : paldata)
            k <<= 2;

        paletteSetColorTable(basepalnum, paldata);
    }

    kclose(fp);
}

//////////

#ifdef FORMAT_UPGRADE_ELIGIBLE
int g_maybeUpgradeSoundFormats = 1;
int g_maybeUpgradeMusic = 1;

static buildvfs_kfd S_TryFormats(char * const testfn, char * const fn_suffix, char const searchfirst)
{
    if (!g_maybeUpgradeSoundFormats)
        return buildvfs_kfd_invalid;

    static char const * extensions[] =
    {
#ifdef HAVE_FLAC
        ".flac",
#endif
#ifdef HAVE_VORBIS
        ".ogg",
#endif
    };

    for (char const * ext : extensions)
    {
        Bstrcpy(fn_suffix, ext);
        buildvfs_kfd const fp = kopen4loadfrommod(testfn, searchfirst);
        if (fp != buildvfs_kfd_invalid)
            return fp;
    }

    return buildvfs_kfd_invalid;
}

static buildvfs_kfd S_TryExtensionReplacements(char * const testfn, char const searchfirst, uint8_t const ismusic)
{
    char * extension = Bstrrchr(testfn, '.');
    char * const fn_end = Bstrchr(testfn, '\0');

    // ex: grabbag.voc --> grabbag_voc.*
    if (extension != NULL)
    {
        *extension = '_';

        buildvfs_kfd const fp = S_TryFormats(testfn, fn_end, searchfirst);
        if (fp != buildvfs_kfd_invalid)
            return fp;
    }
    else
    {
        extension = fn_end;
    }

    // ex: grabbag.mid --> grabbag.*
    if (ismusic)
    {
        buildvfs_kfd const fp = S_TryFormats(testfn, extension, searchfirst);
        if (fp != buildvfs_kfd_invalid)
            return fp;
    }

    return buildvfs_kfd_invalid;
}

buildvfs_kfd S_OpenAudio(const char *fn, char searchfirst, uint8_t const ismusic)
{
    buildvfs_kfd const origfp      = kopen4loadfrommod(fn, searchfirst);
#ifndef USE_PHYSFS
    char const * const origparent  = origfp != buildvfs_kfd_invalid ? kfileparent(origfp) : NULL;
    uint32_t const    parentlength = origparent != NULL ? Bstrlen(origparent) : 0;

    auto testfn = (char *)Xmalloc(Bstrlen(fn) + 12 + parentlength); // "music/" + overestimation of parent minus extension + ".flac" + '\0'
#else
    auto testfn = (char *)Xmalloc(Bstrlen(fn) + 12);
#endif

    buildvfs_kfd fp = buildvfs_kfd_invalid;

    if (g_maybeUpgradeMusic)
    {
        // look in ./
        // ex: ./grabbag.mid
        Bstrcpy(testfn, fn);
        fp = S_TryExtensionReplacements(testfn, searchfirst, ismusic);
        if (fp != buildvfs_kfd_invalid)
            goto success;

#ifndef USE_PHYSFS
        // look in ./music/<file's parent GRP name>/
        // ex: ./music/duke3d/grabbag.mid
        // ex: ./music/nwinter/grabbag.mid
        if (origparent != NULL)
        {
            char const * const parentextension = Bstrrchr(origparent, '.');
            uint32_t const namelength = parentextension != NULL ? (unsigned)(parentextension - origparent) : parentlength;

            Bsprintf(testfn, "music/%.*s/%s", namelength, origparent, fn);
            fp = S_TryExtensionReplacements(testfn, searchfirst, ismusic);
            if (fp != buildvfs_kfd_invalid)
                goto success;
        }

        // look in ./music/
        // ex: ./music/grabbag.mid
        Bsprintf(testfn, "music/%s", fn);
        fp = S_TryExtensionReplacements(testfn, searchfirst, ismusic);
        if (fp != buildvfs_kfd_invalid)
            goto success;
#endif
    }

    Xfree(testfn);
    return origfp;

success:
    Xfree(testfn);
    kclose(origfp);
    return fp;
}

#endif

void Duke_CommonCleanup(void)
{
    DO_FREE_AND_NULL(g_grpNamePtr);
    DO_FREE_AND_NULL(g_scriptNamePtr);
    DO_FREE_AND_NULL(g_rtsNamePtr);
}
