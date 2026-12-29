"""The name the game shows (runtime/core/base/players.c player_name_or, player_has_name, player_name_set), cut from
the real source over a made-up file system: a profile's nickname.txt first; without one the Internet LAN's player
name (MKW_INET_NAME) cut to 10 characters; else "Player". player_name_set writes the cleaned name, never an empty one.

Why: RecompLauncher skips the start screen, so its Profiles page never wrote nickname.txt and every player was
"Player" in races, whatever name they typed in F1 (a player's report, 29/12/2026).

Usage: uv run pytest tests/runtime/core/base/test_players.py
"""

from pathlib import Path

import pytest

import srccut

ROOT = Path(__file__).resolve().parents[4]
SOURCE = ROOT / "runtime/core/base/players.c"

HARNESS = r"""
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define PLAT_PATH_MAX 260
#define PLAYER_NAME_CHARS 10
#define PLAYER_NAME_BYTES 33
#define PLAYER_DEFAULT_NAME "Player"
static void rt_log(const char *f, ...) { (void)f; }
// one file: <dir>/nickname.txt, its text in file_text (NULL: missing)
static char file_text[256];
static int file_there, writes;
static void *plat_file_read(const char *path, uint64_t *size) {
    (void)path;
    if (!file_there) return NULL;
    char *t = malloc(strlen(file_text) + 1);
    strcpy(t, file_text);
    *size = strlen(t);
    return t;
}
static int plat_file_write_atomic(const char *path, const void *data, size_t n) {
    (void)path;
    memcpy(file_text, data, n), file_text[n] = 0, file_there = 1, writes++;
    return 1;
}
static void plat_file_mkdir_p(const char *dir) { (void)dir; }
#include "players.inc"

int main(int argc, char **argv) {
    // argv: [file text or "-" for none] [MKW_INET_NAME or "-"] [name to set or "-"]
    file_there = strcmp(argv[1], "-") != 0;
    if (file_there) snprintf(file_text, sizeof file_text, "%s", argv[1]);
    const char *inet = argc > 2 && strcmp(argv[2], "-") ? argv[2] : NULL;
    if (argc > 3 && strcmp(argv[3], "-")) {   // set first: the order of printf's arguments is unspecified
        int ok = player_name_set("p", argv[3]);
        printf("set %d writes %d\n", ok, writes);
    }
    char out[PLAYER_NAME_BYTES];
    player_name_or("p", inet, out);
    int has = player_has_name("p");
    for (char *c = file_text; *c; c++)   // one output line: the file's line ends shown as |
        if (*c == '\n') *c = '|';
    printf("[%s] has %d file [%s]\n", out, has, file_there ? file_text : "-");
    return 0;
}
"""


@pytest.fixture(scope="module")
def exe(tmp_path_factory: pytest.TempPathFactory) -> Path:
    body = (
        srccut.function(SOURCE, "void player_name_clean(")
        + srccut.function(SOURCE, "static void read_name(")
        + srccut.function(SOURCE, "void player_name(")
        + srccut.function(SOURCE, "int player_has_name(")
        + srccut.function(SOURCE, "void player_name_or(")
        + srccut.function(SOURCE, "static int write_name(")
        + srccut.function(SOURCE, "int player_name_set(")
    )
    flags = ("-std=gnu11", "-Wall", "-Werror", "-Wno-unused-function")
    return srccut.build(tmp_path_factory.mktemp("players"), HARNESS, {"players.inc": body}, flags=flags)


def run(exe: Path, *args: str) -> list[str]:
    r = srccut.run(exe, *args)
    assert r.returncode == 0, r.stderr
    return r.stdout.splitlines()


def test_the_profile_name_comes_first(exe: Path) -> None:
    assert run(exe, "MiDooM\n", "Someone") == ["[MiDooM] has 1 file [MiDooM|]"]


def test_without_nickname_txt_the_internet_lan_name_cut_to_10(exe: Path) -> None:
    # RecompLauncher: no Profiles page, no nickname.txt; F1's player name takes 16 characters, the race 10
    assert run(exe, "-", "  MiDooM the Great  ") == ["[MiDooM the] has 0 file [-]"]
    assert run(exe, "   \n", "MiDooM") == ["[MiDooM] has 0 file [   |]"]  # an empty file is no name


def test_with_neither_the_default(exe: Path) -> None:
    assert run(exe, "-", "-") == ["[Player] has 0 file [-]"]
    assert run(exe, "-", "\x01\x02") == ["[Player] has 0 file [-]"]


def test_set_writes_the_cleaned_name_and_never_an_empty_one(exe: Path) -> None:
    assert run(exe, "-", "-", "  Kart King  ") == ["set 1 writes 1", "[Kart King] has 1 file [Kart King]"]
    assert run(exe, "Old", "-", "   ") == ["set 0 writes 0", "[Old] has 1 file [Old]"]
