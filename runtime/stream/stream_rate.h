// The browser stream's rate against the link (stream_win.c adapt_rate), apart from the stream so it is tested without
// Windows (tests/runtime/stream/test_stream_rate.py). Ported from Orbitals Together's stream_win.c adapt_rate
// (sinedgiveaways/Orbitals-Together @ 97d48cd, 22/12/2026), for several browsers: the slowest one sets the pace.
#pragma once
#include <stdint.h>

// A browser's round trip as the page reports it, against its resting value (the lowest seen, drifting up slowly when
// the network changes). The socket goes to cloudflared on this PC, which buffers: a slow link shows as a round trip that
// grows, not as frames dropped at the socket (Orbitals' owner, 1080p over 4G, 22/12/2026: none dropped).
int stream_rtt_rest(int rest, int rtt);   // the new resting value after this report (rtt > 0)
int stream_rtt_late(int rest, int rtt);   // past twice the rest plus 80 ms, or 400 ms: the rate goes down
int stream_rtt_calm(int rest, int rtt);   // near rest: the rate may go up

typedef struct { int clean; } StreamRate;   // the calm seconds in a row

// Once a second: the rate the encoder should take, from the one it has (cur) and the chosen one (target, the most it
// takes): down a quarter after 2 frames dropped at the socket or with a late browser, up a tenth plus 50 kb/s after 5
// calm seconds without a drop, never below a third of the target nor above it.
int stream_rate_next(StreamRate *st, int cur, int target, int drops, int late, int calm);

// Frames a second in one browser on average, from the browsers' counts and the lengths of their report windows, each
// added up over all of them (the log's "stream: frames/s:" line; 0 without a window).
double stream_per_browser(int frames, int window_ms);

// The capture cadence of webplay_push_video: a frame is taken when it comes no more than a quarter period before the
// next one is due (due, ns, updated), and the next is then due one period later; behind by more than a period (a slower
// game, a pause) or ahead by four, the cadence starts again from now, so no burst follows. From Orbitals Together's
// webplay_push_video (b68d334, 22/12/2026). 1: take this frame.
int stream_cadence_take(uint64_t *due, uint64_t now_ns, int fps);
