# runtime/sdk/ov

Replacements of `nn::*` functions by name: system, input, audio, video, graphics, network, time and touch.

| File | What it is |
|---|---|
| `ov_system.c` | Accounts, applets, time, system fonts, etc. |
| `ov_input.c`, `ov_media.c`, `ov_gfx.c`, `ov_zstd.c` | Input, Opus, the SDK's graphics (`nv::InitializeGraphics(0, 0)` is valid on Switch 2; `nv::InitCheck`), native zstd (its outputs go to `core/hacks/classic.c`, which patches the cups' archive) |
| `ov_codec.c` | MKW's video: the `nn::codec` video API (VP9 with libvpx, decoded in `Submit`) and the `nn::syncpt` events as the game's `SystemEvent` |
| `ov_math.c` | The C library's `powf`, computed on the host with the SDK's own algorithm and bits; its special cases still run the SDK's code |
| `ov_mem.c` | The C library's `memset` on the host: 2 to 17 times the lifted one by size, the page marks kept |
| `powf_usual.h` | `powf`'s usual case and its tables, for `ov_math.c` and the game functions computed on the host that call it (`core/boot/path_score.c`) |
| `ov.h` | Header shared by the replacements and their test (`ov_probe.c`) |
| `ov_touch.c` | MKW's own: the touch screen, read from `input/input_touch.c` (no touches while a menu or text entry is open) |
| `ov_oe2.c` | MKW's own: the `nn::oe` that totk-pc-recomp does not replace (version 1.0.0, graphics scale, notifications) |
| `ov_chat.c` | MKW 1.8.0's `nn::chat` (GameChat): a console where no chat is started; the room-info event is real and never signalled |
| `ov_net.c` | MKW's own: offline network (`nifm`, `friends`, `ldn`, `nsd`, `prepo`); with `MKW_LAN=1`, `nifm`'s local network mode (the LAN lobby) is connected with the host's address |
| `ov_lanaddr.c` | MKW's own: the address and mask `nifm` reports in LAN mode: `MKW_LAN_IP`, else the route to the first of `MKW_LAN_PEERS`, else the best of the host's interfaces (the default route's network, another local network, link-local, a /32 last); Tailscale's 100.64.0.0/10 as its mask; `ov_lan_list` (`ov_lanif.h`) lists the interfaces for the menu's LAN network row, which writes `MKW_LAN_IP` (#707) |
| `ov_inet.c`, `ov_inet.h` | MKW's own: the Internet LAN session (F1 > Multiplayer > LAN over the internet, [internet/](../../../internet/README.md)): host, invite, a friend's response, join, stop; the helper's `MKI` lines read into the state, the address and the notices; the codes through the clipboard, never logged; the 29-byte frame between the game's sockets and the helper; a host's friends kicked or blocked, the players blocked kept in `inet/blocked.txt` of the game folder; the player's name (`MKW_INET_NAME`, cleaned) and a host's places (`MKW_INET_PLACES`); a public game's password for the session (never saved, never logged) and each friend's round trip (a friend's to the host); a pick's wait (the Join rows wait) |
| `ov_inet_win.c` | MKW's own: starts `internet\runtime\node.exe internet\lan_peer.cjs host\|guest` with no window, in a job so it ends with the game; its stderr to `logs/inet.log`; a thread reads its lines; a helper told to stop gets 3 s, waited for on a thread of its own; this player's own key in `inet/identity.key` of the game folder, encrypted with DPAPI |
| `linux_inet.c` | MKW's own: the Internet LAN's process on Linux, as `ov_inet_win.c` (`internet/runtime/node` or the system's `node`, stdin a socket, stdout a pipe a thread reads, stderr to `logs/inet.log`, ended with the game); the player key in `inet/identity.key` of the game folder (0600). Not tested in a game |
| `ov_socket.c` | MKW's own: `nn::socket` as main's network-down stub by default; with `MKW_LAN=1`, over the host's sockets (datagrams, poll, eventfd), with the console's FreeBSD sockaddr, options and flags: the base of LAN play. Bind and SendTo take local network addresses only (private, link-local, multicast, broadcast, and the 25.x and 26.x blocks of Hamachi and Radmin VPN), so LAN play cannot reach the internet. `MKW_LAN_PEERS`: the lobby's broadcasts also sent to each listed PC (a VPN such as Tailscale carries no broadcast); a loopback `MKW_LAN_IP` is bound for two instances on one PC. LAN tested on Linux, and on Windows between two PCs (MKW Together 0.14, 25/12/2026, also with Steam Remote Play Together and browser players in the same session); on Windows with ICMP resets off on datagram sockets and no eventfd (only gRPC, online, calls it) |
| `ov_time2.c` | MKW's own: the `nn::time` that totk-pc-recomp does not replace (exact network clock, host time zone, instant clock correction) |
