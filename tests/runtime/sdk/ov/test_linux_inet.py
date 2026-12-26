"""runtime/sdk/ov/linux_inet.c, the Internet LAN helper's process on Linux, cut from the real source against stubs and
run with a stand-in internet/lan_peer.cjs on the real Node:

- the helper starts from the folder next to the program, with the system's node (PATH) or, when there is one,
  internet/runtime/node; it gets its role, the game's lines reach it one by one, and its lines reach ov_inet_line;
  its stderr goes to logs/inet.log of the game folder.
- stopping closes its stdin: it ends by itself, and is waited for apart (the caller does not wait); a line sent to a
  helper gone fails without killing the game (no SIGPIPE).
- this player's key is made once, kept in inet/identity.key of the game folder, readable by this user only (0600),
  the same the next time, and gone once forgotten.

Why: the Internet LAN was Windows only; on Linux nobody could test it in a game yet (the maintainer, 26/12/2026), so
the process plumbing is checked here. Linux only (fork, socketpair).
Usage: uv run pytest tests/runtime/sdk/ov/test_linux_inet.py
"""

from __future__ import annotations

import os
import shutil
import stat
import subprocess
from pathlib import Path

import pytest

import srccut

ROOT = Path(__file__).resolve().parents[4]
SOURCE = ROOT / "runtime/sdk/ov/linux_inet.c"

HARNESS = r"""
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/random.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define PLAT_PATH_MAX 1024
typedef pthread_mutex_t PlatMutex;
#define PLAT_MUTEX_INIT PTHREAD_MUTEX_INITIALIZER
static void plat_mutex_lock(PlatMutex *m) { pthread_mutex_lock(m); }
static void plat_mutex_unlock(PlatMutex *m) { pthread_mutex_unlock(m); }
typedef void (*PlatThreadFn)(void *);
struct Start { PlatThreadFn fn; void *arg; };
static void *thread_main(void *p) {
    struct Start s = *(struct Start *)p;
    free(p);
    s.fn(s.arg);
    return NULL;
}
static int plat_thread_spawn(PlatThreadFn fn, void *arg, const char *name, size_t stack) {
    (void)name, (void)stack;
    struct Start *s = malloc(sizeof *s);
    s->fn = fn, s->arg = arg;
    pthread_t t;
    if (pthread_create(&t, NULL, thread_main, s)) return free(s), 0;
    pthread_detach(t);
    return 1;
}
static char exe[PLAT_PATH_MAX], game[PLAT_PATH_MAX];
static int plat_exe_path(char *out, size_t cap) { return snprintf(out, cap, "%s", exe) < (int)cap; }
static char *plat_last_sep(const char *p) { return strrchr(p, '/'); }
static int plat_random(void *out, size_t n) { return getrandom(out, n, 0) == (ssize_t)n; }
static const char *cfg_game_dir(void) { return game; }
int ov_inet_file(const char *name, char *out, size_t cap) {   // ov_inet.c's: inet/ of the game folder
    char d[PLAT_PATH_MAX + 8];
    snprintf(d, sizeof d, "%s/inet", game);
    mkdir(d, 0755);
    return snprintf(out, cap, "%s/%s", d, name) < (int)cap;
}
static void rt_log(const char *fmt, ...) {
    char b[600];
    __builtin_va_list ap;
    __builtin_va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    __builtin_va_end(ap);
    printf("log %s\n", b);
    fflush(stdout);
}
static pthread_mutex_t got_lock = PTHREAD_MUTEX_INITIALIZER;
static char got[4096];
static int ended;
void ov_inet_line(const char *line) {
    pthread_mutex_lock(&got_lock);
    strncat(got, line, sizeof got - strlen(got) - 2);
    strcat(got, "|");
    pthread_mutex_unlock(&got_lock);
}
void ov_inet_ended(void) { ended = 1; }
int ov_inet_proc_start(const char *role, char *why, size_t cap);
int ov_inet_proc_send(const char *line);
void ov_inet_proc_stop(void);

#include "piece.inc"

static void wait_for(const char *what) {
    for (int i = 0; i < 200; i++) {
        pthread_mutex_lock(&got_lock);
        int seen = strstr(got, what) != NULL;
        pthread_mutex_unlock(&got_lock);
        if (seen) return;
        usleep(25000);
    }
}

static void session(const char *role) {
    char why[200] = "";
    got[0] = 0, ended = 0;
    int r = ov_inet_proc_start(role, why, sizeof why);
    printf("start %d [%s]\n", r, why);
    wait_for("MKI ready");
    printf("send %d %d\n", ov_inet_proc_send("game 0.16/1.9.0/811c9dc5"), ov_inet_proc_send("invite"));
    wait_for("MKI echo invite");
    pid_t pid = proc;
    ov_inet_proc_stop();   // returns at once: the helper ends by itself
    int gone = 0;
    for (int i = 0; i < 160 && !gone; i++) gone = kill(pid, 0) != 0 && errno == ESRCH, usleep(25000);
    pthread_mutex_lock(&got_lock);
    printf("got %s\n", got);
    pthread_mutex_unlock(&got_lock);
    printf("gone %d sent-after %d\n", gone, ov_inet_proc_send("late"));
}

int main(int argc, char **argv) {
    (void)argc;
    snprintf(exe, sizeof exe, "%s/mkw", argv[1]);
    snprintf(game, sizeof game, "%s", argv[2]);
    signal(SIGCHLD, SIG_DFL);
    session("host");
    char node[PLAT_PATH_MAX + 32];
    snprintf(node, sizeof node, "%s/internet/runtime/node", argv[1]);
    mkdir(argv[1], 0755);
    char dir[PLAT_PATH_MAX + 32];
    snprintf(dir, sizeof dir, "%s/internet/runtime", argv[1]);
    mkdir(dir, 0755);
    if (symlink(argv[3], node)) perror("symlink");
    session("something");   // not host: guest
    uint8_t a[32], b[32];
    int ma = ov_inet_identity(a), mb = ov_inet_identity(b);
    printf("identity %d %d same %d\n", ma, mb, !memcmp(a, b, 32));
    printf("forget %d\n", ov_inet_identity_forget());
    uint8_t c[32];
    ov_inet_identity(c);
    printf("new %d\n", memcmp(a, c, 32) != 0);
    return 0;
}
"""

FAKE_PEER = r"""
// a stand-in for lan_peer.cjs: its role on stdout, each line read echoed, an error on stderr, ends with stdin
process.stderr.write('lan-peer: stand-in\n');
console.log('MKI ready 1 00 10.77.0.1 ' + process.argv[2]);
require('node:readline').createInterface({ input: process.stdin })
  .on('line', l => console.log('MKI echo ' + l))
  .on('close', () => setTimeout(() => process.exit(0), 100));
"""


@pytest.fixture(scope="module")
def out(tmp_path_factory: pytest.TempPathFactory) -> dict:
    if os.name == "nt":
        pytest.skip("Linux only")
    node = shutil.which("node")
    if not node:
        pytest.skip("no Node.js")
    d = tmp_path_factory.mktemp("linux_inet")
    src = SOURCE.read_text(encoding="utf-8")
    piece = src[src.index("static PlatMutex lock = PLAT_MUTEX_INIT;") :]
    exe = srccut.build(d, HARNESS, {"piece.inc": piece}, flags=("-std=gnu11", "-Wall", "-pthread"))
    prog, game = d / "prog", d / "game"
    (prog / "internet").mkdir(parents=True)
    (prog / "internet/lan_peer.cjs").write_text(FAKE_PEER, encoding="utf-8")
    (game / "logs").mkdir(parents=True)
    env = {**os.environ, "PATH": f"{Path(node).parent}:{os.environ.get('PATH', '')}"}
    r = subprocess.run([str(exe), str(prog), str(game), node], capture_output=True, text=True, timeout=60, env=env)
    assert r.returncode == 0, r.stderr
    key = game / "inet/identity.key"
    return {
        "lines": r.stdout.splitlines(),
        "inet_log": (game / "logs/inet.log").read_text(encoding="utf-8"),
        "key_mode": stat.S_IMODE(key.stat().st_mode) if key.exists() else None,
        "key_size": key.stat().st_size if key.exists() else 0,
    }


def test_the_helper_starts_with_its_role_and_trades_lines(out: dict) -> None:
    lines = out["lines"]
    assert "start 0 []" in lines and "send 0 0" in lines
    assert "log inet: helper started (host, the system's node)" in lines
    assert "got MKI ready 1 00 10.77.0.1 host|MKI echo game 0.16/1.9.0/811c9dc5|MKI echo invite|" in lines
    assert "log inet: helper started (something, bundled node)" in lines
    assert "got MKI ready 1 00 10.77.0.1 guest|MKI echo game 0.16/1.9.0/811c9dc5|MKI echo invite|" in lines
    assert out["inet_log"] == "lan-peer: stand-in\n"  # the second session's stderr


def test_a_stopped_helper_ends_and_a_late_line_fails_quietly(out: dict) -> None:
    assert out["lines"].count("gone 1 sent-after -1") == 2


def test_the_players_key_is_kept_for_this_user_only(out: dict) -> None:
    assert "identity 1 1 same 1" in out["lines"] and "forget 1" in out["lines"] and "new 1" in out["lines"]
    assert out["key_mode"] == 0o600 and out["key_size"] == 32
