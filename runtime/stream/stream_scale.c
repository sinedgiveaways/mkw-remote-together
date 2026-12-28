// The browser stream's picture made smaller for one browser (stream_scale.h).
#include "stream/stream_scale.h"

void stream_scale(const uint8_t *src, int stride, int sw, int sh, uint8_t *dst, int dw, int dh) {
    // 16.16 fixed point, pixel centres aligned: source x = (dx + 0.5) * sw / dw - 0.5
    int64_t sx_step = ((int64_t)sw << 16) / dw, sy_step = ((int64_t)sh << 16) / dh;
    for (int dy = 0; dy < dh; dy++) {
        int64_t fy = (int64_t)dy * sy_step + sy_step / 2 - 32768;
        if (fy < 0) fy = 0;
        int y0 = (int)(fy >> 16), wy = (int)(fy & 0xffff) >> 8;   // 0..255
        int y1 = y0 + 1 < sh ? y0 + 1 : y0;
        const uint8_t *r0 = src + (int64_t)y0 * stride, *r1 = src + (int64_t)y1 * stride;
        uint8_t *out = dst + (int64_t)dy * dw * 4;
        for (int dx = 0; dx < dw; dx++) {
            int64_t fx = (int64_t)dx * sx_step + sx_step / 2 - 32768;
            if (fx < 0) fx = 0;
            int x0 = (int)(fx >> 16), wx = (int)(fx & 0xffff) >> 8;
            int x1 = x0 + 1 < sw ? x0 + 1 : x0;
            const uint8_t *a = r0 + x0 * 4, *b = r0 + x1 * 4, *c = r1 + x0 * 4, *d = r1 + x1 * 4;
            for (int k = 0; k < 4; k++) {
                int top = a[k] * (256 - wx) + b[k] * wx, bottom = c[k] * (256 - wx) + d[k] * wx;
                out[dx * 4 + k] = (uint8_t)((top * (256 - wy) + bottom * wy + 32768) >> 16);
            }
        }
    }
}

void stream_step_size(int lines, int steps, int *w, int *h) {
    static const int L[4] = {480, 720, 900, 1080}, W[4] = {854, 1280, 1600, 1920};
    int i = 3;
    while (i > 0 && L[i] > lines) i--;
    i -= steps;
    if (i < 0) i = 0;
    *w = W[i], *h = L[i];
}

StreamQuality stream_level(StreamQuality q, int level) {
    if (level <= 0) return q;
    if (q.fps == 60) q.fps = 30, level--;
    if (level > 0) {
        int w, h;
        int64_t area = (int64_t)q.w * q.h;
        stream_step_size(q.h, level, &w, &h);
        if (h < q.h) q.kbps = (int)((int64_t)q.kbps * w * h / area), q.w = w, q.h = h;
    }
    if (q.kbps < 1000) q.kbps = 1000;
    return q;
}

void stream_fit(int fw, int fh, int mw, int mh, int *ow, int *oh) {
    int w = fw < mw ? fw : mw, h = fh < mh ? fh : mh;
    if (fw > 0 && fh > 0) {
        int64_t a = (int64_t)w * fh, b = (int64_t)h * fw;   // w / h against fw / fh, within 1 %
        if (a * 100 > b * 101) w = (int)((int64_t)h * fw / fh);
        else if (b * 100 > a * 101) h = (int)((int64_t)w * fh / fw);
    }
    *ow = w & ~1, *oh = h & ~1;
}

int stream_view_rect(int views, int view, const int pic[4], int out[4]) {
    if (views < 2 || views > 4 || view < 1 || view > views) return 0;
    int hw = pic[2] / 2, hh = pic[3] / 2, k = view - 1;
    out[0] = pic[0] + (k & 1 ? pic[2] - hw : 0), out[2] = hw;
    if (views == 2) out[1] = pic[1], out[3] = pic[3];
    else out[1] = pic[1] + (k & 2 ? pic[3] - hh : 0), out[3] = hh;
    return out[2] > 0 && out[3] > 0;
}
