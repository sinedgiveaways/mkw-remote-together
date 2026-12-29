"""The game language row, the presentation note, the upscaler row and where the language and test builds' rows are in
the settings menu (runtime/ui/menu/settings_tabs.cpp), cut from the real source (the language row with ui_text_lang,
runtime/gfx/nvn/host/ui_text.c) and built as C++ without ImGui: the rows' values are what reaches MKW_LANG,
MKW_TEMPORAL and the game.

- row_game_lang: Chinese is offered as zh-Hans and zh-Hant, the codes the game reads (#1012: zh-CN reached it), and
  Brazilian Portuguese as pt-BR (d655a8e7), and the other regional variants the game ships as their own rows (es-419,
  en-GB, fr-CA: discussion #1291); Polish and Thai only when this copy of the game ships them; a value set by an alias
  (zh-CN) selects its language's row.
- present_note: "in use" under Presentation only when the swapchain got another mode than the setting.
- the upscaler row (row_temporal): its four engines, AMD FSR 4 the fourth; the libraries the picks ask for
  (libs_wanted): fsr4 asks for FSR 3.1's files on Windows (AMD's SDK 2.4.0 holds both) and for nothing on Linux, where
  the library is the player's own; the note under the row (temporal_note): a download names the engine picked,
  "after restart" and "not available" as vk_tmp_menu_state says, and Linux's fsr4 without its library says where one
  goes instead.
- the Screen and General tabs (tab_screen, tab_general): the game's and the menu's language rows are in Screen, after
  the window's rows under a Language heading of their own (before Picture's), and no longer in General; General has
  no Start screen or Interface row any more, nor the native interface's look, and starts with a LAN heading over LAN
  play and its network row (the maintainer, 25/12/2026).
- the Advanced tab (tab_advanced, rows_updates built as on Windows and as on Linux): the update check and the test
  builds' rows (Test builds, its key, Forget the key; Windows only) last, under a Dev heading of their own after
  Diagnostics' Reset, and no longer in General (the maintainer, 25/12/2026); where the launcher updates the game itself,
  neither the rows nor the heading.

Usage: uv run pytest tests/runtime/ui/menu/test_settings_tabs.py
"""

from __future__ import annotations

import os
from pathlib import Path
import sys

import pytest

import srccut

ROOT = Path(__file__).resolve().parents[4]
SOURCE = ROOT / "runtime/ui/menu/settings_tabs.cpp"
UI_TEXT = ROOT / "runtime/gfx/nvn/host/ui_text.c"

HARNESS = r"""
// C headers: the Windows CI's clang is older than the MSVC STL's <cstdio> accepts (STL1000)
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IDS(X) X(UI_MENU_LANGNAME_EN) X(UI_MENU_LANGNAME_JA) X(UI_MENU_LANGNAME_FR) X(UI_MENU_LANGNAME_DE) \
    X(UI_MENU_LANGNAME_IT) X(UI_MENU_LANGNAME_ES) X(UI_MENU_LANGNAME_NL) X(UI_MENU_LANGNAME_PT) \
    X(UI_MENU_LANGNAME_PT_BR) X(UI_MENU_LANGNAME_RU) X(UI_MENU_LANGNAME_ZH_HANS) X(UI_MENU_LANGNAME_ZH_HANT) \
    X(UI_MENU_LANGNAME_KO) X(UI_MENU_LANGNAME_CA) X(UI_MENU_LANGNAME_GL) X(UI_MENU_LANGNAME_EU) X(UI_MENU_LANGNAME_TR) \
    X(UI_MENU_LANGNAME_VI) X(UI_MENU_LANGNAME_UK) X(UI_MENU_LANGNAME_ID) X(UI_MENU_LANGNAME_AR) X(UI_MENU_LANGNAME_HI) \
    X(UI_MENU_LANGNAME_PL) X(UI_MENU_LANGNAME_TH) X(UI_MENU_LANGNAME_ES_419) X(UI_MENU_LANGNAME_EN_GB) \
    X(UI_MENU_LANGNAME_FR_CA) X(UI_MENU_GAME_LANG_AUTO) X(UI_MENU_GAME_LANG) \
    X(UI_MENU_GAME_LANG_DESC) X(UI_MENU_PRESENT_MAILBOX) X(UI_MENU_PRESENT_VSYNC) X(UI_MENU_PRESENT_IMMEDIATE) \
    X(UI_MENU_PRESENT_IN_USE)
#define ENUM(x) x,
#define NAME(x) #x,
enum UiTextId { IDS(ENUM) };
static const char *const names[] = {IDS(NAME)};
static const char *menu_text(UiTextId id) { return id == UI_MENU_PRESENT_IN_USE ? "in use: %s" : names[id]; }

static const char *lang_set = "", *present_set = "mailbox", *present_got = "";
static bool polish;
static const char *cfg_value(const char *k) { return !strcmp(k, "MKW_LANG") ? lang_set : present_set; }
static int romfs_has_language(const char *code) { return polish && !strcmp(code, "pl"); }
static const char *gfx_window_present_mode(void) { return present_got; }
static const char *const *row_vals;
static int row_n, row_cur;
static void opt_choice_list(const char *key, UiTextId label, const char *const *vals, const char *const *nm, int n,
                            UiTextId desc, int cur) {
    (void)key, (void)label, (void)nm, (void)desc;
    static const char *keep[64];
    for (int i = 0; i < n; i++) keep[i] = vals[i];
    row_vals = keep, row_n = n, row_cur = cur;
}

#include "ui_text_lang.inc"
#include "pieces.inc"

static int has(const char *code) {
    for (int i = 0; i < row_n; i++)
        if (!strcmp(row_vals[i], code)) return 1;
    return 0;
}

static const char *selected(const char *set) {
    lang_set = set;
    row_game_lang();
    return row_cur < 0 ? "none" : row_vals[row_cur];
}

int main() {
    row_game_lang();
    assert(has("zh-Hans") && has("zh-Hant") && !has("zh-CN") && !has("zh-TW"));   // the game's codes (#1012)
    assert(has("pt-BR") && has("pt") && !has("pl") && !has("th") && row_cur == 0 && !*row_vals[0]);
    int n = row_n;
    polish = true;
    row_game_lang();
    assert(has("pl") && !has("th") && row_n == n + 1);
    assert(!strcmp(selected("pl"), "pl"));
    assert(has("es-419") && has("en-GB") && has("fr-CA"));                           // the game's variants (#1291)
    assert(!strcmp(selected("es-419"), "es-419") && !strcmp(selected("en-GB"), "en-GB"));
    assert(!strcmp(selected("fr-CA"), "fr-CA") && !strcmp(selected("es"), "es"));
    assert(!strcmp(selected("zh-CN"), "zh-Hans"));
    assert(!strcmp(selected("pt-BR"), "pt-BR") && !strcmp(selected(""), ""));
    assert(!strcmp(selected("xx"), "none"));

    assert(present_note() == nullptr);                                               // no swapchain yet
    present_got = "fifo";
    assert(!strcmp(present_note(), "in use: UI_MENU_PRESENT_VSYNC"));                // asked mailbox, got VSync
    present_set = "fifo";
    assert(present_note() == nullptr);
    present_got = "other";
    assert(present_note() == nullptr && settings_present_name("other") == nullptr);
    puts("ok");
    return 0;
}
"""


@pytest.fixture(scope="module")
def exe(tmp_path_factory: pytest.TempPathFactory) -> Path:
    pieces = srccut.function(SOURCE, "static void row_game_lang(") + srccut.between(
        SOURCE, "const char *settings_present_name(", "static void hdr_rows(void);"
    )
    cuts = {"ui_text_lang.inc": srccut.function(UI_TEXT, "const char *ui_text_lang("), "pieces.inc": pieces}
    return srccut.build(tmp_path_factory.mktemp("settings_tabs"), HARNESS, cuts,
                        flags=("-x", "c++", "-std=c++17", "-Wall", "-Werror", "-Wno-format-security"))  # fmt: skip


def test_language_row_and_present_note(exe: Path) -> None:
    r = srccut.run(exe)
    assert r.returncode == 0 and r.stdout == "ok\n", r.stdout + r.stderr


UPSCALER = r"""
// C headers: the Windows CI's clang is older than the MSVC STL's <cstdio> accepts (STL1000)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IDS(X) X(UI_MENU_PERF_OFF) X(UI_MENU_TEMPORAL) X(UI_MENU_TEMPORAL_DESC) X(UI_MENU_AFTER_RESTART) \
    X(UI_MENU_NOT_AVAILABLE) X(UI_MENU_DOCKED_ONLY) X(UI_MENU_LIB_FETCHING) X(UI_MENU_LIB_FAILED) X(UI_MENU_LIB_READY) \
    X(UI_MENU_FSR4_LINUX_LIBRARY) X(UI_MENU_TQ_NATIVE) X(UI_MENU_TQ_NATIVE_AA)
#define ENUM(x) x,
#define NAME(x) #x,
enum UiTextId { IDS(ENUM) };
static const char *const ids[] = {IDS(NAME)};
static const char *menu_text(UiTextId id) {
    return id == UI_MENU_LIB_FETCHING ? "fetching %s %d" : id == UI_MENU_LIB_FAILED ? "failed %s: %s"
         : id == UI_MENU_LIB_READY    ? "ready %s"        : ids[id];
}
static void opt_text(UiTextId id, bool warn = false) { printf("note %s%s\n", ids[id], warn ? " warn" : ""); }
static void opt_text(const char *text, bool warn = false) { printf("note %s%s\n", text, warn ? " warn" : ""); }
static bool opt_choice_list(const char *key, UiTextId label, const char *const *vals, const char *const *names, int n,
                            UiTextId desc) {
    printf("%s %s %s:", key, ids[label], ids[desc]);
    for (int i = 0; i < n; i++) printf(" %s=%s", vals[i], names[i]);
    printf("\n");
    return false;
}
struct LibsState {
    int running;
    long long done, total;
    int fetched, finished;
    char features[64], error[256];
};
static LibsState libs = {};
static LibsState libs_state(void) { return libs; }
static const char *temporal = "fsr4";
static const char *cfg_value(const char *k) { return !strcmp(k, "MKW_TEMPORAL") ? temporal : ""; }
static int vk_tmp_menu_state(const char *k) { (void)k; return 0; }
static int lookups, library_there;
static unsigned version = 7;
static unsigned cfg_version(void) { return version; }
static int vk_tmp_fsr4_library_path(char *out, size_t cap) { (void)out, (void)cap; lookups++; return library_there; }
static void libs_sync(void) { printf("libs synced\n"); }

#include "pieces.inc"

int main(int argc, char **argv) {
    (void)argc;
    if (!strcmp(argv[1], "row")) row_temporal();
    if (!strcmp(argv[1], "frames")) {   // the open menu's frames, a setting changed, the library put in place
        for (int i = 0; i < 3; i++) row_temporal();
        printf("lookups %d\n", lookups);
        library_there = 1;   // not seen until a setting changes
        row_temporal();
        printf("lookups %d\n", lookups);
        version++;
        for (int i = 0; i < 3; i++) row_temporal();
        printf("lookups %d\n", lookups);
        temporal = "fsr3";   // another engine: its library is not looked for
        version++;
        row_temporal();
        printf("lookups %d\n", lookups);
    }
    if (!strcmp(argv[1], "want")) {   // want NV TEMPORAL FG ENGINE RENHDRUM WINDOWS
        char want[64] = "";
        libs_wanted(want, sizeof want, argv[2][0] == '1', argv[3], argv[4][0] == '1', argv[5], argv[6][0] == '1',
                    argv[7][0] == '1');
        printf("want '%s'\n", want);
    }
    if (!strcmp(argv[1], "native")) printf("%s\n", ids[native_quality_label(argv[2])]);
    if (!strcmp(argv[1], "note")) {   // note TEMPORAL STATE NO_LIBRARY [FETCHING_FEATURES]
        if (argc > 5) libs.running = 1, libs.done = 1, libs.total = 2, snprintf(libs.features, 64, "%s", argv[5]);
        const char *names[4] = {"off", "NVIDIA DLSS", "AMD FSR 3.1", "AMD FSR 4"};
        temporal_note(argv[2], names, atoi(argv[3]), argv[4][0] == '1');
    }
    return 0;
}
"""


@pytest.fixture(scope="module")
def upscaler_exe(tmp_path_factory: pytest.TempPathFactory) -> Path:
    names = ("static void engine_note(", "static void libs_wanted(", "static void libs_note(")
    names += ("static void temporal_note(", "static bool fsr4_library_missing(", "static void row_temporal(")
    names += ("static UiTextId native_quality_label(",)
    cuts = {"pieces.inc": "".join(srccut.function(SOURCE, n) for n in names)}
    flags = ("-x", "c++", "-std=c++17", "-Wall", "-Werror", "-Wno-format-security", "-Wno-unused-function")
    return srccut.build(tmp_path_factory.mktemp("settings_upscaler"), UPSCALER, cuts, flags=flags)


def lines(exe: Path, *args: str) -> list[str]:
    r = srccut.run(exe, *args)
    assert r.returncode == 0, r.stderr
    return r.stdout.splitlines()


def test_the_upscaler_row_has_four_engines(upscaler_exe: Path) -> None:
    assert lines(upscaler_exe, "row")[0] == (
        "MKW_TEMPORAL UI_MENU_TEMPORAL UI_MENU_TEMPORAL_DESC: off=UI_MENU_PERF_OFF dlss=NVIDIA DLSS "
        "fsr3=AMD FSR 3.1 fsr4=AMD FSR 4"
    )


@pytest.mark.parametrize(
    ("args", "want"),
    [
        (("1", "fsr4", "0", "flow", "0", "1"), "fsr3"),  # Windows: AMD's SDK 2.4.0, FSR 3.1's files
        (("1", "fsr4", "0", "flow", "0", "0"), ""),  # Linux: the player's own library, nothing fetched
        (("1", "fsr3", "0", "flow", "0", "1"), "fsr3"),
        (("1", "fsr3", "0", "flow", "0", "0"), ""),
        (("1", "fsr4", "1", "dlss", "1", "1"), "dlssg,fsr3,renhdrum"),
        (("1", "dlss", "1", "dlss", "0", "0"), "dlss,dlssg"),
        (("0", "dlss", "1", "dlss", "0", "1"), ""),  # DLSS's files for an NVIDIA card only
        (("1", "off", "1", "fsr3", "0", "1"), "fsr3,fsr3fg"),
    ],
)
def test_the_libraries_the_picks_ask_for(upscaler_exe: Path, args: tuple[str, ...], want: str) -> None:
    assert lines(upscaler_exe, "want", *args) == [f"want '{want}'"]


@pytest.mark.parametrize(
    ("args", "said"),
    [
        (("fsr4", "2", "1"), ["note UI_MENU_FSR4_LINUX_LIBRARY warn"]),  # Linux, no library: where one goes
        (("fsr4", "1", "0"), ["note UI_MENU_AFTER_RESTART warn"]),  # found after the start: the next start
        (("fsr4", "2", "0"), ["note UI_MENU_NOT_AVAILABLE warn"]),
        (("fsr4", "0", "0"), []),
        (("fsr4", "2", "0", "fsr3"), ["note fetching AMD FSR 4 50"]),  # Windows: FSR 3.1's files, under FSR 4's name
        (("fsr4", "4", "0"), ["note UI_MENU_DOCKED_ONLY warn"]),  # handheld mode (#1319)
        (("fsr3", "2", "1"), ["note UI_MENU_NOT_AVAILABLE warn"]),  # the Linux text is FSR 4's only
        (("fsr3", "2", "0", "fsr3"), ["note fetching AMD FSR 3.1 50"]),
        (("dlss", "1", "0"), ["note UI_MENU_AFTER_RESTART warn"]),
    ],
)
def test_the_note_under_the_upscaler_row(upscaler_exe: Path, args: tuple[str, ...], said: list[str]) -> None:
    assert lines(upscaler_exe, "note", *args) == said


# The row is laid out on every frame of the open menu: the library is looked for once per change of the settings, not
# per frame (one or two access() calls each, review of #1173), and the note follows what the last lookup found.
@pytest.mark.skipif(sys.platform == "win32", reason="Windows has FSR 4 in AMD's library: no file is looked for")
def test_the_library_is_looked_for_once_per_change_of_the_settings(upscaler_exe: Path) -> None:
    out = lines(upscaler_exe, "frames")
    assert [x for x in out if x.startswith("lookups")] == ["lookups 1", "lookups 1", "lookups 2", "lookups 2"]
    notes = [x for x in out if x.startswith("note")]
    assert notes[:4] == ["note UI_MENU_FSR4_LINUX_LIBRARY warn"] * 4  # still the missing library's note
    assert "note UI_MENU_FSR4_LINUX_LIBRARY warn" not in notes[4:]


# The quality row's 100 % entry carries the name its engine's maker gives the mode: NVIDIA's DLAA, AMD's Native AA.
@pytest.mark.parametrize(
    ("engine", "label"),
    [
        ("fsr4", "UI_MENU_TQ_NATIVE_AA"),
        ("fsr3", "UI_MENU_TQ_NATIVE_AA"),
        ("dlss", "UI_MENU_TQ_NATIVE"),
        ("off", "UI_MENU_TQ_NATIVE"),  # no engine picked: the text the row had
    ],
)
def test_the_native_entry_is_named_for_the_engine(upscaler_exe: Path, engine: str, label: str) -> None:
    assert lines(upscaler_exe, "native", engine) == [label]


# The Screen and General tabs as written, each row's key printed in order (a heading as "group"): every other row and
# helper is a stub that prints its key, so a row moved from one tab to the other moves in this list too
TABS = r"""
#include <stdio.h>
#include <string.h>

enum UiTextId { UI_ANY, UI_MENU_GROUP_LANGUAGE, UI_MENU_GRAPHICS, UI_MENU_GROUP_LAN };
#define X(n) static const UiTextId n = UI_ANY;
X(UI_MENU_FULLSCREEN) X(UI_MENU_FULLSCREEN_DESC) X(UI_MENU_PRESENT_MAILBOX) X(UI_MENU_PRESENT_VSYNC)
X(UI_MENU_PRESENT_IMMEDIATE) X(UI_MENU_PRESENT) X(UI_MENU_PRESENT_DESC) X(UI_MENU_PICTURE_FIT_KEEP)
X(UI_MENU_PICTURE_FIT_STRETCH) X(UI_MENU_PICTURE_FIT) X(UI_MENU_PICTURE_FIT_DESC) X(UI_MENU_ASPECT_WINDOW)
X(UI_MENU_ASPECT) X(UI_MENU_ASPECT_DESC) X(UI_MENU_HUD_POSITION_16X9) X(UI_MENU_HUD_POSITION_EDGES)
X(UI_MENU_HUD_POSITION) X(UI_MENU_HUD_POSITION_DESC) X(UI_MENU_FPCAM) X(UI_MENU_FPCAM_DESC) X(UI_MENU_FPCAM_SHAKE)
X(UI_MENU_FPCAM_SHAKE_DESC) X(UI_MENU_FPCAM_HEIGHT) X(UI_MENU_FPCAM_HEIGHT_DESC) X(UI_MENU_FPCAM_AHEAD)
X(UI_MENU_FPCAM_AHEAD_DESC) X(UI_MENU_FPCAM_PITCH) X(UI_MENU_FPCAM_PITCH_DESC) X(UI_MENU_FPS_AUTO) X(UI_MENU_PERF_OFF)
X(UI_MENU_HDR) X(UI_MENU_HDR_DESC) X(UI_MENU_MENU_LANG_AUTO) X(UI_MENU_LANGNAME_EN) X(UI_MENU_LANGNAME_JA)
X(UI_MENU_LANGNAME_FR) X(UI_MENU_LANGNAME_DE) X(UI_MENU_LANGNAME_IT) X(UI_MENU_LANGNAME_ES) X(UI_MENU_LANGNAME_NL)
X(UI_MENU_LANGNAME_PT) X(UI_MENU_LANGNAME_PT_BR) X(UI_MENU_LANGNAME_RU) X(UI_MENU_LANGNAME_ZH_HANS)
X(UI_MENU_LANGNAME_ZH_HANT) X(UI_MENU_LANGNAME_KO) X(UI_MENU_LANGNAME_ES_419) X(UI_MENU_LANGNAME_CA)
X(UI_MENU_LANGNAME_GL) X(UI_MENU_LANGNAME_EU) X(UI_MENU_LANGNAME_PL) X(UI_MENU_LANGNAME_TR) X(UI_MENU_LANGNAME_UK)
X(UI_MENU_LANGNAME_TH) X(UI_MENU_LANGNAME_VI) X(UI_MENU_LANGNAME_ID) X(UI_MENU_LANGNAME_AR) X(UI_MENU_LANGNAME_HI)
X(UI_MENU_MENU_LANG) X(UI_MENU_MENU_LANG_DESC) X(UI_MENU_LAN) X(UI_MENU_LAN_DESC)
#undef X

static const char *menu_text(UiTextId) { return ""; }
static const char *cfg_value(const char *) { return "classic"; }
static const char *present_note(void) { return nullptr; }
static void row(const char *k) { puts(k); }
static void opt_begin(const char *id, float) { printf("begin %s\n", id); }
static void opt_end(void) { puts("end"); }
static void opt_group(UiTextId id) {
    row(id == UI_MENU_GROUP_LANGUAGE ? "group language"
        : id == UI_MENU_GRAPHICS     ? "group picture"
        : id == UI_MENU_GROUP_LAN    ? "group lan"
                                     : "group");
}
static void opt_toggle(const char *k, UiTextId, UiTextId) { row(k); }
static void opt_choice(const char *k, UiTextId, const UiTextId *, int, UiTextId, const char * = nullptr) { row(k); }
static void opt_choice_list(const char *k, UiTextId, const char *const *, const char *const *, int, UiTextId,
                            int = 0) { row(k); }
static void opt_slider(const char *k, UiTextId, float, float, UiTextId, float, const char *) { row(k); }
static void row_fullscreen_mode(void) { row("MKW_FULLSCREEN_MODE"); }
static void row_window_size(void) { row("MKW_WINDOW_SIZE"); }
static void row_gpu(void) { row("MKW_GPU"); }
static void row_game_lang(void) { row("MKW_LANG"); }
static void hdr_rows(void) { row("hdr_rows"); }
static void row_lan_network(void) { row("MKW_LAN_IP"); }
static void rows_inet(void) { row("rows_inet"); }
static void rows_updates(void) { row("rows_updates"); }
static void rows_remote_play(void) { row("rows_remote_play"); }
static void rows_stream(void) { row("rows_stream"); }
static void rows_profile(void) { row("rows_profile"); }

#include "tabs.inc"

int main() {
    tab_screen(1.0f);
    tab_general(1.0f);
    return 0;
}
"""


@pytest.fixture(scope="module")
def tabs(tmp_path_factory: pytest.TempPathFactory) -> dict[str, list[str]]:
    names = ("static void rows_languages(", "static void tab_screen(", "static void tab_general(")
    cuts = {"tabs.inc": "".join(srccut.function(SOURCE, n) for n in names)}
    flags = ("-x", "c++", "-std=c++17", "-Wall", "-Werror", "-Wno-unused-function")
    exe = srccut.build(tmp_path_factory.mktemp("settings_tab_rows"), TABS, cuts, flags=flags)
    out, tab = {}, None
    for line in lines(exe):
        if line.startswith("begin "):
            tab = out.setdefault(line.removeprefix("begin ##"), [])
        elif line != "end":
            tab.append(line)
    return out


def test_the_languages_are_in_the_screen_tab_with_the_window(tabs: dict[str, list[str]]) -> None:
    screen, general = tabs["screen"], tabs["general"]
    assert "MKW_LANG" not in general and "MKW_MENU_LANG" not in general  # the maintainer, 25/12/2026
    # after the window's rows, under a Language heading of their own, then the Picture heading
    at = screen.index("group language")
    assert screen.index("MKW_VK_PRESENT") < at
    assert screen[at + 1 : at + 4] == ["MKW_LANG", "MKW_MENU_LANG", "group picture"]
    assert general[:3] == ["group lan", "MKW_LAN", "MKW_LAN_IP"]  # under a LAN heading (the maintainer, 25/12/2026)
    assert general[-1] == "rows_profile"  # the profile's name, under its own heading, last (29/12/2026)
    # the start screen and interface choices went with mkw-recomp's native interface (the maintainer, 25/12/2026)
    gone = {"MKW_START_SCREEN", "MKW_SHELL", "MKW_UI_THEME", "MKW_UI_CONTRAST", "MKW_MENU_FPS"}
    assert not gone & {row for rows in tabs.values() for row in rows}


# The Advanced tab as written, with the test builds' rows (rows_test_builds, Windows only: built here as on Windows),
# each row printed in order; the confirmation popup's ImGui calls are stubs that draw nothing
ADVANCED = r"""
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "ui_text.h"

const char *menu_text(UiTextId) { return ""; }
#define PLAT_PATH_MAX 260
enum { TEST_KEY_REFUSED = 2 };
static bool managed;
static void row(const char *k) { puts(k); }
static void opt_begin(const char *id, float) { printf("begin %s\n", id); }
static void opt_end(void) { puts("end"); }
static void opt_text(UiTextId, bool) {}
static void opt_group(UiTextId id) {
    row(id == UI_MENU_GROUP_DEV ? "group dev" : id == UI_MENU_GROUP_DIAG ? "group diag" : "group");
}
static void opt_toggle(const char *k, UiTextId, UiTextId, bool = false) { row(k); }
static void opt_choice(const char *k, UiTextId, const UiTextId *, int, UiTextId, const char * = nullptr) { row(k); }
static void opt_slider(const char *k, UiTextId, float, float, UiTextId, float, const char *) { row(k); }
static bool opt_button(const char *id, UiTextId, UiTextId, const char * = "") { row(id); return false; }
static void opt_disable_next(UiTextId) {}
static bool opt_sinking(void) { return false; }
static void opt_sink_refuse(void) {}
static void opt_focus_key(const char *) {}
static void row_set_or_not(const char *k, UiTextId, UiTextId, const char *) { row(k); }
static bool validation_layer_present(void) { return true; }
static bool cfg_bool(const char *) { return true; }
static bool sysinfo_log_folder(char *dir, size_t cap) { snprintf(dir, cap, "."); return true; }
static bool plat_open_folder(const char *) { return true; }
static int sysinfo_text(char *, size_t) { return 0; }
static bool plat_clipboard_set(const char *) { return true; }
static uint64_t plat_now_ns(void) { return 0; }
static void reset_all(void) {}
static bool updates_managed_externally(void) { return managed; }
static bool update_test_key_saved(void) { return true; }
static int update_test_key_status(void) { return 0; }
static int update_test_key_set(const char *) { return 0; }
static void update_test_key_forget(void) {}
static char *SDL_GetClipboardText(void) { return nullptr; }
static void SDL_SetClipboardText(const char *) {}
static void SDL_free(void *) {}
static void rt_log(const char *, ...) {}
static bool g_modal;

struct ImVec2 { float x, y; ImVec2(float a = 0, float b = 0) : x(a), y(b) {} };
enum { ImGuiCond_Always, ImGuiWindowFlags_NoDecoration = 1, ImGuiWindowFlags_AlwaysAutoResize = 2 };
enum { ImGuiKey_Escape, ImGuiKey_GamepadFaceRight };
namespace ImGui {
struct Viewport { ImVec2 GetCenter() const { return {}; } };
struct Style { ImVec2 FramePadding; };
}
using ImGuiStyle = ImGui::Style;
namespace ImGui {
static void OpenPopup(const char *) {}
static Viewport viewport;
static Style style;
static Viewport *GetMainViewport() { return &viewport; }
static void SetNextWindowPos(ImVec2, int, ImVec2) {}
static bool BeginPopupModal(const char *, bool *, int) { return false; }
static void TextUnformatted(const char *) {}
static void Spacing() {}
static const Style &GetStyle() { return style; }
static ImVec2 CalcTextSize(const char *) { return {}; }
static bool Button(const char *, ImVec2) { return false; }
static bool IsWindowAppearing() { return false; }
static void SetItemDefaultFocus() {}
static void SameLine() {}
static bool IsKeyPressed(int, bool) { return false; }
static void CloseCurrentPopup() {}
static void EndPopup() {}
}

#if defined(AS_WINDOWS) && !defined(_WIN32)
#define _WIN32 1   // the test builds' rows exist on Windows only: the cut as the Windows build sees it
#endif
#include "advanced.inc"

int main(int argc, char **argv) {
    managed = argc > 1;   // under RecompLauncher, which updates the game itself
    tab_advanced(1.0f);
    return 0;
}
"""


def advanced_build(tmp_path_factory: pytest.TempPathFactory, windows: bool) -> Path:
    names = ("struct ActionNote {", "static const char *action_value(", "static void action_done(")
    names += ("static void rows_updates(", "static void tab_advanced(")
    cuts = {
        "advanced.inc": "".join(srccut.function(SOURCE, n) + (";\n" if n.startswith("struct") else "") for n in names)
    }
    flags = ("-x", "c++", "-std=c++17", "-Wall", "-Werror", "-Wno-unused-function", "-I", str(UI_TEXT.parent))
    flags += ("-DAS_WINDOWS",) if windows else ()
    return srccut.build(tmp_path_factory.mktemp("settings_advanced"), ADVANCED, cuts, flags=flags)


@pytest.fixture(scope="module")
def advanced_exe(tmp_path_factory: pytest.TempPathFactory) -> Path:
    return advanced_build(tmp_path_factory, True)


@pytest.fixture(scope="module")
def advanced_linux_exe(tmp_path_factory: pytest.TempPathFactory) -> Path:
    if os.name == "nt":
        pytest.skip("the Windows build always has the test builds' rows")
    return advanced_build(tmp_path_factory, False)


def test_the_test_builds_rows_are_last_in_advanced_under_dev(advanced_exe: Path, tabs: dict[str, list[str]]) -> None:
    rows = lines(advanced_exe)
    dev = ["group dev", "MKW_UPDATE_CHECK", "MKW_UPDATE_TEST", "##test_key", "##test_key_forget", "end"]
    assert rows[-6:] == dev  # the update check first, from General too (the maintainer, 25/12/2026)
    assert rows.index("group diag") < rows.index("##reset") < rows.index("group dev")  # Reset stays under Diagnostics
    assert not {"rows_updates", "MKW_UPDATE_CHECK"} & set(tabs["general"])  # the maintainer, 25/12/2026
    # where the launcher updates the game itself, no rows and no empty Dev heading
    assert not {"group dev", "MKW_UPDATE_CHECK"} & set(lines(advanced_exe, "managed"))


def test_on_linux_dev_holds_the_update_check_alone(advanced_linux_exe: Path) -> None:
    assert lines(advanced_linux_exe)[-3:] == ["group dev", "MKW_UPDATE_CHECK", "end"]
