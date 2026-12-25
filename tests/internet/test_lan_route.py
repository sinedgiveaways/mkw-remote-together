"""internet/lan_route.cjs, the Internet LAN's addresses and routing, run with plain Node: the friends' addresses
10.77.0.2 to 10.77.0.12 (11 friends and the host: the game's LAN maximum of 12 consoles, 24 players), where the host sends each
datagram (a friend's broadcast to the host and the other friends, never back; a datagram between two friends through
the host; a friend that sends as another refused), and both frame layouts read back.

Why: the host's PC carries every friend's traffic to the others; a wrong route sends a race to the wrong PC, or lets
one friend pass as another.
Usage: uv run pytest tests/internet/test_lan_route.py
"""

import json
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]
JS = r"""
const R = require(process.argv[1]);
const ip = t => t.split('.').reduce((a, x) => (a * 256 + +x) >>> 0, 0);
const g = [ip('10.77.0.2'), ip('10.77.0.3'), ip('10.77.0.4')];
const t = (s, d, f) => R.hostTargets(ip(s), ip(d), f ? ip(f) : 0, g).map(x => x === 'local' ? x : R.ipText(x));
const token = Buffer.alloc(16, 7), other = Buffer.alloc(16, 8);
const l = R.unlocal(R.local(token, R.DATA, 49152, ip('10.77.0.3'), 35000, Buffer.from('hi')), token);
const w = R.unwire(R.wire(ip('10.77.0.2'), 49152, ip('255.255.255.255'), 49152, Buffer.from('yo')));
console.log(JSON.stringify({
  first: R.ipText(R.guestAddress(1)), last: R.ipText(R.guestAddress(11)), full: R.guestAddress(12),
  bcast_friend: t('10.77.0.2', '255.255.255.255', '10.77.0.2'), bcast_net: t('10.77.0.3', '10.77.0.255', '10.77.0.3'),
  bcast_host: t('10.77.0.1', '255.255.255.255', ''), to_friend: t('10.77.0.2', '10.77.0.4', '10.77.0.2'),
  to_host: t('10.77.0.2', '10.77.0.1', '10.77.0.2'), spoof: t('10.77.0.3', '10.77.0.4', '10.77.0.2'),
  outside: t('10.77.0.2', '8.8.8.8', '10.77.0.2'), host_to_friend: t('10.77.0.1', '10.77.0.3', ''),
  local: [l.type, l.lport, R.ipText(l.rip), l.rport, l.data.toString()],
  wrong_token: R.unlocal(R.local(token, R.DATA, 1, 0, 0), other), wire: [R.ipText(w.src), w.sport, R.ipText(w.dst), w.dport, w.data.toString()],
  header: [R.LOCAL, R.WIRE],
}));
"""


@pytest.fixture(scope="module")
def out() -> dict:
    node = shutil.which("node")
    if not node:
        pytest.skip("no Node.js")
    done = subprocess.run([node, "-e", JS, str(ROOT / "internet/lan_route.cjs")], capture_output=True, text=True, check=True)
    return json.loads(done.stdout)


def test_addresses_for_11_friends(out: dict) -> None:
    assert (out["first"], out["last"], out["full"]) == ("10.77.0.2", "10.77.0.12", 0)


def test_a_broadcast_goes_everywhere_but_back(out: dict) -> None:
    assert out["bcast_friend"] == ["local", "10.77.0.3", "10.77.0.4"]
    assert out["bcast_net"] == ["local", "10.77.0.2", "10.77.0.4"]
    assert out["bcast_host"] == ["10.77.0.2", "10.77.0.3", "10.77.0.4"]


def test_a_datagram_goes_to_its_pc_only(out: dict) -> None:
    assert out["to_friend"] == ["10.77.0.4"] and out["to_host"] == ["local"] and out["host_to_friend"] == ["10.77.0.3"]


def test_spoofed_and_outside_datagrams_go_nowhere(out: dict) -> None:
    assert out["spoof"] == [] and out["outside"] == []


def test_frames_read_back(out: dict) -> None:
    assert out["local"] == [3, 49152, "10.77.0.3", 35000, "hi"] and out["wrong_token"] is None
    assert out["wire"] == ["10.77.0.2", 49152, "255.255.255.255", 49152, "yo"]
    assert out["header"] == [29, 12]  # runtime/sdk/ov/ov_inet.h's OV_INET_HEADER is 29
