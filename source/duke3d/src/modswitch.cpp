// SPDX-License-Identifier: GPL-2.0-only
// The Mods menu's game switcher (see modswitch.h and package/vr/games.txt).

#include "duke3d.h"
#include "grpscan.h"
#include "colmatch.h"
#include "kplib.h"
#include "miniz_tinfl.h"
#include "modswitch.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>

#ifdef _WIN32
# include "windows_inc.h"
# include <direct.h>
# include <io.h>
#else
# include <climits>
# include <csignal>
# include <fcntl.h>
# include <sys/wait.h>
# include <unistd.h>
#endif

namespace
{
using Strings = std::vector<std::string>;

// ------------------------------------------------------------------ small path helpers

std::string lower(std::string s)
{
    for (auto &c : s) c = char(std::tolower((unsigned char)c));
    return s;
}
bool iequals(std::string const &a, std::string const &b) { return lower(a) == lower(b); }
bool endsWithI(std::string const &s, char const *suffix)
{
    size_t const n = std::strlen(suffix);
    return s.size() >= n && iequals(s.substr(s.size() - n), suffix);
}
std::string slashes(std::string p)
{
    std::replace(p.begin(), p.end(), '\\', '/');
    while (p.size() > 1 && p.back() == '/' && !(p.size() == 3 && p[1] == ':')) p.pop_back();
    return p;
}
std::string joinPath(std::string const &a, std::string const &b)
{
    if (a.empty()) return b;
    if (b.empty()) return a;
    return a.back() == '/' ? a + b : a + "/" + b;
}
std::string dirName(std::string const &p)
{
    auto const s = p.find_last_of('/');
    return s == std::string::npos ? std::string(".") : s == 0 ? std::string("/") : p.substr(0, s);
}
std::string baseName(std::string const &p)
{
    auto const s = p.find_last_of('/');
    return s == std::string::npos ? p : p.substr(s + 1);
}
std::string stem(std::string const &name)
{
    auto const dot = name.find_last_of('.');
    return dot == std::string::npos || dot == 0 ? name : name.substr(0, dot);
}
std::string extOf(std::string const &name)
{
    auto const dot = name.find_last_of('.');
    return dot == std::string::npos ? std::string() : lower(name.substr(dot + 1));
}
bool statPath(std::string const &p, struct stat &st) { return !p.empty() && stat(p.c_str(), &st) == 0; }
bool isDir(std::string const &p) { struct stat st; return statPath(p, st) && S_ISDIR(st.st_mode); }
bool isFile(std::string const &p) { struct stat st; return statPath(p, st) && S_ISREG(st.st_mode); }
bool isAbsolute(std::string const &p) { return (!p.empty() && p[0] == '/') || (p.size() > 2 && p[1] == ':'); }

std::string canon(std::string const &p)
{
    if (p.empty()) return p;
#ifdef _WIN32
    char buf[MAX_PATH * 2];
    if (_fullpath(buf, p.c_str(), sizeof(buf))) return slashes(buf);
    return slashes(p);
#else
    char buf[PATH_MAX];
    if (realpath(p.c_str(), buf)) return buf;
    return slashes(p);
#endif
}
bool under(std::string const &path, std::string const &root)
{
    if (root.empty() || path.size() < root.size()) return false;
#ifdef _WIN32
    if (!iequals(path.substr(0, root.size()), root)) return false;
#else
    if (path.compare(0, root.size(), root)) return false;
#endif
    return path.size() == root.size() || path[root.size()] == '/';
}
Strings listDir(std::string const &dir)
{
    Strings names;
    if (DIR *d = opendir(dir.c_str()))
    {
        while (struct dirent *e = readdir(d))
            if (std::strcmp(e->d_name, ".") && std::strcmp(e->d_name, "..")) names.push_back(e->d_name);
        closedir(d);
    }
    std::sort(names.begin(), names.end(), [](std::string const &a, std::string const &b) { return lower(a) < lower(b); });
    return names;
}
// A path below dir, matched without regard to case one component at a time ("" when missing).
std::string findCI(std::string const &dir, std::string const &rel)
{
    std::string cur = dir;
    size_t start = 0;
    while (start <= rel.size())
    {
        size_t const end = std::min(rel.find_first_of("/\\", start), rel.size());
        std::string const part = rel.substr(start, end - start);
        start = end + 1;
        if (part.empty()) continue;
        std::string const direct = joinPath(cur, part);
        struct stat st;
        if (statPath(direct, st)) { cur = direct; continue; }
        std::string found;
        for (auto const &name : listDir(cur))
            if (iequals(name, part)) { found = joinPath(cur, name); break; }
        if (found.empty()) return {};
        cur = found;
    }
    return cur == dir ? std::string() : cur;
}
std::string readText(std::string const &path, size_t limit = 1 << 20)
{
    std::string out;
    if (FILE *f = std::fopen(path.c_str(), "rb"))
    {
        char buf[4096];
        size_t n;
        while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0 && out.size() < limit) out.append(buf, n);
        std::fclose(f);
    }
    return out;
}
std::string trim(std::string s)
{
    while (!s.empty() && std::isspace((unsigned char)s.back())) s.pop_back();
    size_t i = 0;
    while (i < s.size() && std::isspace((unsigned char)s[i])) ++i;
    return s.substr(i);
}
Strings split(std::string const &s, char sep)
{
    Strings out;
    size_t start = 0;
    for (;;)
    {
        size_t const end = s.find(sep, start);
        out.push_back(s.substr(start, end == std::string::npos ? std::string::npos : end - start));
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return out;
}
// Command-line words of a template: spaces separate, double quotes keep spaces.
Strings words(std::string const &s)
{
    Strings out;
    std::string cur;
    bool quoted = false, any = false;
    for (char c : s)
    {
        if (c == '"') { quoted = !quoted; any = true; continue; }
        if (!quoted && std::isspace((unsigned char)c))
        {
            if (any || !cur.empty()) out.push_back(cur);
            cur.clear(); any = false;
            continue;
        }
        cur += c;
    }
    if (any || !cur.empty()) out.push_back(cur);
    return out;
}
std::string replaceAll(std::string s, std::string const &from, std::string const &to)
{
    for (size_t at = 0; (at = s.find(from, at)) != std::string::npos; at += to.size()) s.replace(at, from.size(), to);
    return s;
}
std::string selfExe()
{
#ifdef _WIN32
    char buf[MAX_PATH * 2];
    DWORD const n = GetModuleFileNameA(nullptr, buf, sizeof(buf));
    return n ? slashes(std::string(buf, n)) : std::string();
#else
    char buf[PATH_MAX];
    ssize_t const n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    return n > 0 ? std::string(buf, size_t(n)) : std::string();
#endif
}
std::string currentDir()
{
    char buf[4096];
#ifdef _WIN32
    if (_getcwd(buf, sizeof(buf))) return slashes(buf);
#else
    if (getcwd(buf, sizeof(buf))) return buf;
#endif
    return ".";
}
void setEnv(char const *name, char const *value)
{
#ifdef _WIN32
    SetEnvironmentVariableA(name, value);   // what CreateProcess passes on
    std::string const kv = std::string(name) + "=" + (value ? value : "");
    _putenv(kv.c_str());
#else
    if (value) setenv(name, value, 1);
    else unsetenv(name);
#endif
}
char const *envOr(char const *name, char const *fallback)
{
    char const *v = std::getenv(name);
    return v && *v ? v : fallback;
}

// ------------------------------------------------------------------ the table (data/games.txt)

struct Row
{
    std::string id, detect, engine, flags, pack, prepare, preview, name, by, args;
    bool flag(char const *f) const
    {
        for (auto const &x : split(flags, ',')) if (iequals(trim(x), f)) return true;
        return false;
    }
    bool generic() const { return detect == "*"; }
};
struct Prepare
{
    std::string name, needs, command, notice, env, notes;
    std::string note(char const *key) const
    {
        for (auto const &item : split(notes, ';'))
        {
            auto const eq = item.find('=');
            if (eq != std::string::npos && iequals(trim(item.substr(0, eq)), key)) return trim(item.substr(eq + 1));
        }
        return {};
    }
};

struct Entry : ModSwitchGame
{
    int row = -1;
    std::string detectFile;   // the file that matched (the game's main file)
};

struct State
{
    bool loaded = false;
    std::string table, dataDir, releaseDir, exe, launchCwd;
    Strings argv;
    std::vector<Row> rows;
    std::vector<Prepare> prepares;
    std::vector<Entry> entries;
    bool scanned = false;
    int running = -1, last = -1;
    std::string lastKey;      // id|dir|file of the last game chosen (the state file)
    bool autostart = false;
    Strings extraPaths;
    std::map<int, std::vector<uint8_t>> previews;   // index -> 320x200 image ("" when none)
    // the pending relaunch
    bool pending = false;
    std::string pendingExe, pendingCwd, pendingName;
    Strings pendingArgs;
    // the prepare step
    int preparing = 0;
    int prepareEntry = -1, prepareIndex = -1;
    std::string prepareNotice, prepareLog;
    mutable std::string prepareLastLine;
    time_t prepareStart = 0;
#ifdef _WIN32
    HANDLE prepareProcess = nullptr, prepareJob = nullptr;
#else
    pid_t preparePid = -1;
#endif
} S;

std::string stateFile()
{
    if (!S.dataDir.empty())
    {
        // data/modswitch.cfg when it is there or data/ is writable (no empty file is made just by asking).
        std::string const path = joinPath(S.dataDir, "modswitch.cfg");
        if (isFile(path)) return path;
#ifdef _WIN32
        if (_access(S.dataDir.c_str(), 2) == 0) return path;
#else
        if (access(S.dataDir.c_str(), W_OK) == 0) return path;
#endif
    }
#ifdef _WIN32
    std::string dir = slashes(envOr("APPDATA", "."));
    dir = joinPath(dir, "EDuke VR");
    _mkdir(dir.c_str());
#else
    std::string dir = envOr("XDG_CONFIG_HOME", "");
    if (dir.empty()) dir = joinPath(envOr("HOME", "."), ".config");
    mkdir(dir.c_str(), 0755);
    dir = joinPath(dir, "eduke32-vr");
    mkdir(dir.c_str(), 0755);
#endif
    return joinPath(dir, "modswitch.cfg");
}

void readState()
{
    S.extraPaths.clear();
    S.lastKey.clear();
    S.autostart = false;
    std::string const text = readText(stateFile());
    for (auto line : split(text, '\n'))
    {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        auto const sp = line.find(' ');
        std::string const key = lower(line.substr(0, sp)), value = sp == std::string::npos ? std::string() : trim(line.substr(sp + 1));
        if (key == "path" && !value.empty()) S.extraPaths.push_back(slashes(value));
        else if (key == "last") S.lastKey = value;
        else if (key == "autostart") S.autostart = value == "1";
    }
}
void writeState()
{
    std::string const path = stateFile();
    FILE *f = std::fopen(path.c_str(), "w");
    if (!f) { LOG_F(WARNING, "Mods: cannot write %s.", path.c_str()); return; }
    std::fprintf(f, "# EDuke VR Mods menu (written by the game; \"path DIR\" lines add folders to search for games)\n");
    for (auto const &p : S.extraPaths) std::fprintf(f, "path %s\n", p.c_str());
    if (!S.lastKey.empty()) std::fprintf(f, "last %s\n", S.lastKey.c_str());
    std::fprintf(f, "autostart %d\n", int(S.autostart));
    std::fclose(f);
}

void loadTable()
{
    if (S.loaded) return;
    S.loaded = true;
    S.exe = selfExe();
    std::string const exeDir = dirName(S.exe);
    Strings candidates;
    if (char const *t = std::getenv("EDUKE32_VR_GAMES_TABLE")) candidates.push_back(slashes(t));
    candidates.push_back(joinPath(exeDir, "../data/games.txt"));
    candidates.push_back(joinPath(exeDir, "data/games.txt"));
    candidates.push_back(joinPath(exeDir, "package/vr/games.txt"));
    for (auto const &c : candidates)
        if (isFile(c)) { S.table = canon(c); break; }
    if (S.table.empty())
    {
        LOG_F(INFO, "Mods: no games.txt beside %s; the Mods menu lists nothing.", S.exe.c_str());
        return;
    }
    S.dataDir = dirName(S.table);
    S.releaseDir = dirName(S.dataDir);
    for (auto line : split(readText(S.table), '\n'))
    {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trim(line).empty() || trim(line)[0] == '#') continue;
        auto const f = split(line, '|');
        auto const field = [&](size_t i) { std::string v = i < f.size() ? trim(f[i]) : std::string(); return v == "-" ? std::string() : v; };
        if (f.size() >= 7 && iequals(trim(f[0]), "prepare"))
        {
            Prepare p;
            p.name = field(1); p.needs = field(2); p.command = field(3); p.notice = field(4); p.env = field(5); p.notes = field(6);
            S.prepares.push_back(p);
        }
        else if (f.size() >= 10)
        {
            Row r;
            r.id = field(0); r.detect = field(1); r.engine = field(2); r.flags = field(3); r.pack = field(4);
            r.prepare = field(5); r.preview = field(6); r.name = field(7); r.by = field(8);
            // args may hold "|"? No: the last field is the rest of the line.
            std::string rest;
            for (size_t i = 9; i < f.size(); ++i) rest += (i > 9 ? "|" : "") + f[i];
            r.args = trim(rest);
            S.rows.push_back(r);
        }
    }
    LOG_F(INFO, "Mods: game table %s (%d games, data %s).", S.table.c_str(), int(S.rows.size()), S.dataDir.c_str());
}

// ------------------------------------------------------------------ scanning

char const *const kContentExts[] = { "map", "con", "def", "art", "grp", "zip", "pk3" };
bool contentExt(std::string const &ext)
{
    for (auto e : kContentExts) if (ext == e) return true;
    return false;
}

// The names inside a zip/pk3 (central directory only; nothing is unpacked).
struct ZipEntry { std::string name; uint32_t method, csize, usize, local; };
std::vector<ZipEntry> zipDirectory(std::string const &path)
{
    std::vector<ZipEntry> out;
    FILE *f = std::fopen(path.c_str(), "rb");
    if (!f) return out;
    std::fseek(f, 0, SEEK_END);
    long const size = std::ftell(f);
    long const tail = std::min<long>(size, 65536 + 22);
    std::vector<uint8_t> buf(size_t(tail > 0 ? tail : 0));
    std::fseek(f, size - tail, SEEK_SET);
    if (tail <= 22 || std::fread(buf.data(), 1, buf.size(), f) != buf.size()) { std::fclose(f); return out; }
    auto const u16 = [](uint8_t const *p) { return uint32_t(p[0] | p[1] << 8); };
    auto const u32 = [](uint8_t const *p) { return uint32_t(p[0] | p[1] << 8 | p[2] << 16 | uint32_t(p[3]) << 24); };
    long eocd = -1;
    for (long i = long(buf.size()) - 22; i >= 0; --i)
        if (u32(&buf[size_t(i)]) == 0x06054b50u) { eocd = i; break; }
    if (eocd < 0) { std::fclose(f); return out; }
    uint32_t const count = u16(&buf[size_t(eocd) + 10]), cdSize = u32(&buf[size_t(eocd) + 12]), cdOffset = u32(&buf[size_t(eocd) + 16]);
    if (uint64_t(cdOffset) + cdSize > uint64_t(size)) { std::fclose(f); return out; }   // (a broken or hostile file)
    std::vector<uint8_t> cd(cdSize);
    std::fseek(f, long(cdOffset), SEEK_SET);
    if (std::fread(cd.data(), 1, cd.size(), f) != cd.size()) { std::fclose(f); return out; }
    std::fclose(f);
    size_t at = 0;
    for (uint32_t i = 0; i < count && at + 46 <= cd.size(); ++i)
    {
        uint8_t const *p = &cd[at];
        if (u32(p) != 0x02014b50u) break;
        ZipEntry e;
        e.method = u16(p + 10); e.csize = u32(p + 20); e.usize = u32(p + 24);
        uint32_t const nameLen = u16(p + 28), extraLen = u16(p + 30), commentLen = u16(p + 32);
        e.local = u32(p + 42);
        if (at + 46 + nameLen > cd.size()) break;
        e.name = std::string((char const *)p + 46, nameLen);
        out.push_back(e);
        at += 46 + nameLen + extraLen + commentLen;
    }
    return out;
}
// Counts of Duke content in a zip ("" when none: not a game archive).
std::string zipContent(std::string const &path, int &maps)
{
    maps = 0;
    bool con = false, art = false, grp = false, def = false;
    for (auto const &e : zipDirectory(path))
    {
        std::string const ext = extOf(e.name);
        maps += ext == "map";
        con |= ext == "con"; art |= ext == "art"; grp |= ext == "grp"; def |= ext == "def";
    }
    if (!maps && !con && !art && !grp) return {};
    std::string s;
    auto add = [&](char const *t) { s += s.empty() ? "" : ", "; s += t; };
    if (con) add("scripts");
    if (art) add("art");
    if (def) add("DEF");
    if (grp) add("GRP");
    return s;
}

// A version in a name: "v1.3", "3.03", "5.2.2"; or a folder ending in _566 (5.66).
std::string versionIn(std::string const &s)
{
    std::string best;
    for (size_t i = 0; i < s.size(); ++i)
    {
        if (!std::isdigit((unsigned char)s[i]) || (i && std::isdigit((unsigned char)s[i - 1]))) continue;
        size_t j = i;
        bool dot = false;
        while (j < s.size() && (std::isdigit((unsigned char)s[j]) || (s[j] == '.' && j + 1 < s.size() && std::isdigit((unsigned char)s[j + 1]))))
            dot |= s[j++] == '.';
        if (dot) best = s.substr(i, j - i);
        i = j;
    }
    if (best.empty() && s.size() > 4 && s[s.size() - 4] == '_' && std::isdigit((unsigned char)s[s.size() - 3])
        && std::isdigit((unsigned char)s[s.size() - 2]) && std::isdigit((unsigned char)s.back()))
        best = s.substr(s.size() - 3, 1) + "." + s.substr(s.size() - 2);
    return best;
}
// The name in a folder's .grpinfo ("" none).
std::string grpinfoName(std::string const &dir)
{
    for (auto const &name : listDir(dir))
    {
        if (!endsWithI(name, ".grpinfo")) continue;
        std::string const text = readText(joinPath(dir, name), 1 << 16);
        auto const at = lower(text).find("name");
        if (at == std::string::npos) continue;
        auto const q1 = text.find('"', at), q2 = q1 == std::string::npos ? q1 : text.find('"', q1 + 1);
        if (q2 != std::string::npos) return text.substr(q1 + 1, q2 - q1 - 1);
    }
    return {};
}
// A map or episode readme's "title:", "author:" and "description:" fields (the usual Duke 3D map readme layout).
void readmeInfo(std::string const &dir, std::string &title, std::string &author, std::string &description)
{
    std::string path;
    for (auto const &n : listDir(dir))
        if (lower(n).find("readme") != std::string::npos && (extOf(n) == "txt" || extOf(n).empty()) && isFile(joinPath(dir, n)))
        { path = joinPath(dir, n); break; }
    if (path.empty()) return;
    bool inDescription = false;
    for (auto line : split(readText(path, 1 << 16), '\n'))
    {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto const colon = line.find(':');
        std::string const key = colon == std::string::npos ? std::string() : lower(trim(line.substr(0, colon)));
        bool const field = (colon != std::string::npos && colon < 24 && !key.empty() && key.find(' ') == std::string::npos)
            || key == "e-mail adress" || key == "e-mail address";
        if (field)
        {
            std::string const value = trim(line.substr(colon + 1));
            inDescription = key == "description";
            if (key == "title" && title.empty()) title = value;
            else if ((key == "author" || key == "authors" || key == "by") && author.empty()) author = value;
            else if (inDescription) description = value;
            continue;
        }
        if (inDescription)
        {
            std::string const more = trim(line);
            if (more.empty() || description.size() > 160) inDescription = false;
            else description += " " + more;
        }
    }
    if (description.size() > 200) description = description.substr(0, 197) + "...";
}
std::string prettyName(std::string s)
{
    s = stem(s);
    for (auto &c : s) if (c == '_' || c == '-') c = ' ';
    bool start = true;
    bool anyUpper = false;
    for (char c : s) anyUpper |= std::isupper((unsigned char)c) != 0;
    for (auto &c : s)
    {
        if (start && !anyUpper) c = char(std::toupper((unsigned char)c));
        start = c == ' ';
    }
    return trim(s);
}

std::string engineExe(std::string const &engine)
{
    // Our own name with or without "-amc" (eduke32-vr / eduke32-vr-amc, eduke32-xr / eduke32-xr-amc), beside us.
    std::string dir = dirName(S.exe), name = baseName(S.exe), ext;
    if (endsWithI(name, ".exe")) { ext = name.substr(name.size() - 4); name = name.substr(0, name.size() - 4); }
    if (endsWithI(name, "-amc")) name = name.substr(0, name.size() - 4);
    if (engine == "amc")
    {
        if (char const *o = std::getenv("EDUKE32_VR_BINARY_AMC")) if (*o) return slashes(o);
        name += "-amc";
    }
    return joinPath(dir, name + ext);
}

Prepare const *prepareByName(std::string const &name)
{
    for (auto const &p : S.prepares) if (p.name == name) return &p;
    return nullptr;
}

void addEntry(int row, std::string const &dir, std::string const &file, std::string const &detectFile)
{
    Row const &r = S.rows[size_t(row)];
    std::string const cdir = canon(dir);
    for (auto const &e : S.entries)
    {
        if (e.row == row && e.dir == cdir && e.file == file) return;
        // Duke 3D itself once per GRP (the same file reached through links).
        if (r.flag("single") && e.row == row && !detectFile.empty() && canon(e.detectFile) == canon(detectFile)) return;
    }
    Entry e;
    e.row = row;
    e.id = r.id;
    e.dir = cdir;
    e.file = file;
    e.detectFile = detectFile;
    e.by = r.by;
    std::string const info = grpinfoName(cdir);
    e.version = versionIn(info);
    if (e.version.empty()) e.version = versionIn(baseName(cdir));
    if (e.version.empty()) e.version = versionIn(baseName(dirName(cdir)));
    if (r.generic())
    {
        int maps = 0;
        std::string what;
        if (!file.empty())
        {
            e.name = prettyName(baseName(file));
            if (extOf(file) == "map") { what = "a Duke 3D user map"; maps = 1; }
            else { what = zipContent(file, maps); what = "Duke 3D add-on archive" + (what.empty() ? std::string() : " (" + what + ")"); }
        }
        else
        {
            e.name = !info.empty() ? info : prettyName(baseName(cdir));
            bool con = false, def = false, art = false, grp = false;
            for (auto const &n : listDir(cdir))
            {
                std::string const ext = extOf(n);
                maps += ext == "map"; con |= ext == "con"; def |= ext == "def"; art |= ext == "art"; grp |= ext == "grp" || ext == "zip" || ext == "pk3";
            }
            std::string const mapsDir = findCI(cdir, "maps");
            if (!mapsDir.empty()) for (auto const &n : listDir(mapsDir)) maps += extOf(n) == "map";
            what = "Duke 3D add-on";
            Strings parts;
            if (con) parts.push_back("scripts");
            if (art) parts.push_back("art");
            if (def) parts.push_back("DEF");
            if (grp) parts.push_back("GRP");
            if (!parts.empty())
            {
                what += " (";
                for (size_t i = 0; i < parts.size(); ++i) what += (i ? ", " : "") + parts[i];
                what += ")";
            }
        }
        if (maps > 1) what += ", " + std::to_string(maps) + " maps";
        else if (maps == 1 && extOf(file) != "map") what += ", 1 map";
        e.about = what;
        if (file.empty())
        {
            std::string title, author, description;
            readmeInfo(cdir, title, author, description);
            if (!title.empty() && info.empty()) e.name = title;
            if (!author.empty()) e.by = author;
            if (!description.empty()) e.about = description + " (" + what + ")";
        }
    }
    else
    {
        e.name = r.name;
        e.about = r.flag("duke") ? "A Duke Nukem 3D game" : "An EDuke32 game";
        if (r.id == "duke3d") e.about = "The original game";
        else if (r.id == "worldtour") e.about = "20th Anniversary World Tour: Duke 3D with the fifth episode and its extras";
        else if (r.id == "aa") e.about = "Duke 3D overhaul: new weapons, enemies and episodes";
        else if (r.id == "dukedc") e.about = "Duke 3D add-on episode";
        else if (r.id == "vacation") e.about = "Life's a Beach: Duke 3D add-on episode";
        else if (r.id == "nwinter") e.about = "Duke: Nuclear Winter, a Duke 3D add-on episode";
        else if (r.id == "demonthrone") e.about = "WG Realms: Demon Throne, a fantasy RPG shooter";
        else if (r.id == "amc") e.about = "Story-driven total conversion; its own engine build";
        else if (r.id == "awol") e.about = "Military total conversion of Duke 3D";
        else if (r.id == "fury") e.about = "Commercial shooter on EDuke32";
        else if (r.id == "serioustc") e.about = "Serious Sam: The Build Engine Encounter, a total conversion of Duke 3D";
    }
    // VR support line
    std::string const profile = joinPath(S.dataDir, "games/" + (r.id == "aa" ? std::string("aa") : r.id) + "/vrgame.txt");
    bool const hasProfile = isFile(profile);
    std::string models;
    if (r.pack.compare(0, 6, "built:") == 0)
    {
        std::string const pack = r.pack.substr(6);
        models = isFile(joinPath(S.dataDir, "vrpacks/" + pack + ".zip")) ? "3D weapons built from your files" : "3D weapons built on its first start";
    }
    else if (r.pack == "none") models = "its own 2D weapons";
    else if (r.flag("duke")) models = "Duke's 3D models";
    else models = "3D models from the model set";
    e.vr = (r.flag("duke") ? std::string("Duke's controls") : hasProfile ? std::string("its own profile") : std::string("no profile")) + ", " + models;
    // can it start?
    std::string const exe = engineExe(r.engine);
    if (!isFile(exe))
        e.problem = r.engine == "amc" ? "No AMC Squad engine build here (" + baseName(exe) + ")" : "Game executable missing (" + baseName(exe) + ")";
    S.entries.push_back(e);
}

bool detectRow(Row const &r, std::string const &dir, std::string &matched)
{
    for (auto const &alt : split(r.detect, ','))
    {
        bool all = true;
        std::string first;
        for (auto const &part : split(alt, '+'))
        {
            std::string const p = findCI(dir, trim(part));
            if (p.empty() || !isFile(p)) { all = false; break; }
            if (first.empty()) first = p;
        }
        if (all && !first.empty()) { matched = first; return true; }
    }
    return false;
}
int genericRow()
{
    for (size_t i = 0; i < S.rows.size(); ++i) if (S.rows[i].generic()) return int(i);
    return -1;
}

bool pruned(std::string const &name)
{
    if (name.empty() || name[0] == '.') return true;
    static char const *const skip[] = { "data", "linux", "linux-arm64", "windows", "voxelbuilder", "licenses", "lib",
                                        "screenshots", "saves", "texturecache", "autoload" };
    for (auto s : skip) if (iequals(name, s)) return true;
    return false;
}
// Duke 3D content directly in a folder (a custom game content directory): maps, CON, DEF, ART, GRP, game zips.
bool genericFolder(std::string const &dir)
{
    for (auto const &n : listDir(dir))
    {
        std::string const ext = extOf(n), p = joinPath(dir, n);
        if (!contentExt(ext) || !isFile(p)) continue;
        if (ext == "zip" || ext == "pk3") { int maps; if (zipContent(p, maps).empty()) continue; }
        if (iequals(n, "DUKE3D.GRP")) continue;
        return true;
    }
    std::string const maps = findCI(dir, "maps");
    if (!maps.empty() && isDir(maps))
        for (auto const &n : listDir(maps)) if (extOf(n) == "map") return true;
    return false;
}

std::set<std::string> visited;

bool matchRows(std::string const &dir)
{
    bool any = false;
    for (size_t i = 0; i < S.rows.size(); ++i)
    {
        std::string matched;
        if (!S.rows[i].generic() && detectRow(S.rows[i], dir, matched)) { addEntry(int(i), dir, "", matched); any = true; }
    }
    return any;
}
// Loose files of Duke content in a top folder (the play folder, a user's folder): maps and episode archives.
void looseFiles(std::string const &dir)
{
    int const g = genericRow();
    if (g < 0) return;
    for (auto const &n : listDir(dir))
    {
        std::string const ext = extOf(n), p = joinPath(dir, n);
        if (!isFile(p)) continue;
        if (ext == "map") addEntry(g, dir, canon(p), canon(p));
        else if (ext == "zip" || ext == "pk3" || ext == "grp")
        {
            // Not EDuke VR's own downloads (the release, Voxel Duke) nor a known game's GRP.
            std::string const l = lower(n);
            if (l.compare(0, 8, "eduke-vr") == 0 || l.compare(0, 9, "eduke32-v") == 0 || l == "voxel_duke3d.zip") continue;
            bool known = false;
            for (auto const &r : S.rows)
                if (!r.generic()) for (auto const &alt : split(r.detect, ',')) known |= iequals(trim(split(alt, '+')[0]), n);
            if (known) continue;
            int maps;
            if (ext != "grp" && zipContent(p, maps).empty()) continue;
            addEntry(g, dir, canon(p), canon(p));
        }
    }
}
void scanFolder(std::string const &dir, int depth, int maxDepth)
{
    std::string const c = canon(dir);
    if (!isDir(c) || visited.count(c) || under(c, S.dataDir)) return;
    visited.insert(c);
    // A game in a folder is that game (its subfolders are its data), except the top folder: games around a GRP
    // put beside play.sh are still searched.
    if (matchRows(c) && depth > 0) return;
    if (depth > 0 && genericFolder(c))
    {
        int const g = genericRow();
        if (g >= 0) addEntry(g, c, "", "");
        return;
    }
    if (depth >= maxDepth) return;
    for (auto const &n : listDir(c))
        if (!pruned(n)) scanFolder(joinPath(c, n), depth + 1, maxDepth);
}
void scanRoot(std::string const &dir, int maxDepth)
{
    std::string const c = canon(dir);
    if (!isDir(c) || under(c, S.dataDir)) return;
    looseFiles(c);
    scanFolder(c, 0, maxDepth);
}

std::string userDukeDir()
{
#ifdef _WIN32
    return {};
#else
    std::string dir = envOr("XDG_CONFIG_HOME", "");
    if (dir.empty()) dir = joinPath(envOr("HOME", "."), ".config");
    return joinPath(dir, "eduke32");
#endif
}

// ------------------------------------------------------------------ command lines

// The Duke GRP an entry runs on: its own folder's, data/grp/, then the first Duke 3D found.
std::string dukeGrpFor(Entry const &e)
{
    if (!e.file.empty() || !e.dir.empty())
    {
        std::string const own = findCI(e.dir, "DUKE3D.GRP");
        if (!own.empty() && isFile(own)) return canon(own);
    }
    std::string const bundled = findCI(S.dataDir, "grp/DUKE3D.GRP");
    if (!bundled.empty()) return canon(bundled);
    // A game that wants the Atomic Edition (flag "atomic": Serious Sam TC) takes a Duke 3D found away from World Tour's
    // files first (the GRPs cannot be told apart by size; World Tour's folder can).
    if (e.row >= 0 && S.rows[size_t(e.row)].flag("atomic"))
        for (auto const &x : S.entries)
            if (x.id == "duke3d" && !x.detectFile.empty() && findCI(x.dir, "EPISODE5BOSS.CON").empty()) return canon(x.detectFile);
    for (auto const &x : S.entries)
        if (x.id == "duke3d" && !x.detectFile.empty()) return canon(x.detectFile);
    for (auto const &x : S.entries)
        if (x.id == "worldtour" && !x.detectFile.empty()) return canon(x.detectFile);
    return {};
}

// Only the GRP exposed: data/local/grp/DUKE3D.GRP, a link to it (made unless dry). "" when it cannot be made.
std::string linkGrp(std::string const &grp, bool dry)
{
    std::string const dir = joinPath(S.dataDir, "local/grp"), link = joinPath(dir, "DUKE3D.GRP");
    if (dry) return dir;
    if (canon(link) == canon(grp) && isFile(link)) return dir;
#ifdef _WIN32
    _mkdir(joinPath(S.dataDir, "local").c_str());
    _mkdir(dir.c_str());
    DeleteFileA(link.c_str());
    typedef BOOLEAN(WINAPI * CreateSymbolicLinkA_t)(LPCSTR, LPCSTR, DWORD);
    auto const symlink = (CreateSymbolicLinkA_t)(void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "CreateSymbolicLinkA");
    if (symlink && symlink(link.c_str(), grp.c_str(), 0x2 /* ALLOW_UNPRIVILEGED_CREATE */)) return dir;
    if (CreateHardLinkA(link.c_str(), grp.c_str(), nullptr)) return dir;
    return {};
#else
    mkdir(joinPath(S.dataDir, "local").c_str(), 0755);
    mkdir(dir.c_str(), 0755);
    unlink(link.c_str());
    return symlink(grp.c_str(), link.c_str()) == 0 ? dir : std::string();
#endif
}

Strings python()
{
#ifdef _WIN32
    char buf[MAX_PATH];
    if (SearchPathA(nullptr, "py.exe", nullptr, sizeof(buf), buf, nullptr)) return { "py", "-3" };
    return { "python" };
#else
    return { "python3" };
#endif
}

bool hasCon(std::string const &dir)
{
    for (auto const &n : listDir(dir)) if (extOf(n) == "con") return true;
    return false;
}

// A custom content folder made for DOS or Windows names its files in any case (Shaky Grounds' "USER.con"), while
// the game asks for "USER.CON", and Linux file names are case-sensitive: the folder is played through a folder of
// links holding each of its files under its own name, in capitals and in small letters (data/local/content/).
// Windows needs none (the folder itself).
std::string caseOverlay(std::string const &dir)
{
#ifdef _WIN32
    return dir;
#else
    std::string name = baseName(dir);
    for (auto &c : name) if (!std::isalnum((unsigned char)c)) c = '_';
    unsigned hash = 5381;
    for (char c : dir) hash = hash * 33 + (unsigned char)c;
    std::string const root = joinPath(S.dataDir, "local/content");
    mkdir(joinPath(S.dataDir, "local").c_str(), 0755);
    mkdir(root.c_str(), 0755);
    char suffix[16];
    std::snprintf(suffix, sizeof(suffix), "-%08x", hash);
    std::string const overlay = joinPath(root, name + suffix);
    mkdir(overlay.c_str(), 0755);
    if (!isDir(overlay)) return dir;
    for (auto const &n : listDir(overlay)) unlink(joinPath(overlay, n).c_str());   // links only
    // Real names first: where two files differ only in case, each keeps its own.
    for (auto const &n : listDir(dir))
        if (symlink(joinPath(dir, n).c_str(), joinPath(overlay, n).c_str()) != 0 && errno != EEXIST) return dir;
    std::string upper = "", low = "";
    for (auto const &n : listDir(dir))
    {
        upper = n; low = n;
        for (auto &c : upper) c = char(std::toupper((unsigned char)c));
        for (auto &c : low) c = char(std::tolower((unsigned char)c));
        std::string const target = joinPath(dir, n);
        for (auto const &alias : { upper, low })
            if (symlink(target.c_str(), joinPath(overlay, alias).c_str()) != 0 && errno != EEXIST)
                return dir;
    }
    return overlay;
#endif
}

// Expands one template word. dry: no side effects (no link made); the GRP then appears as its own path.
void expandWord(Entry const &e, Row const &r, std::string const &w, std::string const &packArg, bool dry, Strings &out)
{
    if (w == "{pack}")
    {
        if (!packArg.empty()) { out.push_back("-vrpack"); out.push_back(packArg); }
        return;
    }
    if (w == "{python}") { for (auto const &p : python()) out.push_back(p); return; }
    if (w == "{localdata}")
    {
        std::string const local = joinPath(S.dataDir, "local/duke3d");
        if (isFile(joinPath(local, "vr-local.def"))) { out.push_back("-j"); out.push_back(local); out.push_back("-mh"); out.push_back("vr-local.def"); }
        return;
    }
    if (w == "{hitfeedback}")
    {
        std::string const mod = joinPath(S.dataDir, "mods/hitfeedback");
        bool const ownCon = r.generic() && ((e.file.empty() && hasCon(e.dir)) || (!e.file.empty() && extOf(e.file) != "map"));
        if (!ownCon && std::strcmp(envOr("EDUKE32_VR_HITFEEDBACK", "1"), "0") && isFile(joinPath(mod, "hitfeedback.con")))
        { out.push_back("-j"); out.push_back(mod); out.push_back("-mx"); out.push_back("hitfeedback.con"); }
        return;
    }
    if (w == "{dukegrp}" || w == "{linkgrp}")
    {
        std::string const grp = w == "{linkgrp}" ? canon(e.detectFile) : dukeGrpFor(e);
        if (grp.empty()) return;   // EDuke32 finds an installed copy itself
        if (w == "{dukegrp}" && dirName(grp) == e.dir) { out.push_back("-gamegrp"); out.push_back(dry ? grp : baseName(grp)); return; }
        std::string const bundled = canon(joinPath(S.dataDir, "grp"));
        if (dirName(grp) == bundled) { out.push_back("-j"); out.push_back(bundled); out.push_back("-gamegrp"); out.push_back(dry ? grp : baseName(grp)); return; }
        if (dry) { out.push_back("-gamegrp"); out.push_back(grp); return; }
        std::string const dir = linkGrp(grp, false);
        if (!dir.empty()) { out.push_back("-j"); out.push_back(dir); out.push_back("-gamegrp"); out.push_back("DUKE3D.GRP"); }
        else { out.push_back("-j"); out.push_back(dirName(grp)); out.push_back("-gamegrp"); out.push_back(baseName(grp)); }
        return;
    }
    if (w == "{content}")
    {
        if (!e.file.empty())
        {
            std::string const ext = extOf(e.file);
            if (ext == "map") { out.push_back("-j"); out.push_back(dirName(e.file)); out.push_back("-map"); out.push_back(baseName(e.file)); }
            else { out.push_back("-g"); out.push_back(e.file); }
            return;
        }
        out.push_back("-j"); out.push_back(dry ? e.dir : caseOverlay(e.dir));
        Strings cons, defs;
        bool stockCon = false;
        for (auto const &n : listDir(e.dir))
        {
            std::string const ext = extOf(n);
            if ((ext == "grp" || ext == "zip" || ext == "pk3") && !iequals(n, "DUKE3D.GRP")) { out.push_back("-g"); out.push_back(joinPath(e.dir, n)); }
            if (ext == "con")
            {
                cons.push_back(n);
                // The game's own script names: a copy in the folder replaces the game's (USER.CON of a custom episode).
                stockCon |= iequals(n, "GAME.CON") || iequals(n, "EDUKE.CON") || iequals(n, "USER.CON") || iequals(n, "DEFS.CON");
            }
            if (ext == "def" && !iequals(n, "duke3d.def")) defs.push_back(n);
        }
        // EDuke32 picks up the stock script names in the folder itself; a single other CON is the add-on's main script.
        if (!stockCon && cons.size() == 1) { out.push_back("-x"); out.push_back(cons[0]); }
        if (defs.size() == 1) { out.push_back("-mh"); out.push_back(defs[0]); }
        return;
    }
    std::string v = w;
    v = replaceAll(v, "{data}", S.dataDir);
    v = replaceAll(v, "{release}", S.releaseDir);
    v = replaceAll(v, "{dir}", e.dir);
    v = replaceAll(v, "{file}", e.file);
    out.push_back(v);
}

std::string packFor(Row const &r)
{
    if (r.pack == "none") return "none";
    if (r.pack.compare(0, 6, "built:") == 0)
    {
        std::string const pack = r.pack.substr(6);
        return isFile(joinPath(S.dataDir, "vrpacks/" + pack + ".zip")) || isDir(joinPath(S.dataDir, "vrpacks/" + pack)) ? pack : "none";
    }
    return {};
}

Strings buildArgs(Entry const &e, bool dry)
{
    Row const &r = S.rows[size_t(e.row)];
    Strings out;
    std::string const pack = packFor(r);
    for (auto const &w : words(r.args)) expandWord(e, r, w, pack, dry, out);
    if (!dry)
    {
        // How the player runs EDuke32 carries over (settings in the start folder, no logos, no sound...); what
        // chooses or starts a game (GRPs, maps, episodes, servers) does not.
        static char const *const keep[] = { "-usecwd", "-nologo", "-noautoload", "-ns", "-nm", "-forcegl" };
        for (size_t i = 1; i < S.argv.size(); ++i)
            for (auto k : keep)
                if (iequals(S.argv[i], k) && std::find(out.begin(), out.end(), S.argv[i]) == out.end()) out.push_back(S.argv[i]);
    }
    return out;
}

// What identifies a command line: the folders it adds and the game files it names (realpaths), leaving out
// EDuke VR's own data folder (profiles, mods, packs) and the switches that do not choose a game.
std::set<std::string> argKeys(Strings const &args)
{
    std::set<std::string> keys;
    Strings jdirs;
    for (size_t i = 0; i + 1 < args.size(); ++i)
    {
        std::string const &a = args[i];
        std::string const la = lower(a);
        if (la == "-j")
        {
            std::string const d = canon(args[i + 1]);
            jdirs.push_back(d);
            if (!under(d, S.dataDir)) keys.insert("d:" + d);
            ++i;
        }
        else if (la == "-gamegrp" || la == "-grp" || la == "-g" || la == "-x" || la == "-mx" || la == "-h" || la == "-mh" || la == "-map")
        {
            std::string const name = args[i + 1];
            std::string path;
            if (isAbsolute(name) && isFile(name)) path = name;
            else
                for (auto it = jdirs.rbegin(); it != jdirs.rend() && path.empty(); ++it)
                {
                    std::string const p = findCI(*it, name);
                    if (!p.empty() && isFile(p)) path = p;
                }
            if (path.empty() && isFile(name)) path = name;
            if (!path.empty())
            {
                std::string const c = canon(path);
                if (!under(c, S.dataDir) || under(canon(dirName(path)), canon(joinPath(S.dataDir, "local/grp"))) || under(c, canon(joinPath(S.dataDir, "grp"))))
                    keys.insert("f:" + c);
            }
            ++i;
        }
    }
    return keys;
}

void findRunning()
{
    S.running = -1;
    if (char const *marker = std::getenv("EDUKE32_VR_GAME"))
    {
        auto const f = split(marker, '|');
        for (size_t i = 0; i < S.entries.size(); ++i)
            if (f.size() >= 2 && S.entries[i].id == f[0] && S.entries[i].dir == f[1] && (f.size() < 3 || S.entries[i].file == f[2]))
            { S.running = int(i); break; }
        if (S.running >= 0) { S.entries[size_t(S.running)].running = true; return; }
    }
    Strings argv(S.argv.size() > 1 ? S.argv.begin() + 1 : S.argv.end(), S.argv.end());
    auto const current = argKeys(argv);
    size_t best = 0;
    for (size_t i = 0; i < S.entries.size(); ++i)
    {
        auto const keys = argKeys(buildArgs(S.entries[i], true));
        if (keys.empty() || keys.size() <= best) continue;
        bool all = true;
        for (auto const &k : keys) all &= current.count(k) != 0;
        if (all) { best = keys.size(); S.running = int(i); }
    }
    if (S.running < 0 && current.empty())
    {
        // No game named on the command line (plain play.sh): Duke 3D, from the GRP the engine found itself.
        std::string loaded;
        if (g_selectedGrp && g_selectedGrp->filename)
        {
            char *where = nullptr;
            if (findfrompath(g_selectedGrp->filename, &where) == 0 && where) { loaded = canon(where); Xfree(where); }
            else if (isFile(g_selectedGrp->filename)) loaded = canon(g_selectedGrp->filename);
        }
        for (size_t i = 0; i < S.entries.size() && !loaded.empty(); ++i)
            if (S.entries[i].id == "duke3d" && canon(S.entries[i].detectFile) == loaded) { S.running = int(i); break; }
    }
    if (S.running >= 0) S.entries[size_t(S.running)].running = true;
}

// A start that names no game (play.sh without data/grp/DUKE3D.GRP): EDuke32 plays the Duke 3D it finds.
bool plainStart()
{
    Strings argv(S.argv.size() > 1 ? S.argv.begin() + 1 : S.argv.end(), S.argv.end());
    return argKeys(argv).empty();
}

std::string keyOf(Entry const &e) { return e.id + "|" + e.dir + "|" + e.file; }

void doScan()
{
    loadTable();
    readState();
    S.entries.clear();
    S.previews.clear();
    visited.clear();
    S.running = S.last = -1;
    if (S.rows.empty()) { S.scanned = true; return; }
    // The play folder (the release unpacked beside the games), folders the player added, Duke's own data folder,
    // then the game's search paths (only the folders themselves: Steam and GOG installs, -j folders).
    scanRoot(S.releaseDir, 3);
    for (auto const &p : S.extraPaths) scanRoot(p, 3);
    std::string const user = userDukeDir();
    if (!user.empty()) scanRoot(user, 1);
    for (char *p = listsearchpath(1); p; p = listsearchpath(0))
    {
        std::string const c = canon(slashes(p));
        if (!isDir(c) || visited.count(c) || under(c, S.dataDir)) continue;
        visited.insert(c);
        matchRows(c);
    }
    // Duke in EDuke VR's own data/grp folder (the documented place), which the scans above leave out.
    {
        std::string const own = joinPath(S.dataDir, "grp");
        for (size_t i = 0; i < S.rows.size(); ++i)
        {
            std::string matched;
            if (S.rows[i].id != "duke3d" || !detectRow(S.rows[i], own, matched)) continue;
            bool have = false;
            for (auto const &e : S.entries) have |= e.id == "duke3d" && canon(e.detectFile) == canon(matched);
            if (!have) addEntry(int(i), own, "", matched);
        }
    }
    // Duke's add-ons and the generic content need the Duke GRP: say so when there is none.
    bool const haveDuke = !dukeGrpFor(Entry()).empty();
    for (auto &e : S.entries)
    {
        Row const &r = S.rows[size_t(e.row)];
        if (!haveDuke && e.problem.empty() && r.args.find("{dukegrp}") != std::string::npos && findCI(e.dir, "DUKE3D.GRP").empty())
            e.vr += "; needs Duke 3D's DUKE3D.GRP (EDuke32 looks for an installed one)";
    }
    // Alphabetical (Duke 3D and its add-ons sort together), the same name told apart by where it is.
    std::stable_sort(S.entries.begin(), S.entries.end(), [](Entry const &a, Entry const &b) { return lower(a.name) < lower(b.name); });
    // Same names: say where each is.
    {
        std::map<std::string, int> counts;
        for (auto const &e : S.entries) ++counts[e.name];
        for (auto &e : S.entries)
        {
            if (counts[e.name] <= 1) continue;
            std::string where = baseName(e.file.empty() ? e.dir : dirName(e.file));
            if (e.id == "duke3d" && !findCI(e.dir, "EPISODE5BOSS.CON").empty()) where = "World Tour";
            e.name += " (" + where + ")";
        }
    }
    findRunning();
    for (size_t i = 0; i < S.entries.size(); ++i)
        if (keyOf(S.entries[i]) == S.lastKey) S.last = int(i);
    S.scanned = true;
    LOG_F(INFO, "Mods: %d games found (running: %s, last chosen: %s).", int(S.entries.size()),
          S.running >= 0 ? S.entries[size_t(S.running)].name.c_str() : "unknown", S.last >= 0 ? S.entries[size_t(S.last)].name.c_str() : "none");
    for (auto const &e : S.entries)
        LOG_F(INFO, "Mods:   %-10s %s%s  [%s%s%s]%s%s", e.id.c_str(), e.name.c_str(), e.running ? " (running)" : "", e.dir.c_str(),
              e.file.empty() ? "" : " ", e.file.empty() ? "" : baseName(e.file).c_str(), e.problem.empty() ? "" : " -- ", e.problem.c_str());
}

// ------------------------------------------------------------------ previews

struct Source
{
    enum Kind { Folder, Grp, Zip } kind;
    std::string path;
    struct Item { std::string name; uint32_t offset, size, csize, method; };
    std::vector<Item> items;   // archives only
};
Source openSource(std::string const &path)
{
    Source s{ Source::Folder, path, {} };
    if (isDir(path)) return s;
    FILE *f = std::fopen(path.c_str(), "rb");
    if (!f) return s;
    char magic[16] = {};
    size_t const got = std::fread(magic, 1, 16, f);
    if (got >= 16 && !std::memcmp(magic, "KenSilverman", 12))
    {
        s.kind = Source::Grp;
        int32_t const count = int32_t(uint8_t(magic[12]) | uint8_t(magic[13]) << 8 | uint8_t(magic[14]) << 16 | uint32_t(uint8_t(magic[15])) << 24);
        if (count > 0 && count < 1000000)
        {
            std::vector<uint8_t> dir(size_t(count) * 16);
            if (std::fread(dir.data(), 1, dir.size(), f) == dir.size())
            {
                uint32_t offset = 16 + uint32_t(count) * 16;
                for (int32_t i = 0; i < count; ++i)
                {
                    uint8_t const *p = &dir[size_t(i) * 16];
                    std::string name((char const *)p, strnlen((char const *)p, 12));
                    uint32_t const size = uint32_t(p[12] | p[13] << 8 | p[14] << 16 | uint32_t(p[15]) << 24);
                    s.items.push_back({ name, offset, size, size, 0 });
                    offset += size;
                }
            }
        }
    }
    else if (got >= 4 && magic[0] == 'P' && magic[1] == 'K')
    {
        s.kind = Source::Zip;
        for (auto const &e : zipDirectory(path)) s.items.push_back({ e.name, e.local, e.usize, e.csize, e.method });
    }
    std::fclose(f);
    if (s.kind == Source::Folder) s.path.clear();   // not a game archive
    return s;
}
// A file's bytes from a source (name matched without regard to case; folders: a relative path).
bool readFrom(Source const &s, std::string const &name, std::vector<uint8_t> &out)
{
    out.clear();
    if (s.path.empty()) return false;
    if (s.kind == Source::Folder)
    {
        std::string const p = findCI(s.path, name);
        if (p.empty() || !isFile(p)) return false;
        std::string const text = readText(p, size_t(1) << 30);
        out.assign(text.begin(), text.end());
        return !out.empty();
    }
    for (auto const &item : s.items)
    {
        if (!iequals(item.name, name)) continue;
        FILE *f = std::fopen(s.path.c_str(), "rb");
        if (!f) return false;
        uint32_t offset = item.offset;
        if (s.kind == Source::Zip)
        {
            uint8_t local[30];
            std::fseek(f, long(item.offset), SEEK_SET);
            if (std::fread(local, 1, 30, f) != 30) { std::fclose(f); return false; }
            offset = item.offset + 30 + uint32_t(local[26] | local[27] << 8) + uint32_t(local[28] | local[29] << 8);
        }
        std::fseek(f, 0, SEEK_END);
        uint64_t const fileSize = uint64_t(std::max(0l, std::ftell(f)));
        if (uint64_t(offset) + item.csize > fileSize || item.size > (1u << 29)) { std::fclose(f); return false; }
        std::vector<uint8_t> raw(item.csize);
        std::fseek(f, long(offset), SEEK_SET);
        bool const ok = std::fread(raw.data(), 1, raw.size(), f) == raw.size();
        std::fclose(f);
        if (!ok) return false;
        if (s.kind == Source::Grp || item.method == 0) { out.swap(raw); return true; }
        if (item.method != 8) return false;
        out.resize(item.size);
        size_t const n = tinfl_decompress_mem_to_mem(out.data(), out.size(), raw.data(), raw.size(), TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
        if (n != item.size) { out.clear(); return false; }
        return true;
    }
    return false;
}
Strings artNames(Source const &s)
{
    Strings names;
    if (s.path.empty()) return names;
    if (s.kind == Source::Folder)
    {
        for (auto const &n : listDir(s.path))
            if (endsWithI(n, ".art") && lower(n).compare(0, 5, "tiles") == 0) names.push_back(n);
    }
    else
        for (auto const &item : s.items)
            if (endsWithI(item.name, ".art") && lower(item.name).compare(0, 5, "tiles") == 0 && item.name.find('/') == std::string::npos)
                names.push_back(item.name);
    return names;
}

// Part of a file stored plainly (a folder's file, a GRP entry, a stored zip entry). False: not possible that way.
bool readPart(Source const &s, std::string const &name, size_t at, size_t len, std::vector<uint8_t> &out)
{
    std::string path = s.path;
    size_t base = 0, size = 0;
    if (s.kind == Source::Folder)
    {
        path = findCI(s.path, name);
        struct stat st;
        if (path.empty() || !statPath(path, st)) return false;
        size = size_t(st.st_size);
    }
    else
    {
        Source::Item const *found = nullptr;
        for (auto const &item : s.items) if (iequals(item.name, name)) { found = &item; break; }
        if (!found || (s.kind == Source::Zip && found->method != 0)) return false;
        base = found->offset;
        size = found->size;
        if (s.kind == Source::Zip)
        {
            FILE *f = std::fopen(s.path.c_str(), "rb");
            uint8_t local[30];
            if (!f) return false;
            std::fseek(f, long(found->offset), SEEK_SET);
            bool const ok = std::fread(local, 1, 30, f) == 30;
            std::fclose(f);
            if (!ok) return false;
            base = found->offset + 30 + uint32_t(local[26] | local[27] << 8) + uint32_t(local[28] | local[29] << 8);
        }
    }
    if (at + len > size) return false;
    FILE *f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    out.resize(len);
    std::fseek(f, long(base + at), SEEK_SET);
    bool const ok = std::fread(out.data(), 1, len, f) == len;
    std::fclose(f);
    return ok;
}

struct Rgb { int w = 0, h = 0; std::vector<uint8_t> px; };   // 3 bytes a pixel, row-major

bool tileFrom(std::vector<Source> const &sources, int tile, Rgb &out)
{
    // The palette first (the first source with one).
    uint8_t pal[768];
    bool havePal = false;
    std::vector<uint8_t> buf;
    for (auto const &s : sources)
    {
        if (readFrom(s, "PALETTE.DAT", buf) && buf.size() >= 768)
        { for (int i = 0; i < 768; ++i) pal[i] = uint8_t(std::min(255, buf[size_t(i)] * 4)); havePal = true; break; }
        if (readFrom(s, "palette/basepalette_000.raw", buf) && buf.size() >= 768)
        { std::memcpy(pal, buf.data(), 768); havePal = true; break; }
    }
    if (!havePal) return false;
    for (auto const &s : sources)
        for (auto const &name : artNames(s))
        {
            // Only the parts needed (the header, the size table, the tile) where the file is stored plainly; a
            // compressed zip entry is unpacked whole (Ion Fury's one ART file, once per picture).
            std::vector<uint8_t> whole;
            bool wholeTried = false;
            auto const get = [&](size_t at, size_t len, std::vector<uint8_t> &out) {
                if (readPart(s, name, at, len, out)) return true;
                if (!wholeTried) { wholeTried = true; readFrom(s, name, whole); }
                if (whole.size() < at + len) return false;
                out.assign(whole.begin() + long(at), whole.begin() + long(at + len));
                return true;
            };
            std::vector<uint8_t> head;
            if (!get(0, 24, head)) continue;
            size_t const base = !std::memcmp(head.data(), "BUILDART", 8) ? 8 : 0;
            auto const i32 = [&](std::vector<uint8_t> const &b, size_t at) { return int32_t(b[at] | b[at + 1] << 8 | b[at + 2] << 16 | uint32_t(b[at + 3]) << 24); };
            if (i32(head, base) != 1) continue;
            int32_t const first = i32(head, base + 8), last = i32(head, base + 12);
            if (tile < first || tile > last || first < 0 || last < first || int64_t(last) - first > 100000) continue;
            int32_t const count = last - first + 1;
            size_t const sizes = base + 16, table = sizes + size_t(count) * 8;
            std::vector<uint8_t> dims;
            if (!get(sizes, size_t(count) * 4, dims)) continue;
            auto const i16 = [&](size_t at) { return int(int16_t(dims[at] | dims[at + 1] << 8)); };
            size_t offset = table;
            for (int32_t t = 0; t < tile - first; ++t)
                offset += size_t(std::max(0, i16(size_t(t) * 2))) * size_t(std::max(0, i16(size_t(count) * 2 + size_t(t) * 2)));
            int const w = i16(size_t(tile - first) * 2), h = i16(size_t(count) * 2 + size_t(tile - first) * 2);
            std::vector<uint8_t> px;
            if (w <= 0 || h <= 0 || w > 8192 || h > 8192 || !get(offset, size_t(w) * size_t(h), px)) continue;
            out.w = w; out.h = h;
            out.px.resize(size_t(w) * size_t(h) * 3);
            for (int x = 0; x < w; ++x)
                for (int y = 0; y < h; ++y)
                {
                    uint8_t const c = px[size_t(x) * size_t(h) + size_t(y)];
                    uint8_t *d = &out.px[(size_t(y) * size_t(w) + size_t(x)) * 3];
                    if (c == 255) d[0] = d[1] = d[2] = 0;
                    else { d[0] = pal[c * 3]; d[1] = pal[c * 3 + 1]; d[2] = pal[c * 3 + 2]; }
                }
            return true;
        }
    return false;
}
bool imageFrom(std::vector<uint8_t> const &file, Rgb &out)
{
    int32_t w = 0, h = 0;
    kpgetdim((char const *)file.data(), int32_t(file.size()), &w, &h);
    if (w <= 0 || h <= 0 || w > 8192 || h > 8192) return false;
    std::vector<uint32_t> bgra(size_t(w) * size_t(h));
    if (kprender((char const *)file.data(), int32_t(file.size()), (intptr_t)bgra.data(), w * 4, w, h) < 0) return false;
    out.w = w; out.h = h;
    out.px.resize(size_t(w) * size_t(h) * 3);
    for (size_t i = 0; i < bgra.size(); ++i)
    {
        uint8_t const *p = (uint8_t const *)&bgra[i];
        out.px[i * 3] = p[2]; out.px[i * 3 + 1] = p[1]; out.px[i * 3 + 2] = p[0];
    }
    return true;
}
// Fit into 320x200 (letterboxed, area-averaged) in the running game's palette.
void toPreview(Rgb const &img, uint8_t *dst)
{
    int const black = paletteGetClosestColor(0, 0, 0);
    std::memset(dst, black, 320 * 200);
    double const scale = std::min(320.0 / img.w, 200.0 / img.h);
    int const w = std::max(1, int(img.w * scale)), h = std::max(1, int(img.h * scale));
    int const x0 = (320 - w) / 2, y0 = (200 - h) / 2;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
        {
            int const sx0 = int(x / scale), sy0 = int(y / scale);
            int const sx1 = std::max(sx0 + 1, std::min(img.w, int((x + 1) / scale))), sy1 = std::max(sy0 + 1, std::min(img.h, int((y + 1) / scale)));
            unsigned r = 0, g = 0, b = 0, n = 0;
            for (int sy = sy0; sy < sy1 && sy < img.h; ++sy)
                for (int sx = sx0; sx < sx1 && sx < img.w; ++sx)
                {
                    uint8_t const *p = &img.px[(size_t(sy) * size_t(img.w) + size_t(sx)) * 3];
                    r += p[0]; g += p[1]; b += p[2]; ++n;
                }
            if (n) dst[(y0 + y) * 320 + x0 + x] = uint8_t(paletteGetClosestColor(int(r / n), int(g / n), int(b / n)));
        }
}

std::vector<Source> sourcesFor(Entry const &e)
{
    std::vector<Source> out;
    auto add = [&](std::string const &p) {
        if (p.empty()) return;
        for (auto const &s : out) if (s.path == p) return;
        Source s = openSource(p);
        if (!s.path.empty()) out.push_back(s);
    };
    std::string const duke = dukeGrpFor(e);
    if (!e.file.empty()) add(e.file);
    if (!e.detectFile.empty() && !iequals(baseName(e.detectFile), "DUKE3D.GRP") && extOf(e.detectFile) != "con") add(e.detectFile);
    if (e.file.empty())
    {
        add(e.dir);
        std::string const tiles = findCI(e.dir, "TILES");
        if (!tiles.empty() && isDir(tiles)) add(tiles);
        // The game's own subfolders it plays from (-j "{dir}/WGR2": Demon Throne's art and palette).
        for (auto const &w : words(S.rows[size_t(e.row)].args))
            if (w.compare(0, 6, "{dir}/") == 0)
            {
                std::string const sub = findCI(e.dir, w.substr(6));
                if (!sub.empty() && isDir(sub)) add(sub);
            }
        for (auto const &n : listDir(e.dir))
        {
            std::string const ext = extOf(n), p = joinPath(e.dir, n);
            if ((ext == "grp" || ext == "zip" || ext == "pk3") && !iequals(n, "DUKE3D.GRP") && isFile(p)) add(p);
        }
    }
    if (!e.detectFile.empty() && iequals(baseName(e.detectFile), "DUKE3D.GRP")) add(canon(e.detectFile));
    else if (S.rows[size_t(e.row)].flag("duke") || S.rows[size_t(e.row)].args.find("{dukegrp}") != std::string::npos) add(duke);
    return out;
}

// The picture fitted into 320x200 (letterboxed, area-averaged), in RGB.
Rgb fitted(Rgb const &img)
{
    Rgb out;
    out.w = 320; out.h = 200;
    out.px.assign(320 * 200 * 3, 0);
    double const scale = std::min(320.0 / img.w, 200.0 / img.h);
    int const w = std::max(1, std::min(320, int(img.w * scale))), h = std::max(1, std::min(200, int(img.h * scale)));
    int const x0 = (320 - w) / 2, y0 = (200 - h) / 2;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
        {
            int const sx0 = int(x / scale), sy0 = int(y / scale);
            int const sx1 = std::max(sx0 + 1, std::min(img.w, int((x + 1) / scale))), sy1 = std::max(sy0 + 1, std::min(img.h, int((y + 1) / scale)));
            unsigned c[3] = {}, n = 0;
            for (int sy = sy0; sy < sy1 && sy < img.h; ++sy)
                for (int sx = sx0; sx < sx1 && sx < img.w; ++sx, ++n)
                    for (int k = 0; k < 3; ++k) c[k] += img.px[(size_t(sy) * size_t(img.w) + size_t(sx)) * 3 + size_t(k)];
            if (n) for (int k = 0; k < 3; ++k) out.px[(size_t(y0 + y) * 320 + size_t(x0 + x)) * 3 + size_t(k)] = uint8_t(c[k] / n);
        }
    return out;
}

// Pictures already made, kept as 320x200 RGB in data/local/previews/ (a GRP's compressed ART can take a second to
// read; the menu should not wait for it on every visit).
std::string previewCache(Entry const &e)
{
    struct stat st;
    long long const size = statPath(e.detectFile.empty() ? e.file : e.detectFile, st) ? (long long)st.st_size : 0;
    std::string const key = keyOf(e) + "|" + S.rows[size_t(e.row)].preview + "|" + std::to_string(size);
    unsigned long long hash = 1469598103934665603ull;
    for (char c : key) hash = (hash ^ (unsigned char)c) * 1099511628211ull;
    char name[32];
    std::snprintf(name, sizeof(name), "%016llx.rgb", hash);
    return joinPath(joinPath(S.dataDir, "local/previews"), name);
}

bool makePreview(Entry const &e, uint8_t *dst)
{
    Row const &r = S.rows[size_t(e.row)];
    std::string const cache = previewCache(e);
    {
        std::string const bytes = readText(cache, 320 * 200 * 3 + 1);
        if (bytes.size() == 320 * 200 * 3)
        {
            Rgb img;
            img.w = 320; img.h = 200;
            img.px.assign(bytes.begin(), bytes.end());
            toPreview(img, dst);
            return true;
        }
    }
    std::vector<Source> sources;
    bool sourcesMade = false;
    for (auto hint : split(r.preview, ','))
    {
        hint = trim(hint);
        Rgb img;
        if (hint.compare(0, 5, "file:") == 0)
        {
            std::string const rel = hint.substr(5);
            std::string const p = e.file.empty() ? findCI(e.dir, rel) : std::string();
            if (p.empty() || !isFile(p)) continue;
            std::string const text = readText(p, size_t(64) << 20);
            std::vector<uint8_t> bytes(text.begin(), text.end());
            if (!imageFrom(bytes, img)) continue;
            LOG_F(INFO, "Mods: preview of %s: %s (%dx%d).", e.name.c_str(), p.c_str(), img.w, img.h);
        }
        else if (hint.compare(0, 5, "tile:") == 0)
        {
            if (!sourcesMade) { sources = sourcesFor(e); sourcesMade = true; }
            int const tile = std::atoi(hint.c_str() + 5);
            if (!tileFrom(sources, tile, img)) continue;
            LOG_F(INFO, "Mods: preview of %s: tile %d (%dx%d) from its data.", e.name.c_str(), tile, img.w, img.h);
        }
        else continue;
        Rgb const fit = fitted(img);
        toPreview(fit, dst);
#ifdef _WIN32
        _mkdir(joinPath(S.dataDir, "local").c_str()); _mkdir(dirName(cache).c_str());
#else
        mkdir(joinPath(S.dataDir, "local").c_str(), 0755); mkdir(dirName(cache).c_str(), 0755);
#endif
        if (FILE *f = std::fopen(cache.c_str(), "wb")) { std::fwrite(fit.px.data(), 1, fit.px.size(), f); std::fclose(f); }
        return true;
    }
    std::memset(dst, paletteGetClosestColor(0, 0, 0), 320 * 200);
    LOG_F(INFO, "Mods: no preview found for %s.", e.name.c_str());
    return false;
}

// ------------------------------------------------------------------ relaunch

void setPending(std::string const &exe, Strings const &args, std::string const &cwd, std::string const &name)
{
    S.pending = true;
    S.pendingExe = exe;
    S.pendingArgs = args;
    S.pendingCwd = cwd;
    S.pendingName = name;
}

std::string commandText(std::string const &exe, Strings const &args)
{
    std::string s = exe;
    for (auto const &a : args) s += a.find(' ') != std::string::npos || a.empty() ? " \"" + a + "\"" : " " + a;
    return s;
}

#ifdef _WIN32
// Quoting for CommandLineToArgvW / the C runtime.
std::string winQuote(std::string const &a)
{
    if (!a.empty() && a.find_first_of(" \t\"") == std::string::npos) return a;
    std::string out = "\"";
    size_t backslashes = 0;
    for (char c : a)
    {
        if (c == '\\') { ++backslashes; continue; }
        if (c == '"') out.append(backslashes * 2 + 1, '\\');
        else out.append(backslashes, '\\');
        backslashes = 0;
        out += c;
    }
    out.append(backslashes * 2, '\\');
    return out + "\"";
}
std::string winPath(std::string p) { std::replace(p.begin(), p.end(), '/', '\\'); return p; }
#endif

// Starts the switch: what the new process needs to know (which game it is, where the player started).
void prepareEnvironment(Entry const &e)
{
    setEnv("EDUKE32_VR_GAME", keyOf(e).c_str());
    setEnv("EDUKE32_VR_LAUNCH_CWD", S.launchCwd.c_str());
    // A launcher's restart request belongs to the game it started: this game restarts itself (G_ModSwitchRestartSelf).
    setEnv("EDUKE32_XR_RESTART_REQUEST", nullptr);
}

void makePending(Entry const &e)
{
    Row const &r = S.rows[size_t(e.row)];
    Strings const args = buildArgs(e, false);
    // A game that runs from its own folder (AMC Squad, started there by the launcher) does not pass that folder on:
    // its loose files (PALETTE.DAT...) would be in the next game's search path. The play folder instead.
    std::string cwd = S.launchCwd;
    if (S.running >= 0 && S.rows[size_t(S.entries[size_t(S.running)].row)].flag("cd") && canon(cwd) == S.entries[size_t(S.running)].dir)
        cwd = S.releaseDir;
    S.launchCwd = cwd;   // what the next game passes on
    if (r.flag("cd")) cwd = e.dir;
    prepareEnvironment(e);
    setPending(engineExe(r.engine), args, cwd, e.name);
    LOG_F(INFO, "Mods: switching to %s: %s (in %s).", e.name.c_str(), commandText(S.pendingExe, S.pendingArgs).c_str(), cwd.c_str());
}

void finishPrepare(int code)
{
    Entry const &e = S.entries[size_t(S.prepareEntry)];
    Row const &r = S.rows[size_t(e.row)];
    Prepare const *p = prepareByName(r.prepare);
    std::string note;
    if (code != 0 && p)
    {
        note = p->note(std::to_string(code).c_str());
        if (note.empty()) note = p->note("*");
    }
    LOG_F(INFO, "Mods: %s's prepare step finished (exit %d)%s%s.", e.name.c_str(), code, note.empty() ? "" : ": ", note.c_str());
    if (p && !p->env.empty())
    {
        bool const built = !packFor(r).empty() && packFor(r) != "none";
        setEnv(p->env.c_str(), built ? nullptr : (note.empty() ? "the model build did not leave the models" : note.c_str()));
    }
    S.preparing = 2;
    makePending(e);
}

bool startPrepare(Entry const &e, Prepare const &p, bool blocking)
{
    std::string const off = p.note("off");
    if (!off.empty() && !std::strcmp(envOr(off.c_str(), "1"), "0"))
    {
        if (!p.env.empty()) setEnv(p.env.c_str(), ("the model build is turned off (" + off + "=0)").c_str());
        return false;
    }
    std::string const req = replaceAll(replaceAll(replaceAll(p.needs, "{release}", S.releaseDir), "{data}", S.dataDir), "{dir}", e.dir);
    if (!req.empty() && !isFile(req))
    {
        if (!p.env.empty()) setEnv(p.env.c_str(), p.note("skip").c_str());
        LOG_F(INFO, "Mods: %s: no %s; its prepare step is skipped.", e.name.c_str(), req.c_str());
        return false;
    }
    Row const &r = S.rows[size_t(e.row)];
    Strings cmd;
    for (auto const &w : words(p.command)) expandWord(e, r, w, std::string(), false, cmd);
    if (cmd.empty()) return false;
    {
        std::string const vp = joinPath(S.dataDir, "vrpacks");
#ifdef _WIN32
        _mkdir(vp.c_str());
#else
        mkdir(vp.c_str(), 0755);
#endif
    }
    S.prepareLog = joinPath(dirName(stateFile()), "modswitch-prepare.log");
    S.prepareNotice = p.notice;
    S.prepareLastLine.clear();
    S.prepareStart = std::time(nullptr);
    S.prepareEntry = int(&e - &S.entries[0]);
    LOG_F(INFO, "Mods: %s: %s", e.name.c_str(), p.notice.c_str());
    LOG_F(INFO, "Mods: running %s (output in %s).", commandText(cmd[0], Strings(cmd.begin() + 1, cmd.end())).c_str(), S.prepareLog.c_str());
    std::fprintf(stderr, "EDuke VR: %s\n", p.notice.c_str());
#ifdef _WIN32
    SECURITY_ATTRIBUTES sa = { sizeof(sa), nullptr, TRUE };
    HANDLE log = CreateFileA(S.prepareLog.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    std::string line;
    for (size_t i = 0; i < cmd.size(); ++i) line += (i ? " " : "") + winQuote(i ? cmd[i] : winPath(cmd[i]));
    STARTUPINFOA si = {};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = si.hStdError = log;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    PROCESS_INFORMATION pi = {};
    std::vector<char> mutableLine(line.begin(), line.end());
    mutableLine.push_back(0);
    BOOL const ok = CreateProcessA(nullptr, mutableLine.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED, nullptr, nullptr, &si, &pi);
    if (log != INVALID_HANDLE_VALUE) CloseHandle(log);
    if (!ok) { LOG_F(ERROR, "Mods: could not run %s (error %lu).", cmd[0].c_str(), (unsigned long)GetLastError()); return false; }
    // In a job of its own: cancelling stops the steps it started too.
    if (S.prepareJob) CloseHandle(S.prepareJob);
    S.prepareJob = CreateJobObjectA(nullptr, nullptr);
    if (S.prepareJob && !AssignProcessToJobObject(S.prepareJob, pi.hProcess)) { CloseHandle(S.prepareJob); S.prepareJob = nullptr; }
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    S.prepareProcess = pi.hProcess;
    S.preparing = 1;
    if (blocking)
    {
        WaitForSingleObject(pi.hProcess, INFINITE);
        DWORD code = 1;
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hProcess);
        S.prepareProcess = nullptr;
        finishPrepare(int(code));
    }
#else
    pid_t const pid = fork();
    if (pid < 0) { LOG_F(ERROR, "Mods: could not start the prepare step (%s).", std::strerror(errno)); return false; }
    if (pid == 0)
    {
        setpgid(0, 0);   // its own group: cancelling stops the steps it started too
        int const fd = open(S.prepareLog.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0) { dup2(fd, 1); dup2(fd, 2); close(fd); }
        std::vector<char *> argv;
        for (auto &a : cmd) argv.push_back(const_cast<char *>(a.c_str()));
        argv.push_back(nullptr);
        execvp(argv[0], argv.data());
        std::fprintf(stderr, "could not run %s: %s\n", argv[0], std::strerror(errno));
        _exit(127);
    }
    setpgid(pid, pid);
    S.preparePid = pid;
    S.preparing = 1;
    if (blocking)
    {
        int status = 0;
        while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
        S.preparePid = -1;
        finishPrepare(WIFEXITED(status) ? WEXITSTATUS(status) : 1);
    }
#endif
    return true;
}

bool begin(int index, std::string &error, bool blocking)
{
    if (index < 0 || index >= int(S.entries.size())) { error = "No such game."; return false; }
    Entry const &e = S.entries[size_t(index)];
    if (!e.problem.empty()) { error = e.problem; return false; }
    S.lastKey = keyOf(e);
    S.last = index;
    writeState();
    Row const &r = S.rows[size_t(e.row)];
    if (!r.prepare.empty())
        if (Prepare const *p = prepareByName(r.prepare))
            if (startPrepare(e, *p, blocking)) return true;
    makePending(e);
    return true;
}
}   // namespace

// ------------------------------------------------------------------ interface

bool G_ModSwitchStartup(int argc, char const *const *argv)
{
    S.argv.assign(argv, argv + argc);
    // The folder the player started from (kept across switches: AMC Squad runs from its own folder).
    char const *cwd = std::getenv("EDUKE32_VR_LAUNCH_CWD");
    S.launchCwd = cwd && *cwd ? cwd : currentDir();
    setEnv("EDUKE32_VR_LAUNCH_CWD", S.launchCwd.c_str());
    if (char const *marker = std::getenv("EDUKE32_VR_GAME"))
        LOG_F(INFO, "Mods: started by the Mods menu as %s (%s).", marker, commandText(S.exe.empty() ? selfExe() : S.exe, Strings(S.argv.begin() + (argc > 0), S.argv.end())).c_str());
    loadTable();
    // For the launchers' picker (the same table and scan as the Mods menu): -modlist prints the games found and
    // exits; -modstart N (a number from that list, or id|dir|file) starts that game the way the menu does.
    for (int i = 1; i < argc; ++i)
    {
        if (!Bstrcasecmp(argv[i], "-modlist"))
        {
            doScan();
            if (S.rows.empty()) std::printf("No games.txt found beside %s.\n", S.exe.c_str());
            for (size_t n = 0; n < S.entries.size(); ++n)
            {
                Entry const &e = S.entries[n];
                std::printf("%2d) %s%s%s%s\n", int(n + 1), e.name.c_str(), e.version.empty() ? "" : " ", e.version.c_str(), e.problem.empty() ? "" : " (cannot start)");
                std::printf("    id=%s dir=%s%s%s\n", e.id.c_str(), e.dir.c_str(), e.file.empty() ? "" : " file=", e.file.c_str());
                std::printf("    %s\n", commandText(engineExe(S.rows[size_t(e.row)].engine), buildArgs(e, true)).c_str());
            }
            std::fflush(stdout);
            return true;
        }
        if (!Bstrcasecmp(argv[i], "-modstart") && i + 1 < argc)
        {
            doScan();
            std::string const want = argv[i + 1];
            int index = -1;
            if (!want.empty() && std::all_of(want.begin(), want.end(), [](char c) { return std::isdigit((unsigned char)c) != 0; }))
                index = std::atoi(want.c_str()) - 1;
            else
                for (size_t n = 0; n < S.entries.size(); ++n)
                    if (keyOf(S.entries[n]) == want || S.entries[n].id == want) { index = int(n); break; }
            std::string error;
            S.argv.erase(S.argv.begin() + i, S.argv.begin() + i + 2);   // not carried into the game
            if (index < 0 || !begin(index, error, true) || !S.pending)
            {
                std::fprintf(stderr, "EDuke VR: cannot start game %s%s%s\n", want.c_str(), error.empty() ? "" : ": ", error.c_str());
                std::exit(2);
            }
            return true;
        }
    }
    if (S.rows.empty()) return false;
    readState();
    if (!S.autostart || S.lastKey.empty() || std::getenv("EDUKE32_VR_GAME")) return false;
    for (int i = 1; i < argc; ++i)
    {
        std::string const a = lower(argv[i]);
        if (a == "-connect" || a == "-server" || a == "-dedicated" || a == "-map" || a == "-net" || a.compare(0, 2, "-l") == 0 || a.compare(0, 2, "-v") == 0)
            return false;
    }
    doScan();
    // Only a plain start of Duke 3D (play.sh) goes on to the last game; a game picked on purpose stays.
    S.scanned = false;   // the menu scans again once the game's search paths are set
    // (Duke's own files and nothing more: "-g mod.zip" or a game elsewhere names Duke's GRP as well.)
    Strings const given(S.argv.size() > 1 ? S.argv.begin() + 1 : S.argv.end(), S.argv.end());
    bool const duke = S.running >= 0 ? S.entries[size_t(S.running)].id == "duke3d"
                                       && argKeys(given).size() <= argKeys(buildArgs(S.entries[size_t(S.running)], true)).size()
                                     : plainStart();
    if (!duke || S.last < 0 || S.last == S.running) return false;
    LOG_F(INFO, "Mods: starting the last game played, %s (\"Start in last game\" is on).", S.entries[size_t(S.last)].name.c_str());
    std::string error;
    if (!begin(S.last, error, true) || !S.pending)
    {
        LOG_F(WARNING, "Mods: cannot start %s: %s", S.entries[size_t(S.last)].name.c_str(), error.c_str());
        return false;
    }
    return true;
}

void G_ModSwitchExit(void)
{
    if (!S.pending) return;
    S.pending = false;
    std::fprintf(stderr, "EDuke VR: switching to %s: %s (in %s)\n", S.pendingName.c_str(), commandText(S.pendingExe, S.pendingArgs).c_str(), S.pendingCwd.c_str());
    std::fflush(nullptr);
#ifdef _WIN32
    std::string line = winQuote(winPath(S.pendingExe));
    for (auto const &a : S.pendingArgs) line += " " + winQuote(a);
    line += " -noinstancechecking";   // this process is still there while the new one starts
    STARTUPINFOA si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {};
    std::vector<char> mutableLine(line.begin(), line.end());
    mutableLine.push_back(0);
    std::string const cwd = winPath(S.pendingCwd);
    if (CreateProcessA(winPath(S.pendingExe).c_str(), mutableLine.data(), nullptr, nullptr, FALSE, 0, nullptr, cwd.empty() ? nullptr : cwd.c_str(), &si, &pi))
    {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    else
        std::fprintf(stderr, "EDuke VR: could not start %s (error %lu)\n", S.pendingExe.c_str(), (unsigned long)GetLastError());
#else
    if (!S.pendingCwd.empty() && chdir(S.pendingCwd.c_str()) != 0)
        std::fprintf(stderr, "EDuke VR: cannot enter %s: %s\n", S.pendingCwd.c_str(), std::strerror(errno));
    std::vector<char *> argv;
    argv.push_back(const_cast<char *>(S.pendingExe.c_str()));
    for (auto &a : S.pendingArgs) argv.push_back(const_cast<char *>(a.c_str()));
    argv.push_back(nullptr);
    // Nothing of this process may reach the new game: descriptors other than the standard ones are closed.
    for (int fd = 3; fd < 1024; ++fd) fcntl(fd, F_SETFD, FD_CLOEXEC);
    execv(S.pendingExe.c_str(), argv.data());
    std::fprintf(stderr, "EDuke VR: could not start %s: %s\n", S.pendingExe.c_str(), std::strerror(errno));
#endif
}

int G_ModSwitchScan(bool force)
{
    if (force || !S.scanned) doScan();
    return int(S.entries.size());
}
int G_ModSwitchCount(void) { return int(S.entries.size()); }
ModSwitchGame const *G_ModSwitchGame(int index)
{
    return index >= 0 && index < int(S.entries.size()) ? &S.entries[size_t(index)] : nullptr;
}
int G_ModSwitchRunning(void) { return S.running; }
int G_ModSwitchLast(void) { return S.last; }
char const *G_ModSwitchTable(void) { return S.table.c_str(); }
bool G_ModSwitchAutostart(void) { return S.autostart; }
void G_ModSwitchSetAutostart(bool on)
{
    loadTable();
    readState();
    S.autostart = on;
    writeState();
    LOG_F(INFO, "Mods: start in the last game %s.", on ? "on" : "off");
}

bool G_ModSwitchPreview(int index, uint8_t *image)
{
    if (index < 0 || index >= int(S.entries.size())) { std::memset(image, 0, 320 * 200); return false; }
    auto it = S.previews.find(index);
    if (it == S.previews.end())
    {
        std::vector<uint8_t> img(320 * 200);
        double const t0 = double(timerGetNanoTicks()) / double(timerGetNanoTickRate()) * 1000.0;
        bool const ok = makePreview(S.entries[size_t(index)], img.data());
        LOG_F(INFO, "Mods: picture of %s made in %.0f ms.", S.entries[size_t(index)].name.c_str(), double(timerGetNanoTicks()) / double(timerGetNanoTickRate()) * 1000.0 - t0);
        if (!ok) img.clear();
        it = S.previews.emplace(index, std::move(img)).first;
    }
    if (it->second.empty()) { std::memset(image, paletteGetClosestColor(0, 0, 0), 320 * 200); return false; }
    std::memcpy(image, it->second.data(), 320 * 200);
    return true;
}

bool G_ModSwitchBegin(int index, std::string &error) { return begin(index, error, false); }
bool G_ModSwitchPending(void) { return S.pending; }

int G_ModSwitchPreparing(void)
{
    if (S.preparing != 1) return S.preparing;
#ifdef _WIN32
    if (S.prepareProcess && WaitForSingleObject(S.prepareProcess, 0) == WAIT_OBJECT_0)
    {
        DWORD code = 1;
        GetExitCodeProcess(S.prepareProcess, &code);
        CloseHandle(S.prepareProcess);
        S.prepareProcess = nullptr;
        finishPrepare(int(code));
    }
#else
    int status = 0;
    if (S.preparePid > 0 && waitpid(S.preparePid, &status, WNOHANG) == S.preparePid)
    {
        S.preparePid = -1;
        finishPrepare(WIFEXITED(status) ? WEXITSTATUS(status) : 1);
    }
#endif
    return S.preparing;
}
char const *G_ModSwitchPrepareNotice(void) { return S.prepareNotice.c_str(); }
char const *G_ModSwitchPrepareLastLine(void)
{
    std::string const text = readText(S.prepareLog);
    std::string line;
    for (auto const &l : split(text, '\n'))
    {
        std::string t = trim(l);
        auto const cr = t.find_last_of('\r');
        if (cr != std::string::npos) t = trim(t.substr(cr + 1));
        if (!t.empty()) line = t;
    }
    S.prepareLastLine = line;
    return S.prepareLastLine.c_str();
}
int G_ModSwitchPrepareSeconds(void) { return S.prepareStart ? int(std::time(nullptr) - S.prepareStart) : 0; }
void G_ModSwitchCancel(void)
{
#ifdef _WIN32
    if (S.prepareProcess) { if (S.prepareJob) TerminateJobObject(S.prepareJob, 1); TerminateProcess(S.prepareProcess, 1); CloseHandle(S.prepareProcess); S.prepareProcess = nullptr; }
#else
    if (S.preparePid > 0) { if (kill(-S.preparePid, SIGTERM) != 0) kill(S.preparePid, SIGTERM); int status; waitpid(S.preparePid, &status, 0); S.preparePid = -1; }
#endif
    if (S.preparing || S.pending) LOG_F(INFO, "Mods: switch cancelled.");
    S.preparing = 0;
    S.pending = false;
}

bool G_ModSwitchCanRestartSelf(void) { return S.argv.size() > 0; }
bool G_ModSwitchRestartSelfWithPack(char const *pack)
{
    if (S.argv.empty() || !pack || !*pack) return false;
    if (S.exe.empty()) S.exe = selfExe();
    Strings args;
    for (size_t i = 1; i < S.argv.size(); ++i)
    {
        if (iequals(S.argv[i], "-vrpack")) { ++i; continue; }
        args.push_back(S.argv[i]);
    }
    args.push_back("-vrpack");
    args.push_back(pack);
    setEnv("EDUKE32_XR_RESTART_REQUEST", nullptr);
    setPending(S.exe, args, S.launchCwd.empty() ? currentDir() : S.launchCwd, std::string("this game with the ") + pack + " models");
    LOG_F(INFO, "Mods: restarting with model set %s: %s.", pack, commandText(S.exe, args).c_str());
    return true;
}
