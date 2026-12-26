# internet

The Internet LAN: the game's LAN mode between friends' PCs over the internet (F1 > Multiplayer > LAN over the internet),
up to 12 PCs (the host and 11 friends, the game's LAN maximum of 24 players). Each friend's PC talks to the host's
by a direct WebRTC data channel, set up with codes the players send each other themselves (an invitation, then a
response). A public STUN server (`stun.l.google.com`) only tells each PC its own public address: no game data goes
through it, and there is no relay and no server of ours. When neither network lets the other in (a restrictive
router, 4G on both sides), the game says so and another player can host.

The friends are joined to the host only: the host's helper routes a datagram between two friends and the lobby's
broadcasts. The game starts the helper (`runtime/sdk/ov/ov_inet_win.c`, `linux_inet.c`) and its LAN sockets talk to it
on loopback (`runtime/sdk/ov/ov_socket.c`).

**Linux: not tested in a game.** MKW Together's releases are Windows zips; a build made on Linux from these sources
starts `internet/lan_peer.cjs` next to `mkw` with `internet/runtime/node` when there is one, else the system's `node`
(Node.js 22 or newer, as `WebSocket` is built in). The npm packages go in this folder once:

    cd internet   # next to mkw
    npm install --no-save node-datachannel@0.33.7 @noble/curves@1.9.7 @noble/hashes@1.8.0

The helper and its process are tested on Linux (`tests/internet/`, `tests/runtime/sdk/ov/test_linux_inet.py`); a real
session between Linux PCs is not, as the maintainer has none (26/12/2026).

| File | What it is |
|---|---|
| `lan_peer.cjs` | The helper: `node lan_peer.cjs host\|guest`, commands on stdin (first `game <id>`: this PC's MKW Together version, game version and mods' hash, carried by each code, so a friend refuses another game's invitation and the host another game's response; then `invite`, `answer <code>`, `join <code>`; `identity <key>`, this player's own key; `name <hex>`, its name; a host's `places <n>`, `kick`, `block`, `blocked`, `unblock`), `MKI ...` lines on stdout for the game; the codes and their checks (one use, 15 minutes), WebRTC through node-datachannel. From Orbitals Together's `internet/game-peer.cjs` @ b667029 (the maintainer's, MIT here, [research.md](../docs/project/research.md)) |
| `lan_lobby.cjs` | The public games over Nostr's public relays (no sign-up, no server of ours): a host's signed announcement (its game, its free places, a key made for the session; no address), refreshed every minute and expiring, with a proof of work; a player's list of its own game's announcements; the join request and the codes as encrypted messages (ECDH, AES-256-GCM), every event checked (signature, work, time, size). A stopping host sends a closing announcement and a deletion (NIP-09) and waits up to 1.5 s for the relays to take them; a game that does not answer a player's request in 20 s leaves that player's list. `@noble/curves` (MIT) signs. **Shared** with Orbitals Together (`sinedgiveaways/bibliotheque-commune`, copied by `tools/common/sync.py`: edit it there; its app `mkw-lan`, Orbitals' `orbitals-lan`) |
| `lan_route.cjs` | The virtual LAN 10.77.0.0/24 (host 10.77.0.1, friends 10.77.0.2 to 10.77.0.12), the host's routing and both frame layouts (data channel; game to helper, the same as `ov_inet.h`), apart from WebRTC so plain Node tests it |

A public player is known to the host by its own key: 32 random bytes made once and kept in the
game folder (`inet/identity.key`: DPAPI on Windows, `ov_inet_win.c`; on Linux a file only this user reads, 0600,
`linux_inet.c`; F1's **New player key** erases it). It travels
only inside the encrypted join request, with a Schnorr proof over both session keys, so no relay and no other player
sees it, and a request whose proof is not its key's is ignored. The host can **Kick** a friend (it may ask again) or
**Block** it: its key goes to `inet/blocked.txt` in the game folder (one `<key> <YYYY-MM-DD>` a line, read again each
session; deleting the file unblocks everyone), and its next requests get a refusal. **Unblock** takes it out.

A player may type a **Player name** (F1; `MKW_INET_NAME`): 16 letters, marks, digits, spaces and
`. _ ' -` at most (`lan_lobby.cjs` `cleanName`, the same rule in `ov_inet.c`). It goes in the join request and the
response code, so the host shows it in its players' list and keeps it in `inet/blocked.txt`; a public host's name is in
its announcement, which anyone reads. **PCs in your game** (`MKW_INET_PLACES`: 2, 4, 8 or 12) caps a host's game: the
announcement gives its places, and no invitation is made beyond them.

A public host may set a **Password** for the session (typed in the menu, never saved): its announcement is marked,
and a join request must carry an HMAC of it over both session keys (the password itself never travels); a wrong one
is refused, at most 10 a minute answered. The host's helper also sends each friend a text ping on the data channel
every 2 s and reports the round trip (`ping <address> <ms>`), shown in its players' list; a friend's helper does the
same with the host, shown beside its address.

The `inet/` folder of the game folder holds the Internet LAN's own files: `identity.key` and `blocked.txt`. Under
RecompLauncher the game folder is `{data}`, and `tools/build/recomplauncher.json` lists `{data}/inet` with the saves,
so backups, a move and an update keep them (the launcher's guide: an online identity in a folder of `{data}` that
`saves` lists). Nothing of the Internet LAN is written beside the program, which an update replaces.

In the Windows zip (`tools/build/dist.py`'s `internet_helper()`), this folder also holds `runtime/node.exe` (Node.js,
MIT) and `node_modules/` (node-datachannel, MPL-2.0, and its Windows addon; `@noble/curves` and `@noble/hashes`, MIT,
for the public games), each pinned by sha256.
