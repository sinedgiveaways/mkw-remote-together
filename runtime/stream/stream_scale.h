// The browser stream's picture made smaller for one browser (stream_win.c): the frame is captured once at the size
// chosen in F1 > Multiplayer, and a browser the stream had to step down gets it scaled here before its own encoder. Apart
// from the stream so it is tested without Windows (tests/runtime/stream/test_stream_scale.py).
#pragma once
#include <stdint.h>

// 4-byte pixels (BGRA or RGBA, the order kept) from sw x sh (stride bytes a row) to dw x dh (dw * 4 a row), bilinear,
// for a smaller picture (dw <= sw, dh <= sh). Every channel is filtered alike, so the order does not matter.
void stream_scale(const uint8_t *src, int stride, int sw, int sh, uint8_t *dst, int dw, int dh);

// The browser stream's quality: the picture's size, its rate (kb/s) and frames a second.
typedef struct { int w, h, kbps, fps; } StreamQuality;

// What a browser's encoder makes at `level`: the F1 > Multiplayer quality (top) at 0; a browser that fell behind (its
// decoder's queue past 20 three times, the page's "slow") goes down one level each time: to 30 a second first when that
// was 60, then one resolution at a time (1080 -> 900 -> 720 -> 480 lines), its rate cut in proportion to the smaller
// picture (1000 kb/s at least). Past 480 lines at 30 a level changes nothing.
StreamQuality stream_level(StreamQuality top, int level);

// The size a stepped-down browser gets: the stream's lines (480, 720, 900 or 1080) down `steps` of those, 480 at
// least, in 16:9 (854x480, 1280x720, 1600x900, 1920x1080).
void stream_step_size(int lines, int steps, int *w, int *h);

// The largest size within mw x mh, never larger than fw x fh, of the picture's own shape (within 1 %: a 1280x720
// capture stays 854x480 at 480 lines), both even. A browser's encoder size: its own view of a split screen is 8:9 with
// two players.
void stream_fit(int fw, int fh, int mw, int mh, int *ow, int *oh);

// Each friend's own view (F1 > Multiplayer, MKW_STREAM_OWN_VIEW): the rectangle {x, y, w, h} of player view's
// (1 to views) part of the picture pic {x, y, w, h}. Two players: the left and the right half (patches.c, uw14-split:
// 0,0,640,720 and 640,0,1280,720 on the console's 1280x720); three or four: the quarters, left to right then top to
// bottom (the fourth empty with three). 0 when views is not 2 to 4 or view is not one of them.
int stream_view_rect(int views, int view, const int pic[4], int out[4]);
