# internet

The Internet LAN: the game's LAN mode between friends' PCs over the internet (F1 > Multiplayer > LAN over the internet),
up to 12 PCs (the host and 11 friends, the game's LAN maximum of 24 players). Each friend's PC talks to the host's
by a direct WebRTC data channel, set up with codes the players send each other themselves (an invitation, then a
response). A public STUN server (`stun.l.google.com`) only tells each PC its own public address: no game data goes
through it, and there is no relay and no server of ours. When neither network lets the other in (a restrictive
router, 4G on both sides), the game says so and another player can host.

The friends are joined to the host only: the host's helper routes a datagram between two friends and the lobby's
broadcasts. The game starts the helper (`runtime/sdk/ov/ov_inet_win.c`) and its LAN sockets talk to it on loopback
(`runtime/sdk/ov/ov_socket.c`); Windows only for now.

| File | What it is |
|---|---|
| `lan_peer.cjs` | The helper: `node lan_peer.cjs host\|guest`, commands on stdin (first `game <id>`: this PC's MKW Together version, game version and mods' hash, carried by each code, so a friend refuses another game's invitation and the host another game's response; then `invite`, `answer <code>`, `join <code>`), `MKI ...` lines on stdout for the game; the codes and their checks (one use, 15 minutes), WebRTC through node-datachannel. From Orbitals Together's `internet/game-peer.cjs` @ b667029 (the maintainer's, MIT here, [research.md](../docs/project/research.md)) |
| `lan_lobby.cjs` | The public games over Nostr's public relays (no sign-up, no server of ours): a host's signed announcement (its game, its free places, a key made for the session; no address), refreshed every minute and expiring, with a proof of work; a player's list of its own game's announcements; the join request and the codes as encrypted messages (ECDH, AES-256-GCM), every event checked (signature, work, time, size). `@noble/curves` (MIT) signs |
| `lan_route.cjs` | The virtual LAN 10.77.0.0/24 (host 10.77.0.1, friends 10.77.0.2 to 10.77.0.12), the host's routing and both frame layouts (data channel; game to helper, the same as `ov_inet.h`), apart from WebRTC so plain Node tests it |

In the Windows zip (`tools/build/dist.py`'s `internet_helper()`), this folder also holds `runtime/node.exe` (Node.js,
MIT) and `node_modules/` (node-datachannel, MPL-2.0, and its Windows addon; `@noble/curves` and `@noble/hashes`, MIT,
for the public games), each pinned by sha256.
