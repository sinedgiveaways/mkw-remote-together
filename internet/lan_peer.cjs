'use strict';
// MKW Together's Internet LAN helper: the game's LAN mode between friends' PCs over the internet, by a direct WebRTC
// data channel between each friend's PC and the host's, set up by codes the players exchange themselves (AGENTS.md:
// "Playing with friends over the internet is ours"). A public STUN server (stun.l.google.com) only tells each PC its
// own public address; no game data goes through it and there is no relay. Up to 12 PCs: the host and 11 friends, the
// game's LAN maximum (24 players) (lan_route.cjs: the addresses and the routing through the host).
//
// Started by the game (runtime/sdk/ov/ov_inet_win.c): `node lan_peer.cjs host|guest`. Lines on stdin from the game:
//   invite            (host) make an invitation for the next friend
//   answer <code>     (host) a friend's response
//   join <code>       (guest) the host's invitation
//   public on|off     (host) the game in the public list or not (lan_lobby.cjs, Nostr): a player of the same game
//                     asks, and the invitation and response go by encrypted messages, no copying
//   browse            (guest) the public games of this game: "lobby <id> <friends>" and "lobby-gone <id>" lines
//   pick <id>         (guest) ask that public game to join: the session then starts as with join
//   game <id>         first: this PC's game, "<MKW Together version>/<game version>/<enabled mods' hash>" (ov_inet.c);
//                     each code carries it and the other side refuses a code of another game: the LAN races of two
//                     versions or mods do not match
// Lines on stdout, each "MKI <what> ...":
//   ready <port> <token> <address>   the loopback port and token the game's sockets talk to, and this PC's address
//   invitation <address> <code>      (host) the code to send to a friend, who will be <address>
//   response <code>                  (guest) the code to send back to the host
//   answered <address>               (host) the friend's response was taken; peer-up follows once connected
//   peer-up <address> / peer-down <address>
//   bad-code <why> / no-direct <address> / error <why>
//   public on|off / public-asked <address> (host) / lobby <id> <friends> / lobby-gone <id> / lobby-asked <id> /
//   lobby-error <why> (the public games)
// Codes, tokens and ports go to the game only, never to a log. Stdin closing (the game ending) ends the helper.
//
// From Orbitals Together's internet/game-peer.cjs (sinedgiveaways/Orbitals-Together @ b667029, 23/12/2026, the
// maintainer's, released under MIT here, docs/project/research.md): its codes, their checks and its WebRTC options;
// here the helper starts with the game instead of starting it, and routes a whole virtual LAN instead of one peer.

const dgram = require('node:dgram'), crypto = require('node:crypto'), zlib = require('node:zlib');
const readline = require('node:readline');
const R = require('./lan_route.cjs');
const { Lobby, POW } = require('./lan_lobby.cjs');

const role = process.argv[2];
const localTest = process.env.MKW_INET_TEST_LOCAL === '1';   // tests: no STUN, loopback only
const token = crypto.randomBytes(16), sock = dgram.createSocket('udp4');
const ports = new Map();   // the game's virtual port -> its loopback port
const peers = new Map();   // host: friend address -> {pc, dc, id, until, up}; guest: the host as R.HOST
let rtc = null, me = 0, closed = false;

function say(...words) { if (!closed) process.stdout.write('MKI ' + words.join(' ') + '\n'); }
function warn(text) { process.stderr.write('lan-peer: ' + text + '\n'); }

// ---- the game both sides run (the game line)
let gameId = '';
const GAME_ID = /^[A-Za-z0-9._+-]{1,40}\/[0-9.]{1,12}\/[0-9a-f]{1,16}$/;
function setGame(id) {
    if (gameId || !GAME_ID.test(id || '')) return say('error', gameId ? 'game-already-set' : 'bad-game-line');
    gameId = id;
}
// '' when the code's game is this PC's; else why not, the other side named by who ("the host", "the friend")
function otherGame(o, who) {
    if (typeof o.g !== 'string' || !GAME_ID.test(o.g)) return `made by an older MKW Together: ${who} should update it`;
    if (o.g === gameId) return '';
    const [ta, ga] = o.g.split('/'), [tb, gb] = gameId.split('/');
    if (ta !== tb) return `${who} runs MKW Together ${ta}, this PC ${tb}: use the same version`;
    if (ga !== gb) return `${who} runs the game ${ga}, this PC ${gb}: use the same version`;
    return `${who} has other mods on: turn on the same mods`;
}

function pack(obj) { return zlib.deflateRawSync(Buffer.from(JSON.stringify(obj))).toString('base64url'); }
function unpack(code, want) {
    if (typeof code !== 'string' || code.length > 32768 || !/^[A-Za-z0-9_-]+$/.test(code)) throw Error('not a code');
    let o;
    try { o = JSON.parse(zlib.inflateRawSync(Buffer.from(code, 'base64url'), { maxOutputLength: 65536 }).toString('utf8')); }
    catch { throw Error('not a code'); }
    if (o.v !== 1 || o.app !== 'mkw-lan') throw Error('not an MKW Together code');
    if (o.type !== want) throw Error(want === 'offer' ? 'a response, not an invitation' : 'an invitation, not a response');
    if (typeof o.sdp !== 'string' || o.sdp.length > 60000 || !/^v=0\r?\n/.test(o.sdp)) throw Error('damaged code');
    if (typeof o.id !== 'string' || !/^[a-f0-9]{32}$/.test(o.id)) throw Error('damaged code');
    if (!Number.isSafeInteger(o.until) || o.until < Date.now()) throw Error('expired');
    if (o.until > Date.now() + 30 * 60 * 1000) throw Error('damaged code');
    if (want === 'offer' && !(Number.isSafeInteger(o.ip) && R.inNet(o.ip) && o.ip !== R.HOST && o.ip !== R.BROADCAST)) throw Error('damaged code');
    return o;
}

function newConnection() {
    const options = { iceServers: localTest ? [] : ['stun:stun.l.google.com:19302'], maxMessageSize: 65535 };
    if (localTest) options.bindAddress = '127.0.0.1';
    return new rtc.PeerConnection('mkw-lan', options);
}
function gathered(pc, ms = 20000) {
    return new Promise((ok, bad) => {
        const end = Date.now() + ms;
        const tick = () => {
            const d = pc.localDescription();
            if (d && pc.gatheringState() === 'complete') return ok(d);
            if (Date.now() > end) return bad(Error('no address found'));
            setTimeout(tick, 50);
        };
        tick();
    });
}

// ---- the game's side: datagrams on loopback
function deliver(src, sport, dport, data) {   // to this PC's game socket bound to dport
    const port = ports.get(dport);
    if (port) sock.send(R.local(token, R.DATA, dport, src, sport, data), port, '127.0.0.1');
}
function send(peer, buf) {
    const p = peers.get(peer);
    if (!p || !p.up || !p.dc || !p.dc.isOpen() || p.dc.bufferedAmount() > 256 * 1024) return;
    try { p.dc.sendMessageBinary(buf); } catch (e) { warn('send: ' + e.message); }
}
sock.on('message', (b, info) => {
    if (info.address !== '127.0.0.1') return;
    const f = R.unlocal(b, token);
    if (!f || !f.lport) return;
    if (f.type === R.REGISTER) {
        if (ports.has(f.lport) && ports.get(f.lport) !== info.port) return;   // that virtual port is taken
        if (!ports.has(f.lport) && ports.size >= 64) return;
        return void ports.set(f.lport, info.port);
    }
    if (ports.get(f.lport) !== info.port) return;   // only from the socket that registered it
    if (f.type === R.CLOSE) return void ports.delete(f.lport);
    if (!me) return;
    const buf = R.wire(me, f.lport, f.rip, f.rport, f.data);
    if (role === 'host') for (const t of R.hostTargets(me, f.rip, 0, upGuests())) send(t, buf);
    else if (R.inNet(f.rip) || f.rip === 0xffffffff) send(R.HOST, buf);
});
function upGuests() { return [...peers].filter(([, p]) => p.up).map(([a]) => a); }

// ---- a friend's side of the host, or the host's side of a friend: one data channel
function fromPeer(from, msg) {
    const w = R.unwire(msg);
    if (!w) return;
    if (role === 'host') {
        for (const t of R.hostTargets(w.src, w.dst, from, upGuests())) t === 'local' ? deliver(w.src, w.sport, w.dport, w.data) : send(t, msg);
    } else if (w.dst === me || R.isBroadcast(w.dst)) deliver(w.src, w.sport, w.dport, w.data);
}
function watch(addr, p, dc) {
    p.dc = dc;
    dc.onOpen(() => { p.up = true; say('peer-up', R.ipText(addr)); if (role === 'host') announce(); });   // the free places
    dc.onMessage(m => { if (Buffer.isBuffer(m)) fromPeer(addr, m); });
    dc.onClosed(() => { if (p.up) say('peer-down', R.ipText(addr)); p.up = false; if (role === 'host') announce(); });
    dc.onError(e => warn('channel ' + R.ipText(addr) + ': ' + e));
}

// ---- host: one invitation per friend, 15 minutes each
let invited = 0;
async function invite(lobbyKey) {
    let n = 0, addr = 0;
    for (let i = 1; i <= R.MAX_GUESTS && !addr; i++) {   // the first address no friend holds or waits for
        const a = R.guestAddress(i);
        if (!peers.has(a)) n = i, addr = a;
    }
    if (!addr) return lobbyKey ? null : say('error', 'full');
    invited = Math.max(invited, n);
    const p = { pc: newConnection(), id: crypto.randomBytes(16).toString('hex'), until: Date.now() + 15 * 60 * 1000, up: false };
    peers.set(addr, p);
    p.pc.onStateChange(s => {
        if (s === 'failed' && !p.up) say('no-direct', R.ipText(addr));
        if ((s === 'failed' || s === 'closed') && peers.get(addr) === p) { peers.delete(addr); if (p.up) say('peer-down', R.ipText(addr)); }
    });
    watch(addr, p, p.pc.createDataChannel('mkw-lan', { unordered: true, maxRetransmits: 0 }));
    try {
        const d = await gathered(p.pc);
        const code = pack({ v: 1, app: 'mkw-lan', type: d.type, sdp: d.sdp, id: p.id, until: p.until, ip: addr, g: gameId });
        if (lobbyKey) return p.lobby = lobbyKey, { addr, code };
        say('invitation', R.ipText(addr), code);
    } catch (e) {
        peers.delete(addr);
        say('error', e.message.replace(/\s+/g, '-'));
        return null;
    }
    setTimeout(() => { if (peers.get(addr) === p && !p.answered) { peers.delete(addr); try { p.pc.close(); } catch {} } }, p.until - Date.now());
}
function answer(code) {
    let o;
    try { o = unpack(code, 'answer'); } catch (e) { return say('bad-code', e.message.replace(/\s+/g, '-')); }
    for (const [addr, p] of peers) {
        if (p.id !== o.id || p.until !== o.until) continue;
        if (p.answered) return say('bad-code', 'already-used');
        const other = otherGame(o, 'the friend');   // the invitation stays open for a response of this game
        if (other) return say('bad-code', other.replace(/\s+/g, '-'));
        p.answered = true;
        p.pc.setRemoteDescription(o.sdp, o.type);
        return say('answered', R.ipText(addr));
    }
    say('bad-code', 'not-for-an-open-invitation');
}

// ---- guest: the host's invitation
let joined = false;
async function join(code, lobbyKey) {
    if (joined) return say('bad-code', 'already-joined');
    let o;
    try { o = unpack(code, 'offer'); } catch (e) { return say('bad-code', e.message.replace(/\s+/g, '-')); }
    const other = otherGame(o, 'the host');
    if (other) return say('bad-code', other.replace(/\s+/g, '-'));
    joined = true, me = o.ip;
    const p = { pc: newConnection(), up: false };
    peers.set(R.HOST, p);
    p.pc.onDataChannel(dc => watch(R.HOST, p, dc));
    p.pc.onStateChange(s => {
        if (s === 'failed' && !p.up) say('no-direct', R.ipText(R.HOST));
        if (s === 'failed' || s === 'closed') { if (p.up) say('peer-down', R.ipText(R.HOST)); p.up = false; }
    });
    p.pc.setRemoteDescription(o.sdp, o.type);
    try {
        const d = await gathered(p.pc);
        say('ready', sock.address().port, token.toString('hex'), R.ipText(me));
        const response = pack({ v: 1, app: 'mkw-lan', type: d.type, sdp: d.sdp, id: o.id, until: o.until, g: gameId });
        if (lobbyKey) lobby.tell(lobbyKey, { type: 'response', code: response });
        else say('response', response);
    } catch (e) {
        say('error', e.message.replace(/\s+/g, '-'));
    }
}

// ---- the public games (lan_lobby.cjs)
let lobby = null, isPublic = false, picked = null, pickTimer = null;
const asking = new Map();   // host: a player's key -> the address its invitation is for
function theLobby() {
    if (lobby) return lobby;
    const relays = process.env.MKW_INET_RELAYS ? process.env.MKW_INET_RELAYS.split(',') : undefined;
    lobby = new Lobby(gameId, {
        game: (id, g) => say('lobby', id, g.friends),
        gone: id => say('lobby-gone', id),
        trouble: why => say('lobby-error', why.replace(/\s+/g, '-')),
        message: (from, m, work) => role === 'host' ? hostMessage(from, m, work) : guestMessage(from, m),
    }, relays);
    lobby.connect();
    return lobby;
}
function announce() { if (isPublic) theLobby().announce({ friends: upGuests().length }); }
async function hostMessage(from, m, work) {
    if (!isPublic) return;
    if (m.type === 'join' && work) {
        if (asking.has(from)) return;   // one invitation per player at a time
        if (asking.size >= 4) return;   // a few at once: the others ask again
        asking.set(from, 0);
        const inv = await invite(from);
        if (!inv) { asking.delete(from); return lobby.tell(from, { type: 'full' }); }
        asking.set(from, inv.addr);
        setTimeout(() => { if (asking.get(from) === inv.addr) asking.delete(from); }, 15 * 60 * 1000).unref();
        lobby.tell(from, { type: 'invite', code: inv.code });
        say('public-asked', R.ipText(inv.addr));
    } else if (m.type === 'response' && typeof m.code === 'string' && asking.get(from)) {
        asking.delete(from);
        answer(m.code);
    }
}
function guestMessage(from, m) {
    if (from !== picked) return;
    if (m.type === 'invite' && typeof m.code === 'string') {
        clearTimeout(pickTimer), picked = null;
        join(m.code, from);
    } else if (m.type === 'full') {
        clearTimeout(pickTimer), picked = null;
        say('lobby-error', 'that-game-is-full');
    }
}
function pick(id) {
    if (joined || picked) return say('lobby-error', 'already-asked');
    const key = lobby && lobby.keyOf(id);
    if (!key) return say('lobby-error', 'that-game-is-gone');
    picked = key;
    lobby.tell(key, { type: 'join' }, POW);
    say('lobby-asked', id);
    pickTimer = setTimeout(() => { if (picked === key) picked = null, say('lobby-error', 'no-answer-from-that-game'); }, 20000);
    pickTimer.unref();
}

function quit() {
    if (closed) return;
    closed = true;
    if (lobby) lobby.close();
    for (const p of peers.values()) try { p.pc.close(); } catch {}
    try { sock.close(); } catch {}
    try { rtc && rtc.cleanup && rtc.cleanup(); } catch {}
    setTimeout(() => process.exit(0), 200).unref();
}

async function main() {
    if (role !== 'host' && role !== 'guest') throw Error('started by MKW Together: host or guest');
    rtc = require('node-datachannel');
    await new Promise((ok, bad) => { sock.once('error', bad); sock.bind(0, '127.0.0.1', ok); });
    if (role === 'host') me = R.HOST, say('ready', sock.address().port, token.toString('hex'), R.ipText(me));
    const rl = readline.createInterface({ input: process.stdin, terminal: false });
    rl.on('line', line => {
        const [what, arg] = line.trim().split(/\s+/, 2);
        if (what === 'game') setGame(arg);
        else if (!gameId && what !== 'quit') say('error', 'no-game-line');   // the game says which game first
        else if (role === 'host' && what === 'invite') invite();
        else if (role === 'host' && what === 'public') {
            isPublic = arg === 'on';
            if (isPublic) announce(); else if (lobby) lobby.unannounce();
            say('public', isPublic ? 'on' : 'off');
        }
        else if (role === 'guest' && what === 'browse') theLobby().browse();
        else if (role === 'guest' && what === 'pick') pick(arg || '');
        else if (role === 'host' && what === 'answer') answer(arg || '');
        else if (role === 'guest' && what === 'join') join(arg || '');
        else if (what === 'quit') quit();
    });
    rl.on('close', quit);
}

main().catch(e => { say('error', String(e.message || e).replace(/\s+/g, '-')); quit(); });
