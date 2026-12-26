"""runtime/sdk/ov/ov_inet.c and ov_inet.h, cut from the real source against stubs: the helper's lines read (ready
gives the bridge and this PC's address, the codes go to the clipboard and never to the log, friends counted up and
down), the helper's first line says which game this PC runs (MKW Together's version, the game's, the mods' hash: the
codes carry it, internet/lan_peer.cjs refuses another game's), a player's public games listed from the helper's lines
(updated, gone, damaged ones left out, with their places, host's name and password mark) and picked (a locked one
with the password typed; the Join rows wait for an answer) (a pick that did not go says why in the player's language),
this player's own key sent at the start and never logged, its name cleaned and sent, a host's places sent, its password set and removed, its friends' round trips, a host's
friends kicked and blocked (inet/blocked.txt read at the start, written, a player unblocked), a damaged ready line
stops the session, a code from the clipboard is checked before it goes to the helper, and
ov_inet_frame writes the same 29 bytes as internet/lan_route.cjs's local().

Why: the game's sockets go through the helper on loopback; one byte off in the frame and no datagram reaches the
other PCs, and a code in the log would let anyone who reads it join the session.
Usage: uv run pytest tests/runtime/sdk/ov/test_ov_inet.py
"""

from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

import srccut

ROOT = Path(__file__).resolve().parents[4]
SOURCE = ROOT / "runtime/sdk/ov/ov_inet.c"

HARNESS = r"""
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32   // the Windows CI's C runtime: _mkdir, no mode
#include <direct.h>
#define MAKE_DIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MAKE_DIR(p) mkdir(p, 0755)
#endif
#include "ov_inet.h"
typedef struct { int x; } PlatMutex;
#define PLAT_MUTEX_INIT {0}
static void plat_mutex_lock(PlatMutex *m) { (void)m; }
static void plat_mutex_unlock(PlatMutex *m) { (void)m; }
typedef int UiTextId;
enum { UI_NOTICE_INET_FAILED, UI_NOTICE_INET_INVITE, UI_NOTICE_INET_RESPONSE, UI_NOTICE_INET_ANSWERED, UI_NOTICE_INET_UP,
       UI_NOTICE_INET_DOWN, UI_NOTICE_INET_BAD, UI_NOTICE_INET_NO_DIRECT, UI_NOTICE_INET_FULL, UI_NOTICE_INET_NO_CODE,
       UI_MENU_INET_NEED_LAN, UI_NOTICE_INET_PUBLIC_ON, UI_NOTICE_INET_PUBLIC_OFF, UI_NOTICE_INET_PUBLIC_ASKED,
       UI_NOTICE_INET_LOBBY_ASKED, UI_NOTICE_INET_LOBBY_ERROR, UI_NOTICE_INET_KICKED, UI_NOTICE_INET_BLOCKED,
       UI_NOTICE_INET_UNBLOCKED, UI_NOTICE_INET_KICKED_OUT, UI_NOTICE_INET_FORGOTTEN, UI_NOTICE_INET_LOBBY_WAIT,
       UI_NOTICE_INET_LOBBY_NO_ANSWER, UI_NOTICE_INET_LOBBY_FULL, UI_NOTICE_INET_LOBBY_REFUSED, UI_NOTICE_INET_LOBBY_GONE,
       UI_NOTICE_INET_NAME_SET, UI_NOTICE_INET_NAME_BAD, UI_NOTICE_INET_NO_PLACE, UI_NOTICE_INET_PASSWORD_ON,
       UI_NOTICE_INET_PASSWORD_OFF, UI_NOTICE_INET_PASSWORD_BAD, UI_NOTICE_INET_PICK_PASS, UI_NOTICE_INET_LOBBY_PASSWORD };
static const char *menu_text(UiTextId id) { static char t[16]; snprintf(t, sizeof t, "N%d:%%s", (int)id); return t; }
static void menu_notice(const char *text, int secs) { (void)secs; printf("notice %s\n", text); }
static int plat_clipboard_set(const char *t) { printf("clip %s\n", t); return 1; }
static void rt_log(const char *fmt, ...) {
    char b[600];
    __builtin_va_list ap;
    __builtin_va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    __builtin_va_end(ap);
    printf("log %s\n", b);
}
static int ov_lan(void) { return 1; }
typedef struct { const char *display; } RtVersion;
static const RtVersion *rt_version(void) { static const RtVersion v = {"1.9.0"}; return &v; }
static const char rt_port_version[] = "v0.15-2 (test)";
static const char *mods = "Rainbow,Karts";
static char inet_name[100] = "", inet_places[8] = "4";
static const char *cfg_get(const char *k) {
    return !strcmp(k, "MKW_MODS") ? mods : !strcmp(k, "MKW_INET_NAME") ? inet_name : NULL;
}
static void cfg_set(const char *k, const char *v) {
    if (!strcmp(k, "MKW_INET_NAME")) snprintf(inet_name, sizeof inet_name, "%s", v);
    printf("cfg %s\n", k);
}
static int cfg_int(const char *k) { return !strcmp(k, "MKW_INET_PLACES") ? atoi(inet_places) : 0; }
static const char *game_dir;
static const char *cfg_game_dir(void) { return game_dir; }
static void plat_file_mkdir_p(const char *path) { MAKE_DIR(path); }
static int plat_file_write_atomic(const char *path, const void *data, size_t n) {
    FILE *f = fopen(path, "wb");
    int ok = f && fwrite(data, 1, n, f) == n;
    if (f) fclose(f);
    return ok;
}
int ov_inet_identity(uint8_t key[32]) { memset(key, 0x5a, 32); return 1; }
int ov_inet_identity_forget(void) { printf("forget\n"); return 1; }
static int sent;
int ov_inet_proc_start(const char *role, char *why, size_t cap) { (void)why, (void)cap; printf("start %s\n", role); return 0; }
int ov_inet_proc_send(const char *line) {
    if (!strncmp(line, "game ", 5) || !strncmp(line, "kick ", 5) || !strncmp(line, "block ", 6) ||
        !strncmp(line, "blocked ", 8) || !strncmp(line, "unblock ", 8) || !strncmp(line, "name", 4) ||
        !strncmp(line, "places ", 7) || !strncmp(line, "pick ", 5) || !strncmp(line, "password", 8))
        printf("send %s\n", line);   // no code in them (a key blocked is a public key)
    else if (!strncmp(line, "identity ", 9)) printf("send identity %zu %d\n", strlen(line), !strcmp(line + 9 + 60, "5a5a"));
    else printf("send %.24s %zu\n", line, strlen(line));
    sent++;
    return 0;
}
void ov_inet_proc_stop(void) { printf("stop\n"); }

#include "pieces.inc"

static void show_file(void) {
    char p[600], l[200];
    snprintf(p, sizeof p, "%s/inet/blocked.txt", game_dir);
    FILE *f = fopen(p, "r");
    printf("file");
    while (f && fgets(l, sizeof l, f)) l[strcspn(l, "\r\n")] = 0, printf(" [%s]", l);
    if (f) fclose(f);
    printf("\n");
}

int main(int argc, char **argv) {
    game_dir = argc > 1 ? argv[1] : ".";
    char code[200];
    memset(code, 'A', 120), code[120] = 0;
    ov_inet_host();
    printf("active %d\n", ov_inet_active());
    ov_inet_line("MKI ready 40000 00112233445566778899aabbccddeeff 10.77.0.1");
    uint16_t port; uint8_t tok[16];
    ov_inet_bridge(&port, tok);
    uint32_t a = ov_inet_address();
    printf("state %d active %d port %u tok %02x%02x addr %u.%u.%u.%u\n", ov_inet_state(), ov_inet_active(),
           (unsigned)((port >> 8) | (port << 8)) & 0xffff, tok[0], tok[15], a & 255, a >> 8 & 255, a >> 16 & 255, a >> 24);
    char line[300];
    snprintf(line, sizeof line, "MKI invitation 10.77.0.2 %s", code);
    ov_inet_line(line);
    ov_inet_line("MKI peer-up 10.77.0.2");
    ov_inet_line("MKI peer-up 10.77.0.3");
    ov_inet_line("MKI peer-down 10.77.0.3");
    printf("peers %d\n", ov_inet_peers());
    ov_inet_line("MKI bad-code not-for-an-open-invitation");
    ov_inet_answer("  not a code!  ");
    ov_inet_answer(code);
    ov_inet_line("MKI error full");
    ov_inet_stop();
    // a player's public games: the list from the helper's lines, a game gone, a damaged line, and a pick
    ov_inet_browse();
    ov_inet_line("MKI lobby 0123456789abcdef 2");
    ov_inet_line("MKI lobby fedcba9876543210 0");
    ov_inet_line("MKI lobby fedcba9876543210 1 4 426f62");   // "Bob", 4 places
    ov_inet_line("MKI lobby 1111111111111111 0 99 0a3c3e 1");   // places out of bounds, no name left, a password
    ov_inet_line("MKI lobby NOTHEX0123456789 1");
    ov_inet_line("MKI lobby 0011223344556677 99");
    ov_inet_line("MKI lobby-gone 0123456789abcdef");
    char gid[17], gname[OV_INET_NAME];
    int pcs = 0, gplaces = 0, glocked = 0;
    printf("browsing %d games %d", ov_inet_browsing(), ov_inet_public_count());
    for (int i = 0; ov_inet_public_game(i, gid, &pcs, &gplaces, gname, &glocked); i++)
        printf(" %s:%d/%d:[%s]%s", gid, pcs, gplaces, gname, glocked ? ":locked" : "");
    printf("\n");
    int nopass = ov_inet_pick(0, NULL);   // a locked game: its password copied first
    printf("pick without %d\n", nopass);
    ov_inet_pick(0, "  s\xc3\xa9same \r\n");
    int idle_ask = ov_inet_asking();
    ov_inet_line("MKI lobby-asked 1111111111111111");
    int waiting = ov_inet_asking();
    ov_inet_line("MKI lobby-error wrong-password");
    printf("asking %d %d %d\n", idle_ask, waiting, ov_inet_asking());   // the Join rows wait for the answer
    // the reasons a pick did not go: each its own text, any other the helper's words
    ov_inet_line("MKI lobby-error that-host-refused-you");
    ov_inet_line("MKI lobby-error no-answer-from-that-game");
    ov_inet_line("MKI lobby-error some-new-reason");
    ov_inet_stop();
    // this player's name cleaned (and refused with nothing left); a host's places, told at the start and on a change
    char cleaned[OV_INET_NAME];
    int c1 = ov_inet_clean_name("  Zo\xc3\xa9 <b>\x01  \xf0\x9f\x98\x80 x ", cleaned);
    printf("clean %d [%s]", c1, cleaned);
    int c2 = ov_inet_clean_name("\xc3", cleaned);
    printf(" %d [%s]", c2, cleaned);
    ov_inet_clean_name("abcdefghijklmnopqrstuvwxyz", cleaned);
    printf(" %d", (int)strlen(cleaned));
    printf("\n");
    int bad = ov_inet_set_name("<>!", 1);   // one call a statement: printf's arguments have no order
    printf("name after bad [%s]\n", inet_name);
    int good = ov_inet_set_name(" Ana  Mar\xc3\xad" "a ", 0);
    int said = ov_inet_set_name(" Ana  Mar\xc3\xad" "a ", 1);   // Enter: said, not set again
    printf("said %d\n", said);
    printf("set %d %d [%s]\n", bad, good, inet_name);
    // a host's friends kicked and blocked: the blocked list read at the start, its file written, a player unblocked
    ov_inet_host();
    ov_inet_line("MKI ready 40000 00112233445566778899aabbccddeeff 10.77.0.1");
    snprintf(inet_places, sizeof inet_places, "8");
    ov_inet_places_changed();
    ov_inet_line("MKI peer-up 10.77.0.2");
    ov_inet_line("MKI peer-id 10.77.0.2 " "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb");
    ov_inet_line("MKI peer-name 10.77.0.2 4cc3a961");   // "Léa"
    ov_inet_line("MKI ping 10.77.0.2 37");
    // the public game's password: none in the clipboard refused, one set, then removed
    int w0 = ov_inet_set_password("  ", 1);
    int w1 = ov_inet_set_password(" pw1 ", 0);
    ov_inet_line("MKI password on");
    int on = ov_inet_has_password();
    int w2 = ov_inet_set_password(NULL, 0);
    ov_inet_line("MKI password off");
    printf("password %d %d %d %d %d\n", w0, w1, on, w2, ov_inet_has_password());
    ov_inet_line("MKI peer-up 10.77.0.3");
    ov_inet_line("MKI peer-id 10.77.0.3 nothex");
    ov_inet_line("MKI error no-place");
    char fa[16], ft[5], fn[OV_INET_NAME];
    int fp = 0;
    printf("friends %d", ov_inet_friend_count());
    for (int i = 0; ov_inet_friend(i, fa, ft, fn, &fp); i++) printf(" %s:%s:[%s]:%d", fa, ft, fn, fp);
    printf("\n");
    int k1 = ov_inet_kick("10.77.0.3", 0), k2 = ov_inet_kick("nobody", 0), k3 = ov_inet_kick("10.77.0.2", 1);
    printf("kick %d %d %d\n", k1, k2, k3);
    ov_inet_line("MKI kicked 10.77.0.3");
    ov_inet_line("MKI peer-down 10.77.0.3");
    ov_inet_line("MKI blocked 10.77.0.2 " "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb");
    ov_inet_line("MKI peer-down 10.77.0.2");
    printf("friends after %d\n", ov_inet_friend_count());
    show_file();
    char bt[5], bd[11], bn[OV_INET_NAME];
    printf("blocked %d", ov_inet_blocked_count());
    for (int i = 0; ov_inet_blocked(i, bt, bd, bn); i++) printf(" %s:%d:[%s]", bt, (int)strlen(bd), bn);
    printf("\n");
    printf("unblock %d %d\n", ov_inet_unblock(0), ov_inet_unblock(7));
    show_file();
    printf("new key while hosting %d\n", ov_inet_new_identity());
    ov_inet_stop();
    printf("new key %d\n", ov_inet_new_identity());
    ov_inet_line("MKI kicked-out");
    ov_inet_join(code);
    ov_inet_line("MKI ready 40001 zz 10.77.0.5");
    printf("state %d\n", ov_inet_state());
    uint8_t f[OV_INET_HEADER], t2[16];
    for (int i = 0; i < 16; i++) t2[i] = (uint8_t)i;
    uint16_t lp = (uint16_t)((49152 >> 8) | (49152 << 8)), rp = (uint16_t)((35000 >> 8) | (35000 << 8));
    uint32_t rip;
    uint8_t ripb[4] = {10, 77, 0, 3};
    memcpy(&rip, ripb, 4);
    ov_inet_frame(f, t2, OV_INET_DATA, lp, rip, rp);
    printf("frame ");
    for (int i = 0; i < OV_INET_HEADER; i++) printf("%02x", f[i]);
    uint32_t r2; uint16_t p2;
    printf("\nunframe %d %d\n", ov_inet_unframe(f, sizeof f, t2, lp, &r2, &p2) && r2 == rip && p2 == rp,
           ov_inet_unframe(f, sizeof f, t2, rp, &r2, &p2));
    return 0;
}
"""

JS = r"""
const R = require(process.argv[1]);
const t = Buffer.from([...Array(16).keys()]);
console.log(R.local(t, R.DATA, 49152, ((10 << 24) | (77 << 16) | 3) >>> 0, 35000).toString('hex'));
"""


@pytest.fixture(scope="module")
def out(tmp_path_factory: pytest.TempPathFactory) -> list[str]:
    src = SOURCE.read_text(encoding="utf-8")
    pieces = src[src.index("static PlatMutex lock = PLAT_MUTEX_INIT;") :]
    d = tmp_path_factory.mktemp("inet")
    shutil.copy(ROOT / "runtime/sdk/ov/ov_inet.h", d / "ov_inet.h")
    exe = srccut.build(d, HARNESS, {"pieces.inc": pieces}, flags=("-std=gnu11", "-Wall"))
    game = d / "game"
    game.mkdir()
    # a player blocked before, and a damaged line that is left out
    (game / "inet").mkdir()
    (game / "inet/blocked.txt").write_text("a" * 64 + " 2026-12-01\nnot a key 2026-12-02\n", encoding="utf-8")
    return srccut.run(exe, str(game)).stdout.splitlines()


def test_the_first_line_says_which_game(out: list[str]) -> None:
    # FNV-1a of "Rainbow,Karts"; the version's space and parentheses made the helper's characters
    h = 2166136261
    for c in b"Rainbow,Karts":
        h = ((h ^ c) * 16777619) & 0xFFFFFFFF
    assert out[1] == f"send game v0.15-2__test_/1.9.0/{h:08x}"  # right after the start, before any code


def test_ready_gives_the_bridge_and_the_address(out: list[str]) -> None:
    assert "start host" in out and "active 0" in out  # nothing goes through the helper before ready
    assert "state 2 active 1 port 40000 tok 00ff addr 10.77.0.1" in out
    assert not any("40000" in x or "00112233" in x for x in out if x.startswith("log "))


def test_codes_go_to_the_clipboard_and_not_the_log(out: list[str]) -> None:
    assert "clip " + "A" * 120 in out and any(x.startswith("notice N1:10.77.0.2") for x in out)
    assert not any("AAAAAAAAAA" in x for x in out if x.startswith(("log ", "notice ")))


def test_friends_are_counted(out: list[str]) -> None:
    assert "peers 1" in out


def test_a_bad_clipboard_is_not_sent_a_good_one_is(out: list[str]) -> None:
    sends = [x for x in out if x.startswith("send ") and not x.startswith(("send game ", "send identity ", "send blocked ", "send name", "send places "))]
    assert sends[0] == "send answer AAAAAAAAAAAAAAAAA 127"  # "answer " + 120 characters
    assert any(x.startswith("notice N9:") for x in out)  # the bad one: no code in the clipboard
    assert any(x.startswith("notice N8:") for x in out)  # 11 friends already


def test_a_friend_joins_and_a_damaged_ready_stops_it(out: list[str]) -> None:
    assert "start guest" in out and "send join AAAAAAAAAAAAAAAAAAA 125" in out
    assert out[-3] == "state 5"  # OV_INET_FAILED


def test_the_frame_is_lan_route_cjs_s(out: list[str]) -> None:
    node = shutil.which("node")
    if not node:
        pytest.skip("no Node.js")
    js = subprocess.run([node, "-e", JS, str(ROOT / "internet/lan_route.cjs")], capture_output=True, text=True, check=True)
    assert out[-2] == "frame " + js.stdout.strip()
    assert out[-1] == "unframe 1 0"


def test_the_public_games_are_listed_and_picked(out: list[str]) -> None:
    # the host and one friend, 4 places, Bob's; places out of 2..12 count as 12, a name with nothing left is none
    assert "browsing 1 games 2 1111111111111111:1/12:[]:locked fedcba9876543210:2/4:[Bob]" in out
    assert "pick without 0" in out and any(x.startswith("notice N32:") for x in out)  # copy the password first
    assert "send pick 1111111111111111 73c3a973616d65" in out  # "sésame", spaces and line ends dropped
    assert any(x.startswith("notice N33:") for x in out)  # a wrong one: in the player's language
    assert not any("73c3a9" in x or "sésame" in x for x in out if x.startswith(("log ", "notice ")))


def test_this_players_key_is_sent_and_never_logged(out: list[str]) -> None:
    assert "send identity 73 1" in out  # "identity " and 64 hex digits, right after the game line
    assert out[3] == "send identity 73 1"  # after the game line and its log
    assert not any("5a5a" in x for x in out if not x.startswith("send identity"))


def test_a_host_kicks_blocks_and_unblocks(out: list[str]) -> None:
    a, b = "a" * 64, "b" * 64
    assert "send blocked " + a in out  # the list read at the start goes to the helper
    assert "friends 2 10.77.0.2:bbbb:[Léa]:37 10.77.0.3::[]:-1" in out  # a friend by codes has no key (a damaged one is left out)
    assert "send kick 10.77.0.3" in out and "send block 10.77.0.2" in out and "kick 1 0 1" in out
    assert "friends after 0" in out
    files = [x for x in out if x.startswith("file")]
    assert files[0].startswith(f"file [{a} 2026-12-01] [{b} 20") and files[0].endswith(" Léa]")  # its name then
    assert len(files[0]) == len(f"file [{a} 2026-12-01] [{b} 2026-12-01 Léa]")
    assert "blocked 2 aaaa:10:[] bbbb:10:[Léa]" in out
    assert "unblock 1 0" in out and "send unblock " + a in out
    assert files[1].startswith(f"file [{b} 20")
    assert any(x.startswith("notice N16:") for x in out)  # kicked
    assert any(x.startswith("notice N17:") for x in out)  # blocked
    assert any(x.startswith("notice N18:aaaa") for x in out)  # unblocked, by its tag
    assert any(x.startswith("notice N19:") for x in out)  # this PC removed by its host
    assert not any(b in x or a in x for x in out if x.startswith(("log ", "notice ")))  # tags only
    assert not any("Léa" in x for x in out if x.startswith("log "))  # names stay out of the log


def test_a_new_player_key_only_while_off(out: list[str]) -> None:
    assert "new key while hosting 0" in out and "new key 1" in out and out.count("forget") == 1
    assert any(x.startswith("notice N20:") for x in out)


def test_a_pick_that_did_not_go_says_why_in_the_players_language(out: dict) -> None:
    i = out.index("log inet: public games: that host refused you")
    assert out[i + 1] == "notice N24:%s"  # UI_NOTICE_INET_LOBBY_REFUSED, no English in it
    j = out.index("log inet: public games: no answer from that game")
    assert out[j + 1] == "notice N22:%s"  # UI_NOTICE_INET_LOBBY_NO_ANSWER
    k = out.index("log inet: public games: some new reason")
    assert out[k + 1] == "notice N15:some new reason"  # UI_NOTICE_INET_LOBBY_ERROR, the helper's words


def test_a_players_name_is_cleaned_and_said_and_a_hosts_places(out: dict) -> None:
    assert "clean 1 [Zoé b x] 0 [] 16" in out  # no control, symbol or emoji; a cut UTF-8 byte dropped; 16 at most
    assert "name after bad []" in out and "set 0 1 [Ana María]" in out and "said 1" in out  # nothing left: no name
    assert not any(x.startswith("notice N27:") for x in out)  # typed: no notice for a name with nothing left
    assert [x for x in out if x.startswith("notice N26:")] == ["notice N26:Ana María"]  # once, on Enter
    assert out.count("cfg MKW_INET_NAME") == 1  # "" was already none: set once, for Ana María
    # logged on Enter only, not a line a key (test-3695e59's log had one a letter)
    assert [x for x in out if x.startswith("log inet: player name")] == [
        "log inet: player name removed (0 bytes)",  # Enter on "<>!": nothing left
        "log inet: player name set (10 bytes)",  # Enter on Ana María, not the call before it
    ]
    i = len(out) - 1 - out[::-1].index("start host")  # the second host, after the name was set
    assert "send name 416e61204d6172c3ad61" in out[i:]  # "Ana María", at the start
    assert "send places 4" in out[i:] and "send places 8" in out[i:]  # at the start, then the row changed
    assert any(x.startswith("notice N28:8") for x in out)  # no place left: the places said


def test_a_hosts_password_set_and_removed(out: dict) -> None:
    assert "password 0 1 1 1 0" in out  # nothing to take, set, on, removed, off
    assert any(x.startswith("notice N31:") for x in out)  # the clipboard held none
    assert "send password 707731" in out and "send password" in out  # "pw1"; then none
    assert any(x.startswith("notice N29:") for x in out) and any(x.startswith("notice N30:") for x in out)
    assert not any("707731" in x or "pw1" in x for x in out if x.startswith(("log ", "notice ")))


def test_the_join_rows_wait_while_a_pick_is_asked(out: list[str]) -> None:
    assert "asking 0 1 0" in out  # set by lobby-asked, cleared by the answer
