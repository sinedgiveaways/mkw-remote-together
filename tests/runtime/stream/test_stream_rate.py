"""runtime/stream/stream_rate.c, the browser stream's rate against the link: down when a browser's round trip grows well
past its resting value or frames are dropped, back up after calm seconds, between a third of the chosen rate and the
chosen rate; the browsers' frames a second in the log; and the capture cadence, 30 or 60 frames a second taken
from the game's presents however they jitter.

Why: the stream sent its chosen rate whatever the link; cloudflared buffers on the host, so a slow link showed only as
a delay that grew (Orbitals Together, 1080p over 4G, 22/12/2026), and with several browsers the slowest one must set
the pace (stream_win.c adapt_rate).
Usage: uv run pytest tests/runtime/stream/test_stream_rate.py
"""

import random
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[3]
DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stream/stream_rate.h"
int main(int argc, char **argv) {
    if (!strcmp(argv[1], "rest")) { printf("%d\n", stream_rtt_rest(atoi(argv[2]), atoi(argv[3]))); return 0; }
    if (!strcmp(argv[1], "late")) { printf("%d\n", stream_rtt_late(atoi(argv[2]), atoi(argv[3]))); return 0; }
    if (!strcmp(argv[1], "calm")) { printf("%d\n", stream_rtt_calm(atoi(argv[2]), atoi(argv[3]))); return 0; }
    if (!strcmp(argv[1], "cadence")) {   /* cadence FPS FILE: a frame time in microseconds per line, how many taken */
        uint64_t due = 0;
        int taken = 0, fps = atoi(argv[2]);
        FILE *f = fopen(argv[3], "r");
        char line[64];
        while (f && fgets(line, sizeof line, f)) taken += stream_cadence_take(&due, (uint64_t)strtoll(line, NULL, 10) * 1000, fps);
        if (f) fclose(f);
        printf("%d\n", taken);
        return 0;
    }
    if (!strcmp(argv[1], "per")) { printf("%d\n", (int)(stream_per_browser(atoi(argv[2]), atoi(argv[3])) + 0.5)); return 0; }
    /* steps CUR TARGET then per second "drops,late,calm": the rate after each */
    StreamRate st = {0};
    int cur = atoi(argv[2]), target = atoi(argv[3]);
    for (int i = 4; i < argc; i++) {
        char *e;   /* strtol, not sscanf: Windows' clang warns about sscanf (-Werror) */
        int d = (int)strtol(argv[i], &e, 10), l = (int)strtol(e + 1, &e, 10), c = (int)strtol(e + 1, &e, 10);
        cur = stream_rate_next(&st, cur, target, d, l, c);
        printf("%d ", cur);
    }
    printf("\n");
    return 0;
}
"""


@pytest.fixture(scope="module")
def exe(tmp_path_factory: pytest.TempPathFactory) -> Path:
    cc = shutil.which("clang") or shutil.which("cc") or shutil.which("gcc")
    if not cc:
        pytest.skip("no C compiler")
    d = tmp_path_factory.mktemp("rate")
    (d / "driver.c").write_text(DRIVER, encoding="utf-8")
    out = d / "rate.exe"
    src = [str(d / "driver.c"), str(ROOT / "runtime/stream/stream_rate.c")]
    subprocess.run(
        [cc, "-O1", "-Wall", "-Werror", "-D_CRT_SECURE_NO_WARNINGS", f"-I{ROOT / 'runtime'}", *src, "-o", str(out)],
        check=True,
    )
    return out


def run(exe: Path, *args: object) -> list[int]:
    out = subprocess.run([str(exe), *map(str, args)], capture_output=True, text=True, check=True)
    return [int(x) for x in out.stdout.split()]


def test_rest_is_the_lowest_and_drifts_up_slowly(exe: Path) -> None:
    assert run(exe, "rest", 0, 60) == [60]
    assert run(exe, "rest", 60, 40) == [40]
    assert run(exe, "rest", 60, 380) == [70]  # a 32nd of the way up


def test_late_and_calm(exe: Path) -> None:
    assert run(exe, "late", 60, 199) == [0] and run(exe, "late", 60, 201) == [1]  # twice the rest plus 80 ms
    assert run(exe, "late", 300, 401) == [1]  # 400 ms at most
    assert run(exe, "calm", 60, 99) == [1] and run(exe, "calm", 60, 120) == [0]


def test_a_late_browser_brings_the_rate_down_to_a_third_at_least(exe: Path) -> None:
    assert run(exe, "steps", 4500, 4500, *["0,1,0"] * 6) == [3375, 2531, 1898, 1500, 1500, 1500]


def test_two_drops_bring_it_down_one_does_not(exe: Path) -> None:
    assert run(exe, "steps", 4500, 4500, "1,0,1", "2,0,1") == [4500, 3375]


def test_it_goes_back_up_after_five_calm_seconds_never_past_the_target(exe: Path) -> None:
    rates = run(exe, "steps", 3000, 4500, *["0,0,1"] * 15)
    assert rates[:4] == [3000] * 4 and rates[4] == 3350
    assert rates[9] == 3735 and rates[14] == 4158
    assert run(exe, "steps", 4400, 4500, *["0,0,1"] * 5)[-1] == 4500


def test_a_second_that_is_not_calm_starts_the_count_again(exe: Path) -> None:
    assert run(exe, "steps", 3000, 4500, "0,0,1", "0,0,1", "0,0,1", "0,0,1", "0,0,0", *["0,0,1"] * 4) == [3000] * 9


def test_frames_a_second_are_a_browsers_average(exe: Path) -> None:
    # one browser, ten one-second reports of 50 frames: 50 a second, not the 484 the first test build printed
    assert run(exe, "per", 500, 10000) == [50]
    # two browsers over the same 10 s, 50 and 60 frames a second: 55 on average
    assert run(exe, "per", 1100, 20000) == [55]
    assert run(exe, "per", 300, 0) == [0]


def cadence(exe: Path, tmp_path: Path, fps: int, times_us: list[int]) -> int:
    f = tmp_path / "times.txt"
    f.write_text("".join(f"{t}\n" for t in times_us), encoding="ascii")
    return run(exe, "cadence", fps, f)[0]


def presents(rate: float, secs: int, jitter_us: int, seed: int = 1) -> list[int]:
    rnd, step = random.Random(seed), 1e6 / rate
    return [int(1_000_000 + i * step + rnd.uniform(-jitter_us, jitter_us)) for i in range(int(secs * rate))]


def test_a_game_at_60_with_jitter_gives_30_and_60(exe: Path, tmp_path: Path) -> None:
    # presents up to 4 ms early or late: the rule before (0.9 / fps since the last capture) refused a frame presented
    # soon after a late one, and took 51 a second for a game at 59 (24/12/2026)
    times = presents(60, 10, 4000)
    assert 297 <= cadence(exe, tmp_path, 30, times) <= 301
    assert 597 <= cadence(exe, tmp_path, 60, times) <= 600


def test_a_game_at_25_gives_every_frame_at_30(exe: Path, tmp_path: Path) -> None:
    assert cadence(exe, tmp_path, 30, presents(25, 10, 3000)) == 250


def test_no_burst_after_a_pause(exe: Path, tmp_path: Path) -> None:
    # 60 a second, a 2 s pause (a load), then 60 a second again: 30 a second on both sides, none caught up after it
    times = presents(60, 5, 1000) + [t + 7_000_000 for t in presents(60, 5, 1000)]
    assert 296 <= cadence(exe, tmp_path, 30, times) <= 302
