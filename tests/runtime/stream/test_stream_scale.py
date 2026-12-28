"""runtime/stream/stream_scale.c: the picture made smaller for one browser (bilinear, every channel alike) and the
quality a browser that fell behind steps down to (stream_level): 60 a second to 30 first, then one resolution at a
time to 480 lines, its rate cut with the picture. Each friend's own view (MKW_STREAM_OWN_VIEW): the part of the
picture a player's view is (stream_view_rect: halves with two players, quarters with three or four) and the encoder
size that keeps its shape (stream_fit: an 8:9 half stays 8:9 at a lower level, where the old min() of each side made
640x480 of it).

Why: one encoder served every browser, so one that could not keep up (Firefox at 1080p and 60) took the others down to
30 a second (24/12/2026); each browser now has its own encoder at its own level, and the picture is captured once.
Usage: uv run pytest tests/runtime/stream/test_stream_scale.py
"""

import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[3]
DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stream/stream_scale.h"
int main(int argc, char **argv) {
    if (!strcmp(argv[1], "fit")) {   /* fit FW FH MW MH */
        int w, h;
        stream_fit(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]), atoi(argv[5]), &w, &h);
        printf("%d %d\n", w, h);
        return 0;
    }
    if (!strcmp(argv[1], "view")) {   /* view VIEWS VIEW X Y W H */
        int pic[4] = {atoi(argv[4]), atoi(argv[5]), atoi(argv[6]), atoi(argv[7])}, r[4] = {0};
        int ok = stream_view_rect(atoi(argv[2]), atoi(argv[3]), pic, r);
        printf("%d %d %d %d %d\n", ok, r[0], r[1], r[2], r[3]);
        return 0;
    }
    if (!strcmp(argv[1], "level")) {   /* level W H KBPS FPS LEVEL */
        StreamQuality q = {atoi(argv[2]), atoi(argv[3]), atoi(argv[4]), atoi(argv[5])};
        StreamQuality o = stream_level(q, atoi(argv[6]));
        printf("%d %d %d %d\n", o.w, o.h, o.kbps, o.fps);
        return 0;
    }
    /* scale: a 1920x1080 picture, its left half red and right half blue (BGRA), its top row white, to 1280x720 */
    int sw = 1920, sh = 1080, dw = 1280, dh = 720;
    unsigned char *src = malloc((size_t)sw * sh * 4), *dst = malloc((size_t)dw * dh * 4);
    for (int y = 0; y < sh; y++)
        for (int x = 0; x < sw; x++) {
            unsigned char *p = src + ((size_t)y * sw + x) * 4;
            if (y == 0) p[0] = p[1] = p[2] = 255;
            else if (x < sw / 2) p[0] = 0, p[1] = 0, p[2] = 255;
            else p[0] = 255, p[1] = 0, p[2] = 0;
            p[3] = 255;
        }
    stream_scale(src, sw * 4, sw, sh, dst, dw, dh);
    const unsigned char *a = dst + ((size_t)400 * dw + 100) * 4, *b = dst + ((size_t)400 * dw + 1200) * 4;
    const unsigned char *m = dst + ((size_t)400 * dw + 639) * 4, *n = dst + ((size_t)400 * dw + 640) * 4;
    printf("%d %d %d %d | %d %d %d %d | %d %d | %d\n", a[0], a[1], a[2], a[3], b[0], b[1], b[2], b[3], m[2], n[2], dst[3]);
    return 0;
}
"""


@pytest.fixture(scope="module")
def exe(tmp_path_factory: pytest.TempPathFactory) -> Path:
    cc = shutil.which("clang") or shutil.which("cc") or shutil.which("gcc")
    if not cc:
        pytest.skip("no C compiler")
    d = tmp_path_factory.mktemp("scale")
    (d / "driver.c").write_text(DRIVER, encoding="utf-8")
    out = d / "scale.exe"
    src = [str(d / "driver.c"), str(ROOT / "runtime/stream/stream_scale.c")]
    cmd = [cc, "-O1", "-Wall", "-Werror", "-D_CRT_SECURE_NO_WARNINGS", f"-I{ROOT / 'runtime'}", *src, "-o", str(out)]
    subprocess.run(cmd, check=True)
    return out


def run(exe: Path, *args: object) -> str:
    return subprocess.run([str(exe), *map(str, args)], capture_output=True, text=True, check=True).stdout.strip()


def test_flat_areas_keep_their_colour_and_the_edge_stays_sharp(exe: Path) -> None:
    red, blue, edge, alpha = run(exe, "scale").split(" | ")
    assert red == "0 0 255 255" and blue == "255 0 0 255"
    left, right = map(int, edge.split())
    assert left > 200 and right < 60  # the red/blue edge falls between pixels 639 and 640 of 1280
    assert alpha == "255"  # the white top row blends with the red below, alpha stays opaque


def test_levels_go_to_30_then_down_one_resolution_at_a_time(exe: Path) -> None:
    top = (1920, 1080, 12000, 60)
    assert run(exe, "level", *top, 0) == "1920 1080 12000 60"
    assert run(exe, "level", *top, 1) == "1920 1080 12000 30"
    assert run(exe, "level", *top, 2) == "1600 900 8333 30"  # the rate cut with the area
    assert run(exe, "level", *top, 3) == "1280 720 5333 30"
    assert run(exe, "level", *top, 4) == "854 480 2372 30"
    assert run(exe, "level", *top, 9) == "854 480 2372 30"  # nothing below 480 lines


def test_a_30_stream_steps_down_resolution_first_and_keeps_1000_kbps(exe: Path) -> None:
    assert run(exe, "level", 1280, 720, 2000, 30, 1) == "854 480 1000 30"
    assert run(exe, "level", 854, 480, 2000, 30, 1) == "854 480 2000 30"  # already the smallest: unchanged


def test_fit_keeps_the_old_sizes_of_the_whole_picture(exe: Path) -> None:
    assert run(exe, "fit", 1280, 720, 1280, 720) == "1280 720"
    assert run(exe, "fit", 1280, 720, 854, 480) == "854 480"  # within 1 %: the 480-line size as before
    assert run(exe, "fit", 1920, 1080, 1600, 900) == "1600 900"


def test_fit_keeps_the_shape_of_an_own_view(exe: Path) -> None:
    assert run(exe, "fit", 960, 1080, 1280, 720) == "640 720"  # a 1080p window's half, 8:9
    assert run(exe, "fit", 640, 720, 854, 480) == "426 480"  # stepped down: still 8:9, not 640x480
    assert run(exe, "fit", 960, 540, 1280, 720) == "960 540"  # a quarter is never made larger


def test_two_players_get_the_left_and_the_right_half(exe: Path) -> None:
    pic = (0, 0, 1920, 1080)
    assert run(exe, "view", 2, 1, *pic) == "1 0 0 960 1080"
    assert run(exe, "view", 2, 2, *pic) == "1 960 0 960 1080"
    assert run(exe, "view", 2, 3, *pic) == "0 0 0 0 0"


def test_three_or_four_players_get_the_quarters(exe: Path) -> None:
    pic = (0, 140, 1920, 1080)  # a picture with bars above and below
    assert run(exe, "view", 4, 1, *pic) == "1 0 140 960 540"
    assert run(exe, "view", 4, 2, *pic) == "1 960 140 960 540"
    assert run(exe, "view", 4, 3, *pic) == "1 0 680 960 540"
    assert run(exe, "view", 3, 3, *pic) == "1 0 680 960 540"
    assert run(exe, "view", 3, 4, *pic) == "0 0 0 0 0"  # with three, no fourth view
    assert run(exe, "view", 1, 1, *pic) == "0 0 0 0 0"  # no split screen
