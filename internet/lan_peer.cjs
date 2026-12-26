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
//   identity <hex>    this player's own key (32 bytes, kept by the game: ov_inet_win.c), the same from one session to the
//                     next; in a public game's join request only, inside the encrypted message, with a proof that it is
//                     its owner's: no relay and no other player sees it (without the line: one made for this session)
//   kick <address> / block <address>   (host) that friend leaves; block also refuses its key's next requests
//   blocked <key> / unblock <key>      (host) the keys refused, as the game keeps them (one line each at the start)
//   name <hex>        this player's name (UTF-8, in hex; lan_lobby.cjs cleanName): in a join request and a response,
//                     and in a public host's announcement, which anyone reads
//   places <n>        (host) PCs the game takes, its own included (2 to 12): no invitation beyond
//   password <hex>    (host) the public game's password for this session (UTF-8 in hex; "password" alone: none): a
//                     player's join request proves it knows it (an HMAC over both session keys), never sends it
//   pick <id> <hex>   (guest) as pick, with the password of a game that asks one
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
//   lobby-error <why> (the public games; lobby also gives the game's places and its host's name in hex, or -) /
//   peer-id <address> <key> (host: who a public player is) / peer-name <address> <hex> (host: a friend's name) /
//   kicked <address> / blocked <address> <key> (host: either one, as the friend leaves) / kicked-out (a friend the
//   host removed) / ping <address> <ms> (a friend's round trip on the host, the host's on a friend, every 2 s;
//   lobby's 5th word: 1 with a password)
// Codes, tokens and ports go to the game only, never to a log. Stdin closing (the game ending) ends the helper.
//
// From Orbitals Together's internet/game-peer.cjs (sinedgiveaways/Orbitals-Together @ b667029, 23/12/2026, the
// maintainer's, released under MIT here, docs/project/research.md): its codes, their checks and its WebRTC options;
// here the helper starts with the game instead of starting it, and routes a whole virtual LAN instead of one peer.

const dgram = require('node:dgram'), crypto = require('node:crypto'), zlib = require('node:zlib');
const readline = require('node:readline');
const R = require('./lan_route.cjs');
const { Lobby, POW, cleanName } = require('./lan_lobby.cjs');

const role = process.argv[2];
const localTest = process.env.MKW_INET_TEST_LOCAL === '1';   // tests: no STUN, loopback only
const token = crypto.randomBytes(16), sock = dgram.createSocket('udp4');
const ports = new Map();   // the game's virtual port -> its loopback port
const peers = new Map();   // host: friend address -> {pc, dc, id, until, up}; guest: the host as R.HOST
let rtc = null, me = 0, closed = false;

let myName = '', places = R.MAX_GUESTS + 1, nameTimer = null;   // this player's name; a host's PCs at most
const hexName = n => n ? Buffer.from(n, 'utf8').toString('hex') : '-';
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
// A PC gone: its channel and its connection both say so, the game hears it once (two lines a friend before, 26/12/2026)
function down(addr, p) {
    if (p.up) say('peer-down', R.ipText(addr));
    p.up = false;
}
function watch(addr, p, dc) {
    p.dc = dc;
    dc.onOpen(() => {
        p.up = true;
        say('peer-up', R.ipText(addr));
        if (role === 'host' && who.has(addr)) say('peer-id', R.ipText(addr), who.get(addr));
        if (role === 'host' && p.name) say('peer-name', R.ipText(addr), hexName(p.name));
        if (role === 'host') announce();   // the free places
    });
    dc.onMessage(m => {
        if (Buffer.isBuffer(m)) fromPeer(addr, m);
        else if (m === KICKED && role !== 'host') say('kicked-out');   // the host's word before it closes
        else if (typeof m === 'string' && m.startsWith(PING) && m.length < 40) {   // the other side's ping: sent back as it is
            try { dc.sendMessage(PONG + m.slice(PING.length)); } catch {}
        } else if (typeof m === 'string' && m.startsWith(PONG) && m.length < 40) {
            const ms = Math.round(Number(process.hrtime.bigint() / 1000n) / 1000 - Number(m.slice(PONG.length)));
            if (ms >= 0 && ms < 60000) say('ping', R.ipText(addr), ms);
        }
    });
    dc.onClosed(() => { down(addr, p); if (role === 'host') announce(); });
    dc.onError(e => warn('channel ' + R.ipText(addr) + ': ' + e));
}

// ---- host: one invitation per friend, 15 minutes each
let invited = 0;
async function invite(lobbyKey) {
    let n = 0, addr = 0;
    if (peers.size >= places - 1) return lobbyKey ? null : say('error', 'no-place');   // the friends and the invited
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
        if ((s === 'failed' || s === 'closed') && peers.get(addr) === p) { peers.delete(addr); down(addr, p); }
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
        if (!p.name) p.name = cleanName(o.n);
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
        if (s === 'failed' || s === 'closed') down(R.HOST, p);
    });
    p.pc.setRemoteDescription(o.sdp, o.type);
    try {
        const d = await gathered(p.pc);
        say('ready', sock.address().port, token.toString('hex'), R.ipText(me));
        const response = pack({ v: 1, app: 'mkw-lan', type: d.type, sdp: d.sdp, id: o.id, until: o.until, g: gameId, n: myName || undefined });
        if (lobbyKey) lobby.tell(lobbyKey, { type: 'response', code: response });
        else say('response', response);
    } catch (e) {
        say('error', e.message.replace(/\s+/g, '-'));
    }
}

// ---- this player's own key, and the host's refusals
const KICKED = 'mkw-lan:kicked', PING = 'mkw-lan:ping ', PONG = 'mkw-lan:pong ';
// each friend's round trip every 2 s, a friend's to the host too (text on the data channel; the game's datagrams are binary)
function pingAll() {
    const t = (Number(process.hrtime.bigint() / 1000n) / 1000).toFixed(1);
    for (const p of peers.values()) if (p.up && p.dc) try { if (p.dc.isOpen()) p.dc.sendMessage(PING + t); } catch {}
}
let identity = null;   // { secret, pub }: the game's (identity line), else one for this session
function setIdentity(h) {
    if (!/^[0-9a-f]{64}$/.test(h || '')) return say('error', 'bad-identity-line');
    let k = Buffer.from(h, 'hex');
    const { schnorr } = require('@noble/curves/secp256k1');
    for (let i = 0; i < 8; i++) {   // a value the curve takes (all but about one in 2^128)
        try { identity = { secret: k, pub: Buffer.from(schnorr.getPublicKey(k)).toString('hex') }; return; } catch {}
        k = crypto.createHash('sha256').update(k).digest();
    }
}
function myIdentity() {
    if (!identity) setIdentity(crypto.randomBytes(32).toString('hex'));
    return identity;
}
// What a join request signs: the host's and the asker's keys of this session, so the proof serves for that one only
const proofOf = (hostKey, askerKey) => crypto.createHash('sha256').update(`mkw-lan-who|${hostKey}|${askerKey}`).digest();
function proved(m, hostKey, askerKey) {
    if (typeof m.who !== 'string' || !/^[0-9a-f]{64}$/.test(m.who) || typeof m.proof !== 'string' || !/^[0-9a-f]{128}$/.test(m.proof))
        return false;
    try { return require('@noble/curves/secp256k1').schnorr.verify(m.proof, proofOf(hostKey, askerKey), m.who); } catch { return false; }
}
const blocked = new Set();   // host: the keys refused
const who = new Map();       // host: a public player's address -> its key
function kick(addr, block) {
    const a = [...peers.keys()].find(x => R.ipText(x) === addr);   // a friend's address, as the game shows it
    const p = a !== undefined && peers.get(a);
    if (!p) return say('error', 'no-such-friend');
    const key = who.get(a);
    if (block && key) blocked.add(key);
    try { if (p.dc && p.dc.isOpen()) p.dc.sendMessage(KICKED); } catch {}
    setTimeout(() => { try { p.pc.close(); } catch {} }, 300).unref();
    for (const [k, v] of asking) if (v === a || (v && v.addr === a)) asking.delete(k);
    who.delete(a);
    if (block && key) say('blocked', addr, key); else say('kicked', addr);   // one line: the game shows one notice
}

// ---- the public games (lan_lobby.cjs)
let lobby = null, isPublic = false, picked = null, pickTimer = null;
let passKey = null, wrong = [], passTimer = null;   // host: the password's key, and the times of the last wrong ones
const passKeyOf = text => crypto.createHash('sha256').update('mkw-lan-pass|' + text).digest();
const passProof = (k, hostKey, askerKey) => crypto.createHmac('sha256', k).update(`mkw-lan-pass|${hostKey}|${askerKey}`).digest('hex');
const WRONG_MAX = 10;   // wrong passwords a minute the host answers; beyond them, silence (a guesser waits)
const asking = new Map();   // host: a player's key -> the address its invitation is for
function theLobby() {
    if (lobby) return lobby;
    const relays = process.env.MKW_INET_RELAYS ? process.env.MKW_INET_RELAYS.split(',') : undefined;
    lobby = new Lobby(gameId, {
        game: (id, g) => say('lobby', id, g.friends, g.places, hexName(g.name), g.locked ? 1 : 0),
        gone: id => say('lobby-gone', id),
        trouble: why => say('lobby-error', why.replace(/\s+/g, '-')),
        message: (from, m, work) => role === 'host' ? hostMessage(from, m, work) : guestMessage(from, m),
    }, relays);
    lobby.connect();
    return lobby;
}
function announce() {
    if (isPublic) theLobby().announce({ friends: upGuests().length, places, name: myName || undefined, locked: passKey ? true : undefined });
}
async function hostMessage(from, m, work) {
    if (!isPublic) return;
    if (m.type === 'join' && work) {
        if (!proved(m, lobby.me, from)) return;   // a request without its owner's proof: not a player of ours
        if (blocked.has(m.who)) return lobby.tell(from, { type: 'refused' });
        if (passKey) {
            const good = passProof(passKey, lobby.me, from);
            if (typeof m.pass !== 'string' || m.pass.length !== good.length ||
                !crypto.timingSafeEqual(Buffer.from(m.pass), Buffer.from(good))) {
                const now = Date.now();
                wrong = wrong.filter(t => now - t < 60000);
                if (wrong.length >= WRONG_MAX) return;
                wrong.push(now);
                return lobby.tell(from, { type: 'wrong-password' });
            }
        }
        if (asking.has(from)) return;   // one invitation per player at a time
        if (asking.size >= 4) return;   // a few at once: the others ask again
        asking.set(from, 0);
        const inv = await invite(from);
        if (!inv) { asking.delete(from); return lobby.tell(from, { type: 'full' }); }
        asking.set(from, inv.addr);
        who.set(inv.addr, m.who);
        const p = peers.get(inv.addr);
        if (p) p.name = cleanName(m.n);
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
    } else if (m.type === 'full' || m.type === 'refused' || m.type === 'wrong-password') {
        clearTimeout(pickTimer), picked = null;
        say('lobby-error', m.type === 'full' ? 'that-game-is-full' : m.type === 'refused' ? 'that-host-refused-you' : 'wrong-password');
    }
}
function pick(id, passHex) {
    if (joined || picked) return say('lobby-error', 'already-asked');
    const key = lobby && lobby.keyOf(id);
    if (!key) return say('lobby-error', 'that-game-is-gone');
    picked = key;
    const me = myIdentity();
    const proof = Buffer.from(require('@noble/curves/secp256k1').schnorr.sign(proofOf(key, lobby.me), me.secret)).toString('hex');
    const pass = /^[0-9a-f]{2,512}$/.test(passHex || '') && passHex.length % 2 === 0
        ? passProof(passKeyOf(Buffer.from(passHex, 'hex').toString('utf8')), key, lobby.me) : undefined;
    lobby.tell(key, { type: 'join', who: me.pub, proof, n: myName || undefined, pass }, POW);
    say('lobby-asked', id);
    pickTimer = setTimeout(() => {   // no answer: most likely a game that ended and a relay still lists, so off the list
        if (picked !== key) return;
        picked = null;
        lobby.forget(id);
        say('lobby-error', 'no-answer-from-that-game');
    }, +process.env.MKW_INET_TEST_PICK_MS || 20000);
    pickTimer.unref();
}

function quit() {
    if (closed) return;
    closed = true;
    const lobbyDone = lobby ? lobby.close() : Promise.resolve();   // a public game's end, taken by the relays
    for (const p of peers.values()) try { p.pc.close(); } catch {}
    try { sock.close(); } catch {}
    try { rtc && rtc.cleanup && rtc.cleanup(); } catch {}
    lobbyDone.then(() => setTimeout(() => process.exit(0), 200));
}

async function main() {
    if (role !== 'host' && role !== 'guest') throw Error('started by MKW Together: host or guest');
    rtc = require('node-datachannel');
    await new Promise((ok, bad) => { sock.once('error', bad); sock.bind(0, '127.0.0.1', ok); });
    if (role === 'host') me = R.HOST, say('ready', sock.address().port, token.toString('hex'), R.ipText(me));
    setInterval(pingAll, +process.env.MKW_INET_TEST_PING_MS || 2000).unref();
    const rl = readline.createInterface({ input: process.stdin, terminal: false });
    rl.on('line', line => {
        const [what, arg] = line.trim().split(/\s+/, 2);
        if (what === 'game') setGame(arg);
        else if (what === 'identity') setIdentity(arg);
        else if (what === 'name') {
            myName = /^[0-9a-f]{0,400}$/.test(arg || '') && (arg || '').length % 2 === 0 ? cleanName(Buffer.from(arg || '', 'hex').toString('utf8')) : '';
            clearTimeout(nameTimer);   // typed in the menu: announced once typing stops
            if (role === 'host') nameTimer = setTimeout(announce, 800);
        }
        else if (!gameId && what !== 'quit') say('error', 'no-game-line');   // the game says which game first
        else if (role === 'host' && what === 'invite') invite();
        else if (role === 'host' && what === 'password') {
            // the game sends it as it is typed: on / off said when that changes, the announcement once typing stops
            const ok = /^[0-9a-f]{2,512}$/.test(arg || '') && arg.length % 2 === 0, was = !!passKey;
            passKey = ok ? passKeyOf(Buffer.from(arg, 'hex').toString('utf8')) : null;
            wrong = [];
            if (!!passKey !== was) say('password', passKey ? 'on' : 'off');
            clearTimeout(passTimer);
            passTimer = setTimeout(announce, 800);
        }
        else if (role === 'host' && what === 'places') {
            const n = +arg;
            if (Number.isInteger(n) && n >= 2 && n <= R.MAX_GUESTS + 1) places = n, announce();
        }
        else if (role === 'host' && what === 'public') {
            isPublic = arg === 'on';
            if (isPublic) announce(); else if (lobby) lobby.unannounce();
            say('public', isPublic ? 'on' : 'off');
        }
        else if (role === 'host' && (what === 'kick' || what === 'block')) kick(arg || '', what === 'block');
        else if (role === 'host' && what === 'blocked' && /^[0-9a-f]{64}$/.test(arg || '')) blocked.add(arg);
        else if (role === 'host' && what === 'unblock') blocked.delete(arg || '');
        else if (role === 'guest' && what === 'browse') theLobby().browse();
        else if (role === 'guest' && what === 'pick') pick(arg || '', line.trim().split(/\s+/)[2]);
        else if (role === 'host' && what === 'answer') answer(arg || '');
        else if (role === 'guest' && what === 'join') join(arg || '');
        else if (what === 'quit') quit();
    });
    rl.on('close', quit);
}

main().catch(e => { say('error', String(e.message || e).replace(/\s+/g, '-')); quit(); });
