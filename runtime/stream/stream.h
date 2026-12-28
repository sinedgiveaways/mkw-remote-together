// Online play in a browser (runtime/stream/stream_win.c): the game's picture and sound stream to a friend's browser
// through a Cloudflare quick tunnel, and each browser's gamepad, keyboard or touch controls drive the first player
// without a controller (players 2 to 4 with one local controller: up to three browsers). F1 > Multiplayer > Online play in a browser starts it
// (ui/menu/settings_tabs.cpp); Steam Remote Play Together stays as it was (steam/steam_rpt.c).
// Windows only; elsewhere (linux_stream.c) every call says it is off.
#pragma once
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { WEBPLAY_OFF, WEBPLAY_STARTING, WEBPLAY_READY, WEBPLAY_FAILED };

// Online play asked for (Orbitals Together's ov_online_call; not hooked in MKW Together): starts the stream if it is
// off, else copies its link again. One start per burst of such calls. Any thread.
void webplay_online(const char *what);
// The menu's Start / copy the link (1: started or copied) and Stop. Any thread.
int webplay_start(void);
void webplay_stop(void);
int webplay_state(void);                     // STREAM_*
int webplay_available(void);                 // 1 where the stream is built (Windows), 0 elsewhere
int webplay_clients(void);                   // browsers connected: 0 to 3 (players 2 to 4)
void webplay_link(char *out, size_t cap);    // the tunnel's https address, "" before it is known
const char *webplay_reason(void);            // why it failed (English, for the log and the menu), "" otherwise

// The present path (gfx/nvn/host/gfx_present.c): 1 while a browser is connected, with the picture size it wants;
// each captured frame is handed over with webplay_push_video (bytes in B, G, R, A order, or R, G, B, A with rgba set).
// The copy is all the caller pays: the conversion and VP8 run on the stream's own thread.
int webplay_video_wanted(int *w, int *h);
void webplay_push_video(const uint8_t *px, int w, int h, int stride, int rgba);
// Each friend's own view (F1 > Multiplayer, MKW_STREAM_OWN_VIEW, off by default): the pictures the browsers want this
// present, a bit each: bit 0 the whole picture, bit v (1 to 4) player v's view of a split screen of `views` players
// (vk_exec_player_views; stream_scale.h stream_view_rect). Bit 0 alone with the setting off, outside a split screen,
// and for a browser with two or more gamepads (they share its picture); 0 with no browser. The present thread.
enum { WEBPLAY_PICS = 5 };
unsigned webplay_views(int views);
// The pictures of one present (pic[k].px NULL: not captured), each with its own size, taken together at the stream's
// frame rate; webplay_push_video is pic[0] alone.
typedef struct { const uint8_t *px; int w, h, stride; } WebplayPic;
void webplay_push_views(const WebplayPic pic[WEBPLAY_PICS], int rgba);
// The mixer's output (audio/audio_mixer.c output_push): interleaved float samples; only 48 kHz is sent (Opus, stereo).
int webplay_audio_wanted(void);
void webplay_push_audio(const float *pcm, uint32_t frames, int channels, int rate);

#ifdef __cplusplus
}
#endif
