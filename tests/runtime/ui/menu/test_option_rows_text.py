"""The text rows of the in-game menu (opt_text_field), cut from the real sources and built without SDL or ImGui:
runtime/ui/menu/option_rows.cpp's editing (text_type, text_back) and menu_sdl.cpp's keys that type (types_instead).

- typed text is appended while it fits: at most max_chars characters and the buffer's bytes, any language (UTF-8
  kept whole), no control character and no broken sequence; Backspace takes the last character with all its bytes.
- while a text row has the cursor, Space, Q and E type instead of pressing the row or changing tabs; otherwise they
  keep their menu use.

Why: the public game's password is typed (the maintainer, 26/12/2026: not the codes' clipboard); a cut UTF-8 byte or
a Space that presses the row would set another password than the one typed.
Usage: uv run pytest tests/runtime/ui/menu/test_option_rows_text.py
"""

from __future__ import annotations

from pathlib import Path

import pytest

import srccut

ROOT = Path(__file__).resolve().parents[4]
ROWS = ROOT / "runtime/ui/menu/option_rows.cpp"
SDL = ROOT / "runtime/ui/menu/menu_sdl.cpp"

HARNESS = r"""
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum SDL_Scancode { SDL_SCANCODE_E = 8, SDL_SCANCODE_Q = 20, SDL_SCANCODE_W = 26, SDL_SCANCODE_SPACE = 44 };

#include "piece.inc"

int main() {
    char b[16] = "";
    text_type(b, sizeof b, 6, "ab\x01" "\xc3\xa9" "\x7f");   // control characters dropped, é kept whole
    printf("[%s] %d\n", b, text_chars(b));
    text_type(b, sizeof b, 6, "\xc3" "c");                    // a broken sequence dropped, c kept
    text_type(b, sizeof b, 6, "dEFGH");                       // 6 characters at most
    printf("[%s] %d\n", b, text_chars(b));
    text_back(b);
    text_back(b);
    text_back(b);
    text_back(b);
    printf("[%s]\n", b);
    char s[8] = "";
    text_type(s, sizeof s, 64, "\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e");   // 9 bytes: the bytes cap the third out
    printf("%zu %d\n", strlen(s), text_chars(s));
    for (int i = 0; i < 5; i++) text_back(b);
    printf("[%s]\n", b);
    printf("%d%d%d%d %d%d\n", types_instead(SDL_SCANCODE_SPACE, true), types_instead(SDL_SCANCODE_Q, true),
           types_instead(SDL_SCANCODE_E, true), types_instead(SDL_SCANCODE_W, true), types_instead(SDL_SCANCODE_SPACE, false),
           types_instead(SDL_SCANCODE_Q, false));
    return 0;
}
"""


@pytest.fixture(scope="module")
def out(tmp_path_factory: pytest.TempPathFactory) -> list[str]:
    piece = "".join(
        srccut.function(ROWS, head) for head in ("static int text_chars(", "static void text_type(", "static void text_back(")
    )
    piece += srccut.function(SDL, "static bool types_instead(")
    exe = srccut.build(tmp_path_factory.mktemp("text_field"), HARNESS, {"piece.inc": piece},
                       flags=("-x", "c++", "-std=c++17", "-Wall", "-Werror"))  # fmt: skip
    r = srccut.run(exe)
    assert r.returncode == 0, r.stderr
    return r.stdout.splitlines()


def test_typed_text_fits_and_stays_whole(out: list[str]) -> None:
    assert out[0] == "[abé] 3"
    assert out[1] == "[abécdE] 6"
    assert out[3] == "6 2"  # two of the three ideographs: the third does not fit the bytes left


def test_backspace_takes_whole_characters(out: list[str]) -> None:
    assert out[2] == "[ab]"  # E, d, c, then é's two bytes at once
    assert out[4] == "[]"


def test_space_q_and_e_type_only_in_a_text_row(out: list[str]) -> None:
    assert out[5] == "1110 00"
