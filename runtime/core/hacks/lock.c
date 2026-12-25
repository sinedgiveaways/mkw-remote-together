// The hacks' lock (plugin API 6, MkwPluginApi.hacks_lock): while a plugin holds it, the hacks that
// can be used to cheat are ignored whatever mkw.ini or the environment says, where each is read: turbo (turbo.c),
// freeze (freeze.c) and the input script's playback (input/input_script.c); the menu's Hacks tab greys their rows out
// with Same randomness (ui/menu/settings_tabs.cpp). From API 7 the frame rate is automatic too (core/boot/game.c
// fps_setting): a fixed rate the PC does not hold runs the race slower than real time, so that player falls behind. The seed and the logic rate apply at start and cannot be taken back
// live: hacks_lock says when one is on, and (API 7) when a mod's exefs/ code change was built into the game's code,
// which no lock can take out either: a patch that changes the game's frame pacing (a 30 FPS one) changes its speed.
// The other hacks (Classic GP / VS, unlock everything, the quick race, skip movies) are left as they are.
#include <stdatomic.h>

#include "cfg.h"
#include "hacks.h"
#include "host.h"
#include "input.h"
#include "mkw_plugin.h"
#include "sdk/ov/ov_inet.h"
#include "steam/steam_rpt.h"
#include "stream/stream.h"

static _Atomic int locked;

int hacks_locked(void) { return atomic_load_explicit(&locked, memory_order_relaxed); }

// The cheats work in solo only (the maintainer, 25/12/2026): one player on this PC and nobody else in the game. Not
// solo: LAN play on (another PC may join), an Internet LAN session, a Steam Remote Play Together guest, a friend in a
// browser, or a second player's controller (input_player_mask counts the guests' controllers and the browsers'
// players too). The controllers are asked only once input runs: before, there is no second one, and asking would
// start them from whatever thread calls (the save's file, the boot's random entropy).
static int solo_now(int players) {
    if (cfg_bool("MKW_LAN") || ov_inet_active()) return 0;
    if (!players) return 1;
    if (steam_rpt_guests() > 0 || webplay_clients() > 0) return 0;
    return !input_gamepads_running() || input_player_mask() == 1;
}

static void solo_log(int solo, int players) {
    static _Atomic int last = -1;
    if (players && atomic_exchange(&last, solo) != solo)
        rt_log("hacks: %s", solo ? "solo: the cheats work again" : "not solo (a second player, LAN or a remote "
                                                                     "player): the cheats are off");
}

int hacks_solo(void) {
    int solo = solo_now(1);
    solo_log(solo, 1);
    return solo;
}

int hacks_solo_at_start(void) { return solo_now(0); }

int hacks_off(void) { return hacks_locked() || !hacks_solo(); }

int hacks_lock(int on) {
    int was = atomic_exchange(&locked, on != 0);   // a frozen game runs again at its next present (freeze.c)
    int stuck = 0;
    if (on) {
        if (seed_used() || *cfg_value("MKW_SEED")) stuck |= MKW_HACK_SEED;   // the generators seeded at start
        if (frame_logic_hz_set() != 60) stuck |= MKW_HACK_LOGIC_HZ;          // the game steps at N Hz this run
        if (rt_game_code_mods() > 0) stuck |= MKW_HACK_CODE_MODS;             // mods' code built into the game's
    }
    static _Atomic int last_stuck = -1;   // a plugin may call this every second: a line only when something changed
    int stuck_changed = atomic_exchange(&last_stuck, on ? stuck : -1) != (on ? stuck : -1);
    if ((on != 0) != (was != 0) || (on && stuck_changed))
        rt_log("hacks: %s by a plugin%s%s%s%s", on ? "locked" : "unlocked", stuck ? "; on since the start:" : "",
               stuck & MKW_HACK_SEED ? " seed" : "", stuck & MKW_HACK_LOGIC_HZ ? " logic rate" : "",
               stuck & MKW_HACK_CODE_MODS ? " code mods" : "");
    return stuck;
}
