"""input_rumble (runtime/input/input.c) hands a remote player's rumble to the hook the browser stream sets
(input_remote_rumble_set), cut from the real source against stubs: a browser's player goes to the hook with the
game's values, a local gamepad's player to SDL as before, and without a hook a remote player does not rumble.

Why: the friends who play in a browser felt nothing when the game rumbled their player (25/12/2026): their player has
no SDL gamepad on the host, so input_rumble had nowhere to send it.
Usage: uv run pytest tests/runtime/input/test_input_remote_rumble.py
"""

from __future__ import annotations

from pathlib import Path

import pytest

import srccut

ROOT = Path(__file__).resolve().parents[3]
SOURCE = ROOT / "runtime/input/input.c"

HARNESS = r"""
#include <stdint.h>
#include <stdio.h>
#define INPUT_MAX_PLAYERS 8
typedef int (*InputRemoteRumble)(int player, uint16_t low, uint16_t high, uint32_t ms);
typedef struct { int x; } PlatMutex;
typedef struct { int x; } PlatCond;
typedef struct SDL_Gamepad SDL_Gamepad;
typedef struct { uint16_t low, high; uint32_t ms; uint8_t pending; } RumbleReq;
typedef struct { int on, rumble; } Snap;
static PlatMutex lock, snap_lock;
static PlatCond snap_req;
static uint8_t remote_on[INPUT_MAX_PLAYERS];
static Snap snap[INPUT_MAX_PLAYERS];
static RumbleReq rumble_q[INPUT_MAX_PLAYERS];
static int rumble_waiting, state = 1, pad_rumble = 1, extra_rumble[INPUT_MAX_PLAYERS];
static SDL_Gamepad *pad, *extra[INPUT_MAX_PLAYERS];
static void plat_mutex_lock(PlatMutex *m) { (void)m; }
static void plat_mutex_unlock(PlatMutex *m) { (void)m; }
static void plat_cond_signal(PlatCond *c) { (void)c; }
static unsigned cfg_version(void) { return 1; }
static int thread_on(void) { return 0; }
static int wheel_owns_rumble(int p) { (void)p; return 0; }
static int SDL_RumbleGamepad(SDL_Gamepad *g, uint16_t lo, uint16_t hi, uint32_t ms) {
    printf("sdl %p %u %u %u\n", (void *)g, lo, hi, ms);
    return 1;
}
static int SDL_RumbleGamepadTriggers(SDL_Gamepad *g, uint16_t lo, uint16_t hi, uint32_t ms) {
    (void)g, (void)lo, (void)hi, (void)ms;
    return 1;
}
static int cfg_bool(const char *k) { (void)k; return 0; }
int input_rumble_triggers_enabled(void);
int input_rumble(int player, uint16_t low, uint16_t high, uint32_t ms);
void input_remote_rumble_set(InputRemoteRumble fn);

#include "pieces.inc"

static int hook(int player, uint16_t low, uint16_t high, uint32_t ms) {
    printf("hook %d %u %u %u\n", player, low, high, ms);
    return player != 3;   /* player 4: a Remote Play guest's keyboard, none of the stream's */
}

int main(void) {
    static int dummy;
    extra[1] = (SDL_Gamepad *)&dummy, extra_rumble[1] = 1;   /* player 2: a local gamepad */
    remote_on[2] = remote_on[3] = 1;                         /* players 3 and 4: remote */
    printf("ret %d\n", input_rumble(2, 100, 200, 250));      /* no hook yet: nothing */
    input_remote_rumble_set(hook);
    printf("ret %d\n", input_rumble(2, 100, 200, 250));
    printf("ret %d\n", input_rumble(3, 1, 2, 0));
    printf("ret %d\n", input_rumble(1, 300, 400, 250));
    return 0;
}
"""


@pytest.fixture(scope="module")
def out(tmp_path_factory: pytest.TempPathFactory) -> list[str]:
    pieces = srccut.between(SOURCE, "static InputRemoteRumble remote_rumble;", "void input_remote_key(")
    pieces += srccut.function(SOURCE, "int input_rumble_triggers_enabled(void) {")
    pieces += srccut.function(SOURCE, "int input_rumble(int player, uint16_t low, uint16_t high, uint32_t ms) {")
    exe = srccut.build(tmp_path_factory.mktemp("remote_rumble"), HARNESS, {"pieces.inc": pieces})
    return srccut.run(exe).stdout.splitlines()


def test_a_remote_player_rumbles_through_the_hook(out: list[str]) -> None:
    assert out[0] == "ret 0"  # before the stream sets its hook: nowhere to send it
    assert out[1:3] == ["hook 2 100 200 250", "ret 1"]


def test_a_player_the_hook_does_not_have_is_refused(out: list[str]) -> None:
    assert out[3:5] == ["hook 3 1 2 0", "ret 0"]


def test_a_local_gamepad_still_rumbles_through_sdl(out: list[str]) -> None:
    assert out[5].startswith("sdl ") and out[5].endswith(" 300 400 250") and out[6] == "ret 1"
