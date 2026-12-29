// The settings pages: the tab bar (L / R or Q / E switch tabs) and the rows of each tab over the cfg settings (core/base/cfg.h),
// shared by the in-game menu (ui/menu/menu.cpp) and the start screen (ui/launcher/launcher.cpp). Split from menu.cpp, whose look
// follows SavageWindRecomp's runtime/ui/menu.mm (MIT); the rows are option_rows.cpp's.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "imgui.h"
#include "ui/menu/binds_page.h"
#include "ui/menu/option_rows.h"
#include "ui/glyphs/glyphs.h"
#include "ui/menu/settings_tabs.h"
#include "ui/menu/wheel_page.h"
#include "ui/launcher/libs_fetch.h"
#include "ui/launcher/launcher_update.h"
#include "plugin/plugin.h"

extern "C" {
#include "cfg.h"
#include "fs.h"
#include "gfx.h"
#include "hacks.h"
#include "input.h"
#include "input_map.h"
#include "platform/platform.h"
#include "steam_rpt.h"
#include "stream/stream.h"
#include "sysinfo.h"
#include "ui/menu/menu.h"
#include "host.h"
#include "players.h"
#include "sdk/ov/ov_inet.h"
#include "sdk/ov/ov_lanif.h"
#include "ui_text.h"
void rt_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
}

// ---- the lists the Screen and Multiplayer tabs build
enum { MAX_GPUS = 8 };
static char g_gpu_names[MAX_GPUS][VK_MAX_PHYSICAL_DEVICE_NAME_SIZE];
static int g_gpu_n = -1;   // -1: not listed yet
static uint32_t g_gpu_vram_mb[MAX_GPUS];   // the largest device-local heap, for Auto-set
static bool g_gpu_discrete[MAX_GPUS];
static bool g_gpu_nvidia[MAX_GPUS];   // DLSS's files are downloaded only for an NVIDIA card (its licence: theirs only)

// The Vulkan devices in vkEnumeratePhysicalDevices order, which MKW_GPU_INDEX counts in (vk_device.c pick_device).
void settings_list_gpus(VkInstance inst) {
    if (g_gpu_n >= 0) return;
    VkPhysicalDevice pd[MAX_GPUS];
    uint32_t n = MAX_GPUS;
    if (vkEnumeratePhysicalDevices(inst, &n, pd) < 0) n = 0;   // VK_INCOMPLETE keeps the first MAX_GPUS
    for (uint32_t i = 0; i < n; i++) {
        VkPhysicalDeviceProperties p;
        vkGetPhysicalDeviceProperties(pd[i], &p);
        snprintf(g_gpu_names[i], sizeof g_gpu_names[i], "%s", p.deviceName);
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(pd[i], &mp);
        uint64_t vram = 0;
        for (uint32_t h = 0; h < mp.memoryHeapCount; h++)
            if (mp.memoryHeaps[h].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT && mp.memoryHeaps[h].size > vram)
                vram = mp.memoryHeaps[h].size;
        g_gpu_vram_mb[i] = (uint32_t)(vram >> 20);
        g_gpu_discrete[i] = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU;
        g_gpu_nvidia[i] = p.vendorID == 0x10DE;
    }
    g_gpu_n = (int)n;
}

// Window sizes: the common 16:9 sizes that fit the monitor, the 1920x1080 default and the current size.
static const int kSizes[][2] = {{1280, 720}, {1366, 768}, {1600, 900}, {1920, 1080}, {2560, 1440}, {3200, 1800},
                                {3840, 2160}, {5120, 2880}};
enum { MAX_SIZES = sizeof kSizes / sizeof *kSizes + 1 };

static void row_window_size(void) {
    int sz[MAX_SIZES][2], n = 0, mw = 0, mh = 0, cw = 0, ch = 0;
    int have = gfx_window_monitor_size(&mw, &mh);
    int cur_ok = sscanf(cfg_value("MKW_WINDOW_SIZE"), "%dx%d", &cw, &ch) == 2;
    bool listed = false;
    for (size_t i = 0; i < sizeof kSizes / sizeof *kSizes; i++) {
        int w = kSizes[i][0], h = kSizes[i][1];
        bool cur = cur_ok && w == cw && h == ch;
        if (have && (w > mw || h > mh) && !cur && !(w == 1920 && h == 1080)) continue;
        listed |= cur;
        sz[n][0] = w, sz[n][1] = h, n++;
    }
    if (cur_ok && !listed) {   // the current size where its area puts it
        int at = n;
        while (at > 0 && (long)sz[at - 1][0] * sz[at - 1][1] > (long)cw * ch) at--;
        memmove(sz[at + 1], sz[at], sizeof sz[0] * (n - at));
        sz[at][0] = cw, sz[at][1] = ch, n++;
    }
    char vals[MAX_SIZES][24], shown[MAX_SIZES][32];
    const char *pv[MAX_SIZES], *pn[MAX_SIZES];
    for (int i = 0; i < n; i++) {
        snprintf(vals[i], sizeof vals[i], "%dx%d", sz[i][0], sz[i][1]);
        snprintf(shown[i], sizeof shown[i], "%d × %d", sz[i][0], sz[i][1]);   // U+00D7, the multiplication sign
        pv[i] = vals[i];
        pn[i] = shown[i];
    }
    opt_choice_list("MKW_WINDOW_SIZE", UI_MENU_WINDOW_SIZE, pv, pn, n, UI_MENU_WINDOW_SIZE_DESC);
}

// Fullscreen mode: borderless in the desktop's mode, or exclusive in one of the display's 16:9 modes (and the current
// value when the display does not list it).
enum { MAX_FS_MODES = 32 };
static void row_fullscreen_mode(void) {
    char modes[MAX_FS_MODES][24], shown[MAX_FS_MODES + 1][40];
    const char *pv[MAX_FS_MODES + 2], *pn[MAX_FS_MODES + 2];
    int n = gfx_window_fullscreen_modes(modes, MAX_FS_MODES), k = 0;
    pv[k] = "desktop", pn[k] = menu_text(UI_MENU_FULLSCREEN_MODE_DESKTOP), k++;
    const char *cur = cfg_value("MKW_FULLSCREEN_MODE");
    bool listed = !strcmp(cur, "desktop");
    for (int i = 0; i < n; i++) {
        int w, h, hz;
        if (sscanf(modes[i], "%dx%d@%d", &w, &h, &hz) != 3) continue;
        snprintf(shown[k], sizeof shown[k], "%d × %d, %d Hz", w, h, hz);   // U+00D7, the multiplication sign
        listed |= !strcmp(cur, modes[i]);
        pv[k] = modes[i], pn[k] = shown[k], k++;
    }
    if (!listed && *cur) pv[k] = cur, pn[k] = cur, k++;
    opt_choice_list("MKW_FULLSCREEN_MODE", UI_MENU_FULLSCREEN_MODE, pv, pn, k, UI_MENU_FULLSCREEN_MODE_DESC);
}

static void row_gpu(void) {
    const char *vals[MAX_GPUS + 1], *names[MAX_GPUS + 1];
    char idx[MAX_GPUS][4];
    vals[0] = "";
    names[0] = menu_text(UI_MENU_GPU_AUTO);
    for (int i = 0; i < g_gpu_n; i++) {
        snprintf(idx[i], sizeof idx[i], "%d", i);
        vals[i + 1] = idx[i];
        names[i + 1] = g_gpu_names[i];
    }
    opt_choice_list("MKW_GPU_INDEX", UI_MENU_GPU, vals, names, g_gpu_n + 1, UI_MENU_GPU_DESC);
}

// The game language: one entry per language MKW ships (romfs/Mals: a Switch code that names it), each under its
// own name, the regional variants too (EUen, CAfr, USes: discussion #1291). The value must be the code the game matches
// its texts by: a region tag (zh-CN, zh-TW) names no text set and the game falls back to Japanese.
static void row_game_lang(void) {
    static const struct { const char *code; UiTextId name; } langs[] = {
        {"en-US", UI_MENU_LANGNAME_EN}, {"en-GB", UI_MENU_LANGNAME_EN_GB}, {"ja", UI_MENU_LANGNAME_JA},
        {"fr", UI_MENU_LANGNAME_FR}, {"fr-CA", UI_MENU_LANGNAME_FR_CA}, {"de", UI_MENU_LANGNAME_DE},
        {"it", UI_MENU_LANGNAME_IT}, {"es", UI_MENU_LANGNAME_ES}, {"es-419", UI_MENU_LANGNAME_ES_419},
        {"nl", UI_MENU_LANGNAME_NL}, {"pt", UI_MENU_LANGNAME_PT}, {"pt-BR", UI_MENU_LANGNAME_PT_BR},
        {"ru", UI_MENU_LANGNAME_RU},
        {"zh-Hans", UI_MENU_LANGNAME_ZH_HANS}, {"zh-Hant", UI_MENU_LANGNAME_ZH_HANT}, {"ko", UI_MENU_LANGNAME_KO},
        // ours, rebuilt over the game's Spanish and British English (tools/i18n/game_texts.py)
        {"ca", UI_MENU_LANGNAME_CA}, {"gl", UI_MENU_LANGNAME_GL}, {"eu", UI_MENU_LANGNAME_EU},
        {"tr", UI_MENU_LANGNAME_TR}, {"vi", UI_MENU_LANGNAME_VI}, {"uk", UI_MENU_LANGNAME_UK},
        {"id", UI_MENU_LANGNAME_ID},
        {"ar", UI_MENU_LANGNAME_AR}, {"hi", UI_MENU_LANGNAME_HI},
        // added by updates (Polish 1.5.0, Thai 1.7.0): listed only when this copy of the game ships them
        {"pl", UI_MENU_LANGNAME_PL}, {"th", UI_MENU_LANGNAME_TH},
    };
    int n_langs = 0;
    for (const auto &l : langs)
        if ((strcmp(l.code, "pl") && strcmp(l.code, "th")) || romfs_has_language(l.code)) n_langs++;
    const int N = n_langs + 1;
    const char *vals[sizeof langs / sizeof *langs + 1], *names[sizeof langs / sizeof *langs + 1];
    vals[0] = "";
    names[0] = menu_text(UI_MENU_GAME_LANG_AUTO);
    const char *now = cfg_value("MKW_LANG");
    int cur = *now ? -1 : 0;
    // Prefer a dedicated row over a shared UI catalog. Aliases such as zh-CN still show their language.
    int i = 1;
    for (const auto &l : langs) {
        if ((!strcmp(l.code, "pl") || !strcmp(l.code, "th")) && !romfs_has_language(l.code)) continue;
        vals[i] = l.code;
        names[i] = menu_text(l.name);
        if (!strcmp(now, vals[i])) cur = i;
        else if (cur < 0 && !strcmp(ui_text_lang(now), ui_text_lang(vals[i]))) cur = i;
        i++;
    }
    opt_choice_list("MKW_LANG", UI_MENU_GAME_LANG, vals, names, N, UI_MENU_GAME_LANG_DESC, cur);
}

// The menu's name of a MKW_VK_PRESENT mode (gfx_window_present_mode); NULL for another.
const char *settings_present_name(const char *mode) {
    static const struct { const char *mode; UiTextId name; } names[] = {
        {"mailbox", UI_MENU_PRESENT_MAILBOX}, {"fifo", UI_MENU_PRESENT_VSYNC}, {"immediate", UI_MENU_PRESENT_IMMEDIATE},
    };
    for (const auto &n : names)
        if (!strcmp(n.mode, mode)) return menu_text(n.name);
    return nullptr;
}

// "in use: VSync" under the Presentation value when the swapchain got another mode than the setting (a driver without
// mailbox gets fifo); NULL when they agree or before the first swapchain.
static const char *present_note(void) {
    const char *got = gfx_window_present_mode(), *name = settings_present_name(got);
    if (!*got || !strcmp(got, cfg_value("MKW_VK_PRESENT")) || !name) return nullptr;
    static char note[96];
    snprintf(note, sizeof note, menu_text(UI_MENU_PRESENT_IN_USE), name);
    return note;
}

// ---- the tabs
static void hdr_rows(void);   // after the HDR row, below

// The cheats greyed out: Turbo, its speed, Same randomness, Freeze and its controller keys while a plugin locks the
// hacks; every one of them when not solo (core/hacks/lock.c: a second player, LAN play, the Internet LAN, a Remote
// Play guest or a browser; the maintainer, 25/12/2026).
static void locked_next(void) {
    if (hacks_locked()) opt_disable_next(UI_MENU_HACKS_LOCKED);
    else if (!hacks_solo()) opt_disable_next(UI_MENU_HACKS_SOLO);
}

static void solo_next(void) {
    if (!hacks_solo()) opt_disable_next(UI_MENU_HACKS_SOLO);
}

// The game's and the menu's languages, in the Screen tab since 25/12/2026 (the maintainer: what the screen shows, not
// General's network and start-up rows).
static void rows_languages(void) {
    opt_group(UI_MENU_GROUP_LANGUAGE);   // its own heading, as Picture's below (the maintainer, 25/12/2026)
    row_game_lang();
    // the order of cfg.c's MENU_LANG values, after Automatic
    static const UiTextId langs[] = {
        UI_MENU_MENU_LANG_AUTO, UI_MENU_LANGNAME_EN, UI_MENU_LANGNAME_JA, UI_MENU_LANGNAME_FR,
        UI_MENU_LANGNAME_DE, UI_MENU_LANGNAME_IT, UI_MENU_LANGNAME_ES, UI_MENU_LANGNAME_NL,
        UI_MENU_LANGNAME_PT, UI_MENU_LANGNAME_PT_BR, UI_MENU_LANGNAME_RU, UI_MENU_LANGNAME_ZH_HANS,
        UI_MENU_LANGNAME_ZH_HANT, UI_MENU_LANGNAME_KO, UI_MENU_LANGNAME_ES_419, UI_MENU_LANGNAME_CA,
        UI_MENU_LANGNAME_GL, UI_MENU_LANGNAME_EU, UI_MENU_LANGNAME_PL, UI_MENU_LANGNAME_TR, UI_MENU_LANGNAME_UK,
        UI_MENU_LANGNAME_TH, UI_MENU_LANGNAME_VI, UI_MENU_LANGNAME_ID, UI_MENU_LANGNAME_AR, UI_MENU_LANGNAME_HI,
    };
    opt_choice("MKW_MENU_LANG", UI_MENU_MENU_LANG, langs, sizeof langs / sizeof *langs, UI_MENU_MENU_LANG_DESC);
}

// The window, the languages it shows and the picture's shape on it.
static void tab_screen(float scale) {
    opt_begin("##screen", scale);
    opt_toggle("MKW_FULLSCREEN", UI_MENU_FULLSCREEN, UI_MENU_FULLSCREEN_DESC);
    row_fullscreen_mode();
    row_window_size();
    row_gpu();
    static const UiTextId present[] = {UI_MENU_PRESENT_MAILBOX, UI_MENU_PRESENT_VSYNC, UI_MENU_PRESENT_IMMEDIATE};
    opt_choice("MKW_VK_PRESENT", UI_MENU_PRESENT, present, 3, UI_MENU_PRESENT_DESC, present_note());
    rows_languages();   // after the window's rows, under a Language heading of their own
    opt_group(UI_MENU_GRAPHICS);
    static const UiTextId fit[] = {UI_MENU_PICTURE_FIT_KEEP, UI_MENU_PICTURE_FIT_STRETCH};
    opt_choice("MKW_PICTURE_FIT", UI_MENU_PICTURE_FIT, fit, 2, UI_MENU_PICTURE_FIT_DESC);
    {   // the cameras' aspect and the output's width (core/boot/patches.c, set aspect), read at start
        static const char *const vals[] = {"16:9", "window", "21:9", "32:9", "48:9"};   // 48:9: three screens, #264
        const char *names[5] = {"16:9", menu_text(UI_MENU_ASPECT_WINDOW), "21:9", "32:9", "48:9"};
        opt_choice_list("MKW_ASPECT", UI_MENU_ASPECT, vals, names, 5, UI_MENU_ASPECT_DESC);
    }
    {   // the race HUD in the middle 16:9 of a wider or taller picture, or at its edges (core/boot/patches.c), at start
        static const char *const vals[] = {"16:9", "edges"};
        const char *names[2] = {menu_text(UI_MENU_HUD_POSITION_16X9), menu_text(UI_MENU_HUD_POSITION_EDGES)};
        opt_choice_list("MKW_HUD_POSITION", UI_MENU_HUD_POSITION, vals, names, 2, UI_MENU_HUD_POSITION_DESC);
    }
    opt_toggle("MKW_FPCAM", UI_MENU_FPCAM, UI_MENU_FPCAM_DESC);   // core/boot/fpcam.c, live; also its key (menu_fpcam_key)
    opt_toggle("MKW_FPCAM_SHAKE", UI_MENU_FPCAM_SHAKE, UI_MENU_FPCAM_SHAKE_DESC);   // fpcam.c, live
    opt_slider("MKW_FPCAM_HEIGHT", UI_MENU_FPCAM_HEIGHT, 0, 250, UI_MENU_FPCAM_HEIGHT_DESC, 5, "%.0f cm");
    opt_slider("MKW_FPCAM_AHEAD", UI_MENU_FPCAM_AHEAD, -150, 150, UI_MENU_FPCAM_AHEAD_DESC, 5, "%.0f cm");
    opt_slider("MKW_FPCAM_PITCH", UI_MENU_FPCAM_PITCH, -45, 20, UI_MENU_FPCAM_PITCH_DESC, 1, "%.0f°");
    {   // the game's own HDR picture on an HDR display (gfx/nvn/host/gfx_hdr.c), live
        static const char *const vals[] = {"auto", "off"};
        const char *names[2] = {menu_text(UI_MENU_FPS_AUTO), menu_text(UI_MENU_PERF_OFF)};
        opt_choice_list("MKW_HDR", UI_MENU_HDR, vals, names, 2, UI_MENU_HDR_DESC);
    }
    hdr_rows();
    opt_end();
}

// The HDR rows after HDR: the tone mapper (gfx_shader.c; its programs come from tools/shaders/renodx.py, so without
// them the row is greyed out) and the peak and paper white the game is told (gfx_hdr.c), all only while HDR is on, and
// the two values only with PsychoV35 (with the game's curve the console's system values hold).
static void *g_hdr_window;   // the start screen's window, NULL in the game (settings_hdr_window)
void settings_hdr_window(void *sdl_window) { g_hdr_window = sdl_window; }

static void hdr_rows(void) {
    uint16_t peak, white;
    const bool on = gfx_hdr_output(&peak, &white) != 0 || (g_hdr_window && gfx_hdr_expected(g_hdr_window));
    {
        static const char *const vals[] = {"vanilla", "psychov"};
        const char *names[2] = {menu_text(UI_MENU_HDR_TONEMAP_VANILLA), menu_text(UI_MENU_HDR_TONEMAP_PSYCHOV)};
        static int have = -1;
        if (have < 0) {
            char p[1200];
            const char *sp = cfg_get("MKW_SPIRV");
            if (sp && *sp) snprintf(p, sizeof p, "%s-renodx", sp);   // gfx_shader.c tonemap_dir
            else snprintf(p, sizeof p, "%s/spirv-renodx", cfg_game_dir());
            have = plat_dir_exists(p);
        }
        if (!have) opt_disable_next(UI_MENU_HDR_TONEMAP_MISSING);
        else if (!on) opt_disable_next(UI_MENU_HDR_DESC);
        opt_choice_list("MKW_HDR_TONEMAP", UI_MENU_HDR_TONEMAP, vals, names, 2, UI_MENU_HDR_TONEMAP_DESC);
    }
    // 1 nit a step (ten held); automatic below the lowest, right from it starts at the system's value
    char fmt[32];
    snprintf(fmt, sizeof fmt, menu_text(UI_MENU_HDR_NITS), "%d");
    unsigned sp = 1000, sw = 203;
    sscanf(cfg_value("MKW_HDR_SYSTEM"), "%u/%u", &sp, &sw);
    const bool psychov = !strcmp(cfg_value("MKW_HDR_TONEMAP"), "psychov");
    if (!on) opt_disable_next(UI_MENU_HDR_DESC);
    else if (!psychov) opt_disable_next(UI_MENU_HDR_NEEDS_PSYCHOV);
    opt_slider_auto("MKW_HDR_PEAK", UI_MENU_HDR_PEAK, 100, 10000, UI_MENU_HDR_PEAK_DESC, fmt, menu_text(UI_MENU_FPS_AUTO), (int)sp);
    if (!on) opt_disable_next(UI_MENU_HDR_DESC);
    else if (!psychov) opt_disable_next(UI_MENU_HDR_NEEDS_PSYCHOV);
    opt_slider_auto("MKW_HDR_WHITE", UI_MENU_HDR_WHITE, 40, 1000, UI_MENU_HDR_WHITE_DESC, fmt, menu_text(UI_MENU_FPS_AUTO), (int)sw);
}

// The Quality presets: the values each one gives the four rows below it, in the order
// of kQualityKeys. Console is every row's default. The others are a first guess until each row's cost is measured on
// the Radeon 660M and the GTX 1050 Ti (its PLAN).
static const char *const kQualityKeys[] = {"MKW_ANISO", "MKW_TEX_QUALITY", "MKW_DETAIL_DISTANCE", "MKW_SHADOW_SIZE"};
static const struct { const char *name; const char *v[4]; } kPresets[] = {
    {"low", {"game", "quarter", "1", "1024"}},     {"medium", {"game", "half", "1.5", "2048"}},
    {"console", {"game", "full", "2", "console"}}, {"high", {"8", "full", "3", "4096"}},
    {"ultra", {"16", "full", "4", "4096"}},
};
enum { NPRESETS = sizeof kPresets / sizeof *kPresets };

// The preset whose values the four rows hold now; NPRESETS (Custom) when none.
static int quality_now(void) {
    for (int p = 0; p < NPRESETS; p++) {
        int k = 0;
        while (k < 4 && !strcmp(cfg_value(kQualityKeys[k]), kPresets[p].v[k])) k++;
        if (k == 4) return p;
    }
    return NPRESETS;
}

static void row_quality(void) {
    const char *vals[NPRESETS + 1], *names[NPRESETS + 1];
    static const UiTextId shown[] = {UI_MENU_DETAIL_LOW, UI_MENU_DETAIL_MEDIUM, UI_MENU_DETAIL_CONSOLE,
                                     UI_MENU_DETAIL_HIGH, UI_MENU_DETAIL_ULTRA};
    for (int p = 0; p < NPRESETS; p++) vals[p] = kPresets[p].name, names[p] = menu_text(shown[p]);
    vals[NPRESETS] = "custom", names[NPRESETS] = menu_text(UI_MENU_QUALITY_CUSTOM);
    if (!opt_choice_list("MKW_QUALITY", UI_MENU_QUALITY, vals, names, NPRESETS + 1, UI_MENU_QUALITY_DESC,
                         quality_now()))
        return;
    const char *picked = cfg_value("MKW_QUALITY");
    for (int p = 0; p < NPRESETS; p++)
        if (!strcmp(picked, kPresets[p].name))
            for (int k = 0; k < 4; k++) cfg_set(kQualityKeys[k], kPresets[p].v[k]);
}

// Auto-set: the preset, the internal resolution and AMD FSR 1 from the graphics card in use and the screen, only when
// the player asks (the defaults stay the console's). A first guess from the cards in the README's table, like the
// presets: no dedicated card or under 6 GB (GTX 1050 Ti, 1650 SUPER, RTX 3050 Laptop: 22-37 fps at 720-1080p) Medium
// at 720p; under 16 GB (RTX 3060: ~48 fps at 1080p) Console at 1080p; above (RX 7900 XTX: 60 fps at 2160p) High at the
// screen's height. Never above the screen. Undo puts back what it changed.
static const char *const kAutoKeys[] = {"MKW_QUALITY",         "MKW_ANISO",       "MKW_TEX_QUALITY", "MKW_DETAIL_DISTANCE",
                                        "MKW_SHADOW_SIZE", "MKW_RESOLUTION", "MKW_UPSCALER"};
enum { NAUTO = sizeof kAutoKeys / sizeof *kAutoKeys };
static char g_auto_before[NAUTO][32];   // the rows' values before Auto-set ("" unset)
static bool g_auto_done;

// The card the game runs on: MKW_GPU_INDEX, else the first dedicated one, as the device pick prefers; 0 without a list
static int gpu_index(void) {
    const char *pick = cfg_get("MKW_GPU_INDEX");
    int gi = pick && *pick ? atoi(pick) : -1;
    for (int i = 0; gi < 0 && i < g_gpu_n; i++)
        if (g_gpu_discrete[i]) gi = i;
    return gi < 0 || gi >= g_gpu_n ? 0 : gi;
}

static void auto_set(void) {
    int gi = gpu_index();
    // the game's window when there is one (the in-game menu), else the primary display (the start screen has no game
    // window: gfx_window_monitor_size says nothing there)
    int mw = 0, mh = 0;
    if (!gfx_window_monitor_size(&mw, &mh)) {
        const SDL_DisplayMode *m = SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay());
        mh = m ? (int)(m->h * m->pixel_density + 0.5f) : 1080;
    }
    uint32_t mb = g_gpu_n > 0 ? g_gpu_vram_mb[gi] : 0;
    bool weak = g_gpu_n <= 0 || !g_gpu_discrete[gi] || mb < 6 * 1024, strong = !weak && mb >= 16 * 1024;
    const char *preset = weak ? "medium" : strong ? "high" : "console";
    int want = weak ? 720 : strong ? mh : 1080;
    static const int kRes[] = {540, 720, 900, 1080, 1440, 2160};
    int res = kRes[0];
    for (int r : kRes)
        if (r <= want && r <= mh) res = r;
    for (int k = 0; k < NAUTO && !g_auto_done; k++) {   // pressed again, Undo still goes back to before the first
        const char *v = cfg_get(kAutoKeys[k]);
        snprintf(g_auto_before[k], sizeof g_auto_before[k], "%s", v ? v : "");
    }
    for (int p = 0; p < NPRESETS; p++)
        if (!strcmp(kPresets[p].name, preset))
            for (int k = 0; k < 4; k++) cfg_set(kQualityKeys[k], kPresets[p].v[k]);
    char r[8];
    snprintf(r, sizeof r, "%d", res);
    cfg_set("MKW_QUALITY", preset);
    cfg_set("MKW_RESOLUTION", r);
    cfg_set("MKW_UPSCALER", "fsr");
    g_auto_done = true;
    opt_save_soon();
    rt_log("menu: auto-set for %s (%u MB, %s), screen %d lines: %s at %dp", g_gpu_n > 0 ? g_gpu_names[gi] : "no device",
           mb, weak ? "light" : strong ? "strong" : "middle", mh, preset, res);
}

static void auto_undo(void) {
    for (int k = 0; k < NAUTO; k++) {
        if (g_auto_before[k][0]) cfg_set(kAutoKeys[k], g_auto_before[k]);
        else cfg_reset(&kAutoKeys[k], 1);
    }
    g_auto_done = false;
    opt_save_soon();
}

// What the graphics card draws and how much, each row the console's by default: the preset first with the four rows it
// sets hanging under it, then the resolution, then how fast frames come.
// Under an upscaler, frame generation engine or Reflex row: its value applies after a restart (1), or this PC cannot
// run it (2: the game's own picture and pacing stay), or the game runs in handheld mode, where it does nothing (4)
static void engine_note(int state) {
    if (state == 1) opt_text(UI_MENU_AFTER_RESTART, true);
    else if (state == 2) opt_text(UI_MENU_NOT_AVAILABLE, true);
    else if (state == 4) opt_text(UI_MENU_DOCKED_ONLY, true);
}

// The libraries the upscaler t, the frame generation engine e (fg: on) and RenHDrum picked now need
// (tools/prepare/libs.tsv's features, comma-separated into want). DLSS only for an NVIDIA card (nv), its licence's
// condition. On Linux (windows false) only DLSS and its frame generation: FSR 3.1 has no Linux library, RenHDrum
// publishes no .so, and FSR 4's is the player's own (AMD publishes none). FSR 4 on Windows takes FSR 3.1's files: AMD's
// SDK 2.4.0 library holds both.
static void libs_wanted(char *want, size_t cap, bool nv, const char *t, bool fg, const char *e, bool renhdrum,
                        bool windows) {
    auto add = [&](const char *f) { snprintf(want + strlen(want), cap - strlen(want), "%s%s", *want ? "," : "", f); };
    if (nv && !strcmp(t, "dlss")) add("dlss");
    if (fg && nv && !strcmp(e, "dlss")) add("dlssg");
    if (!windows) return;
    if (!strcmp(t, "fsr3") || !strcmp(t, "fsr4")) add("fsr3");
    if (fg && !strcmp(e, "fsr3")) add("fsr3,fsr3fg");
    if (renhdrum) add("renhdrum");
}

// libs_wanted's, fetched beside the program (on Linux into the game folder) when that pick changes
// (ui/launcher/libs_fetch.cpp): players had to download and copy them by hand.
static void libs_sync(void) {
    bool nv = g_gpu_n <= 0 || g_gpu_nvidia[gpu_index()];   // no list yet: the runtime still says when it cannot run
#ifdef _WIN32
    const bool windows = true;
#else
    const bool windows = false;
#endif
    char want[64] = "";
    libs_wanted(want, sizeof want, nv, cfg_value("MKW_TEMPORAL"), strcmp(cfg_value("MKW_FRAMEGEN"), "off") != 0,
                cfg_value("MKW_FG_ENGINE"), !strcmp(cfg_value("MKW_RENHDRUM"), "1"), windows);
    static char last[64];
    if (!strcmp(want, last)) return;
    snprintf(last, sizeof last, "%s", want);
    if (*want) libs_fetch_start(want);
}

// engine_note, or what the download of feature (name: the engine's) is doing: its progress, its failure, or that the
// files it brought load at the next start (an engine that found none at start says "not available" until then)
static void libs_note(const char *feature, const char *name, int state) {
    LibsState s = libs_state();
    char text[512];
    bool mine = state != 0 && strstr(s.features, feature);
    if (mine && s.running) {
        int pct = s.total > 0 ? (int)(s.done * 100 / s.total) : 0;
        snprintf(text, sizeof text, menu_text(UI_MENU_LIB_FETCHING), name, pct);
        opt_text(text);
    } else if (mine && s.finished < 0) {
        snprintf(text, sizeof text, menu_text(UI_MENU_LIB_FAILED), name, s.error);
        opt_text(text, true);
    } else if (mine && s.fetched > 0) {
        snprintf(text, sizeof text, menu_text(UI_MENU_LIB_READY), name);
        opt_text(text, true);
    } else engine_note(state);
}

// The note under the upscaler row for the engine t picked: its library's download, or what vk_tmp_menu_state says
// (state, engine_note). FSR 4 on Windows shows the download of FSR 3.1's files under its own name. no_library: Linux's
// FSR 4 without its library, which AMD does not publish: where one goes, read at the next start.
static void temporal_note(const char *t, const char *const names[4], int state, bool no_library) {
    bool fsr4 = !strcmp(t, "fsr4"), dlss = !strcmp(t, "dlss");
    if (fsr4 && no_library) {
        opt_text(UI_MENU_FSR4_LINUX_LIBRARY, true);
        return;
    }
    libs_note(dlss ? "dlss" : "fsr3", names[dlss ? 1 : fsr4 ? 3 : 2], state);
}

// DLSS, FSR 3.1 or FSR 4 in the place of the game's upscale (gfx/vk/exec/vk_temporal.c), live
#ifndef _WIN32
// Whether fsr4's library is nowhere it is looked for (Linux), looked up again only when a setting changes: the row
// asked on every frame of the open menu, one or two access() calls each (review of #1173). Picking fsr4 or setting
// MKW_FSR4_LIBRARY moves cfg_version; a file put in place with the menu open shows at the next change of any row.
static bool fsr4_library_missing(void) {
    static unsigned seen;
    static bool looked, missing;
    unsigned v = cfg_version();
    if (!looked || v != seen) {
        char path[4096];
        missing = !vk_tmp_fsr4_library_path(path, sizeof path);
        looked = true, seen = v;
    }
    return missing;
}
#endif

static void row_temporal(void) {
    static const char *const vals[] = {"off", "dlss", "fsr3", "fsr4"};
    const char *names[4] = {menu_text(UI_MENU_PERF_OFF), "NVIDIA DLSS", "AMD FSR 3.1", "AMD FSR 4"};
    opt_choice_list("MKW_TEMPORAL", UI_MENU_TEMPORAL, vals, names, 4, UI_MENU_TEMPORAL_DESC);
    libs_sync();
    const char *t = cfg_value("MKW_TEMPORAL");
    bool no_library = false;   // Windows: FSR 4 is in AMD's own library, fetched with FSR 3.1's files
#ifndef _WIN32
    no_library = !strcmp(t, "fsr4") && fsr4_library_missing();
#endif
    temporal_note(t, names, vk_tmp_menu_state("MKW_TEMPORAL"), no_library);
}

// The quality row's 100 % entry for the upscaler t picked, by the name its maker gives the mode: NVIDIA's DLAA; AMD's
// "Native AA" for FSR 3.1 and FSR 4 (FSR's quality modes, AMD's documentation). No engine picked: the text it had.
static UiTextId native_quality_label(const char *t) {
    return !strcmp(t, "fsr3") || !strcmp(t, "fsr4") ? UI_MENU_TQ_NATIVE_AA : UI_MENU_TQ_NATIVE;
}

static void tab_graphics(float scale) {
    opt_begin("##graphics", scale);
    static bool auto_test = getenv("MKW_LAUNCHER_AUTOSET") != nullptr;   // (test) once, as the button does
    if (opt_button("##autoset", UI_MENU_AUTOSET, UI_MENU_AUTOSET_DESC) || auto_test) auto_set(), auto_test = false;
    if (g_auto_done && opt_button("##autoset_undo", UI_MENU_AUTOSET_UNDO, UI_MENU_AUTOSET_UNDO_DESC)) auto_undo();
    row_quality();
    opt_indent(true);
    {   // a floor on anisotropic filtering (gfx/vk/tex/vk_tex_slots.c make_sampler)
        static const char *const vals[] = {"game", "2", "4", "8", "16"};
        const char *names[5] = {menu_text(UI_MENU_ANISO_GAME), "2x", "4x", "8x", "16x"};
        opt_choice_list("MKW_ANISO", UI_MENU_ANISO, vals, names, 5, UI_MENU_ANISO_DESC);
    }
    static const UiTextId texq[] = {UI_MENU_TEX_QUALITY_FULL, UI_MENU_TEX_QUALITY_HALF, UI_MENU_TEX_QUALITY_QUARTER};
    opt_choice("MKW_TEX_QUALITY", UI_MENU_TEX_QUALITY, texq, 3, UI_MENU_TEX_QUALITY_DESC);
    {   // the game's LODDistanceRatio (sdk/fs/romfs_res.c), 2 on the console
        static const char *const vals[] = {"1", "1.5", "2", "3", "4"};
        const char *names[5] = {menu_text(UI_MENU_DETAIL_LOW), menu_text(UI_MENU_DETAIL_MEDIUM),
                                menu_text(UI_MENU_DETAIL_CONSOLE), menu_text(UI_MENU_DETAIL_HIGH),
                                menu_text(UI_MENU_DETAIL_ULTRA)};
        opt_choice_list("MKW_DETAIL_DISTANCE", UI_MENU_DETAIL, vals, names, 5, UI_MENU_DETAIL_DESC);
    }
    {   // the cascaded shadow map size (core/boot/patches.c, set shadow)
        static const char *const vals[] = {"console", "1024", "2048", "3072", "4096"};
        const char *names[5] = {menu_text(UI_MENU_DETAIL_CONSOLE), "1024", "2048", "3072", "4096"};
        opt_choice_list("MKW_SHADOW_SIZE", UI_MENU_SHADOW, vals, names, 5, UI_MENU_SHADOW_DESC);
    }
    opt_indent(false);
    opt_group(UI_MENU_GROUP_RESOLUTION);
    {   // the game's internal render resolution (sdk/fs/romfs_res.c), read at start
        static const char *const vals[] = {"original", "540", "720", "900", "1080", "1440", "2160", "2880"};   // 2160: issue #55
        const char *names[] = {menu_text(UI_MENU_RESOLUTION_ORIGINAL), "540p", "720p", "900p", "1080p", "1440p", "2160p", "2880p (5K)"};
        opt_choice_list("MKW_RESOLUTION", UI_MENU_RESOLUTION, vals, names, sizeof(vals) / sizeof(vals[0]), UI_MENU_RESOLUTION_DESC);
        // #880: on a 4 GB card at 1080 lines the driver counted 5380 MiB in a race (w880a, 1050 Ti); FSR 3.1's
        // upscaling and frame generation were 65 and 105 of it, so the note goes here, not under those engines
        if (vk_vram_full()) opt_text(UI_MENU_VRAM_FULL, true);
    }
    static const UiTextId up[] = {UI_MENU_UPSCALER_FSR, UI_MENU_UPSCALER_BILINEAR};
    opt_choice("MKW_UPSCALER", UI_MENU_UPSCALER, up, 2, UI_MENU_UPSCALER_DESC);
    if (strcmp(cfg_value("MKW_UPSCALER"), "fsr")) opt_disable_next(UI_MENU_SHARPNESS_FSR_ONLY);   // FSR's own pass
    opt_slider("MKW_SHARPNESS", UI_MENU_SHARPNESS, 0, 100, UI_MENU_SHARPNESS_DESC, 5, "%.0f %%");
    {   // the upscaler: the engine live, the quality at the next start
        row_temporal();
        static const char *const qv[] = {"native", "quality", "balanced", "performance", "ultra"};
        const char *qn[5] = {menu_text(native_quality_label(cfg_value("MKW_TEMPORAL"))), menu_text(UI_MENU_TQ_QUALITY), menu_text(UI_MENU_TQ_BALANCED),
                              menu_text(UI_MENU_TQ_PERFORMANCE), menu_text(UI_MENU_TQ_ULTRA)};
        opt_choice_list("MKW_TEMPORAL_QUALITY", UI_MENU_TEMPORAL_QUALITY, qv, qn, 5, UI_MENU_TEMPORAL_QUALITY_DESC);
        static const char *const pv[] = {"default", "j", "k", "l", "m"};
        const char *pn[5] = {menu_text(UI_MENU_DLSS_PRESET_DEFAULT), "J", "K", "L", "M"};
        opt_choice_list("MKW_DLSS_PRESET", UI_MENU_DLSS_PRESET, pv, pn, 5, UI_MENU_DLSS_PRESET_DESC);
        static const char *const cv[] = {"off", "on"};   // CAS on the upscaler's picture (vk_temporal.c), live
        const char *cn[2] = {menu_text(UI_MENU_PERF_OFF), menu_text(UI_MENU_ON)};
        opt_choice_list("MKW_CAS", UI_MENU_CAS, cv, cn, 2, UI_MENU_CAS_DESC);
        opt_slider("MKW_CAS_SHARPNESS", UI_MENU_CAS_SHARPNESS, 0, 100, UI_MENU_CAS_SHARPNESS_DESC, 5, "%.0f %%");
    }
    static const UiTextId mode[] = {UI_MENU_MODE_DOCKED, UI_MENU_MODE_HANDHELD};
    opt_choice("MKW_OPERATION_MODE", UI_MENU_OPERATION_MODE, mode, 2, UI_MENU_OPERATION_MODE_DESC);
    opt_group(UI_MENU_GROUP_PERFORMANCE);
    {   // the game's present interval (core/boot/game.c), live; "game" (its own 1-2 choice) is for A/B only
        static const char *const vals[] = {"auto", "60", "30", "20", "15"};
        const char *names[5] = {menu_text(UI_MENU_FPS_AUTO), "60", "30", "20", "15"};
        // automatic while a plugin holds the hacks' lock, whatever the row says (core/boot/game.c fps_setting)
        if (hacks_locked()) opt_disable_next(UI_MENU_FPS_LOCKED);
        opt_choice_list("MKW_FPS", UI_MENU_FPS, vals, names, 5, UI_MENU_FPS_DESC);
    }
    // No "Logic rate" row (UI_MENU_LOGIC_HZ) until rates above 60 work: core/boot/game.c frame_logic_hz
    {   // frames made between the game's (gfx/vk/device/vk_framegen.c), live
        static const char *const vals[] = {"off", "auto", "2", "3", "4", "120"};
        const char *names[6] = {menu_text(UI_MENU_PERF_OFF), menu_text(UI_MENU_FPS_AUTO), "2x", "3x", "4x", "120 fps"};
        opt_choice_list("MKW_FRAMEGEN", UI_MENU_FRAMEGEN, vals, names, 6, UI_MENU_FRAMEGEN_DESC);
        if (vk_fg_uneven()) opt_text(UI_MENU_FRAMEGEN_UNEVEN, true);   // a fixed factor that judders on this screen
    }
    {   // who makes those frames (gfx/vk/device/vk_framegen.c, gfx/vk/exec/vk_temporal.c), live
        static const char *const vals[] = {"flow", "dlss", "fsr3"};
        const char *names[3] = {"MKW Together", "NVIDIA DLSS", "AMD FSR 3.1"};   // the port's own engine first
        opt_choice_list("MKW_FG_ENGINE", UI_MENU_FG_ENGINE, vals, names, 3, UI_MENU_FG_ENGINE_DESC);
        libs_sync();
        bool dlss = !strcmp(cfg_value("MKW_FG_ENGINE"), "dlss");
        libs_note(dlss ? "dlssg" : "fsr3fg", names[dlss ? 1 : 2], vk_tmp_menu_state("MKW_FG_ENGINE"));
    }
    {   // NVIDIA Reflex (gfx/vk/device/vk_reflex_frame.c), live
        static const char *const vals[] = {"off", "on", "boost"};
        const char *names[3] = {menu_text(UI_MENU_PERF_OFF), menu_text(UI_MENU_ON), menu_text(UI_MENU_REFLEX_BOOST)};
        opt_choice_list("MKW_REFLEX", UI_MENU_REFLEX, vals, names, 3, UI_MENU_REFLEX_DESC);
        engine_note(vk_rfx_menu_state());
    }
    {   // AMD Anti-Lag 2 (gfx/vk/device/vk_antilag.c): after a restart the first time, then live
        static const char *const vals[] = {"off", "on"};
        const char *names[2] = {menu_text(UI_MENU_PERF_OFF), menu_text(UI_MENU_ON)};
        opt_choice_list("MKW_ANTILAG", UI_MENU_ANTILAG, vals, names, 2, UI_MENU_ANTILAG_DESC);
        engine_note(vk_al_menu_state());
    }
    opt_toggle("MKW_VRR", UI_MENU_VRR, UI_MENU_VRR_DESC);   // gfx/vk/device/vk_framegen.c fits, live
    opt_toggle("MKW_LOW_LATENCY", UI_MENU_LOW_LATENCY, UI_MENU_LOW_LATENCY_DESC);   // core/boot/frame_jit.c, live
#ifndef _WIN32
    opt_toggle("MKW_POWER_PROFILE", UI_MENU_POWER_PROFILE, UI_MENU_POWER_PROFILE_DESC);   // core/boot/power_hold.c, live
#endif
    static const UiTextId perf[] = {UI_MENU_PERF_OFF, UI_MENU_PERF_FPS, UI_MENU_PERF_FULL};
    opt_choice("MKW_PERF_OVERLAY", UI_MENU_PERF_OVERLAY, perf, 3, UI_MENU_PERF_OVERLAY_DESC);
    opt_end();
}

static void tab_sound(float scale) {
    opt_begin("##sound", scale);
    opt_slider("MKW_VOLUME", UI_MENU_VOLUME, 0, 100, UI_MENU_VOLUME_DESC, 5, "%.0f %%");
    // each sound by the file it was read from (audio/audio_tags.c), live like the master volume
    opt_slider("MKW_MUSIC_VOLUME", UI_MENU_MUSIC_VOLUME, 0, 100, UI_MENU_MUSIC_VOLUME_DESC, 5, "%.0f %%");
    opt_slider("MKW_EFFECTS_VOLUME", UI_MENU_EFFECTS_VOLUME, 0, 100, UI_MENU_EFFECTS_VOLUME_DESC, 5, "%.0f %%");
    opt_slider("MKW_VOICE_VOLUME", UI_MENU_VOICE_VOLUME, 0, 100, UI_MENU_VOICE_VOLUME_DESC, 5, "%.0f %%");
    {   // the game's 5.1 mix on a 6-channel output (audio/audio_mixer.c audio_output_channels), at the next start
        static const char *const vals[] = {"auto", "2", "6"};
        const char *names[3] = {menu_text(UI_MENU_FPS_AUTO), menu_text(UI_MENU_SPEAKERS_STEREO),
                                menu_text(UI_MENU_SPEAKERS_51)};
        opt_choice_list("MKW_AUDIO_CHANNELS", UI_MENU_SPEAKERS, vals, names, 3, UI_MENU_SPEAKERS_DESC);
    }
    {   // the title screen's theme (sdk/fs/romfs_music.c, discussion #790), at the next start
        static const char *const vals[] = {"original", "random"};
        const char *names[2] = {menu_text(UI_MENU_TITLE_MUSIC_ORIGINAL), menu_text(UI_MENU_TITLE_MUSIC_RANDOM)};
        opt_choice_list("MKW_TITLE_MUSIC", UI_MENU_TITLE_MUSIC, vals, names, 2, UI_MENU_TITLE_MUSIC_DESC);
    }
    opt_toggle("MKW_BACKGROUND_MUTE", UI_MENU_BACKGROUND_MUTE, UI_MENU_BACKGROUND_MUTE_DESC);   // audio/audio_mixer.c
    opt_toggle("MKW_MUTE", UI_MENU_MUTE, UI_MENU_MUTE_DESC);   // also the Mute Toggle key (Controls tab, menu_mute_key)
    opt_end();
}

// "in use: Xbox" under the layout when it is Automatic and a gamepad is connected; NULL otherwise.
static const char *pad_layout_note(void) {
    int got = input_pad_layout();
    if (got < 0 || strcmp(cfg_value("MKW_PAD_LAYOUT"), "auto")) return nullptr;
    static char note[96];
    snprintf(note, sizeof note, menu_text(UI_MENU_PAD_LAYOUT_IN_USE),
             menu_text(got == PAD_LAYOUT_XBOX ? UI_MENU_PAD_LAYOUT_XBOX : UI_MENU_PAD_LAYOUT_NINTENDO));
    return note;
}

// "in use: Xbox" under the icons when they are Automatic; NULL otherwise.
static const char *button_icons_note(void) {
    if (strcmp(cfg_value("MKW_BUTTON_ICONS"), "auto")) return nullptr;
    static const UiTextId names[] = {UI_MENU_ICONS_NINTENDO, UI_MENU_ICONS_XBOX, UI_MENU_ICONS_PLAYSTATION,
                                     UI_MENU_ICONS_KEYBOARD};
    static char note[96];
    snprintf(note, sizeof note, menu_text(UI_MENU_ICONS_IN_USE), menu_text(names[glyphs_kind()]));
    return note;
}

// Each player's controller and its battery (input/input_power.c), over the settings (discussion #516). On the start
// screen the gamepads start on first use and follow hotplug through input_hotplug (the main page keeps its own list).
static void pad_rows(void) {
    if (!input_gamepads_running()) return;
    opt_group(UI_MENU_PADS);
    int shown = 0;
    for (int p = 0; p < INPUT_MAX_PLAYERS; p++) {
        InputPower w;
        if (input_pad_power(p, &w) == INPUT_POWER_NONE) continue;
        char id[16], label[128], value[64];
        snprintf(id, sizeof id, "##pad%d", p + 1);
        snprintf(label, sizeof label, menu_text(UI_MENU_PAD_PLAYER), p + 1, w.name);
        input_power_text(&w, value, sizeof value);
        // A controller with a player before it trades places with that player's, so any order takes a few presses.
        // Not on the start screen: Play runs the game as another process, which gives them out again.
        if (opt_start_screen() || !input_pad_can_move_up(p)) opt_info(id, label, value, UI_MENU_PAD_BATTERY_DESC);
        else if (opt_button_text(id, label, UI_MENU_PAD_MOVE_DESC, value) && input_pad_swap(p, p - 1))
            input_rumble(p - 1, 0x8000, 0x8000, 250);   // which one moved, among equal ones
        shown++;
    }
    if (!shown) opt_text(UI_MENU_PADS_NONE);
}

// Under the Menu shortcut description while Guide is picked: Steam's overlay opens on it too (as does the
// Xbox Game Bar on Windows), so the game may never see it.
static const char *shortcut_guide_note(void) {
    if (strcmp(cfg_value("MKW_MENU_SHORTCUT"), "guide")) return nullptr;
    return menu_text(UI_MENU_SHORTCUT_STEAM_NOTE);
}

static void tab_controls(float scale) {
    opt_begin("##controls", scale);
    pad_rows();
    static const UiTextId layout[] = {UI_MENU_PAD_LAYOUT_AUTO, UI_MENU_PAD_LAYOUT_NINTENDO, UI_MENU_PAD_LAYOUT_XBOX};
    opt_choice("MKW_PAD_LAYOUT", UI_MENU_PAD_LAYOUT, layout, 3, UI_MENU_PAD_LAYOUT_DESC, pad_layout_note());
    static const UiTextId icons[] = {UI_MENU_AUTO, UI_MENU_ICONS_NINTENDO, UI_MENU_ICONS_XBOX, UI_MENU_ICONS_PLAYSTATION,
                                     UI_MENU_ICONS_KEYBOARD};
    opt_choice("MKW_BUTTON_ICONS", UI_MENU_BUTTON_ICONS, icons, 5, UI_MENU_BUTTON_ICONS_DESC, button_icons_note());
    static const UiTextId shortcut[] = {UI_MENU_SHORTCUT_MINUS_PLUS, UI_MENU_SHORTCUT_GUIDE};
    opt_choice("MKW_MENU_SHORTCUT", UI_MENU_MENU_SHORTCUT, shortcut, 2, UI_MENU_MENU_SHORTCUT_DESC, nullptr,
               shortcut_guide_note());
    opt_toggle("MKW_MENU_TOUCHPAD", UI_MENU_MENU_TOUCHPAD, UI_MENU_MENU_TOUCHPAD_DESC);   // input.c, live
    opt_toggle("MKW_MENU_ESC", UI_MENU_MENU_ESC, UI_MENU_MENU_ESC_DESC);   // menu_sdl.cpp, live
    opt_toggle("MKW_MOTION", UI_MENU_MOTION, UI_MENU_MOTION_DESC);
    opt_slider("MKW_RUMBLE_STRENGTH", UI_MENU_RUMBLE_STRENGTH, 0, 300, UI_MENU_RUMBLE_STRENGTH_DESC, 10, "%.0f %%");
    opt_slider("MKW_RUMBLE_CURVE", UI_MENU_RUMBLE_CURVE, 0.2f, 1.5f, UI_MENU_RUMBLE_CURVE_DESC, 0.05f, "%.2f");
    opt_toggle("MKW_RUMBLE_TRIGGERS", UI_MENU_RUMBLE_TRIGGERS, UI_MENU_RUMBLE_TRIGGERS_DESC);
#ifdef _WIN32   // RenHDrum (input/renhdrum_host_win.c) has a Windows DLL only
    opt_toggle("MKW_RENHDRUM", UI_MENU_RENHDRUM, UI_MENU_RENHDRUM_DESC);
    libs_sync();
    // 3: only the download's notes (engine_note has nothing for it); the launcher cannot tell whether the game loaded it
    libs_note("renhdrum", "RenHDrum", strcmp(cfg_value("MKW_RENHDRUM"), "1") ? 0 : 3);
#endif
    opt_toggle("MKW_SWITCH2", UI_MENU_SWITCH2, UI_MENU_SWITCH2_DESC);   // input/switch2.c, at the next start
    opt_toggle("MKW_DSU", UI_MENU_DSU, UI_MENU_DSU_DESC);   // input/dsu.c, live
    opt_toggle("MKW_JOYCON_COMBINE", UI_MENU_JOYCON_COMBINE, UI_MENU_JOYCON_COMBINE_DESC);   // gfx_window_sdl.c, at the next start
    opt_toggle("MKW_PAD_P2", UI_MENU_PAD_P2, UI_MENU_PAD_P2_DESC);   // input.c, live
    opt_slider("MKW_STICK_DEADZONE", UI_MENU_STICK_DEADZONE, 0, 40, UI_MENU_STICK_DEADZONE_DESC, 1, "%.0f %%");   // input.c
    opt_toggle("MKW_KEYBOARD_MOUSE", UI_MENU_KEYBOARD_MOUSE, UI_MENU_KEYBOARD_MOUSE_DESC);   // input.c, live
    opt_slider("MKW_MOUSE_SENS", UI_MENU_MOUSE_SENS, 0, 10, UI_MENU_MOUSE_SENS_DESC, 0.1f, "%.1f");
    opt_toggle("MKW_TOUCH", UI_MENU_TOUCH, UI_MENU_TOUCH_DESC);   // input/input_touch.c, live
    opt_toggle("MKW_MOUSE_TOUCH", UI_MENU_MOUSE_TOUCH, UI_MENU_MOUSE_TOUCH_DESC);   // input_sdl.c, live
    wheel_rows();   // wheel_page.cpp: only while a racing wheel is connected
    binds_rows(scale);
    opt_end();
    binds_after_page();
}

// Steam Remote Play Together (steam/steam_rpt.h): invite through the Steam overlay or copy a guest link. Greyed out with
// the reason when Steam is not running for the game. The App ID row above them sets steam_appid (docs/guides/remote-play.md).
static void rows_remote_play(void) {
    static char value[64];
    static uint64_t link_until;   // "Copied" or "did not work" beside Copy guest link until then
    static int link_ok;
    opt_group(UI_MENU_GROUP_RPT);
    // the App ID: off, the game Steam started, RetroArch (docs/guides/remote-play.md's example), the numbers typed in the row
    // under it (steam_appids, oldest first) and a number from mkw.ini the list lacks
    {
        enum { SAVED = STEAM_RPT_SAVED };
        static char ids[SAVED + 1][16], names_buf[SAVED + 1][64];
        const char *vals[SAVED + 4] = {"", "auto", "1118310"}, *names[SAVED + 4] = {
            menu_text(UI_MENU_RPT_APPID_OFF), menu_text(UI_MENU_RPT_APPID_AUTO), "RetroArch (1118310)"};
        int n = 3, k = 0;
        auto add = [&](const char *id) {
            for (int i = 0; i < n; i++)
                if (!strcmp(vals[i], id)) return;
            snprintf(ids[k], sizeof ids[k], "%s", id);
            snprintf(names_buf[k], sizeof names_buf[k], menu_text(UI_MENU_RPT_APPID_CUSTOM), ids[k]);
            vals[n] = ids[k];
            names[n++] = names_buf[k++];
        };
        char saved[SAVED][16];
        int n_saved = steam_rpt_saved_ids(cfg_get("MKW_STEAM_APPIDS"), saved, SAVED);
        for (int i = 0; i < n_saved; i++) add(saved[i]);
        const char *v = cfg_get("MKW_STEAM_APPID");
        if (v && *v && strlen(v) < 16) add(v);   // a number only mkw.ini has
        opt_choice_list("MKW_STEAM_APPID", UI_MENU_RPT_APPID, vals, names, n, UI_MENU_RPT_APPID_DESC);

        // a typed number: the App ID from the next start, and the newest in steam_appids
        static char typed[11];   // App IDs are 32-bit: 10 digits at most
        if (opt_digits("##rpt_appid_add", UI_MENU_RPT_APPID_ADD, UI_MENU_RPT_APPID_ADD_DESC, typed, sizeof typed,
                       menu_text(UI_MENU_RPT_APPID_ADD_HINT))) {
            const char *id = typed + strspn(typed, "0");   // "0985890" is 985890; "0" is no App ID
            if (*id) {
                char out[SAVED * 12 + 16];
                steam_rpt_saved_add(cfg_get("MKW_STEAM_APPIDS"), id, out, sizeof out);
                if (*out) cfg_set("MKW_STEAM_APPIDS", out);
                cfg_set("MKW_STEAM_APPID", id);
                opt_save_soon();
                rt_log("menu: Steam App ID %s typed: in use from the next start (steam_appids = %s)", id, out);
            }
            typed[0] = 0;
        }
    }
    int st = steam_rpt_state();
    UiTextId why = st == STEAM_RPT_OFF ? UI_MENU_RPT_NEED_APPID : st == STEAM_RPT_IDLE ? UI_MENU_RPT_AT_START
                                                                                        : UI_MENU_RPT_FAILED;
    const char *invite_value = "";
    if (st == STEAM_RPT_READY && steam_rpt_invite_failed()) invite_value = menu_text(UI_MENU_RPT_NO_OVERLAY);
    else if (st == STEAM_RPT_READY && steam_rpt_guests()) {
        snprintf(value, sizeof value, menu_text(UI_MENU_RPT_CONNECTED), steam_rpt_guests());
        invite_value = value;
    }
    if (st != STEAM_RPT_READY) opt_disable_next(why);
    if (opt_button("##rpt_invite", UI_MENU_RPT_INVITE, UI_MENU_RPT_INVITE_DESC, invite_value) && st == STEAM_RPT_READY)
        steam_rpt_invite();

    // the link comes in a Steam callback a moment after the request; it is copied here, on the menu's thread
    static char link[1024];
    int got = steam_rpt_take_link(link, sizeof link);
    if (got) {
        link_ok = got > 0 && plat_clipboard_set(link);
        link_until = plat_now_ns() + 3000000000ull;
    }
    static uint64_t wait_until;   // "waiting for Steam" until the link comes, 10 s at most
    if (got) wait_until = 0;
    if (wait_until && plat_now_ns() > wait_until) {
        wait_until = 0;
        link_ok = 0;
        link_until = plat_now_ns() + 3000000000ull;
    }
    const char *link_value = wait_until ? menu_text(UI_MENU_RPT_WAITING)
                           : plat_now_ns() < link_until ? menu_text(link_ok ? UI_MENU_COPY_INFO_DONE : UI_MENU_ACTION_FAILED)
                                                        : "";
    if (st != STEAM_RPT_READY) opt_disable_next(why);
    if (opt_button("##rpt_link", UI_MENU_RPT_LINK, UI_MENU_RPT_LINK_DESC, link_value) && st == STEAM_RPT_READY) {
        steam_rpt_request_link();
        wait_until = plat_now_ns() + 10000000000ull;
    }
}

// Online play in a browser (stream/stream.h, MKW Together): Start copies the link again once it is known; its value
// says where the stream is. The friend's controller is the next free player: then local multiplayer.
static void rows_stream(void) {
    opt_group(UI_MENU_GROUP_STREAM);
    int st = webplay_state();
    const char *v = st == WEBPLAY_STARTING ? menu_text(UI_MENU_STREAM_STARTING)
                  : st == WEBPLAY_FAILED   ? menu_text(UI_MENU_STREAM_FAILED)
                  : st == WEBPLAY_READY && webplay_clients() ? menu_text(UI_MENU_STREAM_PLAYING)
                  : st == WEBPLAY_READY    ? menu_text(UI_MENU_STREAM_READY)
                                          : menu_text(UI_MENU_STREAM_OFF);
    if (opt_button("##webplay_start", UI_MENU_STREAM_START, UI_MENU_STREAM_START_DESC, v)) webplay_start();
    if (st == WEBPLAY_OFF) opt_disable_next(UI_MENU_STREAM_OFF);
    if (opt_button("##webplay_stop", UI_MENU_STREAM_STOP, UI_MENU_STREAM_STOP_DESC, "") && st != WEBPLAY_OFF) webplay_stop();
    // the picture's quality (cfg.c STREAM_*, read at each frame: they apply while the stream runs)
    static const char *const res_v[] = {"480", "720", "900", "1080"}, *const res_n[] = {"480p", "720p", "900p", "1080p"};
    opt_choice_list("MKW_STREAM_RES", UI_MENU_STREAM_RES, res_v, res_n, 4, UI_MENU_STREAM_RES_DESC);
    static const char *const kb_v[] = {"2000", "3000", "4500", "6000", "8000", "12000"},
                             *const kb_n[] = {"2 Mb/s", "3 Mb/s", "4.5 Mb/s", "6 Mb/s", "8 Mb/s", "12 Mb/s"};
    opt_choice_list("MKW_STREAM_KBPS", UI_MENU_STREAM_KBPS, kb_v, kb_n, 6, UI_MENU_STREAM_KBPS_DESC);
    static const char *const fps_v[] = {"30", "60"}, *const fps_n[] = {"30", "60"};
    opt_choice_list("MKW_STREAM_FPS", UI_MENU_STREAM_FPS, fps_v, fps_n, 2, UI_MENU_STREAM_FPS_DESC);
    // off by default: the friends see the split screen as the game draws it (stream_win.c webplay_views)
    opt_toggle("MKW_STREAM_OWN_VIEW", UI_MENU_STREAM_OWN_VIEW, UI_MENU_STREAM_OWN_VIEW_DESC);
}

// The network LAN play uses (MKW_LAN_IP): Automatic, then each address of a local network with its adapter's name, so
// a player on ZeroTier or N2N picks theirs instead of writing the address in mkw.ini (#707). The list is read again
// every two seconds (listing the adapters is slow on Windows). A set address that is not in it any more (the VPN is
// down) stays shown as it is.
static void row_lan_network(void) {
    static OvLanIf ifs[16];
    static int n;
    static uint64_t read_at;
    if (!read_at || plat_now_ns() - read_at > 2000000000ull) n = ov_lan_list(ifs, 16), read_at = plat_now_ns();
    static char labels[16][80];
    const char *vals[17] = {""}, *names[17] = {menu_text(UI_MENU_AUTO)};
    for (int i = 0; i < n; i++) {
        snprintf(labels[i], sizeof labels[i], "%s (%s)", ifs[i].ip, ifs[i].name);
        vals[i + 1] = ifs[i].ip, names[i + 1] = labels[i];
    }
    opt_choice_list("MKW_LAN_IP", UI_MENU_LAN_NET, vals, names, n + 1, UI_MENU_LAN_NET_DESC);
}

// A host's players, each a row that asks Kick or Block (Block for a player of the public list only: a friend by codes
// has no key to refuse), then the players blocked, each with Unblock (the maintainer, 26/12/2026). After the session's
// rows: their headings start groups of their own.
static char g_kick_addr[16];   // the friend the question is about
static void kick_done(int choice, void *can_block) {
    if (choice == 0) ov_inet_kick(g_kick_addr, 0);
    else if (choice == 1 && can_block) ov_inet_kick(g_kick_addr, 1);
}
static void rows_inet_friends(void) {
    int n = ov_inet_friend_count();
    if (n) opt_group(UI_MENU_GROUP_INET_FRIENDS);
    for (int i = 0; i < n; i++) {
        char addr[16], tag[5], name[OV_INET_NAME], label[200], key[24], ms[16] = "";
        int ping = -1;
        if (!ov_inet_friend(i, addr, tag, name, &ping)) continue;
        if (ping >= 0) snprintf(ms, sizeof ms, "%d ms", ping);   // its round trip (lan_peer.cjs, every 2 s)
        // its name first when it gave one (MKW_INET_NAME on its PC), then its address and tag
        if (name[0] && tag[0]) snprintf(label, sizeof label, menu_text(UI_MENU_INET_FRIEND_NAMED), name, addr, tag);
        else if (name[0]) snprintf(label, sizeof label, "%s (%s)", name, addr);
        else if (tag[0]) snprintf(label, sizeof label, menu_text(UI_MENU_INET_FRIEND), addr, tag);
        else snprintf(label, sizeof label, "%s", addr);
        snprintf(key, sizeof key, "##inet_friend%d", i);
        if (!opt_button_text(key, label, UI_MENU_INET_FRIEND_DESC, ping >= 0 ? ms : menu_text(UI_MENU_INET_KICK))) continue;
        static char title[160];
        snprintf(g_kick_addr, sizeof g_kick_addr, "%s", addr);
        snprintf(title, sizeof title, menu_text(UI_MENU_INET_FRIEND_ASK), name[0] ? name : addr);
        const char *with_block[] = {menu_text(UI_MENU_INET_KICK), menu_text(UI_MENU_INET_BLOCK), menu_text(UI_MENU_RESET_NO)};
        const char *kick_only[] = {menu_text(UI_MENU_INET_KICK), menu_text(UI_MENU_RESET_NO)};
        if (tag[0]) menu_choice(title, with_block, 3, kick_done, (void *)1);
        else menu_choice(title, kick_only, 2, kick_done, NULL);
    }
}
static void rows_inet_blocked(void) {
    int n = ov_inet_blocked_count();
    if (n > 0) opt_group(UI_MENU_GROUP_INET_BLOCKED);
    for (int i = 0; i < n; i++) {
        char tag[5], date[11], name[OV_INET_NAME], label[200], key[24];
        if (!ov_inet_blocked(i, tag, date, name)) continue;
        if (name[0]) snprintf(label, sizeof label, menu_text(UI_MENU_INET_BLOCKED_NAMED), name, tag, date);
        else snprintf(label, sizeof label, menu_text(UI_MENU_INET_BLOCKED_ROW), tag, date);
        snprintf(key, sizeof key, "##inet_unblock%d", i);
        if (opt_button_text(key, label, UI_MENU_INET_UNBLOCK_DESC, menu_text(UI_MENU_INET_UNBLOCK))) {
            ov_inet_unblock(i);
            break;   // the list moved up
        }
    }
}

// The Internet LAN (sdk/ov/ov_inet.h), under LAN play: the host's Host, Invite a friend and Paste a friend's response,
// a friend's Join with an invitation, and Stop. The codes go through the clipboard both ways (the helper copies its own,
// these rows read the one copied), never on screen. Only while LAN play is on: a session uses its sockets.
static char g_host_pass[OV_INET_PASSWORD * 4 + 1], g_join_pass[OV_INET_PASSWORD * 4 + 1];   // typed, this session's
static void rows_inet(void) {
    opt_group(UI_MENU_GROUP_INET);
    if (!cfg_bool("MKW_LAN")) {
        opt_text(UI_MENU_INET_NEED_LAN, false);
        return;
    }
    int st = ov_inet_state();
    static char status[200];
    char addr[16] = "";
    uint32_t a = ov_inet_address();
    snprintf(addr, sizeof addr, "%u.%u.%u.%u", a & 255, a >> 8 & 255, a >> 16 & 255, a >> 24);
    if (st == OV_INET_HOST) snprintf(status, sizeof status, menu_text(UI_MENU_INET_HOSTING), ov_inet_peers());
    else if (st == OV_INET_GUEST) {
        int n = snprintf(status, sizeof status, menu_text(UI_MENU_INET_JOINED), addr);
        int ms = ov_inet_host_ping();   // its round trip to the host (lan_peer.cjs, every 2 s)
        if (ms >= 0 && n > 0 && (size_t)n < sizeof status) snprintf(status + n, sizeof status - (size_t)n, " \xc2\xb7 %d ms", ms);
    }
    else if (st == OV_INET_FAILED) snprintf(status, sizeof status, menu_text(UI_MENU_INET_FAILED), ov_inet_reason());
    else snprintf(status, sizeof status, "%s", menu_text(st == OV_INET_STARTING  ? UI_MENU_INET_STARTING
                                                       : st == OV_INET_JOINING ? UI_MENU_INET_WAITING
                                                                               : UI_MENU_INET_OFF));
    // only the rows that apply now: Host and Join while off, a host's Invite and Paste, a friend's Join until connected
    bool idle = st == OV_INET_OFF || st == OV_INET_FAILED, hosting = st == OV_INET_HOST, browsing = ov_inet_browsing();
    if (!hosting) memset(g_host_pass, 0, sizeof g_host_pass);   // a session's only, kept nowhere
    if (!browsing && st != OV_INET_JOINING) memset(g_join_pass, 0, sizeof g_join_pass);
    if (idle || hosting || (st == OV_INET_STARTING && !browsing)) {
        if (opt_button("##inet_host", UI_MENU_INET_HOST, UI_MENU_INET_HOST_DESC, status) && idle) ov_inet_host();
    }
    if (hosting) {
        // the public list (internet/lan_lobby.cjs): players of the same game join without codes
        if (opt_button("##inet_public", UI_MENU_INET_PUBLIC, UI_MENU_INET_PUBLIC_DESC,
                       menu_text(ov_inet_is_public() ? UI_MENU_ON : UI_MENU_OFF)))
            ov_inet_public(!ov_inet_is_public());
        // its password for this session, typed here (not the codes' clipboard: the maintainer, 26/12/2026), applied
        // as it is typed (test-5c81952: one typed and not confirmed with Enter let anyone in); emptied, none
        if (ov_inet_is_public()) {
            static char applied[sizeof g_host_pass];
            if (!g_host_pass[0] && !ov_inet_has_password()) applied[0] = 0;
            bool enter = opt_text_field("##inet_password", UI_MENU_INET_PASSWORD, UI_MENU_INET_PASSWORD_DESC, g_host_pass,
                                        sizeof g_host_pass, OV_INET_PASSWORD,
                                        menu_text(ov_inet_has_password() ? UI_MENU_INET_PASSWORD_SET : UI_MENU_INET_TYPE_HINT),
                                        true);
            if (strcmp(applied, g_host_pass) || (enter && !g_host_pass[0])) {
                ov_inet_set_password(g_host_pass, enter);
                memcpy(applied, g_host_pass, sizeof applied);
            }
        }
        if (opt_button("##inet_invite", UI_MENU_INET_INVITE, UI_MENU_INET_INVITE_DESC)) ov_inet_invite();
        if (opt_button("##inet_answer", UI_MENU_INET_ANSWER, UI_MENU_INET_ANSWER_DESC)) {
            char *clip = SDL_GetClipboardText();
            ov_inet_answer(clip);
            if (clip) SDL_free(clip);
        }
    }
    if (idle && opt_button("##inet_browse", UI_MENU_INET_BROWSE, UI_MENU_INET_BROWSE_DESC)) ov_inet_browse();
    if (browsing && st == OV_INET_STARTING) {   // the public games of this game, each with its Join
        int n = ov_inet_public_count(), any_locked = 0;
        if (!n) opt_text(UI_MENU_INET_SEARCHING, false);
        for (int i = 0; i < n && !any_locked; i++) {
            char gid[17], gname[OV_INET_NAME];
            int gp = 0, gpl = 0;
            ov_inet_public_game(i, gid, &gp, &gpl, gname, &any_locked);
        }
        if (any_locked)   // a game asks a password: typed here, then its Join
            opt_text_field("##inet_join_password", UI_MENU_INET_JOIN_PASSWORD, UI_MENU_INET_JOIN_PASSWORD_DESC, g_join_pass,
                           sizeof g_join_pass, OV_INET_PASSWORD, menu_text(UI_MENU_INET_TYPE_HINT), true);
        for (int i = 0; i < n; i++) {
            char id[17], name[OV_INET_NAME], label[200], shown[240], key[24];
            int pcs = 0, places = 12, locked = 0;
            if (!ov_inet_public_game(i, id, &pcs, &places, name, &locked)) continue;
            id[4] = 0;   // the first four of its key: enough to tell games apart on screen
            if (name[0]) snprintf(label, sizeof label, menu_text(UI_MENU_INET_PUBLIC_GAME_NAMED), name, pcs, places);
            else snprintf(label, sizeof label, menu_text(UI_MENU_INET_PUBLIC_GAME), id, pcs, places);
            if (locked) snprintf(shown, sizeof shown, menu_text(UI_MENU_INET_LOCKED), label);   // a password: copy it first
            else snprintf(shown, sizeof shown, "%s", label);
            snprintf(key, sizeof key, "##inet_pick%d", i);
            if (ov_inet_asking()) opt_disable_next(UI_MENU_INET_ASKING);   // one request at a time: its answer first
            if (opt_button_text(key, shown, UI_MENU_INET_BROWSE_DESC, menu_text(UI_MENU_INET_PICK)))
                ov_inet_pick(i, locked ? g_join_pass : NULL);
        }
    }
    if (idle || st == OV_INET_JOINING || st == OV_INET_GUEST) {
        if (opt_button("##inet_join", UI_MENU_INET_JOIN, UI_MENU_INET_JOIN_DESC, idle ? "" : status) &&
            (idle || st == OV_INET_JOINING)) {
            char *clip = SDL_GetClipboardText();
            ov_inet_join(clip);
            if (clip) SDL_free(clip);
        }
    }
    if (!idle && opt_button("##inet_stop", UI_MENU_INET_STOP, UI_MENU_INET_STOP_DESC)) ov_inet_stop();
    // this player's name, typed as the password (the maintainer, 26/12/2026: no clipboard), saved as it is typed; Enter
    // says it. And a host's places.
    static char name[OV_INET_NAME * 2];
    static bool name_read;
    if (!name_read) ov_inet_clean_name(cfg_get("MKW_INET_NAME"), name), name_read = true;
    char before[sizeof name];
    memcpy(before, name, sizeof name);
    bool enter = opt_text_field("##inet_name", UI_MENU_INET_NAME, UI_MENU_INET_NAME_DESC, name, sizeof name,
                                OV_INET_NAME_CHARS, menu_text(UI_MENU_INET_NAME_NONE));
    if (enter || strcmp(before, name)) {
        ov_inet_set_name(name, enter);
        opt_save_soon();
    }
    if (idle || hosting) {
        static const char *const places_v[] = {"2", "4", "8", "12"};
        if (opt_choice_list("MKW_INET_PLACES", UI_MENU_INET_PLACES, places_v, places_v, 4, UI_MENU_INET_PLACES_DESC))
            ov_inet_places_changed();
    }
    // the key: ov_inet_win.c (DPAPI) or linux_inet.c (a file only this user reads)
    if (idle && opt_button("##inet_forget", UI_MENU_INET_FORGET, UI_MENU_INET_FORGET_DESC)) ov_inet_new_identity();
    if (hosting) rows_inet_friends();
    rows_inet_blocked();
}

// Advanced's Dev rows: the update check, then the test channel (ui/launcher/launcher_update.h), Windows only. Not under
// RecompLauncher. The key is taken from the clipboard, which is emptied then: no text field, and the key is never
// shown (from Orbitals Together, 22/12/2026).
static void rows_updates(void) {
    // RecompLauncher updates the game itself (launcher_update.cpp): neither row nor the heading there
    if (updates_managed_externally()) return;
    opt_group(UI_MENU_GROUP_DEV);
    // the update check, from General (the maintainer, 25/12/2026); ui/launcher/launcher_update.cpp
    opt_toggle("MKW_UPDATE_CHECK", UI_MENU_UPDATE_CHECK, UI_MENU_UPDATE_CHECK_DESC);
#ifdef _WIN32
    opt_toggle("MKW_UPDATE_TEST", UI_MENU_UPDATE_TEST, UI_MENU_UPDATE_TEST_DESC);
    if (!cfg_bool("MKW_UPDATE_TEST")) return;
    static UiTextId said;   // what the last paste did, shown 3 s
    static uint64_t said_until;
    bool saved = update_test_key_saved();
    int st = update_test_key_status();
    UiTextId v = plat_now_ns() < said_until ? said
               : !saved                     ? UI_MENU_TEST_KEY_NONE
               : st == TEST_KEY_REFUSED     ? UI_MENU_TEST_KEY_REFUSED
                                            : UI_MENU_TEST_KEY_SAVED;
    if (opt_button("##test_key", UI_MENU_TEST_KEY, UI_MENU_TEST_KEY_DESC, menu_text(v))) {
        char *clip = SDL_GetClipboardText();
        int ok = clip && update_test_key_set(clip);
        if (ok) SDL_SetClipboardText("");   // the key does not stay where any program can read it
        if (clip) SDL_free(clip);
        said = ok ? UI_MENU_TEST_KEY_SAVED : UI_MENU_TEST_KEY_NOT_KEY, said_until = plat_now_ns() + 3000000000ull;
    }
    if (!saved) opt_disable_next(UI_MENU_TEST_KEY_NONE);
    if (opt_button("##test_key_forget", UI_MENU_TEST_KEY_FORGET, UI_MENU_TEST_KEY_FORGET_DESC, "") && saved)
        update_test_key_forget();
#endif
}

// LAN play and the remote players (the languages went to Screen, the update check and the test builds to Advanced, and
// the start screen and interface choices went with the native interface, 25/12/2026).
// The profile's name (core/base/players.h): the start screen's Profiles page names it, but RecompLauncher skips that
// screen, so its players stayed "Player" in every race (a player's report, 29/12/2026). Written as it is typed into
// the profile played (rt_config()->profile) once it is not empty after cleaning; Enter says it. The hint is the name
// the game shows now (player_name_or: without nickname.txt, the Internet LAN name).
static void rows_profile(void) {
    opt_group(UI_MENU_GROUP_PROFILE);
    const char *dir = rt_config()->profile;
    static char name[PLAYER_NAME_BYTES], shown[PLAYER_NAME_BYTES];
    static bool read;
    if (!read) {
        if (player_has_name(dir)) player_name(dir, name);
        read = true;
    }
    player_name_or(dir, cfg_get("MKW_INET_NAME"), shown);
    char before[sizeof name];
    memcpy(before, name, sizeof name);
    bool enter = opt_text_field("##profile_name", UI_MENU_PROFILE_NAME, UI_MENU_PROFILE_NAME_DESC, name, sizeof name,
                                PLAYER_NAME_CHARS, shown);
    char clean[PLAYER_NAME_BYTES];
    player_name_clean(name, clean);
    if (strcmp(before, name) && clean[0]) player_name_set(dir, clean);
    if (enter && clean[0]) {
        rt_log("players: profile name set in F1 (%d bytes)", (int)strlen(clean));   // the name itself stays out of the log
        char text[160];
        snprintf(text, sizeof text, menu_text(UI_NOTICE_PROFILE_NAME_SET), clean);
        menu_notice(text, 6);
    }
}

static void tab_general(float scale) {
    opt_begin("##general", scale);
    opt_group(UI_MENU_GROUP_LAN);   // its own heading, as LAN over the internet's below (the maintainer, 25/12/2026)
    opt_toggle("MKW_LAN", UI_MENU_LAN, UI_MENU_LAN_DESC);   // sdk/ov/ov_socket.c, the lan set of recomp/patches-mkw.txt
    row_lan_network();   // sdk/ov/ov_lanaddr.c
    rows_inet();         // sdk/ov/ov_inet.c
    rows_remote_play();   // its own group: last, so no row of the tab falls under its heading
    rows_stream();        // and the browser stream's, after it
    rows_profile();       // its own heading too, after them: the LAN heading stays first (the maintainer, 25/12/2026)
    opt_end();
}

// ---- Advanced: the testing and troubleshooting keys, the bug report helpers and the reset of every setting
static bool g_modal;   // the reset confirmation is open: B and Esc close it, not the menu; L / R stay on the page

// A free-text key shown as Off (unset) / On (value set): On writes on_value, any set value reads as On.
static void row_set_or_not(const char *key, UiTextId label, UiTextId desc, const char *on_value) {
    const char *vals[] = {"", on_value}, *names[] = {menu_text(UI_MENU_OFF), menu_text(UI_MENU_ON)};
    opt_choice_list(key, label, vals, names, 2, desc, *cfg_value(key) ? 1 : 0);
}

static bool validation_layer_present(void) {
    static int have = -1;
    if (have < 0) {
        uint32_t n = 0;
        vkEnumerateInstanceLayerProperties(&n, nullptr);
        VkLayerProperties *l = (VkLayerProperties *)calloc(n ? n : 1, sizeof *l);
        if (l && vkEnumerateInstanceLayerProperties(&n, l) >= 0)
            for (uint32_t i = 0; i < n && have <= 0; i++) have = !strcmp(l[i].layerName, "VK_LAYER_KHRONOS_validation");
        free(l);
        if (have < 0) have = 0;
    }
    return have != 0;
}

// Every setting the menu shows back to its default (the environment's keys stay), written to mkw.ini. The Mods page's
// keys have rows too but are the player's choices, not settings: a reset left every mod disabled.
static void reset_all(void) {
    static const char *const keep[] = {"MODS", "MODS_ACK", "MODS_PLAYED"};
    const char *keys[128];
    int n = 0;
    for (int i = 0; n < 128 && cfg_meta_at(i); i++) {
        const char *k = cfg_meta_at(i)->key;
        bool kept = false;
        for (const char *x : keep) kept |= !strcmp(k, x);
        if (!kept) keys[n++] = k;
    }
    int done = cfg_reset(keys, n);
    opt_save_soon();
    rt_log("menu: reset %d settings to their defaults", done);
}

// A button's result shown in its value for a few seconds: 1 done (done_text), -1 failed (failed_text).
struct ActionNote { uint64_t until; int result; };

static const char *action_value(const ActionNote &a, UiTextId done_text,
                                UiTextId failed_text = UI_MENU_ACTION_FAILED) {
    if (!a.result || plat_now_ns() > a.until) return "";
    return menu_text(a.result > 0 ? done_text : failed_text);
}

static void action_done(ActionNote &a, bool ok) { a = {plat_now_ns() + 3000000000ull, ok ? 1 : -1}; }

static void tab_advanced(float scale) {
    static ActionNote copy_note, log_note;
    opt_begin("##advanced", scale);
    opt_text(UI_MENU_ADV_WARNING, true);

    opt_group(UI_MENU_GROUP_SCHED);
    static const UiTextId preempt[] = {UI_MENU_PREEMPT_OFF, UI_MENU_PREEMPT_ON, UI_MENU_PREEMPT_INHERIT};   // 0|1|2
    opt_choice("MKW_ASYNC_PREEMPT", UI_MENU_ASYNC_PREEMPT, preempt, 3, UI_MENU_ASYNC_PREEMPT_DESC);
    opt_toggle("MKW_REPLAY_ASYNC", UI_MENU_REPLAY_ASYNC, UI_MENU_REPLAY_ASYNC_DESC);
    // "Virtual core gate": on is MKW_FREE_CORES=0. Shown straight, the row read off at the default and its "on" turned
    // the gate off, where the game crashes in its first frames (kernel_cores.c; 28/11/2026, 1.8.0 on Windows: a
    // null read at main+0x17f68a0 on every start with free_cores = 1).
    opt_toggle("MKW_FREE_CORES", UI_MENU_FREE_CORES, UI_MENU_FREE_CORES_DESC, true);
    opt_toggle("MKW_TIMER_1MS", UI_MENU_TIMER_1MS, UI_MENU_TIMER_1MS_DESC);

    opt_group(UI_MENU_GROUP_SHADERS);
    static const UiTextId wait[] = {UI_MENU_PIPE_WAIT_DEFAULT, UI_MENU_PIPE_WAIT_DRAW};
    opt_choice("MKW_PIPE_WAIT", UI_MENU_PIPE_WAIT, wait, 2, UI_MENU_PIPE_WAIT_DESC);
    static const UiTextId skip[] = {UI_MENU_PIPE_SKIP_STRICT, UI_MENU_PIPE_SKIP_ANY, UI_MENU_PIPE_SKIP_FULLSCREEN};
    opt_choice("MKW_PIPE_SKIP", UI_MENU_PIPE_SKIP, skip, 3, UI_MENU_PIPE_SKIP_DESC);
    opt_toggle("MKW_PIPE_PREBUILD", UI_MENU_PIPE_PREBUILD, UI_MENU_PIPE_PREBUILD_DESC);
    opt_toggle("MKW_GPL", UI_MENU_GPL, UI_MENU_GPL_DESC);

    opt_group(UI_MENU_GROUP_TEXMEM);
    static const UiTextId astc[] = {UI_MENU_ASTC_AUTO, UI_MENU_ASTC_GPU, UI_MENU_ASTC_NATIVE, UI_MENU_ASTC_CPU};
    opt_choice("MKW_ASTC", UI_MENU_ASTC, astc, 4, UI_MENU_ASTC_DESC);
    static const UiTextId mem[] = {UI_MENU_MEMORY_AUTO, UI_MENU_MEMORY_IMPORT, UI_MENU_MEMORY_MIRROR,
                                   UI_MENU_MEMORY_VERIFY};
    opt_choice("MKW_MEMORY", UI_MENU_MEMORY, mem, 4, UI_MENU_MEMORY_DESC);
    opt_toggle("MKW_TEX_ALIAS", UI_MENU_TEX_ALIAS, UI_MENU_TEX_ALIAS_DESC);

    opt_group(UI_MENU_GROUP_FIXES);
    opt_toggle("MKW_FIX_C0", UI_MENU_FIX_C0, UI_MENU_FIX_C0_DESC);
    opt_toggle("MKW_FIX_ZERO", UI_MENU_FIX_ZERO, UI_MENU_FIX_ZERO_DESC);
    opt_toggle("MKW_BIND_SKIP", UI_MENU_BIND_SKIP, UI_MENU_BIND_SKIP_DESC);
    opt_toggle("MKW_SHADER_MEMO", UI_MENU_SHADER_MEMO, UI_MENU_SHADER_MEMO_DESC);
    opt_toggle("MKW_PIPE_MEMO", UI_MENU_PIPE_MEMO, UI_MENU_PIPE_MEMO_DESC);
    opt_toggle("MKW_TEX_MEMO", UI_MENU_TEX_MEMO, UI_MENU_TEX_MEMO_DESC);
    opt_toggle("MKW_DESC_TEMPLATE", UI_MENU_DESC_TEMPLATE, UI_MENU_DESC_TEMPLATE_DESC);
    opt_toggle("MKW_PUSH_SKIP", UI_MENU_PUSH_SKIP, UI_MENU_PUSH_SKIP_DESC);
    opt_slider("MKW_SPLIT_DRAWS", UI_MENU_SPLIT_DRAWS, 0, 1000, UI_MENU_SPLIT_DRAWS_DESC, 8, "%.0f");

    opt_group(UI_MENU_GROUP_VULKAN);
    if (!validation_layer_present() && !cfg_bool("MKW_VK_VALIDATION")) opt_disable_next(UI_MENU_VK_VALIDATION_MISSING);
    opt_toggle("MKW_VK_VALIDATION", UI_MENU_VK_VALIDATION, UI_MENU_VK_VALIDATION_DESC);
    static const UiTextId dyn[] = {UI_MENU_AUTO, UI_MENU_OFF, UI_MENU_ON};   // unset, 0, 1
    opt_choice("MKW_VK_DYN_VERTEX", UI_MENU_VK_DYN_VERTEX, dyn, 3, UI_MENU_VK_DYN_VERTEX_DESC);
    opt_toggle("MKW_VK_SUBGROUP_PIN", UI_MENU_VK_SUBGROUP_PIN, UI_MENU_VK_SUBGROUP_PIN_DESC);

    opt_group(UI_MENU_GROUP_DIAG);
    row_set_or_not("MKW_TRACE", UI_MENU_TRACE, UI_MENU_TRACE_DESC, "perf");
    opt_toggle("MKW_FLIGHT", UI_MENU_FLIGHT, UI_MENU_FLIGHT_DESC);
    opt_slider("MKW_FLIGHT_SPIKE_MS", UI_MENU_FLIGHT_SPIKE_MS, 20, 1000, UI_MENU_FLIGHT_SPIKE_MS_DESC, 10, "%.0f");
    static char rec_path[PLAT_PATH_MAX * 3 + 32];   // the recording goes beside the log
    if (!rec_path[0]) {
        char dir[PLAT_PATH_MAX * 3];
        snprintf(rec_path, sizeof rec_path, "%s/input-record.txt", sysinfo_log_folder(dir, sizeof dir) ? dir : ".");
    }
    row_set_or_not("MKW_INPUT_RECORD", UI_MENU_INPUT_RECORD, UI_MENU_INPUT_RECORD_DESC, rec_path);
    if (opt_button("##open_log", UI_MENU_OPEN_LOG, UI_MENU_OPEN_LOG_DESC, action_value(log_note, UI_MENU_OPEN_LOG))) {
        char dir[PLAT_PATH_MAX * 3];
        bool ok = sysinfo_log_folder(dir, sizeof dir) && plat_open_folder(dir);
        if (!ok) action_done(log_note, false);   // success shows as the opened folder
    }
    if (opt_button("##copy_info", UI_MENU_COPY_INFO, UI_MENU_COPY_INFO_DESC,
                   action_value(copy_note, UI_MENU_COPY_INFO_DONE))) {
        static char text[16384];
        action_done(copy_note, sysinfo_text(text, sizeof text) > 0 && plat_clipboard_set(text));
    }
    bool ask = opt_button("##reset", UI_MENU_RESET, UI_MENU_RESET_DESC);
    // the update check and the test builds' rows, last under a Dev heading of their own (from General: the maintainer,
    // 25/12/2026), after Reset so that button stays under Diagnostics
    rows_updates();
    opt_end();
    if (opt_sinking()) {   // a plugin's page asks the player itself, then settings_confirm_reset
        if (ask) opt_sink_refuse();
        return;
    }
    if (ask) ImGui::OpenPopup("##reset_confirm");   // at the level BeginPopupModal looks it up

    // the confirmation, over the menu; Cancel has the cursor first
    g_modal = false;
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    if (ImGui::BeginPopupModal("##reset_confirm", nullptr,
                               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize)) {
        g_modal = true;
        ImGui::TextUnformatted(menu_text(UI_MENU_RESET_CONFIRM));
        ImGui::Spacing();
        const char *yes = menu_text(UI_MENU_RESET_YES), *no = menu_text(UI_MENU_RESET_NO);
        const ImGuiStyle &st = ImGui::GetStyle();
        float bw = fmaxf(ImGui::CalcTextSize(yes).x, ImGui::CalcTextSize(no).x) + st.FramePadding.x * 4;
        bool close = false;
        if (ImGui::Button(no, ImVec2(bw, 0))) close = true;
        if (ImGui::IsWindowAppearing()) ImGui::SetItemDefaultFocus();
        ImGui::SameLine();
        if (ImGui::Button(yes, ImVec2(bw, 0))) {
            reset_all();
            close = true;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false))
            close = true;
        if (close) {
            ImGui::CloseCurrentPopup();
            opt_focus_key("##reset");   // back on the row it came from
        }
        ImGui::EndPopup();
    }
}

// Shortcuts the console does not have (core/hacks/): all off by default, marked experimental.
static void tab_hacks(float scale) {
    opt_begin("##hacks", scale);
    opt_text(UI_MENU_HACKS_WARNING, true);
    // the first four values; "until" is the run scripts' (core/hacks/turbo.c)
    static const UiTextId turbo[] = {UI_MENU_OFF, UI_MENU_TURBO_HOLD, UI_MENU_TURBO_TOGGLE, UI_MENU_ON};
    locked_next();
    opt_choice("MKW_TURBO", UI_MENU_TURBO, turbo, 4, UI_MENU_TURBO_DESC);
    locked_next();
    opt_slider("MKW_TURBO_SPEED", UI_MENU_TURBO_SPEED, 2, 8, UI_MENU_TURBO_SPEED_DESC, 1, "x%.0f");
    solo_next();
    opt_toggle("MKW_SKIP_MOVIES", UI_MENU_SKIP_MOVIES, UI_MENU_SKIP_MOVIES_DESC);
    locked_next();
    row_set_or_not("MKW_SEED", UI_MENU_SEED, UI_MENU_SEED_DESC, "1");
    solo_next();
    opt_toggle("MKW_UNLOCK_ALL", UI_MENU_UNLOCK_ALL, UI_MENU_UNLOCK_ALL_DESC);
    static const UiTextId quick[] = {UI_MENU_OFF, UI_MENU_QUICK_RACE_TT, UI_MENU_QUICK_RACE_GP, UI_MENU_QUICK_RACE_FREE};
    solo_next();
    opt_choice("MKW_QUICK_RACE", UI_MENU_QUICK_RACE, quick, 4, UI_MENU_QUICK_RACE_DESC);
    locked_next();
    opt_toggle("MKW_FREEZE_KEYS", UI_MENU_FREEZE_KEYS, UI_MENU_FREEZE_KEYS_DESC);
    // turbo's and freeze's keys on the controller, for Steam's Gaming Mode (input/input_map.c input_hack_gate)
    static const UiTextId pad[] = {UI_MENU_OFF, UI_MENU_HACK_PAD_MINUS, UI_MENU_HACK_PAD_LSTICK};
    locked_next();
    opt_choice("MKW_HACK_PAD", UI_MENU_HACK_PAD, pad, 3, UI_MENU_HACK_PAD_DESC);
    solo_next();
    opt_toggle("MKW_CLASSIC_GP", UI_MENU_CLASSIC_GP, UI_MENU_CLASSIC_GP_DESC);
    solo_next();
    opt_toggle("MKW_CLASSIC_VS", UI_MENU_CLASSIC_VS, UI_MENU_CLASSIC_VS_DESC);
    opt_end();
}

// ---- Together: the maintainer's three games, each title and under it the link to its GitHub page (the maintainer,
// 28/12/2026, as Mario Tennis Fever Together's runtime/ui/menu.cpp tab_together, b3e0085). A link is a row: A or a
// click hands it to the browser (plat_open_url) and the row says for 3 s whether the system took it. In the in-game
// menu only (settings_show_together).
static void tab_together(float scale) {
    static const struct { const char *title, *url; } kGames[] = {
        {"MKW Together", "https://github.com/sinedgiveaways/mkw-remote-together"},
        {"Orbitals Together", "https://github.com/sinedgiveaways/Orbitals-Together"},
        {"Mario Tennis Fever Together", "https://github.com/sinedgiveaways/Mario-Tennis-Fever-Together"},
    };
    static ActionNote note[3];
    opt_begin("##together", scale);
    opt_text(UI_MENU_TOGETHER_INTRO);
    for (int i = 0; i < 3; i++) {
        opt_group(kGames[i].title);
        char id[24];
        snprintf(id, sizeof id, "##together_%d", i);
        if (opt_button_text(id, kGames[i].url, UI_MENU_TOGETHER_LINK_DESC,
                            action_value(note[i], UI_MENU_TOGETHER_OPENED, UI_MENU_TOGETHER_FAILED))) {
            bool ok = plat_open_url(kGames[i].url) == 1;
            action_done(note[i], ok);
            rt_log("menu: Together: %s %s", kGames[i].url, ok ? "opened" : "did not open");
        }
    }
    opt_end();
}

static const UiTextId kTabNames[TAB_COUNT] = {UI_MENU_TAB_SCREEN,   UI_MENU_TAB_GRAPHICS, UI_MENU_TAB_SOUND,
                                              UI_MENU_TAB_CONTROLS, UI_MENU_TAB_GENERAL,  UI_MENU_TAB_ADVANCED,
                                              UI_MENU_TAB_HACKS};
static int g_tab;               // the tab shown
static int g_tab_request = -1;  // select this tab at the next layout; -1 none
static int g_focus_page = -1;   // this tab's first row takes the cursor once it is shown; -1 none

void settings_select(int tab) { g_tab_request = tab; }

void settings_opened(void) {
    g_focus_page = g_tab_request >= 0 ? g_tab_request : g_tab;   // the first row has the cursor
    g_modal = false;
}

// The in-game menu opened (discussion #577): no row takes the cursor, layout_menu focuses "Continue" instead, so a
// stray D-pad deflection on open cannot retune a setting. A pending tab request survives: tab switches in
// settings_tabs still focus the new page's first row, and the test hook's settings_select(0) keeps its screenshots
// on the first row.
void settings_opened_menu(void) {
    g_focus_page = -1;
    g_modal = false;
}

bool settings_modal(void) { return g_modal || binds_modal(); }

// The tabs in their order: the players' (Screen to General), the mods' (MkwPluginApi.settings_tab: ids from TAB_MOD,
// in the game only), then Advanced and Hacks, and last Together (in the in-game menu only). Returns how many.
// TAB_TOGETHER is outside the core enum, as the mods' ids are: TAB_COUNT and the core tabs' indices are plugin API 6's
// (settings_tab_count, settings_tab_record), which replays Screen..Hacks only.
enum { TAB_TOGETHER = 99, TAB_MOD = 100 };
static bool g_together;   // settings_show_together: the in-game menu's pages, not the start screen's
void settings_show_together(bool on) { g_together = on; }
static int tab_order(int *out) {
    int n = 0;
    for (int k = TAB_SCREEN; k <= TAB_GENERAL; k++) out[n++] = k;
    for (int i = 0; i < plugins_tab_count(); i++) out[n++] = TAB_MOD + i;
    out[n++] = TAB_ADVANCED;
    out[n++] = TAB_HACKS;
    if (g_together) out[n++] = TAB_TOGETHER;
    return n;
}

void settings_tabs(float scale, float bottom) {
    int order[TAB_COUNT + 16], ntabs = tab_order(order);
    int step = settings_modal()                                                                          ? 0
             : ImGui::IsKeyPressed(ImGuiKey_GamepadR1, false) || ImGui::IsKeyPressed(ImGuiKey_E, false) ? 1
             : ImGui::IsKeyPressed(ImGuiKey_GamepadL1, false) || ImGui::IsKeyPressed(ImGuiKey_Q, false) ? -1
                                                                                                         : 0;
    if (step) {
        int at = 0;
        for (int i = 0; i < ntabs; i++)
            if (order[i] == g_tab) at = i;
        g_tab_request = order[(at + step + ntabs) % ntabs];
    }
    if (g_tab_request >= 0) g_focus_page = g_tab_request;   // the new page's first row takes the cursor

    if (ImGui::BeginTabBar("##tabs", ImGuiTabBarFlags_NoTabListScrollingButtons)) {
        for (int at = 0; at < ntabs; at++) {
            int k = order[at];
            char label[128];
            snprintf(label, sizeof label, "  %s  ###tab%d", k >= TAB_MOD        ? plugins_tab_title(k - TAB_MOD)
                                                             : k == TAB_TOGETHER ? menu_text(UI_MENU_TAB_TOGETHER)
                                                                                 : menu_text(kTabNames[k]),
                     k);   // the id stays per language
            // the testing and shortcut tabs in the dim colour: the ones most players need come first and stand out
            bool quiet = (k == TAB_ADVANCED || k == TAB_HACKS) && k != g_tab;
            if (quiet) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            bool open = ImGui::BeginTabItem(label, nullptr, g_tab_request == k ? ImGuiTabItemFlags_SetSelected : 0);
            if (quiet) ImGui::PopStyleColor();
            if (!open) continue;
            if (k >= TAB_MOD && g_tab != k) plugins_tab_shown(k - TAB_MOD);   // its page's first frame again
            g_tab = k;
            if (g_focus_page == k) {
                opt_focus_first();
                g_focus_page = -1;
            }
            ImGui::Spacing();
            // the page's rows are a NavFlattened child of this window itself: ImGui clips the items of a direct child
            // only, so behind a second child level the rows scrolled out above the tabs won D-pad moves from the
            // buttons and the tabs (up from "Continue" went to the tabs, down from the tabs to "Continue")
            opt_reserve_bottom(bottom);
            switch (k) {
            case TAB_SCREEN: tab_screen(scale); break;
            case TAB_GRAPHICS: tab_graphics(scale); break;
            case TAB_SOUND: tab_sound(scale); break;
            case TAB_CONTROLS: tab_controls(scale); break;
            case TAB_GENERAL: tab_general(scale); break;
            case TAB_ADVANCED: tab_advanced(scale); break;
            case TAB_HACKS: tab_hacks(scale); break;
            case TAB_TOGETHER: tab_together(scale); break;
            default: plugins_tab_draw(k - TAB_MOD, scale); break;   // a mod's (MkwPage)
            }
            ImGui::EndTabItem();
        }
        g_tab_request = -1;
        ImGui::EndTabBar();
    }
}

void settings_tabs_done(void) {
    if (g_tab != TAB_ADVANCED) g_modal = false;
}

// ---- the core tabs replayed into a recorder (plugin API 6: plugin/plugin_overlay.cpp)
int settings_tab_count(void) { return TAB_COUNT; }

const char *settings_tab_name(int tab) { return tab >= 0 && tab < TAB_COUNT ? menu_text(kTabNames[tab]) : nullptr; }

int settings_tab_record(int tab, OptSink *sink) {
    if (tab < 0 || tab >= TAB_COUNT || opt_sinking()) return -1;
    if (tab >= TAB_ADVANCED) sink->flags |= MKW_SETF_DIM;   // drawn dim in the menu's tab bar
    opt_sink_begin(sink);
    switch (tab) {
    case TAB_SCREEN: tab_screen(1); break;
    case TAB_GRAPHICS: tab_graphics(1); break;
    case TAB_SOUND: tab_sound(1); break;
    case TAB_CONTROLS: tab_controls(1); break;
    case TAB_GENERAL: tab_general(1); break;
    case TAB_ADVANCED: tab_advanced(1); break;
    case TAB_HACKS: tab_hacks(1); break;
    }
    opt_sink_end();
    return 0;
}

void settings_confirm_reset(void) { reset_all(); }
