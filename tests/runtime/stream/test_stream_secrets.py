"""The browser stream's address and Steam's guest link never go into logs/mkw.log (runtime/stream/stream_win.c,
runtime/steam/steam_rpt.c), and a gamepad refused for want of a free player is told once.

Why: the address of the stream is the room's secret (whoever has it takes a free player) and Steam's guest link lets
anyone join as a guest; players attach logs/mkw.log to public issues. The first test build of MKW Together's port
(24/12/2026) still wrote "stream: link ready: https://...trycloudflare.com" (Orbitals Together had stopped on 06/12).
Usage: uv run pytest tests/runtime/stream/test_stream_secrets.py
"""

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]


def log_calls(path: str) -> list[str]:
    src = (ROOT / path).read_text(encoding="utf-8")
    return re.findall(r"rt_log\((.*?)\);", src, re.S)


def test_the_stream_address_is_not_logged() -> None:
    calls = log_calls("runtime/stream/stream_win.c")
    assert any("link ready" in c for c in calls)
    assert not [c for c in calls if re.search(r",\s*(link|g_link|pending|lc->link)\b", c)]


def test_the_steam_guest_link_is_not_logged() -> None:
    calls = log_calls("runtime/steam/steam_rpt.c")
    assert any("guest link ready" in c for c in calls)
    assert not [c for c in calls if "link_url" in c]


def test_a_refused_gamepad_is_told_once() -> None:
    # 25/12/2026: a second gamepad with every player taken put "no free player" on the host's screen every 2 s
    src = (ROOT / "runtime/stream/stream_win.c").read_text(encoding="utf-8")
    i = src.index("if (!c->pad_told[pad]) {")
    block = src[i : src.index("}", i)]
    assert "c->pad_told[pad] = 1;" in block and "notice_text(UI_NOTICE_STREAM_FULL" in block
    assert src.count("notice_text(UI_NOTICE_STREAM_FULL, NULL, 6)") == 1
