"""internet/lan_lobby.cjs, the Internet LAN's public games over Nostr, with plain Node and an in-memory relay (no network):

- events are signed and checked: a changed content, a wrong signature, a missing proof of work or a time far off is
  dropped; the proof of work is the asked number of leading zero bits.
- a player's name keeps letters, marks, digits, spaces and . _ ' - only, 16 at most (both sides clean it the same way);
  an announcement's places out of 2..12 count as 12.
- a public host's announcement reaches a player of the same game and not one of another game (MKW Together's version,
  the game's or the mods: the game line), and holds no address; closing it, or its expiration, takes the game off.
- a join request without work from a stranger is dropped; with it, the two sides talk in messages only they can read
  (the relay sees no code), and a third key cannot read them.
- the lobby is shared with Orbitals Together (sinedgiveaways/bibliotheque-commune): another project's app sees none of
  this one's games, and its message keys differ.
- a game that did not answer is forgotten (off the list); a public host's close sends a closing announcement and a
  deletion, waits for the relay's OKs, and gives up after CLOSE_WAIT; an open announcement older than the closing one,
  given after it, stays out.

Needs @noble/curves (internet/README.md): skipped without it; MKW_TEST_NODE_PATH points Node at it.
Usage: uv run pytest tests/internet/test_lan_lobby.py
"""

import json
import os
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]
DRIVER = r"""
'use strict';
const path = require('node:path');
const L = require(path.join(process.argv[2], 'internet/lan_lobby.cjs'));
// an in-memory relay: the stored events and each socket's subscriptions, Nostr's filters (kinds, #t, #p, since)
const stored = [], socks = new Set(), seen = [];
let okAfter = 1;   // ms before the relay's OK to an event; -1: never

const match = (f, e) => (!f.kinds || f.kinds.includes(e.kind)) && (!f.since || e.created_at >= f.since) &&
  Object.keys(f).filter(k => k[0] === '#').every(k => e.tags.some(t => t[0] === k.slice(1) && f[k].includes(t[1])));
class WS {
  constructor() { this.subs = new Map(); socks.add(this); setTimeout(() => this.onopen && this.onopen(), 1); }
  send(t) {
    const m = JSON.parse(t);
    if (m[0] === 'REQ') { this.subs.set(m[1], m[2]); for (const e of stored) if (match(m[2], e)) this.deliver(m[1], e); }
    if (m[0] === 'EVENT') {
      const e = m[1]; seen.push(t);
      if (okAfter >= 0) setTimeout(() => this.onmessage && this.onmessage({ data: JSON.stringify(['OK', e.id, true, '']) }), okAfter);
      if (e.kind >= 30000 && e.kind < 40000) { const d = (e.tags.find(x => x[0] === 'd') || [])[1];
        for (let i = stored.length - 1; i >= 0; i--) if (stored[i].pubkey === e.pubkey && stored[i].kind === e.kind) stored.splice(i, 1); stored.push(e); }
      for (const s of socks) for (const [id, f] of s.subs) if (match(f, e)) s.deliver(id, e);
    }
  }
  deliver(id, e) { const t = JSON.stringify(['EVENT', id, e]); setTimeout(() => this.onmessage && this.onmessage({ data: t }), 1); }
  close() { socks.delete(this); }
}
const delay = ms => new Promise(r => setTimeout(r, ms));
function lobby(game, log) {
  const on = { game: (id, g) => log.push('game ' + id + ' ' + g.friends), gone: id => log.push('gone ' + id),
    trouble: w => log.push('trouble ' + w), message: (f, m, w) => log.push({ f, m, w }) };
  const l = new L.Lobby(game, on, ['wss://fake'], WS); l.connect(); return l;
}
(async () => {
  const out = {};
  const { schnorr } = require('@noble/curves/secp256k1');
  const sk = schnorr.utils.randomPrivateKey();
  const e = L.makeEvent(sk, 1, [], 'hello', 8);
  out.work = L.zeroBits(e.id) >= 8 && L.valid(e, 8);
  out.changed = L.valid({ ...e, content: 'hellO' });
  out.badsig = L.valid({ ...e, sig: e.sig.replace(/^./, c => c === '0' ? '1' : '0') });
  out.nowork = L.valid(L.makeEvent(sk, 1, [], 'x'), 12);
  const old = L.makeEvent(sk, 1, [], 'x'); old.created_at -= 3600;
  out.old = L.valid(old);
  out.clean = [L.cleanName('  Ana\u0000 <script>  María  '), L.cleanName('x'.repeat(40)).length, L.cleanName(5),
    L.cleanName('e\u0301'), L.cleanName('\u202eevil')];

  const G = '0.16/1.9.0/811c9dc5';
  const hl = [], pl = [], ol = [];
  const host = lobby(G, hl), player = lobby(G, pl), other = lobby('0.16/1.8.0/811c9dc5', ol);
  await delay(20);
  host.announce({ friends: 2, places: 99, name: 'Bob\n<i>' });
  player.browse(); other.browse();
  await delay(50);
  const id = host.me.slice(0, 16);
  out.listed = pl.includes('game ' + id + ' 2');
  out.shown = [player.games.get(id).places, player.games.get(id).name];
  out.other_game = ol.length === 0;
  out.no_address = !seen.some(t => /10\.77|192\.168|candidate/.test(t));
  // a stranger's first message without work is dropped; the player's join request carries it
  player.tell(host.me, { type: 'join' }, 0);
  await delay(30);
  out.nowork_dropped = hl.filter(x => typeof x === 'object').length === 0;
  player.tell(host.keyOf ? player.keyOf(id) : host.me, { type: 'join' }, L.POW);
  await delay(50);
  const got = hl.find(x => typeof x === 'object');
  out.join = got && got.m.type === 'join' && got.w === true && got.f === player.me;
  host.tell(player.me, { type: 'invite', code: 'SECRET-CODE-123' });
  await delay(50);
  const inv = pl.find(x => typeof x === 'object');
  out.invite = inv && inv.m.code === 'SECRET-CODE-123';
  out.relay_blind = !seen.some(t => t.includes('SECRET-CODE'));
  const third = L.sharedKey(schnorr.utils.randomPrivateKey(), host.me);
  const msg = JSON.parse(seen.find(t => t.includes('"kind":20078') && JSON.parse(t)[1].pubkey === host.me))[1];
  out.third_cannot = L.open(third, msg.content) === null;
  host.unannounce();
  await delay(50);
  out.closed = pl.includes('gone ' + id);
  // an open announcement that a relay gives after the closing one (offchain.pub kept one), made a second before it
  const stale = L.makeEvent(host.secret, 30078, [['d', 'mkw-lan'], ['t', 'mkw-lan:' + G],
    ['expiration', String(Math.floor(Date.now() / 1000) + 150)]], JSON.stringify({ v: 1, friends: 1 }), L.POW);
  await delay(1100);
  // a game turned on again is listed; one that did not answer, forgotten; a closing host waits for the relay's OK
  host.announce({ friends: 0 });
  await delay(50);
  out.on_again = pl.includes('game ' + id + ' 0');
  pl.length = 0;
  player.forget(id);
  out.forgot = pl.includes('gone ' + id) && !player.keyOf(id);
  okAfter = 200;
  let t0 = Date.now();
  const before = seen.length;
  await host.close();
  out.close_waited = Date.now() - t0;
  const sent = seen.slice(before).map(t => JSON.parse(t)[1]);
  out.deleted = sent.some(e => e.kind === 5 && e.tags.some(t => t[0] === 'a' && t[1] === '30078:' + host.me + ':mkw-lan'));
  await delay(20);
  pl.length = 0;
  player.read(JSON.stringify(['EVENT', 'games', stale]));
  out.stale_out = !pl.includes('game ' + id + ' 1') && !player.keyOf(id);
  okAfter = -1;
  const silent = lobby(G, []);
  await delay(20);
  silent.announce({ friends: 0 });
  t0 = Date.now();
  await silent.close();
  out.close_gave_up = Date.now() - t0;
  out.close_wait = L.CLOSE_WAIT;
  t0 = Date.now();
  await lobby(G, []).close();   // never announced: nothing to wait for
  out.close_quiet = Date.now() - t0;
  // another project's app (Orbitals Together's "orbitals-lan") never lists this one's games, nor reads its messages
  const og = new L.Lobby(G, { game: id => ol2.push(id), gone() {}, trouble() {}, message() {} }, ['wss://fake'], WS, 'orbitals-lan');
  const ol2 = [];
  og.connect(); og.browse();
  const mk = lobby(G, []);
  await delay(20);
  mk.announce({ friends: 0 });
  await delay(50);
  out.other_app = ol2.length;
  out.app_keys = L.sharedKey(sk, mk.me).equals(L.sharedKey(sk, mk.me, 'orbitals-lan'));
  og.close(); mk.close();
  console.log(JSON.stringify(out));
  [player, other].forEach(l => l.close());
  setTimeout(() => process.exit(0), 400);
})().catch(e => { console.error(e.stack); process.exit(1); });
"""


@pytest.fixture(scope="module")
def out(tmp_path_factory: pytest.TempPathFactory) -> dict:
    node = shutil.which("node")
    if not node:
        pytest.skip("no Node.js")
    env = {**os.environ}
    if os.environ.get("MKW_TEST_NODE_PATH"):
        env["NODE_PATH"] = os.environ["MKW_TEST_NODE_PATH"]
    probe = subprocess.run(
        [node, "-e", "require('@noble/curves/secp256k1')"], env=env, capture_output=True, check=False
    )
    if probe.returncode:
        pytest.skip("@noble/curves is not installed")
    f = tmp_path_factory.mktemp("lobby") / "driver.cjs"
    f.write_text(DRIVER, encoding="utf-8")
    done = subprocess.run([node, str(f), str(ROOT)], env=env, capture_output=True, text=True, timeout=120, check=False)
    assert done.returncode == 0, done.stderr[-2000:]
    return json.loads(done.stdout.strip().splitlines()[-1])


def test_events_are_signed_and_checked(out: dict) -> None:
    assert out["work"]
    assert not out["changed"] and not out["badsig"] and not out["nowork"] and not out["old"]


def test_a_public_game_reaches_the_same_game_only_without_an_address(out: dict) -> None:
    assert out["listed"] and out["other_game"] and out["no_address"]


def test_join_needs_work_and_messages_stay_between_the_two(out: dict) -> None:
    assert out["nowork_dropped"] and out["join"] and out["invite"]
    assert out["relay_blind"] and out["third_cannot"]


def test_a_closed_game_leaves_the_list(out: dict) -> None:
    assert out["closed"]


def test_a_silent_game_is_forgotten_and_close_waits_for_the_relays(out: dict) -> None:
    assert out["on_again"] and out["forgot"] and out["deleted"] and out["stale_out"]
    assert 150 <= out["close_waited"] < out["close_wait"]  # the relay's OK, 200 ms later
    assert out["close_wait"] - 50 <= out["close_gave_up"] < out["close_wait"] + 500
    assert out["close_quiet"] < 50


def test_names_are_cleaned_and_places_bounded(out: dict) -> None:
    assert out["clean"] == ["Ana script María", 16, "", "\u00e9", "evil"]  # NFC; no control or direction mark
    assert out["shown"] == [12, "Bobi"]


def test_another_projects_app_sees_nothing(out: dict) -> None:
    assert out["other_app"] == 0 and out["app_keys"] is False
