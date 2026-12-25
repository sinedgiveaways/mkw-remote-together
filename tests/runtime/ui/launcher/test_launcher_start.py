"""The start screen under RecompLauncher (runtime/ui/launcher/launcher.cpp launcher_start), cut from the source over
stubs: RecompLauncher (RECOMPLAUNCHER=1) is the player's start screen, so ours is skipped, as the manifest's
MKW_START_SCREEN=skip did before that setting went with mkw-recomp's native interface (the maintainer, 25/12/2026).

- under RecompLauncher with nothing to do: skipped, the mods merged and the player's mods applied as Play does;
- not under RecompLauncher (a plain start, Steam's Big Picture included): shown, as the Start screen setting's Always;
- shown anyway when it has something to do or say: the game files not set up or gone, a setup to run again, a code
  mod to build, the last run's fatal error, View / Select held at start, a screenshot run or a GameBanana link.

Usage: uv run pytest tests/runtime/ui/launcher/test_launcher_start.py
"""

from __future__ import annotations

from pathlib import Path

import pytest

import srccut

ROOT = Path(__file__).resolve().parents[4]
SOURCE = ROOT / "runtime/ui/launcher/launcher.cpp"

HARNESS = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PLAT_PATH_MAX 1024
static struct { int shot_at, gb_open; char exe_dir[64]; } L = {0, 0, "exe"};
static int managed, present = 1, gone, code, state_file = 1, fatal, held;
static bool updates_managed_externally(void) { return managed; }
static const char *cfg_game_dir(void) { return "game"; }
static int rt_game_present(void) { return present; }
static int files_gone(void) { return gone; }
static int mods_code_changed(void) { return code; }
static int plat_file_exists(const char *p) { return state_file && strstr(p, "setup-state.json") != nullptr; }
static int last_run_fatal(void) { return fatal; }
static int start_screen_asked(void) { return held; }
static void mods_merge_sync(const char *dir) { printf("merge %s\n", dir); }
static void launcher_player_dir(char *out, size_t cap) { snprintf(out, cap, "player"); }
static void mods_before_play(const char *dir) { printf("before play %s\n", dir); }
static void rt_log(const char *fmt, ...) { (void)fmt; }

#include "start.inc"

int main(int argc, char **argv) {
    // argv: managed updated other, then any of: absent gone code fatal held shot gb
    managed = atoi(argv[1]);
    int updated = atoi(argv[2]), other = atoi(argv[3]);
    for (int i = 4; i < argc; i++) {
        if (!strcmp(argv[i], "absent")) present = 0;
        if (!strcmp(argv[i], "gone")) gone = 1;
        if (!strcmp(argv[i], "code")) code = 1;
        if (!strcmp(argv[i], "fatal")) fatal = 1;
        if (!strcmp(argv[i], "held")) held = 1;
        if (!strcmp(argv[i], "shot")) L.shot_at = 1;
        if (!strcmp(argv[i], "gb")) L.gb_open = 1;
    }
    printf("skipped %d\n", launcher_start(updated, other));
    return 0;
}
"""


@pytest.fixture(scope="module")
def exe(tmp_path_factory: pytest.TempPathFactory) -> Path:
    cuts = {"start.inc": srccut.function(SOURCE, "static int launcher_start(int updated, int other) {")}
    flags = ("-x", "c++", "-std=c++17", "-Wall", "-Werror", "-Wno-unused-function")
    return srccut.build(tmp_path_factory.mktemp("launcher_start"), HARNESS, cuts, flags=flags)


def run(exe: Path, *args: object) -> list[str]:
    r = srccut.run(exe, *map(str, args))
    assert r.returncode == 0, r.stderr
    return r.stdout.splitlines()


def test_under_recomplauncher_it_is_skipped_as_play_does(exe: Path) -> None:
    assert run(exe, 1, 0, 0) == ["merge exe", "before play player", "skipped 1"]


def test_a_plain_start_shows_it(exe: Path) -> None:
    assert run(exe, 0, 0, 0) == ["skipped 0"]


@pytest.mark.parametrize(
    ("updated", "other", "why"),
    [(0, 0, "absent"), (0, 0, "gone"), (1, 0, ""), (0, 1, ""), (0, 0, "code"), (0, 0, "fatal"), (0, 0, "held"),
     (0, 0, "shot"), (0, 0, "gb")],
)  # fmt: skip
def test_it_opens_anyway_with_something_to_do(exe: Path, updated: int, other: int, why: str) -> None:
    assert run(exe, 1, updated, other, *([why] if why else [])) == ["skipped 0"]
