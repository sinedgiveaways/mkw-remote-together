// The Internet LAN (ov_inet.c): the game's LAN mode with friends over the internet, through MKW Together's helper
// (internet/lan_peer.cjs, a WebRTC data channel to each friend's PC, set up by codes the players exchange). While a
// session runs, the game's datagram sockets (ov_socket.c) talk to the helper on loopback instead of the network, and
// nifm reports the session's virtual address (ov_lanaddr.c): 10.77.0.1 for the host, 10.77.0.2 to 10.77.0.12 for the
// friends (the game's LAN maximum, 12 consoles).
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

// ---- between a game socket and the helper, on loopback (internet/lan_route.cjs: the same layout): "MKI1", the
// session's token (16), the type, the socket's virtual port (2), the other end's address (4) and port (2), all network
// order, then the datagram.
#define OV_INET_HEADER 29
#define OV_INET_MAX (65507 - OV_INET_HEADER)
enum { OV_INET_REGISTER = 1, OV_INET_CLOSE = 2, OV_INET_DATA = 3 };

static inline void ov_inet_frame(uint8_t *b, const uint8_t token[16], uint8_t type, uint16_t lport, uint32_t rip,
                                 uint16_t rport) {
    memcpy(b, "MKI1", 4);
    memcpy(b + 4, token, 16);
    b[20] = type;
    memcpy(b + 21, &lport, 2);
    memcpy(b + 23, &rip, 4);
    memcpy(b + 27, &rport, 2);
}

// A data frame of this session for the socket of virtual port lport: 1 with the other end in rip, rport.
static inline int ov_inet_unframe(const uint8_t *b, size_t n, const uint8_t token[16], uint16_t lport, uint32_t *rip,
                                  uint16_t *rport) {
    if (n < OV_INET_HEADER || memcmp(b, "MKI1", 4) || memcmp(b + 4, token, 16) || b[20] != OV_INET_DATA) return 0;
    uint16_t to;
    memcpy(&to, b + 21, 2);
    if (to != lport) return 0;
    memcpy(rip, b + 23, 4);
    memcpy(rport, b + 27, 2);
    return 1;
}

// ---- the session
enum { OV_INET_OFF, OV_INET_STARTING, OV_INET_HOST, OV_INET_JOINING, OV_INET_GUEST, OV_INET_FAILED };
int ov_inet_state(void);
// The game's sockets go through the helper: its loopback port (network order) and token, and this PC's address.
int ov_inet_active(void);
uint32_t ov_inet_address(void);   // network order; 0 when no session has one
int ov_inet_bridge(uint16_t *port, uint8_t token[16]);
int ov_inet_peers(void);   // the PCs connected (host: its friends; a friend: 1 once the host is reached)
const char *ov_inet_reason(void);   // why the session failed, in English ("" none)

// The menu's buttons (any thread): each answers through notices and the clipboard. 1 when the request went out.
int ov_inet_host(void);                // host a session (the helper starts)
int ov_inet_invite(void);              // host: an invitation for the next friend, copied
int ov_inet_answer(const char *code);  // host: a friend's response
int ov_inet_join(const char *code);    // a friend: the host's invitation; the response is copied
void ov_inet_stop(void);
// ---- the public games (internet/lan_lobby.cjs, over Nostr's public relays): a host lists its game; a player of the same
// game (version, game version, mods) sees the list and joins one, with no code to copy.
int ov_inet_public(int on);         // host: the game in the public list (1) or out of it (0)
int ov_inet_is_public(void);
int ov_inet_browse(void);           // a player: the helper starts and lists the public games
int ov_inet_browsing(void);
int ov_inet_public_count(void);     // the public games seen, at most OV_INET_LIST
#define OV_INET_LIST 16
// A player's name (MKW_INET_NAME): at most OV_INET_NAME_CHARS characters, in OV_INET_NAME bytes with its NUL
#define OV_INET_NAME_CHARS 16
#define OV_INET_NAME 65
// 1 with the game's id, its PCs (the host and its friends), its places (PCs at most) and its host's name ("" none)
// locked: its host asks a password
int ov_inet_public_game(int i, char id[17], int *pcs, int *places, char name[OV_INET_NAME], int *locked);
// a player: ask that game to join; password: the one typed, for a locked game (none: a notice, 0)
int ov_inet_pick(int i, const char *password);
#define OV_INET_PASSWORD 64   // characters at most
// a host: its public game's password for this session (typed in the menu; never saved): set or replaced as it is
// typed, or with nothing in text removed (asked: Enter on an empty row with none set, a notice that one is needed);
// the helper's word (MKI password on|off) sets has_password
int ov_inet_set_password(const char *text, int asked);
int ov_inet_has_password(void);
int ov_inet_asking(void);      // a player: a pick waits for its answer (the Join rows wait too)
int ov_inet_host_ping(void);   // a friend: its round trip to the host in ms, -1 not yet or not a friend
// The Internet LAN's file name in inet/ of the game folder (the folder made): blocked.txt, identity.key. 0 too long.
int ov_inet_file(const char *name, char *out, size_t cap);
// ---- a host's friends and the players it blocked. A public player is known by its own key (the identity line: the
// same from one session to the next, seen by the host only), shown by its first four letters.
#define OV_INET_FRIENDS 11
int ov_inet_friend_count(void);
// 1 with its address, tag ("" for a friend by codes), name ("" when it gave none) and round trip in ms (-1 not yet)
int ov_inet_friend(int i, char addr[16], char tag[5], char name[OV_INET_NAME], int *ping);
int ov_inet_kick(const char *addr, int block);           // that friend leaves; block: and its key is refused
#define OV_INET_BLOCKED 64
int ov_inet_blocked_count(void);
// 1 with its tag, the day it was blocked (YYYY-MM-DD) and its name then ("" none)
int ov_inet_blocked(int i, char tag[5], char date[11], char name[OV_INET_NAME]);
int ov_inet_unblock(int i);
int ov_inet_new_identity(void);   // off only: this PC's player key is erased, the next session makes another
// This player's name: text cleaned (out: what is left, "" none; 1 when something is); set: cleaned into MKW_INET_NAME
// ("" none) and told to a running session, as it is typed; said: a notice with it (Enter). A host's places
// (MKW_INET_PLACES, 2 to 12 PCs) changed: told to its session.
int ov_inet_clean_name(const char *text, char out[OV_INET_NAME]);
int ov_inet_set_name(const char *text, int said);
void ov_inet_places_changed(void);

// For the platform's side (ov_inet_win.c, linux_inet.c) and the tests: one line the helper printed, and its end.
void ov_inet_line(const char *line);
void ov_inet_ended(void);
// The platform's side: start the helper for role ("host" or "guest"), send it a line, stop it. 0 / -1.
int ov_inet_proc_start(const char *role, char *why, size_t cap);
// This player's own key (32 bytes), made once and kept by the platform's side; 0 when there is none to give.
int ov_inet_identity(uint8_t key[32]);
int ov_inet_identity_forget(void);   // the key is removed: the next session makes another (blocks on it no longer apply)
int ov_inet_proc_send(const char *line);
void ov_inet_proc_stop(void);

#ifdef __cplusplus
}
#endif
