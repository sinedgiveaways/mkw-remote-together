// What the H.264 browser stream needs besides the encoder (h264_annexb.h).
#include "stream/h264_annexb.h"

#include <stdio.h>

static int sps_at(const uint8_t *p, size_t n, size_t i) {
    return i + 3 < n && p[i] == 0 && p[i + 1] == 0 && p[i + 2] == 1 && (p[i + 3] & 0x1f) == 7;
}

int h264_has_sps(const uint8_t *p, size_t n) {
    for (size_t i = 0; i + 3 < n; i++)
        if (sps_at(p, n, i)) return 1;
    return 0;
}

int h264_codec_string(const uint8_t *p, size_t n, char out[16]) {
    for (size_t i = 0; i + 6 < n; i++)
        if (sps_at(p, n, i)) {
            snprintf(out, 16, "avc1.%02X%02X%02X", p[i + 4], p[i + 5], p[i + 6]);   // profile, constraints, level
            return 1;
        }
    return 0;
}

void h264_nv12(const uint8_t *px, int stride, int w, int h, int rgba, uint8_t *out) {
    int ri = rgba ? 0 : 2, bi = rgba ? 2 : 0;
    uint8_t *uv = out + (size_t)w * h;
    for (int y = 0; y < h; y++) {
        const uint8_t *row = px + (size_t)y * stride;
        uint8_t *yr = out + (size_t)y * w;
        for (int x = 0; x < w; x++) {
            int r = row[x * 4 + ri], g = row[x * 4 + 1], b = row[x * 4 + bi];
            yr[x] = (uint8_t)(((66 * r + 129 * g + 25 * b + 128) >> 8) + 16);
        }
        if ((y & 1) || y + 1 >= h) continue;
        const uint8_t *r2 = row + stride;
        uint8_t *c = uv + (size_t)(y >> 1) * w;
        for (int x = 0; x + 1 < w; x += 2) {
            int r = (row[x * 4 + ri] + row[x * 4 + 4 + ri] + r2[x * 4 + ri] + r2[x * 4 + 4 + ri]) >> 2;
            int g = (row[x * 4 + 1] + row[x * 4 + 5] + r2[x * 4 + 1] + r2[x * 4 + 5]) >> 2;
            int b = (row[x * 4 + bi] + row[x * 4 + 4 + bi] + r2[x * 4 + bi] + r2[x * 4 + 4 + bi]) >> 2;
            c[x] = (uint8_t)(((-38 * r - 74 * g + 112 * b + 128) >> 8) + 128);
            c[x + 1] = (uint8_t)(((112 * r - 94 * g - 18 * b + 128) >> 8) + 128);
        }
    }
}
