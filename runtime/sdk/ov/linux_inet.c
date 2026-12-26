// The Internet LAN helper's process elsewhere than Windows (ov_inet.h): not packaged yet (internet/README.md), so a
// session does not start and the menu says why.
#include <stdio.h>

#include "ov_inet.h"

int ov_inet_proc_start(const char *role, char *why, size_t cap) {
    (void)role;
    snprintf(why, cap, "the Internet LAN is Windows only for now");
    return -1;
}

int ov_inet_proc_send(const char *line) {
    (void)line;
    return -1;
}

void ov_inet_proc_stop(void) {}

int ov_inet_identity(uint8_t key[32]) {
    (void)key;
    return 0;
}

int ov_inet_identity_forget(void) { return 0; }
