// The browser stream's rate against the link (stream_rate.h).
#include "stream/stream_rate.h"

int stream_rtt_rest(int rest, int rtt) {
    if (rtt <= 0) return rest;
    return !rest || rtt < rest ? rtt : rest + (rtt - rest + 31) / 32;
}

int stream_rtt_late(int rest, int rtt) { return rtt > 0 && (rtt > 400 || rtt > 2 * rest + 80); }

int stream_rtt_calm(int rest, int rtt) { return rtt > 0 && rtt < rest + rest / 3 + 40; }

int stream_rate_next(StreamRate *st, int cur, int target, int drops, int late, int calm) {
    int want = cur;
    if (drops >= 2 || late) want = cur * 3 / 4, st->clean = 0;
    else if (!drops && calm && ++st->clean >= 5) want = cur + cur / 10 + 50, st->clean = 0;
    else if (!calm) st->clean = 0;
    if (want < target / 3) want = target / 3;
    if (want > target) want = target;
    return want;
}

double stream_per_browser(int frames, int window_ms) { return window_ms > 0 ? frames * 1000.0 / window_ms : 0.0; }

int stream_cadence_take(uint64_t *due, uint64_t now, int fps) {
    uint64_t period = 1000000000ull / (uint64_t)(fps > 0 ? fps : 30);
    if (now + period / 4 < *due) return 0;
    *due += period;
    if (*due + period < now || *due > now + 4 * period) *due = now;
    return 1;
}
