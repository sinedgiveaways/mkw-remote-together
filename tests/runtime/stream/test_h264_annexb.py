"""runtime/stream/h264_annexb.c: the NV12 picture the GPU's H.264 encoder takes (BT.601 limited range, as a browser
shows H.264 without colour information) and WebCodecs' codec string from an access unit's SPS.

Why: H.264 for the browser stream (ported from Orbitals Together, 22/12/2026) is set up by the codec string the page
gets before the first key frame; a wrong one and the friend's browser decodes nothing. Wrong colour ranges show as a
washed-out or crushed picture.
Usage: uv run pytest tests/runtime/stream/test_h264_annexb.py
"""

import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[3]
DRIVER = r"""
#include <stdio.h>
#include <string.h>
#include "stream/h264_annexb.h"
int main(void) {
    /* an access delimiter, then an SPS: profile 0x42 (baseline), constraints 0xE0, level 0x1F */
    const unsigned char au[] = {0, 0, 0, 1, 0x09, 0xF0, 0, 0, 1, 0x67, 0x42, 0xE0, 0x1F, 0xAB};
    const unsigned char slice[] = {0, 0, 1, 0x65, 0x88, 0x84, 0x00, 0x33};
    char c[16] = "";
    printf("%d %s\n", h264_codec_string(au, sizeof au, c), c);
    printf("%d %d\n", h264_has_sps(au, sizeof au), h264_has_sps(slice, sizeof slice));
    printf("%d\n", h264_codec_string(slice, sizeof slice, c));
    /* 4x2 BGRA: white, black, red, blue on both rows */
    unsigned char px[2][16];
    const unsigned char row[16] = {255, 255, 255, 255, 0, 0, 0, 255, 0, 0, 255, 255, 255, 0, 0, 255};
    memcpy(px[0], row, 16), memcpy(px[1], row, 16);
    unsigned char nv12[12];
    h264_nv12(&px[0][0], 16, 4, 2, 0, nv12);
    for (int i = 0; i < 12; i++) printf("%d ", nv12[i]);
    printf("\n");
    /* the same as RGBA: red and blue swap places */
    const unsigned char rgba[16] = {255, 0, 0, 255, 255, 0, 0, 255, 255, 0, 0, 255, 255, 0, 0, 255};
    memcpy(px[0], rgba, 16), memcpy(px[1], rgba, 16);
    h264_nv12(&px[0][0], 16, 4, 2, 1, nv12);
    for (int i = 0; i < 12; i++) printf("%d ", nv12[i]);
    printf("\n");
    return 0;
}
"""


@pytest.fixture(scope="module")
def lines(tmp_path_factory: pytest.TempPathFactory) -> list[str]:
    cc = shutil.which("clang") or shutil.which("cc") or shutil.which("gcc")
    if not cc:
        pytest.skip("no C compiler")
    d = tmp_path_factory.mktemp("annexb")
    (d / "driver.c").write_text(DRIVER, encoding="utf-8")
    exe = d / "annexb.exe"
    src = [str(d / "driver.c"), str(ROOT / "runtime/stream/h264_annexb.c")]
    subprocess.run(
        [cc, "-O1", "-Wall", "-Werror", "-D_CRT_SECURE_NO_WARNINGS", f"-I{ROOT / 'runtime'}", *src, "-o", str(exe)],
        check=True,
    )
    return subprocess.run([str(exe)], capture_output=True, text=True, check=True).stdout.splitlines()


def test_codec_string_from_the_sps(lines: list[str]) -> None:
    assert lines[0] == "1 avc1.42E01F"
    assert lines[1] == "1 0"
    assert lines[2] == "0"  # a slice alone: no string, the stream says avc1.42E01F


def test_nv12_limited_range(lines: list[str]) -> None:
    y = [int(v) for v in lines[3].split()]
    assert y[:8] == [235, 16, 82, 41] * 2  # white, black, red, blue: luma from 16 to 235
    # chroma per 2x2 block, U then V: white and black average to grey; red and blue to blue's U and red's V
    assert y[8:] == [128, 128, 165, 175]


def test_rgba_swaps_red_and_blue(lines: list[str]) -> None:
    y = [int(v) for v in lines[4].split()]
    assert y[:8] == [82] * 8 and y[8:] == [90, 240, 90, 240]
