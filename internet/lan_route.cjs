'use strict';
// The Internet LAN's addresses and routing (lan_peer.cjs), apart from WebRTC so tests/internet/test_lan_route.py runs it
// with plain Node. A private virtual LAN, 10.77.0.0/24: the host is 10.77.0.1 and each friend it invites one of
// 10.77.0.2 to 10.77.0.12 (the game's LAN mode takes 12 consoles, 24 players: the maintainer, 25/12/2026). The friends are joined to the host only
// (a star): a datagram between two friends goes through the host's PC, as the game's own traffic, never a server.
//
// Datagrams over a data channel: source address (4), source port (2), destination address (4), destination port (2),
// all network order, then the game's bytes. Between the game and its helper on the same PC (loopback UDP): "MKI1", the
// session's random token (16), the type (1: register a port, 2: close it, 3: data), the game socket's virtual port
// (2), the other end's address (4) and port (2), then the bytes: 29 bytes of header (ov_inet.h, the same layout).

const NET = (10 << 24) | (77 << 16);   // 10.77.0.0
const HOST = (NET | 1) >>> 0;
const BROADCAST = (NET | 255) >>> 0;
const MAX_GUESTS = 11;
const WIRE = 12;
const MAGIC = Buffer.from('MKI1');
const LOCAL = 29;
const REGISTER = 1, CLOSE = 2, DATA = 3;

function ipText(a) { return [a >>> 24, (a >>> 16) & 255, (a >>> 8) & 255, a & 255].join('.'); }
function inNet(a) { return (a >>> 8) === (NET >>> 8); }
function isBroadcast(a) { return a === 0xffffffff || a === BROADCAST; }
// The address of the n-th friend invited (1: the first), 0 once the LAN is full.
function guestAddress(n) { return n >= 1 && n <= MAX_GUESTS ? (NET | (n + 1)) >>> 0 : 0; }

function wire(src, sport, dst, dport, data) {
    const b = Buffer.alloc(WIRE + data.length);
    b.writeUInt32BE(src >>> 0, 0), b.writeUInt16BE(sport, 4), b.writeUInt32BE(dst >>> 0, 6), b.writeUInt16BE(dport, 10);
    data.copy(b, WIRE);
    return b;
}
function unwire(b) {
    if (!Buffer.isBuffer(b) || b.length < WIRE || b.length > 65507 + WIRE) return null;
    return { src: b.readUInt32BE(0), sport: b.readUInt16BE(4), dst: b.readUInt32BE(6), dport: b.readUInt16BE(10), data: b.subarray(WIRE) };
}

function local(token, type, lport, rip, rport, data = Buffer.alloc(0)) {
    const b = Buffer.alloc(LOCAL + data.length);
    MAGIC.copy(b, 0), token.copy(b, 4), b[20] = type, b.writeUInt16BE(lport, 21), b.writeUInt32BE(rip >>> 0, 23),
    b.writeUInt16BE(rport, 27);
    data.copy(b, LOCAL);
    return b;
}
// A frame from the game, or null when it is not this session's (another program on the PC, a wrong token).
function unlocal(b, token) {
    const crypto = require('node:crypto');
    if (!Buffer.isBuffer(b) || b.length < LOCAL || b.length > 65507 || !b.subarray(0, 4).equals(MAGIC)) return null;
    if (!crypto.timingSafeEqual(b.subarray(4, 20), token)) return null;
    const type = b[20];
    if (type !== REGISTER && type !== CLOSE && type !== DATA) return null;
    return { type, lport: b.readUInt16BE(21), rip: b.readUInt32BE(23), rport: b.readUInt16BE(27), data: b.subarray(LOCAL) };
}

// Where a datagram goes, on the host: 'local' (this PC's game) and/or the friends' addresses. from: the friend it came
// from (0: this PC's game). A friend may only send as itself; a broadcast goes everywhere but back where it came from.
function hostTargets(src, dst, from, guests) {
    if (from && src !== from) return [];
    if (!inNet(src) || (!inNet(dst) && dst !== 0xffffffff)) return [];
    const out = [];
    if (isBroadcast(dst)) {
        if (from) out.push('local');
        for (const g of guests) if (g !== from) out.push(g);
        return out;
    }
    if (dst === HOST) return from ? ['local'] : [];
    if (dst !== from && guests.includes(dst)) out.push(dst);
    return out;
}

module.exports = {
    NET, HOST, BROADCAST, MAX_GUESTS, WIRE, LOCAL, REGISTER, CLOSE, DATA,
    ipText, inNet, isBroadcast, guestAddress, wire, unwire, local, unlocal, hostTargets,
};
