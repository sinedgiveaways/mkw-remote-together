// MKW Together's own part of the setup (launcher_setup.h, common_config.h): whether the last setup warmed its pipelines
// for the GPU the game would use now. launcher_setup.cpp itself is shared with Orbitals Together, which has no such
// check (sinedgiveaways/bibliotheque-commune).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ui/launcher/launcher_setup.h"
#include "vk_gpu_check.h"

extern "C" {
#include "platform/platform.h"
void rt_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
}

int setup_gpu_changed(const char *game_dir) {
    char path[PLAT_PATH_MAX * 3];
    snprintf(path, sizeof path, "%s/setup-state.json", game_dir);
    uint64_t size = 0;
    uint8_t *data = plat_file_read(path, &size);
    if (!data) return 0;
    char buf[16384];
    size_t n = size < sizeof buf - 1 ? (size_t)size : sizeof buf - 1;
    memcpy(buf, data, n);
    buf[n] = 0;
    free(data);
    const char *warm = strstr(buf, "\"warm\": \"");   // "<build id> <version> ... gpu <key>"
    const char *end = warm ? strchr(warm + 9, '"') : nullptr;
    const char *gpu = warm ? strstr(warm, " gpu ") : nullptr;
    if (!gpu || !end || gpu > end) return 0;
    gpu += 5;
    char now[VK_GPU_CACHE_KEY_MAX];
    if (!vk_gpu_cache_key(now, sizeof now)) return 0;   // no usable device: the main page says so
    size_t len = strlen(now);
    if ((size_t)(end - gpu) == len && !memcmp(gpu, now, len)) return 0;
    rt_log("launcher: the warm step was for %.*s, the game would run on %s: warming its pipelines again",
           (int)(end - gpu), gpu, now);
    return 1;
}
