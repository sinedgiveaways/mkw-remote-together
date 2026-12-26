// The Internet LAN helper's process on Windows (ov_inet.h): internet\runtime\node.exe internet\lan_peer.cjs <role>,
// next to the executable (tools/build/dist.py internet_helper puts them in the zip), with no window, in a job that ends
// it with the game, its stdin a pipe the game writes lines to and its stdout a pipe a thread reads them from. Its
// stderr goes to logs/inet.log, which holds no code (lan_peer.cjs writes only its own errors there).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cfg.h"
#include "host.h"
#include "ov_inet.h"
#include "platform/platform.h"

static PlatMutex lock = PLAT_MUTEX_INIT;
static HANDLE proc, job, to_helper, from_helper;
static volatile int gen;   // one more each start: an old reader that ends says nothing

static void reader_main(void *arg) {
    int mine = (int)(intptr_t)arg;
    HANDLE in = from_helper;
    static char line[70000];   // a code is at most 32768 characters (lan_peer.cjs unpack)
    size_t n = 0;
    char buf[4096];
    DWORD got;
    while (ReadFile(in, buf, sizeof buf, &got, NULL) && got) {
        for (DWORD i = 0; i < got; i++) {
            if (buf[i] == '\r') continue;
            if (buf[i] != '\n') {
                if (n < sizeof line - 1) line[n++] = buf[i];
                continue;
            }
            line[n] = 0, n = 0;
            if (mine == gen) ov_inet_line(line);
        }
    }
    CloseHandle(in);   // this reader's own end: the helper is gone, or stop let go of it
    if (mine == gen) ov_inet_ended();
}

static int exe_dir(wchar_t *out, DWORD cap) {
    DWORD n = GetModuleFileNameW(NULL, out, cap);
    if (!n || n >= cap) return 0;
    wchar_t *cut = wcsrchr(out, L'\\');
    if (cut) *cut = 0;
    return 1;
}

int ov_inet_proc_start(const char *role, char *why, size_t cap) {
    wchar_t dir[1024], node[1200], script[1200], log[1200], cmd[3000];
    if (!exe_dir(dir, 1024)) return snprintf(why, cap, "no program folder"), -1;
    _snwprintf(node, 1200, L"%ls\\internet\\runtime\\node.exe", dir), node[1199] = 0;
    _snwprintf(script, 1200, L"%ls\\internet\\lan_peer.cjs", dir), script[1199] = 0;
    if (GetFileAttributesW(node) == INVALID_FILE_ATTRIBUTES || GetFileAttributesW(script) == INVALID_FILE_ATTRIBUTES)
        return snprintf(why, cap, "the internet folder is missing next to the program: unpack the whole zip again"), -1;
    ov_inet_proc_stop();
    SECURITY_ATTRIBUTES sa = {sizeof sa, NULL, TRUE};
    HANDLE in_r = NULL, in_w = NULL, out_r = NULL, out_w = NULL, err = INVALID_HANDLE_VALUE;
    if (!CreatePipe(&in_r, &in_w, &sa, 0) || !CreatePipe(&out_r, &out_w, &sa, 0))
        return snprintf(why, cap, "no pipe for the helper"), -1;
    SetHandleInformation(in_w, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(out_r, HANDLE_FLAG_INHERIT, 0);
    const char *logs = cfg_game_dir();
    if (logs && *logs) {
        wchar_t g[1024];
        if (MultiByteToWideChar(CP_UTF8, 0, logs, -1, g, 1024) > 0) {
            _snwprintf(log, 1200, L"%ls\\logs\\inet.log", g), log[1199] = 0;
            err = CreateFileW(log, GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        }
    }
    job = CreateJobObjectW(NULL, NULL);   // the helper ends with the game, however the game ends
    if (job) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION j = {0};
        j.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(job, JobObjectExtendedLimitInformation, &j, sizeof j);
    }
    _snwprintf(cmd, 3000, L"\"%ls\" \"%ls\" %hs", node, script, strcmp(role, "host") ? "guest" : "host"), cmd[2999] = 0;
    STARTUPINFOW si = {0};
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW, si.wShowWindow = SW_HIDE;
    si.hStdInput = in_r, si.hStdOutput = out_w, si.hStdError = err != INVALID_HANDLE_VALUE ? err : out_w;
    PROCESS_INFORMATION pi = {0};
    BOOL ok = CreateProcessW(NULL, cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, dir, &si, &pi);
    CloseHandle(in_r), CloseHandle(out_w);
    if (err != INVALID_HANDLE_VALUE) CloseHandle(err);
    if (!ok) {
        CloseHandle(in_w), CloseHandle(out_r);
        if (job) CloseHandle(job), job = NULL;
        return snprintf(why, cap, "the helper could not be started (error %lu)", GetLastError()), -1;
    }
    if (job) AssignProcessToJobObject(job, pi.hProcess);
    CloseHandle(pi.hThread);
    plat_mutex_lock(&lock);
    proc = pi.hProcess, to_helper = in_w, from_helper = out_r;
    int mine = ++gen;
    plat_mutex_unlock(&lock);
    if (!plat_thread_spawn(reader_main, (void *)(intptr_t)mine, "inet helper", 0)) {
        CloseHandle(out_r);
        ov_inet_proc_stop();
        return snprintf(why, cap, "no thread for the helper"), -1;
    }
    rt_log("inet: helper started (%s)", role);
    return 0;
}

int ov_inet_proc_send(const char *line) {
    plat_mutex_lock(&lock);
    int ok = to_helper != NULL;
    size_t n = strlen(line);
    DWORD put;
    ok = ok && WriteFile(to_helper, line, (DWORD)n, &put, NULL) && put == n && WriteFile(to_helper, "\n", 1, &put, NULL);
    plat_mutex_unlock(&lock);
    return ok ? 0 : -1;
}

// A helper that was told to end: given 3 s (a public host waits up to 1.5 s for the relays to take its game off,
// lan_lobby.cjs close), then ended. Its job's handle goes last: closing it ends the helper at once.
typedef struct {
    HANDLE proc, job;
} Ending;
static void ending_main(void *arg) {
    Ending *e = arg;
    if (e->proc && WaitForSingleObject(e->proc, 3000) != WAIT_OBJECT_0) TerminateProcess(e->proc, 0);
    if (e->proc) CloseHandle(e->proc);
    if (e->job) CloseHandle(e->job);
    free(e);
}

void ov_inet_proc_stop(void) {
    plat_mutex_lock(&lock);
    gen++;   // the reader of this helper says nothing more
    if (to_helper) CloseHandle(to_helper), to_helper = NULL;   // its stdin closes: it ends by itself
    Ending *e = (proc || job) ? malloc(sizeof *e) : NULL;
    if (e) e->proc = proc, e->job = job;
    else if (proc || job) {   // no memory: end it now, as before
        if (proc && WaitForSingleObject(proc, 1000) != WAIT_OBJECT_0) TerminateProcess(proc, 0);
        if (proc) CloseHandle(proc);
        if (job) CloseHandle(job);
    }
    proc = NULL, job = NULL;
    from_helper = NULL;   // its reader closes it once the helper is gone (closing it here could cut a read short)
    plat_mutex_unlock(&lock);
    if (e && !plat_thread_spawn(ending_main, e, "inet helper end", 0)) ending_main(e);   // not the menu's frame: no wait
}

// ---- this player's own key (ov_inet_identity): 32 random bytes made once, kept in inet-identity.key next to the
// program, encrypted for this Windows account with DPAPI as launcher_update.cpp's test builds key (crypt32 loaded
// here, not linked). Never written to a log; ov_inet_identity_forget removes it, and the next session makes another.
typedef struct {
    DWORD cbData;
    BYTE *pbData;
} KeyBlob;   // wincrypt.h's CRYPT_INTEGER_BLOB (left out by WIN32_LEAN_AND_MEAN)
typedef BOOL(WINAPI *CryptFn)(KeyBlob *, LPCWSTR, KeyBlob *, PVOID, PVOID, DWORD, KeyBlob *);
typedef BOOL(WINAPI *DecryptFn)(KeyBlob *, LPWSTR *, KeyBlob *, PVOID, PVOID, DWORD, KeyBlob *);

static FARPROC crypt32_fn(const char *name) {
    static HMODULE m;
    if (!m) m = LoadLibraryW(L"crypt32.dll");
    return m ? GetProcAddress(m, name) : NULL;
}

static int identity_path(char *out, size_t cap) {
    char exe[PLAT_PATH_MAX];
    if (!plat_exe_path(exe, sizeof exe)) return 0;
    char *cut = plat_last_sep(exe);
    if (cut) *cut = 0;
    return snprintf(out, cap, "%s/inet-identity.key", exe) < (int)cap;
}

int ov_inet_identity(uint8_t key[32]) {
    char p[PLAT_PATH_MAX + 32];
    DecryptFn dec = (DecryptFn)(void *)crypt32_fn("CryptUnprotectData");
    CryptFn enc = (CryptFn)(void *)crypt32_fn("CryptProtectData");
    if (!dec || !enc || !identity_path(p, sizeof p)) return 0;
    uint64_t n = 0;
    uint8_t *blob = plat_file_read(p, &n);
    if (blob) {
        KeyBlob in = {(DWORD)n, blob}, plain = {0, NULL};
        int ok = dec(&in, NULL, NULL, NULL, NULL, 0, &plain) && plain.cbData == 32;
        if (ok) memcpy(key, plain.pbData, 32);
        if (plain.pbData) SecureZeroMemory(plain.pbData, plain.cbData), LocalFree(plain.pbData);
        free(blob);
        if (ok) return 1;
        rt_log("inet: inet-identity.key unreadable (another Windows account?): a new key");
    }
    if (!plat_random(key, 32)) return 0;
    KeyBlob in = {32, key}, out = {0, NULL};
    if (!enc(&in, L"MKW Together player key", NULL, NULL, NULL, 0, &out)) return SecureZeroMemory(key, 32), 0;
    int saved = plat_file_write_atomic(p, out.pbData, out.cbData);
    LocalFree(out.pbData);
    rt_log("inet: a new player key %s", saved ? "made" : "made, not saved (a new one next session)");
    return 1;
}

int ov_inet_identity_forget(void) {
    wchar_t dir[1024], p[1100];
    if (!exe_dir(dir, 1024)) return 0;
    _snwprintf(p, 1100, L"%ls\\inet-identity.key", dir), p[1099] = 0;
    int ok = DeleteFileW(p) || GetLastError() == ERROR_FILE_NOT_FOUND;
    rt_log("inet: player key %s", ok ? "forgotten" : "not removed");
    return ok;
}
