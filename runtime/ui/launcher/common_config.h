// MKW Together's settings for the files it shares with Orbitals Together (sinedgiveaways/bibliotheque-commune,
// copied by tools/common/sync.py: launcher_look, launcher_lastrun, launcher_players, launcher_setup). The library's
// launcher/README.md lists each name. Not shared: each project writes its own.
#pragma once
// No include: launcher_setup.h includes this file and stays free of SDL (tests/runtime/ui/launcher/test_launcher_paths.c)

#define COMMON_KEY(name) "MKW_" name   // mkw.ini's settings and the test hooks' environment variables
// OptLook's start-screen fields (ui/menu/option_rows.h): no "default" notes, a changed value bright
#define COMMON_LOOK_ROWS_TAIL /* quiet */ true, /* changed */ LOOK_ACCENT_HOT,
#define COMMON_PROC_HEADER "ui/launcher/launcher_proc.h"   // no console window, the real exit code
#define common_proc_spawn proc_spawn
#define common_proc_read proc_read
#define common_proc_wait proc_wait

// MKW Together's own setup function (launcher_setup_gpu.cpp), beside the shared launcher_setup.h's.
// The last setup's warm step was for another GPU or driver than the game would use now (vk_gpu_cache_key against the
// "gpu" of its key in setup-state.json): its caches are dropped at the next start, which then compiles every pipeline
// before its window opens. A record without one (a setup older than this check, or no key) is not taken as changed.
int setup_gpu_changed(const char *game_dir);
// COMMON_PLAYER_SAVES: not defined, the Profiles page lists no saves here
