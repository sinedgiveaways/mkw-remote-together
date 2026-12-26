// The Internet LAN helper's process on Linux (ov_inet.h), as ov_inet_win.c on Windows: node internet/lan_peer.cjs
// <role>, the script next to the executable, node from internet/runtime/node there or else the system's (PATH). Its
// stdin is a socket the game writes lines to (MSG_NOSIGNAL: a helper gone raises no SIGPIPE), its stdout a pipe a
// thread reads them from, its stderr logs/inet.log, which holds no code (lan_peer.cjs writes only its own errors there).
// It ends with the game (PR_SET_PDEATHSIG). Not tested in a game on Linux yet (the maintainer has no Linux PC,
// 26/12/2026): MKW Together's releases are Windows zips, and a Linux build is one made from the sources, with the npm
// packages installed in internet/ (internet/README.md).
#ifndef _GNU_SOURCE   // build.py passes it on Linux
#define _GNU_SOURCE
#endif
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "cfg.h"
#include "host.h"
#include "ov_inet.h"
#include "platform/platform.h"

static PlatMutex lock = PLAT_MUTEX_INIT;
static pid_t proc;
static int to_helper = -1, from_helper = -1;
static volatile int gen;   // one more each start: an old reader that ends says nothing

static void reader_main(void *arg) {
    int mine = (int)(intptr_t)arg, in = from_helper;
    static char line[70000];   // a code is at most 32768 characters (lan_peer.cjs unpack)
    size_t n = 0;
    char buf[4096];
    ssize_t got;
    while ((got = read(in, buf, sizeof buf)) > 0 || (got < 0 && errno == EINTR)) {
        for (ssize_t i = 0; i < got; i++) {
            if (buf[i] == '\r') continue;
            if (buf[i] != '\n') {
                if (n < sizeof line - 1) line[n++] = buf[i];
                continue;
            }
            line[n] = 0, n = 0;
            if (mine == gen) ov_inet_line(line);
        }
    }
    close(in);   // this reader's own end: the helper is gone, or stop let go of it
    if (mine == gen) ov_inet_ended();
}

static int exe_dir(char *out, size_t cap) {
    if (!plat_exe_path(out, cap)) return 0;
    char *cut = plat_last_sep(out);
    if (cut) *cut = 0;
    return 1;
}

int ov_inet_proc_start(const char *role, char *why, size_t cap) {
    char dir[PLAT_PATH_MAX], node[PLAT_PATH_MAX + 32], script[PLAT_PATH_MAX + 32], log[PLAT_PATH_MAX + 32];
    if (!exe_dir(dir, sizeof dir)) return snprintf(why, cap, "no program folder"), -1;
    snprintf(script, sizeof script, "%s/internet/lan_peer.cjs", dir);
    snprintf(node, sizeof node, "%s/internet/runtime/node", dir);
    if (access(script, R_OK)) return snprintf(why, cap, "internet/lan_peer.cjs is missing next to the program"), -1;
    int bundled = access(node, X_OK) == 0;   // else the system's node, found on PATH
    ov_inet_proc_stop();
    int in[2], out[2];
    if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, in)) return snprintf(why, cap, "no socket for the helper"), -1;
    if (pipe2(out, O_CLOEXEC)) {
        close(in[0]), close(in[1]);
        return snprintf(why, cap, "no pipe for the helper"), -1;
    }
    int err = -1;
    const char *g = cfg_game_dir();
    if (g && *g) {
        snprintf(log, sizeof log, "%s/logs/inet.log", g);
        err = open(log, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    }
    pid_t parent = getpid(), pid = fork();
    if (pid == 0) {   // the child: only async-signal-safe calls until exec
        prctl(PR_SET_PDEATHSIG, SIGTERM);
        if (getppid() != parent) _exit(1);   // the game ended in between
        dup2(in[0], 0), dup2(out[1], 1), dup2(err >= 0 ? err : out[1], 2);
        if (chdir(dir)) _exit(1);
        const char *r = strcmp(role, "host") ? "guest" : "host";
        if (bundled) execl(node, node, script, r, (char *)NULL);
        else execlp("node", "node", script, r, (char *)NULL);
        static const char msg[] = "lan-peer: node not found (internet/runtime/node or PATH)\n";
        if (write(2, msg, sizeof msg - 1) < 0) _exit(127);
        _exit(127);
    }
    close(in[0]), close(out[1]);
    if (err >= 0) close(err);
    if (pid < 0) {
        close(in[1]), close(out[0]);
        return snprintf(why, cap, "the helper could not be started (%s)", strerror(errno)), -1;
    }
    plat_mutex_lock(&lock);
    proc = pid, to_helper = in[1], from_helper = out[0];
    int mine = ++gen;
    plat_mutex_unlock(&lock);
    if (!plat_thread_spawn(reader_main, (void *)(intptr_t)mine, "inet helper", 0)) {
        close(out[0]);
        ov_inet_proc_stop();
        return snprintf(why, cap, "no thread for the helper"), -1;
    }
    rt_log("inet: helper started (%s, %s node)", role, bundled ? "bundled" : "the system's");
    return 0;
}

int ov_inet_proc_send(const char *line) {
    plat_mutex_lock(&lock);
    int ok = to_helper >= 0;
    size_t n = strlen(line);
    for (size_t at = 0; ok && at < n + 1;) {   // the line, then its "\n"
        ssize_t put = at < n ? send(to_helper, line + at, n - at, MSG_NOSIGNAL) : send(to_helper, "\n", 1, MSG_NOSIGNAL);
        if (put < 0 && errno == EINTR) continue;
        ok = put > 0;
        at += ok ? (size_t)put : 0;
    }
    plat_mutex_unlock(&lock);
    return ok ? 0 : -1;
}

// A helper that was told to end: given 3 s (a public host waits up to 1.5 s for the relays to take its game off,
// lan_lobby.cjs close), then killed; waited for on a thread of its own, so the menu's frame does not wait.
static void ending_main(void *arg) {
    pid_t pid = (pid_t)(intptr_t)arg;
    for (int i = 0; i < 60; i++) {
        if (waitpid(pid, NULL, WNOHANG) != 0) return;   // gone (or not ours any more)
        struct timespec t = {0, 50 * 1000 * 1000};
        nanosleep(&t, NULL);
    }
    kill(pid, SIGKILL);
    waitpid(pid, NULL, 0);
}

void ov_inet_proc_stop(void) {
    plat_mutex_lock(&lock);
    gen++;   // the reader of this helper says nothing more
    if (to_helper >= 0) close(to_helper), to_helper = -1;   // its stdin closes: it ends by itself
    pid_t pid = proc;
    proc = 0, from_helper = -1;   // its reader closes its end once the helper is gone
    plat_mutex_unlock(&lock);
    if (pid > 0 && !plat_thread_spawn(ending_main, (void *)(intptr_t)pid, "inet helper end", 0)) ending_main((void *)(intptr_t)pid);
}

// ---- this player's own key (ov_inet_identity): 32 random bytes made once, kept in inet-identity.key next to the
// program, readable by this user only (0600, as ssh keys; Linux has no DPAPI). Never written to a log;
// ov_inet_identity_forget removes it, and the next session makes another.
static int identity_path(char *out, size_t cap) {
    char dir[PLAT_PATH_MAX];
    return exe_dir(dir, sizeof dir) && snprintf(out, cap, "%s/inet-identity.key", dir) < (int)cap;
}

int ov_inet_identity(uint8_t key[32]) {
    char p[PLAT_PATH_MAX + 32];
    if (!identity_path(p, sizeof p)) return 0;
    int fd = open(p, O_RDONLY | O_CLOEXEC);
    if (fd >= 0) {
        ssize_t got = read(fd, key, 32);
        close(fd);
        if (got == 32) return 1;
        rt_log("inet: inet-identity.key unreadable: a new key");
    }
    if (!plat_random(key, 32)) return 0;
    char tmp[PLAT_PATH_MAX + 48];
    snprintf(tmp, sizeof tmp, "%s.%d.tmp", p, (int)getpid());
    fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    int saved = fd >= 0 && write(fd, key, 32) == 32 && fsync(fd) == 0;
    if (fd >= 0) close(fd);
    saved = saved && rename(tmp, p) == 0;
    if (!saved) unlink(tmp);
    rt_log("inet: a new player key %s", saved ? "made" : "made, not saved (a new one next session)");
    return 1;
}

int ov_inet_identity_forget(void) {
    char p[PLAT_PATH_MAX + 32];
    if (!identity_path(p, sizeof p)) return 0;
    int ok = unlink(p) == 0 || errno == ENOENT;
    rt_log("inet: player key %s", ok ? "forgotten" : "not removed");
    return ok;
}
