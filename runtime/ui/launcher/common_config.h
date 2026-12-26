// MKW Together's settings for the files it shares with Orbitals Together (sinedgiveaways/bibliotheque-commune,
// copied by tools/common/sync.py: launcher_look, launcher_lastrun, launcher_players). The library's launcher/README.md
// lists each name. Not shared: each project writes its own.
#pragma once
#include "ui/launcher/launcher_proc.h"

#define COMMON_KEY(name) "MKW_" name   // mkw.ini's settings and the test hooks' environment variables
// OptLook's start-screen fields (ui/menu/option_rows.h): no "default" notes, a changed value bright
#define COMMON_LOOK_ROWS_TAIL /* quiet */ true, /* changed */ LOOK_ACCENT_HOT,
#define common_proc_spawn proc_spawn   // launcher_proc.h: no console window, the package's environment
#define common_proc_read proc_read
// COMMON_PLAYER_SAVES: not defined, the Profiles page lists no saves here
