// SPDX-License-Identifier: GPL-2.0-only
// The Mods menu's game switcher: the games and mods found beside EDuke VR (data/games.txt says how to find and
// start each), their previews, and the relaunch into the chosen one (EDuke32 cannot swap its GRP and scripts in
// place: the game shuts down normally and the process is replaced by the chosen game's own command line).
#pragma once

#include <cstdint>
#include <string>

struct ModSwitchGame
{
    std::string id;         // games.txt row id ("generic" for content found by the generic rule)
    std::string name;       // shown in the list
    std::string by;         // makers ("" unknown)
    std::string version;    // from the game's .grpinfo or folder name ("" unknown)
    std::string about;      // one line: what it is
    std::string dir;        // the game's folder
    std::string file;       // the matched loose file (generic maps and zips), else ""
    std::string vr;         // VR support line (profile, models)
    std::string problem;    // why it cannot start ("" = it can)
    bool running = false;   // the game running now
};

// Called from app_main once the log is open: keeps the command line and the folder the game was started from,
// says when this process was started by a switch, and makes the last game's start pending when the player asked
// for that ("Start in last game"; the caller then exits at once). True: exit now.
bool G_ModSwitchStartup(int argc, char const *const *argv);
// Called last on exit (app_exit): runs the chosen game in place of this process when a switch is pending.
void G_ModSwitchExit(void);

// The games found (scanned on first use; force: scan again).
int G_ModSwitchScan(bool force);
int G_ModSwitchCount(void);
ModSwitchGame const *G_ModSwitchGame(int index);
int G_ModSwitchRunning(void);     // index of the running game, -1 unknown
int G_ModSwitchLast(void);        // index of the last game chosen, -1 none
char const *G_ModSwitchTable(void);   // the games.txt in use ("" none found)
bool G_ModSwitchAutostart(void);
void G_ModSwitchSetAutostart(bool on);

// The game's picture as a 320x200 image in the running game's palette (row-major). False: none found (the
// buffer is then cleared to black).
bool G_ModSwitchPreview(int index, uint8_t *image320x200);

// Switching. Begin: remembers the choice and either starts the game's prepare step (G_ModSwitchPreparing then
// says it runs) or makes the relaunch pending; the caller then quits the game normally. False: error says why.
bool G_ModSwitchBegin(int index, std::string &error);
bool G_ModSwitchPending(void);
// The prepare step (Ion Fury's model build): 1 running, 2 finished (the relaunch is pending now), 0 none.
int G_ModSwitchPreparing(void);
char const *G_ModSwitchPrepareNotice(void);
char const *G_ModSwitchPrepareLastLine(void);
int G_ModSwitchPrepareSeconds(void);
void G_ModSwitchCancel(void);

// Restarting this same game with another VR model set (VR Setup) when no launcher waits to do it: this process's
// own command line with -vrpack NAME.
bool G_ModSwitchCanRestartSelf(void);
bool G_ModSwitchRestartSelfWithPack(char const *pack);
