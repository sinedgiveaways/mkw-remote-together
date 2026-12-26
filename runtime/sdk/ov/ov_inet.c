// The Internet LAN's session (ov_inet.h): the helper's state from its lines, the menu's buttons and the notices.
// The helper (internet/lan_peer.cjs) is started by the platform's side (ov_inet_win.c; linux_inet.c says it is not
// there), which hands each line it prints to ov_inet_line. Codes go to the clipboard and never to the log.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "cfg.h"
#include "host.h"
#include "ov.h"
#include "ov_inet.h"
#include "platform/platform.h"
#include "ui/menu/menu.h"
#include "ui_text.h"
#include "version.h"

static PlatMutex lock = PLAT_MUTEX_INIT;
static volatile int state = OV_INET_OFF;
static int host_role, peers;
static uint16_t bridge_port;   // network order
static uint8_t bridge_token[16];
static uint32_t address;   // network order
static char reason[160];
static int is_public, browsing, has_password, asking, host_ping = -1;   // asking: a pick waits for its answer
static struct { char id[17]; int pcs, places, locked; char name[OV_INET_NAME]; } list[OV_INET_LIST];   // public games (under lock)
static int nlist;
static struct { char addr[16]; char key[65]; char name[OV_INET_NAME]; int ping; } friends[OV_INET_FRIENDS];   // a host's PCs (lock)
static int nfriends;
static struct { char key[65]; char date[11]; char name[OV_INET_NAME]; } blocks[OV_INET_BLOCKED];   // inet-blocked.txt
static int nblocks = -1;   // -1: not read yet

int ov_inet_state(void) { return state; }
int ov_inet_peers(void) { return peers; }
const char *ov_inet_reason(void) { return reason; }

int ov_inet_active(void) {
    int s = state;
    return (s == OV_INET_HOST || s == OV_INET_JOINING || s == OV_INET_GUEST) && bridge_port && address;
}

uint32_t ov_inet_address(void) { return ov_inet_active() ? address : 0; }

int ov_inet_bridge(uint16_t *port, uint8_t token[16]) {
    plat_mutex_lock(&lock);
    int ok = bridge_port != 0;
    if (ok) *port = bridge_port, memcpy(token, bridge_token, 16);
    plat_mutex_unlock(&lock);
    return ok;
}

static void notice(UiTextId id, const char *arg, int secs) {
    char text[600];
    if (arg) snprintf(text, sizeof text, menu_text(id), arg);
    else snprintf(text, sizeof text, "%s", menu_text(id));
    menu_notice(text, secs);
}

static void failed(const char *why) {
    plat_mutex_lock(&lock);
    state = OV_INET_FAILED, peers = 0, bridge_port = 0, address = 0;
    is_public = browsing = nlist = nfriends = has_password = asking = 0, host_ping = -1;
    snprintf(reason, sizeof reason, "%s", why);
    plat_mutex_unlock(&lock);
    rt_log("inet: stopped: %s", why);
    notice(UI_NOTICE_INET_FAILED, why, 10);
}

static int parse_ip(const char *t, uint32_t *out) {
    unsigned a, b, c, d;
    char end;
    if (sscanf(t, "%u.%u.%u.%u%c", &a, &b, &c, &d, &end) != 4 || a > 255 || b > 255 || c > 255 || d > 255) return 0;
    uint8_t x[4] = {(uint8_t)a, (uint8_t)b, (uint8_t)c, (uint8_t)d};
    memcpy(out, x, 4);
    return 1;
}

// "a-reason-with-dashes" (the helper's words) as plain words
static void words(const char *in, char *out, size_t cap) {
    size_t i = 0;
    for (; in[i] && i + 1 < cap; i++) out[i] = in[i] == '-' ? ' ' : in[i];
    out[i] = 0;
}

// ---- a player's name (MKW_INET_NAME; internet/lan_lobby.cjs cleanName, the helper's rule, is the one others see):
// UTF-8 without control characters, ASCII punctuation but . _ ' -, symbols and emoji, spaces collapsed, at most
// OV_INET_NAME_CHARS characters. "" when nothing is left.
static int name_char(uint32_t c) {
    if (c < 0x80) return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '.' ||
                         c == '_' || c == '\'' || c == '-';
    return c >= 0xC0 && c != 0xD7 && c != 0xF7 && !(c >= 0x2000 && c <= 0x2BFF) && !(c >= 0xD800 && c <= 0xDFFF) &&
           !(c >= 0xFE00 && c <= 0xFE0F) && !(c >= 0xFFF0 && c <= 0xFFFF) && c < 0x1F000;
}
int ov_inet_clean_name(const char *in, char out[OV_INET_NAME]) {
    size_t n = 0;
    int chars = 0, space = 0;
    const uint8_t *s = (const uint8_t *)(in ? in : "");
    while (*s && chars < OV_INET_NAME_CHARS) {
        int len = *s < 0x80 ? 1 : (*s & 0xE0) == 0xC0 ? 2 : (*s & 0xF0) == 0xE0 ? 3 : (*s & 0xF8) == 0xF0 ? 4 : 0;
        uint32_t c = len == 1 ? *s : len == 2 ? *s & 0x1F : len == 3 ? *s & 0x0F : *s & 0x07;
        int ok = len > 0;
        for (int k = 1; ok && k < len; k++) ok = (s[k] & 0xC0) == 0x80, c = c << 6 | (s[k] & 0x3F);
        if (!ok) {   // not UTF-8: that byte goes
            s++;
            continue;
        }
        if ((len == 2 && c < 0x80) || (len == 3 && c < 0x800) || (len == 4 && (c < 0x10000 || c > 0x10FFFF))) ok = 0;
        if (ok && c == ' ') space = n > 0;
        else if (ok && name_char(c)) {
            if (space && chars + 1 < OV_INET_NAME_CHARS && n + 1 < OV_INET_NAME) out[n++] = ' ', chars++;
            space = 0;
            if (n + (size_t)len >= OV_INET_NAME) break;
            memcpy(out + n, s, (size_t)len), n += (size_t)len, chars++;
        }
        s += len;
    }
    out[n] = 0;
    return n > 0;
}
// A name the helper gives in hex ("-": none), cleaned again here
static void name_from_hex(const char *hex, char out[OV_INET_NAME]) {
    char raw[OV_INET_NAME * 2];
    size_t n = 0, len = hex ? strlen(hex) : 0;
    out[0] = 0;
    if (!len || len % 2 || len / 2 >= sizeof raw || strspn(hex, "0123456789abcdef") != len) return;
    for (size_t i = 0; i < len; i += 2) {
        unsigned v;
        sscanf(hex + i, "%2x", &v);
        raw[n++] = (char)v;
    }
    raw[n] = 0;
    ov_inet_clean_name(raw, out);
}
static void name_line(char *line, size_t cap) {   // "name <hex>" of MKW_INET_NAME ("name " alone: none)
    char name[OV_INET_NAME];
    ov_inet_clean_name(cfg_get("MKW_INET_NAME"), name);
    size_t n = (size_t)snprintf(line, cap, "name ");
    for (const uint8_t *c = (const uint8_t *)name; *c && n + 3 <= cap; c++) n += (size_t)snprintf(line + n, cap - n, "%02x", *c);
}
int ov_inet_set_name(const char *text, int said) {
    char name[OV_INET_NAME], line[OV_INET_NAME * 2 + 8];
    int any = ov_inet_clean_name(text, name);   // nothing left: no name
    const char *was = cfg_get("MKW_INET_NAME");
    if (strcmp(was ? was : "", name)) cfg_set("MKW_INET_NAME", name);
    if (said) rt_log("inet: player name %s (%d bytes)", any ? "set" : "removed", (int)strlen(name));   // not a line a key
    if (said && any) notice(UI_NOTICE_INET_NAME_SET, name, 8);
    name_line(line, sizeof line);
    if (state != OV_INET_OFF && state != OV_INET_FAILED) ov_inet_proc_send(line);   // a public host announces it again
    return any;
}
static int places_wanted(void) {
    int n = cfg_int("MKW_INET_PLACES");
    return n >= 2 && n <= 12 ? n : 12;
}
void ov_inet_places_changed(void) {
    char line[16];
    snprintf(line, sizeof line, "places %d", places_wanted());
    if (state == OV_INET_HOST) ov_inet_proc_send(line);
}

// ---- a host's friends
static void friend_up(const char *addr) {
    plat_mutex_lock(&lock);
    int i = 0;
    while (i < nfriends && strcmp(friends[i].addr, addr)) i++;
    if (i == nfriends && nfriends < OV_INET_FRIENDS)
        snprintf(friends[nfriends].addr, 16, "%s", addr), friends[nfriends].name[0] = 0, friends[nfriends].ping = -1,
            friends[nfriends++].key[0] = 0;
    plat_mutex_unlock(&lock);
}
static void friend_down(const char *addr) {
    plat_mutex_lock(&lock);
    for (int i = 0; i < nfriends; i++)
        if (!strcmp(friends[i].addr, addr)) {
            friends[i] = friends[--nfriends];
            break;
        }
    plat_mutex_unlock(&lock);
}
static int is_key(const char *k) { return strlen(k) == 64 && strspn(k, "0123456789abcdef") == 64; }
static void friend_key(const char *addr, const char *key) {
    if (!is_key(key)) return;
    plat_mutex_lock(&lock);
    for (int i = 0; i < nfriends; i++)
        if (!strcmp(friends[i].addr, addr)) memcpy(friends[i].key, key, 65);
    plat_mutex_unlock(&lock);
}
static void friend_name(const char *addr, const char *hex) {
    char name[OV_INET_NAME];
    name_from_hex(hex, name);
    plat_mutex_lock(&lock);
    for (int i = 0; i < nfriends; i++)
        if (!strcmp(friends[i].addr, addr)) memcpy(friends[i].name, name, sizeof name);
    plat_mutex_unlock(&lock);
}
int ov_inet_friend_count(void) { return nfriends; }
static void friend_ping(const char *addr, int ms) {
    plat_mutex_lock(&lock);
    for (int i = 0; i < nfriends; i++)
        if (!strcmp(friends[i].addr, addr)) friends[i].ping = ms;
    plat_mutex_unlock(&lock);
}
int ov_inet_friend(int i, char addr[16], char tag[5], char name[OV_INET_NAME], int *ping) {
    plat_mutex_lock(&lock);
    int ok = i >= 0 && i < nfriends;
    if (ok) memcpy(addr, friends[i].addr, 16), snprintf(tag, 5, "%.4s", friends[i].key), memcpy(name, friends[i].name, OV_INET_NAME);
    if (ok) *ping = friends[i].ping;
    plat_mutex_unlock(&lock);
    return ok;
}
int ov_inet_kick(const char *addr, int block) {
    char line[48];
    unsigned a, b, c, d;
    if (state != OV_INET_HOST || !addr || sscanf(addr, "%u.%u.%u.%u", &a, &b, &c, &d) != 4) return 0;
    snprintf(line, sizeof line, "%s %u.%u.%u.%u", block ? "block" : "kick", a & 255, b & 255, c & 255, d & 255);
    return ov_inet_proc_send(line) == 0;
}

// ---- the players blocked: inet/blocked.txt in the game folder, "<key> <YYYY-MM-DD>[ <name>]" a line, kept from one
// session to the next (a key is no secret: the player's own public key; the name, the one it had then)
// The Internet LAN's files: in inet/ of the game folder ({data} under RecompLauncher, which keeps that folder with the
// saves: tools/build/recomplauncher.json), not beside the program, which an update replaces
int ov_inet_file(const char *name, char *out, size_t cap) {
    const char *g = cfg_game_dir();
    char dir[1100];
    snprintf(dir, sizeof dir, "%s/inet", g && *g ? g : ".");
    plat_file_mkdir_p(dir);
    return snprintf(out, cap, "%s/%s", dir, name) < (int)cap;
}
static void blocks_path(char *out, size_t cap) { ov_inet_file("blocked.txt", out, cap); }
static void blocks_read(void) {   // under lock
    if (nblocks >= 0) return;
    nblocks = 0;
    char p[1200], line[128];
    blocks_path(p, sizeof p);
    FILE *f = fopen(p, "r");
    if (!f) return;
    while (nblocks < OV_INET_BLOCKED && fgets(line, sizeof line, f)) {
        char k[80] = "", d[16] = "";
        int at = 0;
        if (sscanf(line, "%79s %15s%n", k, d, &at) == 2 && is_key(k) && strlen(d) == 10) {
            line[strcspn(line, "\r\n")] = 0;
            memcpy(blocks[nblocks].key, k, 65), memcpy(blocks[nblocks].date, d, 11);
            ov_inet_clean_name(line + at, blocks[nblocks++].name);
        }
    }
    fclose(f);
}
static void blocks_write(void) {   // under lock
    static char text[OV_INET_BLOCKED * (80 + OV_INET_NAME)];
    size_t n = 0;
    for (int i = 0; i < nblocks; i++)
        n += (size_t)snprintf(text + n, sizeof text - n, "%s %s%s%s\n", blocks[i].key, blocks[i].date, blocks[i].name[0] ? " " : "",
                              blocks[i].name);
    char p[1200];
    blocks_path(p, sizeof p);
    if (!plat_file_write_atomic(p, text, n)) rt_log("inet: the blocked players could not be saved");
}
static void block_add(const char *key, const char *addr) {
    if (!is_key(key)) return;
    plat_mutex_lock(&lock);
    blocks_read();
    char name[OV_INET_NAME] = "";   // the friend's name as it leaves
    for (int f = 0; f < nfriends; f++)
        if (!strcmp(friends[f].addr, addr)) memcpy(name, friends[f].name, sizeof name);
    int i = 0;
    while (i < nblocks && strcmp(blocks[i].key, key)) i++;
    if (i == nblocks && nblocks < OV_INET_BLOCKED) {
        time_t t = time(NULL);
        struct tm tm = *localtime(&t);
        memcpy(blocks[nblocks].key, key, 65), memcpy(blocks[nblocks].name, name, sizeof name);
        snprintf(blocks[nblocks++].date, 11, "%04d-%02d-%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
        blocks_write();
    }
    plat_mutex_unlock(&lock);
}
int ov_inet_blocked_count(void) {
    plat_mutex_lock(&lock);
    blocks_read();
    int n = nblocks;
    plat_mutex_unlock(&lock);
    return n;
}
int ov_inet_blocked(int i, char tag[5], char date[11], char name[OV_INET_NAME]) {
    plat_mutex_lock(&lock);
    blocks_read();
    int ok = i >= 0 && i < nblocks;
    if (ok) snprintf(tag, 5, "%.4s", blocks[i].key), memcpy(date, blocks[i].date, 11), memcpy(name, blocks[i].name, OV_INET_NAME);
    plat_mutex_unlock(&lock);
    return ok;
}
int ov_inet_unblock(int i) {
    char key[65], tag[5], line[80];
    plat_mutex_lock(&lock);
    blocks_read();
    int ok = i >= 0 && i < nblocks;
    if (ok) {
        memcpy(key, blocks[i].key, 65);
        for (; i + 1 < nblocks; i++) blocks[i] = blocks[i + 1];
        nblocks--;
        blocks_write();
    }
    plat_mutex_unlock(&lock);
    if (!ok) return 0;
    snprintf(tag, sizeof tag, "%.4s", key);
    rt_log("inet: player %s unblocked", tag);
    notice(UI_NOTICE_INET_UNBLOCKED, tag, 8);
    snprintf(line, sizeof line, "unblock %s", key);
    if (state == OV_INET_HOST) ov_inet_proc_send(line);
    return 1;
}

int ov_inet_new_identity(void) {
    if (state != OV_INET_OFF && state != OV_INET_FAILED) return 0;   // a session's helper has the old one
    if (!ov_inet_identity_forget()) return 0;
    notice(UI_NOTICE_INET_FORGOTTEN, NULL, 8);
    return 1;
}

// ---- the public games' list
static void list_set(const char *id, int friends, int places, const char *hex, int locked) {
    if (strlen(id) != 16 || strspn(id, "0123456789abcdef") != 16 || friends < 0 || friends > 11) return;
    char name[OV_INET_NAME];
    name_from_hex(hex, name);
    plat_mutex_lock(&lock);
    int i = 0;
    while (i < nlist && strcmp(list[i].id, id)) i++;
    if (i == nlist && nlist < OV_INET_LIST) memcpy(list[nlist++].id, id, 17);
    if (i < nlist)
        list[i].pcs = friends + 1, list[i].places = places >= 2 && places <= 12 ? places : 12, list[i].locked = locked == 1,
        memcpy(list[i].name, name, sizeof name);
    plat_mutex_unlock(&lock);
}
static void list_drop(const char *id) {
    plat_mutex_lock(&lock);
    for (int i = 0; i < nlist; i++)
        if (!strcmp(list[i].id, id)) {
            list[i] = list[--nlist];
            break;
        }
    plat_mutex_unlock(&lock);
}
int ov_inet_is_public(void) { return is_public; }
int ov_inet_browsing(void) { return browsing; }
int ov_inet_public_count(void) { return nlist; }
int ov_inet_public_game(int i, char id[17], int *pcs, int *places, char name[OV_INET_NAME], int *locked) {
    plat_mutex_lock(&lock);
    int ok = i >= 0 && i < nlist;
    if (ok) memcpy(id, list[i].id, 17), *pcs = list[i].pcs, *places = list[i].places, memcpy(name, list[i].name, OV_INET_NAME);
    if (ok) *locked = list[i].locked;
    plat_mutex_unlock(&lock);
    return ok;
}

void ov_inet_line(const char *line) {
    if (strncmp(line, "MKI ", 4)) return;
    const char *p = line + 4, *sp = strchr(p, ' ');
    char what[24] = "";
    size_t wn = sp ? (size_t)(sp - p) : strlen(p);
    if (wn >= sizeof what) return;
    memcpy(what, p, wn);
    const char *rest = sp ? sp + 1 : "";
    char arg[64] = "";
    sscanf(rest, "%63s", arg);
    if (!strcmp(what, "ready")) {
        unsigned port = 0;
        char tok[40] = "", ip[24] = "";
        uint8_t t[16];
        uint32_t a = 0;
        int ok = sscanf(rest, "%u %39s %23s", &port, tok, ip) == 3 && port && port < 65536 && strlen(tok) == 32 &&
                 parse_ip(ip, &a);
        for (int i = 0; ok && i < 16; i++) {
            unsigned v = 0;
            ok = sscanf(tok + 2 * i, "%2x", &v) == 1;
            t[i] = (uint8_t)v;
        }
        if (!ok) {
            failed("the helper's answer could not be read");
            return;
        }
        plat_mutex_lock(&lock);
        uint16_t pn = (uint16_t)port;
        bridge_port = (uint16_t)((pn >> 8) | (pn << 8)), memcpy(bridge_token, t, 16), address = a;
        if (state == OV_INET_STARTING) state = host_role ? OV_INET_HOST : OV_INET_JOINING;
        browsing = asking = 0;   // a public game picked: the session is that game's now
        plat_mutex_unlock(&lock);
        rt_log("inet: %s, this PC is %s on the Internet LAN", host_role ? "hosting" : "joining", ip);   // no port, no token
    } else if (!strcmp(what, "invitation")) {
        const char *code = strchr(rest, ' ');
        if (!code || !code[1]) return;
        plat_clipboard_set(code + 1);
        rt_log("inet: invitation for %s copied (the code is not logged)", arg);
        notice(UI_NOTICE_INET_INVITE, arg, 20);
    } else if (!strcmp(what, "response")) {
        if (!*arg) return;
        plat_clipboard_set(rest);
        rt_log("inet: response copied (the code is not logged)");
        notice(UI_NOTICE_INET_RESPONSE, NULL, 20);
    } else if (!strcmp(what, "answered")) {
        rt_log("inet: the response for %s taken, connecting", arg);
        notice(UI_NOTICE_INET_ANSWERED, arg, 10);
    } else if (!strcmp(what, "peer-up")) {
        plat_mutex_lock(&lock);
        peers++;
        if (state == OV_INET_JOINING) state = OV_INET_GUEST;
        plat_mutex_unlock(&lock);
        if (host_role) friend_up(arg);
        rt_log("inet: %s connected (%d)", arg, peers);
        notice(UI_NOTICE_INET_UP, arg, 8);
    } else if (!strcmp(what, "peer-down")) {
        plat_mutex_lock(&lock);
        if (peers > 0) peers--;
        if (state == OV_INET_GUEST) state = OV_INET_JOINING;
        plat_mutex_unlock(&lock);
        if (host_role) friend_down(arg);
        rt_log("inet: %s disconnected (%d left)", arg, peers);
        notice(UI_NOTICE_INET_DOWN, arg, 8);
    } else if (!strcmp(what, "bad-code")) {
        char w[64];
        words(arg, w, sizeof w);
        rt_log("inet: a code refused: %s", w);
        notice(UI_NOTICE_INET_BAD, w, 10);
    } else if (!strcmp(what, "peer-id")) {
        char key[80] = "";
        if (sscanf(rest, "%*15s %79s", key) == 1) friend_key(arg, key);
        rt_log("inet: %s is player %.4s of the public list", arg, key);   // its tag only
    } else if (!strcmp(what, "ping")) {   // every 2 s: not logged
        int ms = -1;
        if (sscanf(rest, "%*15s %d", &ms) != 1 || ms < 0 || ms >= 60000) return;
        if (host_role) friend_ping(arg, ms);
        else host_ping = ms;   // a friend: its round trip to the host
    } else if (!strcmp(what, "password")) {
        has_password = !strcmp(arg, "on");
        rt_log("inet: the public game %s a password", has_password ? "asks" : "no longer asks");
        notice(has_password ? UI_NOTICE_INET_PASSWORD_ON : UI_NOTICE_INET_PASSWORD_OFF, NULL, 8);
    } else if (!strcmp(what, "peer-name")) {
        char hex[OV_INET_NAME * 2 + 2] = "";
        if (sscanf(rest, "%*15s %129s", hex) == 1) friend_name(arg, hex);
        rt_log("inet: %s gave its player name", arg);   // not the name: the log goes to diagnostics
    } else if (!strcmp(what, "kicked")) {
        rt_log("inet: %s kicked", arg);
        notice(UI_NOTICE_INET_KICKED, arg, 8);
    } else if (!strcmp(what, "blocked")) {
        char key[80] = "";
        if (sscanf(rest, "%*15s %79s", key) == 1) block_add(key, arg);
        rt_log("inet: %s blocked (player %.4s)", arg, key);
        notice(UI_NOTICE_INET_BLOCKED, arg, 10);
    } else if (!strcmp(what, "kicked-out")) {
        rt_log("inet: the host removed this PC from its game");
        notice(UI_NOTICE_INET_KICKED_OUT, NULL, 10);
    } else if (!strcmp(what, "public")) {
        is_public = !strcmp(arg, "on");
        rt_log("inet: the game is %s", is_public ? "public" : "no longer public");
        notice(is_public ? UI_NOTICE_INET_PUBLIC_ON : UI_NOTICE_INET_PUBLIC_OFF, NULL, 8);
    } else if (!strcmp(what, "public-asked")) {
        rt_log("inet: a player of the public list asked: %s", arg);
        notice(UI_NOTICE_INET_PUBLIC_ASKED, arg, 10);
    } else if (!strcmp(what, "lobby")) {
        int friends = -1, places = 12, locked = 0;
        char hex[OV_INET_NAME * 2 + 2] = "-";
        if (sscanf(rest, "%*16s %d %d %129s %d", &friends, &places, hex, &locked) >= 1) list_set(arg, friends, places, hex, locked);
    } else if (!strcmp(what, "lobby-gone")) {
        list_drop(arg);
    } else if (!strcmp(what, "lobby-asked")) {
        asking = 1;
        char shown[5];
        snprintf(shown, sizeof shown, "%.4s", arg);
        rt_log("inet: asked public game %s", shown);
        notice(UI_NOTICE_INET_LOBBY_ASKED, shown, 10);
    } else if (!strcmp(what, "lobby-error")) {
        asking = 0;
        char w[64];
        words(arg, w, sizeof w);
        rt_log("inet: public games: %s", w);
        // the helper's reasons a player meets, in its language; any other in English (lan_peer.cjs pick)
        static const struct { const char *why; UiTextId id; } known[] = {
            {"already-asked", UI_NOTICE_INET_LOBBY_WAIT},           {"no-answer-from-that-game", UI_NOTICE_INET_LOBBY_NO_ANSWER},
            {"that-game-is-full", UI_NOTICE_INET_LOBBY_FULL},       {"that-host-refused-you", UI_NOTICE_INET_LOBBY_REFUSED},
            {"that-game-is-gone", UI_NOTICE_INET_LOBBY_GONE},       {"wrong-password", UI_NOTICE_INET_LOBBY_PASSWORD},
        };
        size_t k = 0;
        while (k < sizeof known / sizeof known[0] && strcmp(arg, known[k].why)) k++;
        if (k < sizeof known / sizeof known[0]) notice(known[k].id, NULL, 10);
        else notice(UI_NOTICE_INET_LOBBY_ERROR, w, 10);
    } else if (!strcmp(what, "no-direct")) {
        rt_log("inet: no direct connection with %s", arg);
        notice(UI_NOTICE_INET_NO_DIRECT, arg, 15);
    } else if (!strcmp(what, "error")) {
        char w[64];
        words(arg, w, sizeof w);
        if (!strcmp(arg, "full")) {
            rt_log("inet: no address left for another friend");
            notice(UI_NOTICE_INET_FULL, NULL, 8);
        } else if (!strcmp(arg, "no-place")) {
            char n[8];
            snprintf(n, sizeof n, "%d", places_wanted());
            rt_log("inet: no place left (%s PCs)", n);
            notice(UI_NOTICE_INET_NO_PLACE, n, 10);
        } else if (state == OV_INET_STARTING) failed(w);
        else rt_log("inet: the helper: %s", w), notice(UI_NOTICE_INET_FAILED, w, 10);
    }
}

void ov_inet_ended(void) {
    if (state != OV_INET_OFF && state != OV_INET_FAILED) failed("the Internet LAN helper ended");
}

// The helper's first line: which game this PC runs, "game <MKW Together>/<game version>/<enabled mods' hash>". Each
// code carries it and the other side refuses one of another game (internet/lan_peer.cjs otherGame): two versions' or
// two sets of mods' LAN races do not match. The mods as MKW_MODS lists them (the Mods page's, in load order), hashed
// (FNV-1a): their names stay on this PC.
static void game_line(char *out, size_t cap) {
    const char *mods = cfg_get("MKW_MODS");
    uint32_t h = 2166136261u;
    for (const char *c = mods ? mods : ""; *c; c++) h = (h ^ (uint8_t)*c) * 16777619u;
    char port[41];
    size_t n = 0;
    for (const char *c = rt_port_version; *c && n + 1 < sizeof port; c++)   // the helper's GAME_ID characters only
        port[n++] = (*c >= 'A' && *c <= 'Z') || (*c >= 'a' && *c <= 'z') || (*c >= '0' && *c <= '9') ||
                            *c == '.' || *c == '_' || *c == '+' || *c == '-' ? *c : '_';
    port[n] = 0;
    snprintf(out, cap, "game %s/%s/%08x", n ? port : "unknown", rt_version()->display, h);
}

static int start(int host) {
    if (!ov_lan()) {
        notice(UI_MENU_INET_NEED_LAN, NULL, 8);
        return 0;
    }
    plat_mutex_lock(&lock);
    int busy = state != OV_INET_OFF && state != OV_INET_FAILED;
    if (!busy) state = OV_INET_STARTING, host_role = host, peers = 0, bridge_port = 0, address = 0, reason[0] = 0;
    plat_mutex_unlock(&lock);
    if (busy) return 0;
    char why[160] = "";
    if (ov_inet_proc_start(host ? "host" : "guest", why, sizeof why) < 0) {
        failed(why);
        return 0;
    }
    char game[96];
    game_line(game, sizeof game);
    if (ov_inet_proc_send(game) < 0) {
        failed("the helper did not take its first line");
        return 0;
    }
    rt_log("inet: %s", game);
    uint8_t id[32];   // this player's own key: the same in each session, so a host can block it (lan_peer.cjs)
    if (ov_inet_identity(id)) {
        char line[80] = "identity ";
        for (int i = 0; i < 32; i++) snprintf(line + 9 + 2 * i, 3, "%02x", id[i]);
        ov_inet_proc_send(line);
        memset(id, 0, sizeof id), memset(line, 0, sizeof line);
    }
    char said[OV_INET_NAME * 2 + 8];   // this player's name, and a host's places (mkw.ini; the menu's rows)
    name_line(said, sizeof said);
    ov_inet_proc_send(said);
    if (host) snprintf(said, sizeof said, "places %d", places_wanted()), ov_inet_proc_send(said);
    if (host) {   // the players blocked before, refused from the start
        static char keys[OV_INET_BLOCKED][65];   // copied under the lock: unblock may change the list meanwhile
        char line[80];
        plat_mutex_lock(&lock);
        blocks_read();
        int n = nblocks;
        for (int i = 0; i < n; i++) memcpy(keys[i], blocks[i].key, 65);
        plat_mutex_unlock(&lock);
        for (int i = 0; i < n; i++) {
            snprintf(line, sizeof line, "blocked %s", keys[i]);
            ov_inet_proc_send(line);
        }
    }
    return 1;
}

int ov_inet_host(void) { return start(1); }

int ov_inet_public(int on) {
    if (state != OV_INET_HOST) return 0;
    return ov_inet_proc_send(on ? "public on" : "public off") == 0;
}

int ov_inet_browse(void) {
    if (browsing) return 1;
    if (!(state == OV_INET_OFF || state == OV_INET_FAILED) || !start(0)) return 0;
    plat_mutex_lock(&lock);
    browsing = 1, nlist = 0;
    plat_mutex_unlock(&lock);
    return ov_inet_proc_send("browse") == 0;
}

// A password as the host or a player copied it: whitespace around it dropped, no control character, at most
// OV_INET_PASSWORD characters; into "<what> <hex>" (0 when there is none to take)
static int password_line(const char *what, const char *text, char *line, size_t cap) {
    if (!text) return 0;
    while (*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n') text++;
    size_t len = strlen(text);
    while (len && (text[len - 1] == ' ' || text[len - 1] == '\t' || text[len - 1] == '\r' || text[len - 1] == '\n')) len--;
    int chars = 0;
    for (size_t k = 0; k < len; k++) {
        uint8_t c = (uint8_t)text[k];
        if (c < 0x20 || c == 0x7f) return 0;
        chars += (c & 0xC0) != 0x80;
    }
    if (!len || chars > OV_INET_PASSWORD || len * 2 + strlen(what) + 2 > cap) return 0;
    size_t n = (size_t)snprintf(line, cap, "%s ", what);
    for (size_t k = 0; k < len; k++) n += (size_t)snprintf(line + n, cap - n, "%02x", (uint8_t)text[k]);
    return 1;
}
int ov_inet_has_password(void) { return has_password; }
int ov_inet_asking(void) { return asking; }
int ov_inet_host_ping(void) { return state == OV_INET_GUEST ? host_ping : -1; }
int ov_inet_set_password(const char *text, int asked) {
    char line[OV_INET_PASSWORD * 8 + 16];
    if (state != OV_INET_HOST) return 0;
    if (!password_line("password", text, line, sizeof line)) {   // nothing typed: none, or (asked) a notice that one is needed
        if (has_password || !asked) return ov_inet_proc_send("password") == 0;
        notice(UI_NOTICE_INET_PASSWORD_BAD, NULL, 10);
        return 0;
    }
    int ok = ov_inet_proc_send(line) == 0;
    memset(line, 0, sizeof line);
    return ok;
}

int ov_inet_pick(int i, const char *password) {
    char id[17], line[OV_INET_PASSWORD * 8 + 48], pass[OV_INET_PASSWORD * 8 + 16] = "";
    char name[OV_INET_NAME];
    int pcs, places, locked = 0;
    if (!browsing || state != OV_INET_STARTING || !ov_inet_public_game(i, id, &pcs, &places, name, &locked)) return 0;
    if (locked && !password_line("", password, pass, sizeof pass)) {   // pass: " <hex>"
        notice(UI_NOTICE_INET_PICK_PASS, NULL, 10);
        return 0;
    }
    snprintf(line, sizeof line, "pick %s%s", id, locked ? pass : "");
    int ok = ov_inet_proc_send(line) == 0;
    memset(line, 0, sizeof line), memset(pass, 0, sizeof pass);
    return ok;
}

int ov_inet_invite(void) {
    if (state != OV_INET_HOST) return 0;
    return ov_inet_proc_send("invite") == 0;
}

// A code from the clipboard: letters, digits, '-' and '_' only (base64url), whitespace around it dropped.
static int code_line(const char *what, const char *code, char *line, size_t cap) {
    if (!code) return 0;
    while (*code == ' ' || *code == '\t' || *code == '\r' || *code == '\n') code++;
    size_t n = 0;
    while (code[n] && code[n] != ' ' && code[n] != '\r' && code[n] != '\n' && code[n] != '\t') {
        char ch = code[n];
        if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-' || ch == '_'))
            return 0;
        n++;
    }
    if (n < 40 || strlen(what) + 1 + n + 1 > cap) return 0;
    snprintf(line, cap, "%s %.*s", what, (int)n, code);
    return 1;
}

int ov_inet_answer(const char *code) {
    static char line[40000];
    if (state != OV_INET_HOST) return 0;
    if (!code_line("answer", code, line, sizeof line)) {
        notice(UI_NOTICE_INET_NO_CODE, NULL, 8);
        return 0;
    }
    return ov_inet_proc_send(line) == 0;
}

int ov_inet_join(const char *code) {
    static char line[40000];
    if (!code_line("join", code, line, sizeof line)) {
        notice(UI_NOTICE_INET_NO_CODE, NULL, 8);
        return 0;
    }
    if ((state == OV_INET_OFF || state == OV_INET_FAILED) && !start(0)) return 0;
    if (state != OV_INET_STARTING && state != OV_INET_JOINING) return 0;
    return ov_inet_proc_send(line) == 0;
}

void ov_inet_stop(void) {
    if (state == OV_INET_OFF) return;
    ov_inet_proc_stop();
    plat_mutex_lock(&lock);
    state = OV_INET_OFF, peers = 0, bridge_port = 0, address = 0, reason[0] = 0;
    is_public = browsing = nlist = nfriends = has_password = asking = 0, host_ping = -1;
    plat_mutex_unlock(&lock);
    rt_log("inet: stopped");
}
