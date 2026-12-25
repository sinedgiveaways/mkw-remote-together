"""The cheats in solo only (runtime/core/hacks/lock.c hacks_solo, hacks_solo_at_start, hacks_off), cut from the real
source over stubs of what makes a game not solo (the maintainer, 25/12/2026):

- solo: one player and nobody else; the cheats work (hacks_off 0) unless a plugin holds the lock.
- not solo, each on its own: LAN play on, an Internet LAN session, a Steam Remote Play Together guest, a friend in a
  browser, a second player's controller (input_player_mask beyond player 1).
- before input runs no controller is asked (it would start them from that thread): LAN play and the Internet LAN only,
  which is all hacks_solo_at_start asks, for the cheats that act once at start (seed, unlock, quick race).

Usage: uv run pytest tests/runtime/core/hacks/test_lock.py
"""

from __future__ import annotations

from pathlib import Path

import pytest

import srccut

ROOT = Path(__file__).resolve().parents[4]
SOURCE = ROOT / "runtime/core/hacks/lock.c"

HARNESS = r"""
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int lan, inet, guests, browsers, running = 1, asked;
static uint32_t mask = 1;
static int cfg_bool(const char *k) { return !strcmp(k, "MKW_LAN") && lan; }
static int ov_inet_active(void) { return inet; }
static int steam_rpt_guests(void) { return guests; }
static int webplay_clients(void) { return browsers; }
static int input_gamepads_running(void) { return running; }
static uint32_t input_player_mask(void) { asked++; return mask; }
static void rt_log(const char *f, ...) { (void)f; }

#include "lock.inc"

int main(int argc, char **argv) {
    // argv[1]: what is on: l LAN, i Internet LAN, g a guest, b a browser, 2 a second controller, k the lock,
    // s input not started yet
    for (const char *c = argv[1]; *c; c++) {
        if (*c == 'l') lan = 1;
        if (*c == 'i') inet = 1;
        if (*c == 'g') guests = 1;
        if (*c == 'b') browsers = 1;
        if (*c == '2') mask = 3;
        if (*c == 'k') atomic_store(&locked, 1);
        if (*c == 's') running = 0;
    }
    (void)argc;
    // one call after the other: printf's arguments have no order (the Windows CI read asked first)
    int solo = hacks_solo(), start = hacks_solo_at_start(), off = hacks_off();
    printf("solo %d start %d off %d asked %d\n", solo, start, off, asked > 0);
    return 0;
}
"""


@pytest.fixture(scope="module")
def exe(tmp_path_factory: pytest.TempPathFactory) -> Path:
    cut = "static _Atomic int locked;\n" + srccut.function(SOURCE, "int hacks_locked(void)")
    cut += "".join(
        srccut.function(SOURCE, h)
        for h in ("static int solo_now(", "static void solo_log(", "int hacks_solo(void)", "int hacks_solo_at_start(",
                  "int hacks_off(void)")
    )  # fmt: skip
    return srccut.build(tmp_path_factory.mktemp("lock"), HARNESS, {"lock.inc": cut})


def run(exe: Path, on: str) -> str:
    r = srccut.run(exe, on or "-")
    assert r.returncode == 0, r.stderr
    return r.stdout.strip()


def test_solo_the_cheats_work(exe: Path) -> None:
    assert run(exe, "") == "solo 1 start 1 off 0 asked 1"


def test_a_plugins_lock_still_turns_them_off(exe: Path) -> None:
    assert run(exe, "k") == "solo 1 start 1 off 1 asked 1"


@pytest.mark.parametrize("on", ["g", "b", "2"])
def test_a_remote_player_or_a_second_controller_is_not_solo(exe: Path, on: str) -> None:
    assert run(exe, on).startswith("solo 0 start 1 off 1")  # live cheats off; those of the start already past


@pytest.mark.parametrize("on", ["l", "i"])
def test_lan_play_or_the_internet_lan_is_not_solo_from_the_start(exe: Path, on: str) -> None:
    assert run(exe, on) == "solo 0 start 0 off 1 asked 0"  # nor are the controllers asked


def test_before_input_runs_no_controller_is_asked(exe: Path) -> None:
    assert run(exe, "s2") == "solo 1 start 1 off 0 asked 0"
