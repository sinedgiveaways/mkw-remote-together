// Online play in a browser (stream.h), Windows: an HTTP + WebSocket server on 127.0.0.1, published through a
// Cloudflare quick tunnel (cloudflared, https://<random>.trycloudflare.com: the random address is the room's secret),
// the game's picture as H.264 from the GPU's encoder or VP8 (libvpx) and its sound as Opus, all decoded by the browser's
// WebCodecs, and the browser's
// gamepad, keyboard or touch controls as a player each, up to three browsers (input_remote_pad).
//
// MKW Together: taken from Orbitals Together (sinedgiveaways/Orbitals-Together @ 9294b3b, runtime/stream/), which
// adapted it from MTF Recomp's; F1 > Multiplayer starts it (the game's own online play is not hooked), its sound comes
// from the mixer's output (audio/audio_mixer.c output_push).
//
// Adapted from MTF Recomp's runtime/stream_host.c (https://github.com/rafael-fj/mtf-recompiled @ b5ff778, MIT,
// Copyright (c) 2026 Kayo Chiaradia and the MTF Recomp contributors): the WebSocket handshake (SHA-1, Base64), the
// frame format, the browser page and its input packet, the VP8 and Opus settings and the cloudflared start-up. Kept
// here: Cloudflare only (the owner's choice, 27/11/2026: no Local Host, no WebRTC), and the conversion and encoding on a
// thread of their own instead of the present thread (AGENTS.md: nothing serial that can run elsewhere).
//
// From Orbitals Together's later stream_win.c (sinedgiveaways/Orbitals-Together, 19 to 22/12/2026), MKW Together
// 24/12/2026: H.264 from the GPU's own encoder (h264_mf_win.c) when every browser decodes it and the PC has one
// (MKW_STREAM_CODEC=vp8 keeps VP8), VP8 otherwise and after any encoder error; the rate follows the slowest browser's
// round trip (stream_rate.c); triggers read as axes on gamepads the browser maps as non-standard; and the frames counted
// at each step, from the capture to the browser's screen, in a log line every 10 s.
//
// cloudflared is not shipped: the first start downloads Cloudflare's release pinned below (Apache-2.0) next to the
// executable and checks its SHA-256; one already there is used as it is.
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <bcrypt.h>
#include <windns.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <opus/opus.h>
#include <vpx/vp8cx.h>
#include <vpx/vpx_encoder.h>

#include "cfg.h"
#include "host.h"
#include "input.h"
#include "platform/platform.h"
#include "stream/h264_annexb.h"
#include "stream/h264_mf_win.h"
#include "stream/stream.h"
#include "stream/stream_rate.h"
#include "stream/stream_scale.h"
#include "ui/menu/menu.h"
#include "ui_text.h"

// cloudflared 2026.11.2 (GitHub release of 23/11/2026), its sha256 from the release's asset digest
#define CF_URL "https://github.com/cloudflare/cloudflared/releases/download/2026.11.2/cloudflared-windows-amd64.exe"
#define CF_SHA256 "555b46c85582461d189cac30d14ad05480d612613801be9f110b8ce08c5b2113"

// The picture's size, bit rate and frame rate: F1 > Multiplayer's rows (MKW_STREAM_RES, MKW_STREAM_KBPS, MKW_STREAM_FPS,
// cfg.c; defaults 720 lines, 4500 kb/s as MTF's "Balanced" preset, 30 a second), read again at each frame: a new size
// or rate makes a new encoder (its first picture a key frame), a new bit rate is set on the running one.
static StreamQuality quality(void) {
    int lines = cfg_int("MKW_STREAM_RES"), kbps = cfg_int_in("MKW_STREAM_KBPS", 500, 40000);
    StreamQuality q = {1280, 720, kbps, cfg_int("MKW_STREAM_FPS") == 60 ? 60 : 30};
    if (lines == 480) q.w = 854, q.h = 480;
    else if (lines == 900) q.w = 1600, q.h = 900;
    else if (lines == 1080) q.w = 1920, q.h = 1080;
    return q;
}
#define OPUS_FRAME 960            // 20 ms at 48 kHz
#define AUDIO_RING (48000 * 2)    // one second of stereo samples

static PlatMutex g_lock = PLAT_MUTEX_INIT;       // state, link, client
static PlatMutex g_send_lock = PLAT_MUTEX_INIT;  // writes to the client's socket
static volatile int g_state = WEBPLAY_OFF;
static char g_link[256], g_reason[200];
static int g_announce;   // copy the link and say so once it is known

static SOCKET g_listen = INVALID_SOCKET;
static int g_port;
static volatile int g_running;
static volatile int g_gen;   // the start a tunnel's output belongs to: an old reader that ends says nothing
static volatile int g_joined_gen;   // the g_gen a browser joined in: its link works, whatever this PC's DNS says

// MKW Together: up to three browsers, players 2 to 4 (the game's local multiplayer has 4; Orbitals Together's had one).
// Each gets the same encoded picture and sound: one VP8 and one Opus encoder for all, the upload grows with each.
// used: the slot is taken until its client_main ends; active: frames may be sent (cleared when a send fails).
// wait_kf: this browser skips delta frames until the next key frame (it joined, or a frame could not go out at once).
enum { MAX_CLIENTS = 3 };
// pads: a browser sends each of its gamepads (3 at most, packet 0x12 with the pad's index): pad 0, with the keyboard and
// touch controls, is player; pads 1 and 2 get a player of their own at their first button (pad_player, -1 none) and
// give it back after PAD_GONE_NS without a packet (the friend unplugged it).
enum { MAX_PADS = 3 };
#define PAD_GONE_NS 2000000000ull
// h264: the page said its VideoDecoder takes H.264 (its "caps" message). rtt_ms, rtt_rest, fps_rx: its last link report
// (link_report) and the resting round trip stream_rtt_rest keeps for it.
// Each browser has its own encoder on a thread of its own (video_main, 24/12/2026: one encoder for all made every
// browser go to 30 a second when one could not keep up): wake, set by each capture; vthread, joined before the slot is
// free again; gen, one more when its encoder must start again (it joined, said what it decodes or fell behind);
// force_kf, its next picture a key frame; level, how far it stepped down (0: the F1 > Multiplayer quality; then 30 a second
// if that was 60, then one resolution lower at a time); w_now, h_now, fps_now, kbps_now: what its encoder makes now;
// drops: its delta frames its socket could not take at once. The s_* counters are its own, read by its log line.
// view: the picture its encoder takes (webplay_views, the present thread): 0 the whole one, 1 to 4 a player's view of
// a split screen; view_can: the host's option is on (its page shows View); view_pick: its page's View button, 0 its own
// player's view, 1 to 4 player N's view, 5 the whole screen (friends who share a browser while one of them plays on a
// controller of the host's PC are not that browser's player: mkw-test-c227d16 and f16e2ac, 28/12/2026); view_sent:
// what its page was last told (type 10, sent by its encoder thread), 0 nothing yet.
typedef struct {
    SOCKET sock;
    int used, active, player, wait_kf;
    volatile int view, view_can, view_pick, view_sent;
    volatile int h264, rtt_ms, fps_rx, gen, force_kf, level, drops;
    volatile int w_now, h_now, fps_now, kbps_now;
    volatile int s_enc, s_enc_us, s_skip, s_rx, s_kfwait, s_dec, s_drawn, s_queue, s_ms;
    PlatEvent wake;
    int wake_init;
    PlatThread *vthread;
    // the game's rumble for this browser's gamepads (pad 0: also the phone's vibration), sent by the encoder thread
    // (stream_rumble only notes it: the game's thread must not wait on a socket); rum_dirty: a bit per pad to send
    uint16_t rum_low[MAX_PADS], rum_high[MAX_PADS], rum_ms[MAX_PADS];
    volatile int rum_dirty;
    int rtt_rest;
    uint64_t last_input_ns;
    int pad_player[MAX_PADS];
    uint64_t pad_seen_ns[MAX_PADS], pad_refused_ns[MAX_PADS];
    uint8_t pad_told[MAX_PADS];   // the "no free player" notice given for that gamepad: once, not at every retry
} Client;
static Client g_cl[MAX_CLIENTS] = {[0 ... MAX_CLIENTS - 1] = {.sock = INVALID_SOCKET}};
static void video_main(void *arg);   // a browser's own encoder
// Where frames go, counted at each step since the last log line (read and reset there): no frame dropped at the socket
// does not mean none were lost (Orbitals Together, 22/12/2026). Host (the shared thread's "stream: captured" line):
// captures handed over (cap), lost for want of a free buffer (over). Each browser (its own line, the Client's s_*):
// frames encoded (enc) and the time scaling, conversion and encoding took (enc_us), captures it let go by (skip: its
// frame rate, or a newer one came), and from its link reports the video messages received (rx), skipped waiting for a
// key frame (kfwait), given to the decoder (dec), drawn (drawn), the decoder's longest queue (queue) and the time its
// windows covered (ms).
static volatile int s_cap, s_over;
static int take(volatile int *x) { return __atomic_exchange_n(x, 0, __ATOMIC_RELAXED); }
static void add(volatile int *x, int v) { __atomic_fetch_add(x, v, __ATOMIC_RELAXED); }

static int any_active(void) {
    for (int i = 0; i < MAX_CLIENTS; i++)
        if (g_cl[i].active) return 1;
    return 0;
}

static HANDLE g_cf_proc, g_cf_job, g_cf_pipe;

// encoder input, handed over by the present and audio threads. g_wake: the shared thread's (sound, rumble).
static PlatEvent g_wake;
static int g_wake_init;
static PlatMutex g_in_lock = PLAT_MUTEX_INIT;
// The captured pictures, shared by the browsers' encoders: the newest of each picture (g_vf_new: the whole one and
// each player's own view, webplay_views) and those an encoder still reads (refs); the present writes into another
// (writing). One per browser, one newest per picture and one more: a capture never waits. A buffer is allocated at its
// first use: without own views the last four stay empty.
enum { VBUF = MAX_CLIENTS + WEBPLAY_PICS + 1 };
typedef struct { uint8_t *px; size_t cap; int w, h, stride, rgba, refs, writing, view; uint64_t seq, at_ns; } VFrame;
static VFrame g_vf[VBUF];   // g_in_lock
static int g_vf_new[WEBPLAY_PICS] = {-1, -1, -1, -1, -1};   // g_in_lock
static uint64_t g_vf_seq;   // g_in_lock
static uint64_t g_vid_due_ns;   // when the next capture is due (stream_cadence_take), the present's thread
static float g_aring[AUDIO_RING];
static uint64_t g_awr, g_ard;

static void set_state(int s, const char *why) {
    plat_mutex_lock(&g_lock);
    g_state = s;
    snprintf(g_reason, sizeof g_reason, "%s", why ? why : "");
    plat_mutex_unlock(&g_lock);
}

static void notice_text(UiTextId id, const char *arg, int secs) {
    char text[512];
    if (arg) snprintf(text, sizeof text, menu_text(id), arg);
    else snprintf(text, sizeof text, "%s", menu_text(id));
    menu_notice(text, secs);
}

static void fail(const char *why) {
    rt_log("stream: %s", why);
    set_state(WEBPLAY_FAILED, why);
    notice_text(UI_NOTICE_STREAM_FAILED, why, 12);
}

// ---- SHA-1 and Base64 for the WebSocket handshake (RFC 6455), from MTF Recomp

static uint32_t rol32(uint32_t v, int n) { return (v << n) | (v >> (32 - n)); }

static void sha1_digest(const uint8_t *data, size_t len, uint8_t out[20]) {
    uint32_t h[5] = {0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u};
    size_t padded = ((len + 8) / 64 + 1) * 64;
    uint8_t *buf = calloc(1, padded);
    if (!buf) return;
    memcpy(buf, data, len);
    buf[len] = 0x80;
    uint64_t bits = (uint64_t)len * 8;
    for (int i = 0; i < 8; i++) buf[padded - 1 - i] = (uint8_t)(bits >> (i * 8));
    for (size_t off = 0; off < padded; off += 64) {
        uint32_t w[80];
        for (int i = 0; i < 16; i++)
            w[i] = ((uint32_t)buf[off + i * 4] << 24) | ((uint32_t)buf[off + i * 4 + 1] << 16) |
                   ((uint32_t)buf[off + i * 4 + 2] << 8) | buf[off + i * 4 + 3];
        for (int i = 16; i < 80; i++) w[i] = rol32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; i++) {
            uint32_t f, k;
            if (i < 20) f = (b & c) | (~b & d), k = 0x5A827999u;
            else if (i < 40) f = b ^ c ^ d, k = 0x6ED9EBA1u;
            else if (i < 60) f = (b & c) | (b & d) | (c & d), k = 0x8F1BBCDCu;
            else f = b ^ c ^ d, k = 0xCA62C1D6u;
            uint32_t t = rol32(a, 5) + f + e + k + w[i];
            e = d, d = c, c = rol32(b, 30), b = a, a = t;
        }
        h[0] += a, h[1] += b, h[2] += c, h[3] += d, h[4] += e;
    }
    free(buf);
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 4; j++) out[i * 4 + j] = (uint8_t)(h[i] >> (24 - 8 * j));
}

static void base64_encode(const uint8_t *in, size_t len, char *out) {
    static const char tbl[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t j = 0;
    for (size_t i = 0; i < len; i += 3) {
        uint32_t v = ((uint32_t)in[i] << 16) | (i + 1 < len ? (uint32_t)in[i + 1] << 8 : 0) | (i + 2 < len ? in[i + 2] : 0);
        out[j++] = tbl[(v >> 18) & 63];
        out[j++] = tbl[(v >> 12) & 63];
        out[j++] = i + 1 < len ? tbl[(v >> 6) & 63] : '=';
        out[j++] = i + 2 < len ? tbl[v & 63] : '=';
    }
    out[j] = 0;
}

// ---- WebSocket frames

static int send_all(SOCKET s, const uint8_t *buf, size_t len) {
    for (size_t sent = 0; sent < len;) {
        int r = send(s, (const char *)buf + sent, (int)(len - sent), 0);
        if (r <= 0) return -1;
        sent += (size_t)r;
    }
    return 0;
}

static size_t ws_header(uint8_t hdr[10], uint8_t opcode, size_t len) {
    hdr[0] = (uint8_t)(0x80 | (opcode & 0x0f));
    if (len < 126) { hdr[1] = (uint8_t)len; return 2; }
    if (len < 65536) { hdr[1] = 126, hdr[2] = (uint8_t)(len >> 8), hdr[3] = (uint8_t)len; return 4; }
    hdr[1] = 127;
    for (int i = 0; i < 8; i++) hdr[2 + i] = (uint8_t)((uint64_t)len >> ((7 - i) * 8));
    return 10;
}

// A frame to one browser (under g_send_lock). A failed send ends it: shutdown wakes its client_main's recv.
static void ws_send_locked(Client *c, const uint8_t *hdr, size_t hlen, const uint8_t *payload, size_t len) {
    if (!c->active || c->sock == INVALID_SOCKET) return;
    if (send_all(c->sock, hdr, hlen) < 0 || (len && send_all(c->sock, payload, len) < 0))
        c->active = 0, shutdown(c->sock, SD_BOTH);
}

static void ws_send_to(Client *c, uint8_t opcode, const uint8_t *payload, size_t len) {
    uint8_t hdr[10];
    size_t hlen = ws_header(hdr, opcode, len);
    plat_mutex_lock(&g_send_lock);
    ws_send_locked(c, hdr, hlen, payload, len);
    plat_mutex_unlock(&g_send_lock);
}

// A frame to every browser: the sound (each browser's pictures go through send_video_to, its own encoder's).
static void ws_send(uint8_t opcode, const uint8_t *payload, size_t len, int unused) {
    (void)unused;
    uint8_t hdr[10];
    size_t hlen = ws_header(hdr, opcode, len);
    plat_mutex_lock(&g_send_lock);
    for (int i = 0; i < MAX_CLIENTS; i++) ws_send_locked(&g_cl[i], hdr, hlen, payload, len);
    plat_mutex_unlock(&g_send_lock);
}

// ---- the page the friend opens (MTF Recomp's, VP8 and the WebSocket only)
static const char k_page[] =
"<!DOCTYPE html><html lang='en'><head><meta charset='utf-8'>"
"<meta name='viewport' content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no'>"
"<title>MKW Together</title><style>"
"*{box-sizing:border-box;margin:0;padding:0;font-family:system-ui,sans-serif;-webkit-tap-highlight-color:transparent;user-select:none}"
"body{background:#0b0e14;color:#e6edf3;display:flex;flex-direction:column;height:100vh;height:100dvh;overflow:hidden;touch-action:none}"
"#bar{display:flex;flex-wrap:wrap;align-items:center;gap:8px;padding:6px 12px;background:#131924;border-bottom:1px solid #263042;font-size:13px}"
"#bar button{background:#2563eb;color:#fff;border:0;border-radius:6px;padding:6px 10px;cursor:pointer;font-weight:600;font-size:12px}"
"#bar button.sec{background:#334155}#stat{margin-left:auto;color:#94a3b8;font-size:12px}"
"#stage{flex:1;min-height:0;display:flex;align-items:center;justify-content:center;background:#000;position:relative;overflow:hidden}"
"canvas{width:100%;height:100%;object-fit:contain;background:#000}"
"#stats{position:absolute;top:10px;right:12px;background:rgba(0,0,0,.65);padding:5px 9px;border-radius:6px;font:12px ui-monospace,monospace;color:#cbd5e1;pointer-events:none;display:none}"
"#sndHint{position:absolute;top:50%;left:50%;transform:translate(-50%,-50%);background:rgba(37,99,235,.92);color:#fff;padding:12px 18px;border-radius:10px;font-weight:700;font-size:15px;pointer-events:none;text-align:center}"
"#hint{position:absolute;bottom:10px;left:12px;background:rgba(0,0,0,.65);padding:6px 10px;border-radius:6px;font-size:12px;color:#cbd5e1;pointer-events:none}"
"#touchUI{position:absolute;inset:0;pointer-events:none;display:none}"
".tstk{position:absolute;left:22px;bottom:22px;width:136px;height:136px;border-radius:50%;background:rgba(255,255,255,.10);border:2px solid rgba(255,255,255,.28);pointer-events:auto;touch-action:none}"
".tknob{position:absolute;left:50%;top:50%;width:54px;height:54px;margin:-27px 0 0 -27px;border-radius:50%;background:rgba(255,255,255,.45);border:2px solid rgba(255,255,255,.8);pointer-events:none}"
"#tBtns{position:absolute;right:20px;bottom:20px;width:152px;height:152px;pointer-events:none}"
".tb{position:absolute;width:50px;height:50px;border-radius:50%;background:rgba(30,41,59,.68);border:2px solid rgba(255,255,255,.42);color:#fff;font-weight:700;font-size:16px;display:flex;align-items:center;justify-content:center;pointer-events:auto;touch-action:none}"
".tb.on,.tsys.on{background:rgba(59,130,246,.85);border-color:#fff}"
"#tbY{left:51px;top:0}#tbX{left:0;top:51px}#tbB{right:0;top:51px}#tbA{left:51px;bottom:0}"
".tsys{position:absolute;top:14px;height:34px;min-width:48px;padding:0 12px;border-radius:17px;background:rgba(30,41,59,.65);border:1.5px solid rgba(255,255,255,.35);color:#fff;font-weight:700;font-size:14px;display:flex;align-items:center;justify-content:center;pointer-events:auto;touch-action:none}"
// the right stick left of the face buttons; on a phone held upright, above them
"#tStickR{left:auto;right:190px}@media (max-aspect-ratio:1/1){#tStickR{right:28px;bottom:196px}}"
"#tbL{left:22px}#tbR{right:22px}#tbZL{left:22px;top:58px}#tbZR{right:22px;top:58px}#tbMin{left:50%;transform:translateX(-58px)}#tbPlus{left:50%;transform:translateX(10px)}"
"</style></head><body>"
"<div id='bar'><strong>MKW Together</strong>"
"<button id='btnConn'>Reconnect</button><button id='btnAudio' class='sec'>Sound: off</button>"
"<button id='btnTouch' class='sec'>Touch controls</button><button id='btnFs' class='sec'>Full screen</button>"
"<button id='btnStats' class='sec'>Stats</button><button id='btnView' class='sec' style='display:none'>View: mine</button>"
"<span id='stat'>Connecting...</span></div>"
"<div id='stage'><canvas id='cv' width='1280' height='720'></canvas><div id='stats'></div><div id='sndHint'>Click or touch the picture to turn the sound on</div>"
"<div id='hint'>Gamepad (automatic) or keyboard: WASD stick, arrows right stick, J/K/U/I = A/B/Y/X, Q/E = L/R, 1/3 = ZL/ZR, Enter = +, Backspace = -</div>"
"<div id='touchUI'><div id='tStick' class='tstk'><div class='tknob'></div></div>"
"<div id='tStickR' class='tstk'><div class='tknob'></div></div><div id='tBtns'>"
"<div id='tbX' class='tb' data-bit='2'>X</div><div id='tbY' class='tb' data-bit='3'>Y</div>"
"<div id='tbA' class='tb' data-bit='0'>A</div><div id='tbB' class='tb' data-bit='1'>B</div></div>"
"<div id='tbL' class='tsys' data-bit='6'>L</div><div id='tbR' class='tsys' data-bit='7'>R</div>"
"<div id='tbZL' class='tsys' data-bit='8'>ZL</div><div id='tbZR' class='tsys' data-bit='9'>ZR</div>"
"<div id='tbMin' class='tsys' data-bit='11'>-</div><div id='tbPlus' class='tsys' data-bit='10'>+</div></div></div>"
"<script>"
"const statEl=document.getElementById('stat'),cv=document.getElementById('cv'),ctx=cv.getContext('2d',{alpha:false,desynchronized:true});"
"let ws=null,vdec=null,adec=null,actx=null,audioOn=false,nextPlay=0,needKf=true,hostLayout=0,pl={},vcodec='vp8',lagN=0,kfAsk=0;const keys={};"
"function showPl(){const v=Object.keys(pl).sort().map(k=>pl[k]+1);statEl.textContent=v.length>1?'Connected as players '+v.join(', '):'Connected as player '+v[0];}"
"const XB=[0,1,2,3,10,11,4,5,6,7,9,8,14,12,15,13],NIN=[1,0,3,2,10,11,4,5,6,7,9,8,14,12,15,13];"
"function padMap(gp){return hostLayout===1||(hostLayout===0&&/057e|nintendo|pro controller|joy-con/i.test(gp.id))?NIN:XB;}"
// A pad the browser does not map as "standard" (Firefox, some DirectInput and Linux pads) gives its triggers as axes,
// not as buttons 6 and 7: no ZL/ZR, and the right stick read from axes 2-3 could be a trigger stuck at -1 (Orbitals
// Together, 19/12/2026). A trigger axis rests at -1 and a stick axis at 0: the first sample of each axis says which,
// the first two resting low are ZL and ZR, and the sticks are the first four others.
"const rest={};addEventListener('gamepaddisconnected',e=>{delete rest[e.gamepad.index];});"
"function trigAxes(gp){if(gp.mapping==='standard')return null;const r=rest[gp.index]||(rest[gp.index]=gp.axes.slice());"
"const t=[];for(let i=0;i<r.length&&t.length<2;i++)if(r[i]<-0.5)t.push(i);return t;}"
"addEventListener('keydown',e=>{keys[e.code]=1;if(['Space','ArrowUp','ArrowDown','ArrowLeft','ArrowRight'].includes(e.code))e.preventDefault();});"
"addEventListener('keyup',e=>{keys[e.code]=0;});"
"document.getElementById('btnFs').onclick=()=>{const st=document.getElementById('stage');"
"if(!document.fullscreenElement)(st.requestFullscreen||st.webkitRequestFullscreen).call(st);else document.exitFullscreen();};"
"async function setAudio(on){if(on&&!actx)actx=new AudioContext({sampleRate:48000,latencyHint:'interactive'});"
"if(on&&actx.state==='suspended')try{await actx.resume();}catch(_){}"
// on only once the browser lets the sound play: before a gesture it keeps the context suspended
"audioOn=on&&actx.state==='running';soundDone=soundDone||audioOn||!on;"
"document.getElementById('btnAudio').textContent='Sound: '+(audioOn?'on':'off');nextPlay=0;"
"document.getElementById('sndHint').style.display=soundDone?'none':'block';}"
"document.getElementById('btnAudio').onclick=()=>setAudio(!audioOn);"
// the sound comes on at the first click, touch or key on the page that the browser counts as a gesture: browsers play
// nothing before one, and friends did not see the Sound button (24/12/2026). A touch counts when the finger lifts, not
// when it lands (the first version listened to pointerdown, and on a phone the sound stayed off), and a gamepad button
// never counts: until the sound plays, a notice in the picture asks for a click or a touch. Each gesture tries again
// until the browser runs the sound; the Sound button itself toggles it as before.
"let soundDone=false;const firstGesture=e=>{if(soundDone||(e.target&&e.target.id==='btnAudio'))return;setAudio(true);};"
"['pointerup','click','touchend','keydown'].forEach(n=>addEventListener(n,firstGesture,true));"
// the video decoder for the codec the host names (type 8: "vp8", or "avc1..." as an Annex B stream); a key frame first
"function makeVdec(c){if(vdec)try{vdec.close()}catch(_){}needKf=true;vcodec=c;"
"vdec=new VideoDecoder({output:f=>{const w=f.displayWidth,h=f.displayHeight;if(cv.width!==w||cv.height!==h){cv.width=w;cv.height=h;}"
"ctx.drawImage(f,0,0,w,h);f.close();framesRx++;},error:e=>{console.error(e);setTimeout(()=>{makeVdec(vcodec);if(ws&&ws.readyState===1)ws.send('{\"type\":\"kf\"}');},50);}});"
"vdec.configure(c==='vp8'?{codec:c,optimizeForLatency:true}:{codec:c,optimizeForLatency:true,avc:{format:'annexb'}});}"
"function initDecoders(){makeVdec('vp8');"
"if(adec)try{adec.close()}catch(_){}"
"if('AudioDecoder'in window){adec=new AudioDecoder({output:ad=>{if(!audioOn||!actx){ad.close();return;}"
"const ch=ad.numberOfChannels,n=ad.numberOfFrames,buf=actx.createBuffer(ch,n,ad.sampleRate);"
"for(let c=0;c<ch;c++){const t=new Float32Array(n);ad.copyTo(t,{planeIndex:c,format:'f32-planar'});buf.copyToChannel(t,c);}"
"ad.close();const src=actx.createBufferSource();src.buffer=buf;src.connect(actx.destination);const now=actx.currentTime;"
"if(nextPlay<now||nextPlay>now+0.12)nextPlay=now+0.015;src.start(nextPlay);nextPlay+=buf.duration;},error:e=>console.error(e)});"
"adec.configure({codec:'opus',sampleRate:48000,numberOfChannels:2});}}"
// the game's rumble (type 9: pad, heavy and light motors 0-65535, ms; 0 stops) on that gamepad, the same order as
// readInput sends them: vibrationActuator (Chrome, Edge), else hapticActuators (Firefox, behind a setting); pad 0 with
// the touch controls shown and no gamepad: the phone's vibration, which has no strength (on from 15 %). The game sends
// a change up to every 10 ms and renews every 50 ms, and each playEffect cuts the one before: an effect starts again
// only 150 ms after the last one or for a change of a quarter, so it is felt (the first version, 25/12/2026: the
// phone vibrated, no gamepad did). rd: what happened, reported to the host every 10 s ("rumble" message, its log)
"const rp=[{},{},{}],rd={rx:0,play:0,ok:0,cut:0,err:0,e:'',kind:'',id:''};"
"function rumble(k,lo,hi,ms){rd.rx++;const gp=(navigator.getGamepads?[...navigator.getGamepads()]:[]).filter(g=>g&&g.connected).slice(0,3)[k];"
"const s=lo/65535,w=hi/65535,on=ms>0&&(s>0||w>0),t=performance.now(),p=rp[k]||{};try{"
"if(gp){const a=gp.vibrationActuator,h=gp.hapticActuators&&gp.hapticActuators[0];rd.id=String(gp.id).slice(0,60);"
"rd.kind=a&&a.playEffect?'vibrationActuator':h&&h.pulse?'hapticActuators':'none';"
"if(!on){if(p.on){p.on=false;if(a&&a.reset){const r=a.reset();if(r&&r.catch)r.catch(()=>{});}else if(h&&h.pulse)h.pulse(0,0);}return;}"
"if(p.on&&t-p.at<150&&Math.abs(s-p.s)<0.25&&Math.abs(w-p.w)<0.25)return;"
"p.on=true;p.at=t;p.s=s;p.w=w;rp[k]=p;rd.play++;"
"if(a&&a.playEffect){const r=a.playEffect('dual-rumble',{startDelay:0,duration:Math.max(ms,200),strongMagnitude:s,weakMagnitude:w});"
"if(r&&r.then)r.then(v=>{if(v==='preempted')rd.cut++;else rd.ok++;},e=>{rd.err++;rd.e=String(e&&e.name||e).slice(0,40);});}"
"else if(h&&h.pulse)h.pulse(Math.max(s,w),Math.max(ms,200));return;}"
"rd.kind='phone';if(k===0&&showTouch&&navigator.vibrate)navigator.vibrate(on&&Math.max(s,w)>=0.15?ms:0);}"
"catch(e){rd.err++;rd.e=String(e&&e.name||e).slice(0,40);}}"
"setInterval(()=>{if(!rd.rx||!ws||ws.readyState!==1)return;ws.send(JSON.stringify(Object.assign({type:'rumble'},rd)));"
"rd.rx=rd.play=rd.ok=rd.cut=rd.err=0;},10000);"
"function onMedia(ab){const u=new Uint8Array(ab),dv=new DataView(ab),t=u[0];"
"if(t===1){const kf=(u[1]&1)===1,ts=dv.getUint32(6,true)*1000;if(!vdec||vdec.state!=='configured')return;cRx++;"
// a decoder behind by more than 20 frames (a third of a second at 60) skips to the next key frame, asked for at once;
// the third time the host goes back to 30 a second ("slow"). Firefox's H.264 decoder does not keep up with 1080p at
// 60: its queue grew to 320 frames, 5 s late (MKW Together, 24/12/2026; Orbitals Together, 278 frames)
"if(!kf&&vdec.decodeQueueSize>20){if(!needKf){needKf=true;lagN++;const n=performance.now();"
"if(n-kfAsk>500&&ws&&ws.readyState===1){kfAsk=n;ws.send('{\"type\":\"kf\"}');}"
"if(lagN===3&&ws&&ws.readyState===1)ws.send('{\"type\":\"slow\"}');}cKf++;return;}"
"if(needKf&&!kf){cKf++;return;}needKf=false;vdec.decode(new EncodedVideoChunk({type:kf?'key':'delta',timestamp:ts,data:u.subarray(10)}));"
"cDec++;if(vdec.decodeQueueSize>cQ)cQ=vdec.decodeQueueSize;}"
"else if(t===2&&adec&&adec.state==='configured'&&audioOn){adec.decode(new EncodedAudioChunk({type:'key',timestamp:dv.getUint32(4,true)*1000,data:u.subarray(8)}));}"
"else if(t===3){hostLayout=u[2];pl={0:u[1]};showPl();if(viewPick)sendView();}"
// type 10: whether the host's option is on, and the view this browser gets now (0: the whole screen). The View button
// shows while it is on, or while the friend picked something
"else if(t===10){viewCan=u[1]===1;showView();}"
"else if(t===5){pl[u[1]]=u[2];showPl();}else if(t===6){delete pl[u[1]];showPl();}"
"else if(t===7){lastRtt=Math.max(1,Math.round(performance.now()-dv.getFloat64(1,true)));"
"statsEl.textContent=lastRtt+' ms \u00b7 '+fpsRx+' fps \u00b7 '+(dv.getUint32(9,true)/1000).toFixed(1)+' Mb/s \u00b7 '+dv.getUint16(15,true)+'p \u00b7 '+(vcodec==='vp8'?'VP8':'H.264');}"
"else if(t===9){rumble(u[1],dv.getUint16(2,true),dv.getUint16(4,true),dv.getUint16(6,true));}"
"else if(t===8){lagN=0;makeVdec(new TextDecoder().decode(u.subarray(3,3+u[2])));}"
"else if(t===4){statEl.textContent='The game has no free player: every player already has a controller, or three friends are in';}}"
"function connect(){if(ws){ws.close();ws=null;}lagN=0;"
"if(!('VideoDecoder'in window)){statEl.textContent='This browser cannot decode the stream: use Chrome, Edge or Firefox';return;}"
"initDecoders();const cur=new WebSocket((location.protocol==='https:'?'wss://':'ws://')+location.host+'/ws');"
"ws=cur;ws.binaryType='arraybuffer';ws.onopen=()=>{statEl.textContent='Connected, waiting for the picture...';"
// what this browser decodes: the host sends H.264 from the GPU when every browser can, VP8 otherwise
"VideoDecoder.isConfigSupported({codec:'avc1.42E01F',optimizeForLatency:true}).then(r=>!!r.supported,()=>false)"
".then(h=>{if(ws===cur&&cur.readyState===1)cur.send(JSON.stringify({type:'caps',h264:h?1:0}));});};"
"ws.onclose=e=>{if(ws!==cur)return;statEl.textContent='Disconnected, reconnecting...';setTimeout(()=>{if(ws===cur)connect();},1500);};"
"ws.onmessage=ev=>{if(typeof ev.data!=='string')onMedia(ev.data);};}"
"document.getElementById('btnConn').onclick=connect;"
"let tBits=0,tTap=0,tTicks=0;const tS=[[0,0],[0,0]];"
"const touchEl=document.getElementById('touchUI'),hintEl=document.getElementById('hint'),btnT=document.getElementById('btnTouch');"
"const coarse=matchMedia('(pointer:coarse)').matches;let showTouch=coarse;"
"function syncTouch(){touchEl.style.display=showTouch?'block':'none';hintEl.style.display=coarse?'none':'block';btnT.textContent='Touch controls: '+(showTouch?'on':'off');}"
"btnT.onclick=()=>{showTouch=!showTouch;syncTouch();};syncTouch();addEventListener('contextmenu',e=>e.preventDefault());"
"addEventListener('gamepadconnected',()=>{if(showTouch){showTouch=false;syncTouch();}});"
// the two touch sticks: the left one drives (left stick), the right one is the right stick (Orbitals Together,
// 19/12/2026: ZL, ZR and this stick were missing from the touch controls)
"['tStick','tStickR'].forEach((id,k)=>{const el=document.getElementById(id),knob=el.firstChild;let pid=null;"
"const upd=(cx,cy)=>{const r=el.getBoundingClientRect(),mx=r.left+r.width/2,my=r.top+r.height/2,rad=r.width*0.42;"
"let dx=cx-mx,dy=cy-my,d=Math.hypot(dx,dy);if(d>rad){dx=dx*rad/d;dy=dy*rad/d;}knob.style.transform='translate('+dx+'px,'+dy+'px)';"
"tS[k][0]=(dx/rad*32767)|0;tS[k][1]=(-dy/rad*32767)|0;};"
"el.addEventListener('pointerdown',e=>{e.preventDefault();pid=e.pointerId;el.setPointerCapture(e.pointerId);upd(e.clientX,e.clientY);});"
"el.addEventListener('pointermove',e=>{if(e.pointerId===pid)upd(e.clientX,e.clientY);});"
"const end=e=>{if(e.pointerId===pid){pid=null;tS[k][0]=tS[k][1]=0;knob.style.transform='';}};"
"el.addEventListener('pointerup',end);el.addEventListener('pointercancel',end);});"
"document.querySelectorAll('#touchUI [data-bit]').forEach(el=>{const bit=1<<(+el.dataset.bit),ids=new Set();"
"el.addEventListener('pointerdown',e=>{e.preventDefault();ids.add(e.pointerId);el.setPointerCapture(e.pointerId);tBits|=bit;tTap|=bit;tTicks=3;el.classList.add('on');});"
"const up=e=>{if(ids.delete(e.pointerId)&&!ids.size){tBits&=~bit;el.classList.remove('on');}};"
"el.addEventListener('pointerup',up);el.addEventListener('pointercancel',up);});"
"function readInput(){let b=tBits|tTap,lx=tS[0][0],ly=tS[0][1],rx=tS[1][0],ry=tS[1][1];if(tTicks>0&&--tTicks===0)tTap=0;"
"if(keys.KeyJ)b|=1;if(keys.KeyK)b|=2;if(keys.KeyI)b|=4;if(keys.KeyU)b|=8;if(keys.KeyQ)b|=64;if(keys.KeyE)b|=128;"
"if(keys.Digit1)b|=256;if(keys.Digit3)b|=512;if(keys.Enter)b|=1024;if(keys.Backspace)b|=2048;"
"if(keys.KeyA)lx=-32767;if(keys.KeyD)lx=32767;if(keys.KeyW)ly=32767;if(keys.KeyS)ly=-32767;"
"if(keys.ArrowLeft)rx=-32767;if(keys.ArrowRight)rx=32767;if(keys.ArrowUp)ry=32767;if(keys.ArrowDown)ry=-32767;"
"const gps=(navigator.getGamepads?[...navigator.getGamepads()]:[]).filter(g=>g&&g.connected).slice(0,3);"
"const s=[b,lx,ly,rx,ry];if(gps[0])gpRead(gps[0],s);const out=[s];"
"for(let k=1;k<gps.length;k++){const e=[0,0,0,0,0];gpRead(gps[k],e);out.push(e);}return out;}"
"function gpRead(gp,s){const map=padMap(gp),tr=trigAxes(gp),ax=tr?[...gp.axes.keys()].filter(i=>!tr.includes(i)):[0,1,2,3];"
"for(let i=0;i<map.length;i++)if(gp.buttons[map[i]]&&gp.buttons[map[i]].pressed)s[0]|=1<<i;"
"if(tr){if(tr.length>0&&gp.axes[tr[0]]>-0.5)s[0]|=256;if(tr.length>1&&gp.axes[tr[1]]>-0.5)s[0]|=512;}"
"if(ax.length>=2&&ax[1]<gp.axes.length){const x=gp.axes[ax[0]],y=-gp.axes[ax[1]];if(Math.abs(x)>0.08)s[1]=(x*32767)|0;if(Math.abs(y)>0.08)s[2]=(y*32767)|0;}"
"if(ax.length>=4&&ax[3]<gp.axes.length){const x=gp.axes[ax[2]],y=-gp.axes[ax[3]];if(Math.abs(x)>0.08)s[3]=(x*32767)|0;if(Math.abs(y)>0.08)s[4]=(y*32767)|0;}}"
// once a second: frames decoded, and the link report the host answers (its round trip, rate and size on the page)
"let framesRx=0,fpsRx=0,lastRtt=0,cRx=0,cKf=0,cDec=0,cQ=0,cT=performance.now();const statsEl=document.getElementById('stats');"
"document.getElementById('btnStats').onclick=()=>{statsEl.style.display=statsEl.style.display==='block'?'none':'block';};"
// View: the player's own view or the whole screen, the friend's choice for this browser (friends who watch one screen
// together, one of them on a controller of the host's PC: 28/12/2026)
// each press: mine, the whole screen, player 1, 2, 3, 4, then mine again (viewPick: 0 mine, 1-4 a player, 5 whole)
"let viewPick=0,viewCan=false;const btnView=document.getElementById('btnView'),viewNext=[5,2,3,4,0,1];"
"function showView(){btnView.style.display=viewCan||viewPick?'':'none';"
"btnView.textContent='View: '+(viewPick===0?'mine':viewPick===5?'whole screen':'player '+viewPick);}"
"function sendView(){if(ws&&ws.readyState===1)ws.send(JSON.stringify({type:'view',pick:viewPick}));}"
"btnView.onclick=()=>{viewPick=viewNext[viewPick];showView();sendView();};"
// the window's counts go with it, and its length (a timer does not fire every 1000 ms exactly), then start again
"setInterval(()=>{const now=performance.now(),ms=Math.min(65535,Math.round(now-cT)),c=[cRx,cKf,cDec,framesRx,cQ,ms];cT=now;"
"fpsRx=Math.round(framesRx*1000/Math.max(ms,1));framesRx=cRx=cKf=cDec=cQ=0;if(!ws||ws.readyState!==1)return;"
"const buf=new ArrayBuffer(25),dv=new DataView(buf);dv.setUint8(0,0x13);dv.setFloat64(1,now,true);"
"dv.setUint16(9,Math.min(lastRtt,65535),true);dv.setUint16(11,fpsRx,true);c.forEach((v,i)=>dv.setUint16(13+2*i,Math.min(v,65535),true));ws.send(buf);},1000);"
"setInterval(()=>{if(!ws||ws.readyState!==1)return;readInput().forEach((s,k)=>{const buf=new ArrayBuffer(14),dv=new DataView(buf);"
"dv.setUint8(0,0x12);dv.setUint8(1,k);dv.setUint32(2,s[0]>>>0,true);dv.setInt16(6,s[1],true);dv.setInt16(8,s[2],true);"
"dv.setInt16(10,s[3],true);dv.setInt16(12,s[4],true);ws.send(buf);});},8);"
"setInterval(()=>{if(ws&&ws.readyState===1)ws.send('{\"type\":\"ping\"}');},25000);connect();"
"</script></body></html>";

// ---- the browser's connection

static int recv_exact(SOCKET s, uint8_t *buf, size_t len) {
    for (size_t got = 0; got < len;) {
        int r = recv(s, (char *)buf + got, (int)(len - got), 0);
        if (r <= 0) return -1;
        got += (size_t)r;
    }
    return 0;
}

// A pad's player, said to the page (5: pad, player) or taken back (6: pad).
static void pad_tell(Client *c, int pad, int player) {
    uint8_t m[3] = {player >= 0 ? 5 : 6, (uint8_t)pad, (uint8_t)(player >= 0 ? player : 0)};
    ws_send_to(c, 0x2, m, player >= 0 ? 3 : 2);
}

// The browser's packets: 0x11 (13 bytes, Orbitals Together's page: pad 0) or 0x12 (14 bytes: the pad's index first),
// then the buttons in nn::hid's order (input_map.h B_A..B_DOWN) and the two sticks.
static void apply_input(Client *c, const uint8_t *buf, size_t len) {
    int pad = 0;
    if (len >= 14 && buf[0] == 0x12) pad = buf[1], buf += 1;
    else if (len < 13 || buf[0] != 0x11) return;
    if (pad >= MAX_PADS) return;
    uint32_t b;
    int16_t v[4];
    memcpy(&b, buf + 1, 4);
    memcpy(v, buf + 5, 8);
    uint64_t now = plat_now_ns();
    c->last_input_ns = now;
    if (pad == 0) { input_remote_pad(c->player, b & 0xffffu, v[0], v[1], v[2], v[3]); return; }
    int p = c->pad_player[pad];
    if (p < 0) {   // a second or third gamepad: a player at its first button, the game's 4 at most
        if (!(b & 0xffffu) || now - c->pad_refused_ns[pad] < PAD_GONE_NS) return;
        p = input_remote_attach();
        if (p < 0 || p >= 4) {
            if (p >= 0) input_remote_detach(p);
            c->pad_refused_ns[pad] = now;
            // tried again every PAD_GONE_NS while its buttons are pressed: said once (25/12/2026: a phone's second
            // gamepad, four players in, put the notice on the host's screen every 2 s)
            if (!c->pad_told[pad]) {
                c->pad_told[pad] = 1;
                rt_log("stream: gamepad %d of the browser of player %d: no free player", pad + 1, c->player + 1);
                notice_text(UI_NOTICE_STREAM_FULL, NULL, 6);
            }
            return;
        }
        c->pad_player[pad] = p;
        rt_log("stream: gamepad %d of the browser of player %d joined as player %d", pad + 1, c->player + 1, p + 1);
        notice_text(UI_NOTICE_STREAM_JOINED, NULL, 6);
        pad_tell(c, pad, p);
    }
    c->pad_seen_ns[pad] = now;
    input_remote_pad(p, b & 0xffffu, v[0], v[1], v[2], v[3]);
}

// The browser's link report, once a second: 0x13, its clock (ms, f64), its last round trip (ms) and the frames it drew a
// second, then, over that window, the video messages received, skipped waiting for a key frame, given to the decoder
// and drawn, the decoder's longest queue and the window's length (ms), all u16 (25 bytes). Answered at once with type
// 7: that clock back (the round trip), the rate and the size.
static void link_report(Client *c, const uint8_t *buf, size_t len) {
    if (len < 13) return;
    uint16_t rtt, fps;
    memcpy(&rtt, buf + 9, 2), memcpy(&fps, buf + 11, 2);
    c->rtt_ms = rtt, c->fps_rx = fps;
    if (len >= 25) {
        uint16_t v[6];
        memcpy(v, buf + 13, sizeof v);
        add(&c->s_rx, v[0]), add(&c->s_kfwait, v[1]), add(&c->s_dec, v[2]), add(&c->s_drawn, v[3]), add(&c->s_ms, v[5]);
        if (v[4] > c->s_queue) c->s_queue = v[4];
    }
    uint8_t out[17];
    uint32_t kbps = (uint32_t)c->kbps_now;
    uint16_t w = (uint16_t)c->w_now, h = (uint16_t)c->h_now;
    out[0] = 7;
    memcpy(out + 1, buf + 1, 8), memcpy(out + 9, &kbps, 4), memcpy(out + 13, &w, 2), memcpy(out + 15, &h, 2);
    ws_send_to(c, 0x2, out, sizeof out);
}

// The extra gamepads that sent nothing for PAD_GONE_NS (all of them with gone set): their players freed.
static void pads_expire(Client *c, int gone) {
    uint64_t now = plat_now_ns();
    for (int k = 1; k < MAX_PADS; k++) {
        int p = c->pad_player[k];
        if (p < 0 || (!gone && now - c->pad_seen_ns[k] < PAD_GONE_NS)) continue;
        input_remote_detach(p);
        c->pad_player[k] = -1;
        rt_log("stream: gamepad %d of the browser of player %d left (player %d free)", k + 1, c->player + 1, p + 1);
        if (!gone) pad_tell(c, k, -1);
    }
}

static void client_main(void *arg) {
    Client *c = arg;
    SOCKET s = c->sock;
    // the host's layout (F1 > Controls > Button layout): 1 Nintendo, 2 Xbox, 0 automatic (the page reads the pad's
    // name: Nintendo's controllers by position, every other one by label, as input.c does for local pads)
    const char *lay = cfg_value("MKW_PAD_LAYOUT");
    uint8_t hello[3] = {3, (uint8_t)c->player, (uint8_t)(!strcmp(lay, "nintendo") ? 1 : !strcmp(lay, "xbox") ? 2 : 0)};
    ws_send_to(c, 0x2, hello, sizeof hello);
    uint8_t *buf = malloc(8192);
    while (buf && g_running && c->active) {
        uint8_t h[2], mask[4] = {0};
        if (recv_exact(s, h, 2) < 0) break;
        uint8_t op = h[0] & 0x0f;
        uint64_t len = h[1] & 0x7f;
        if (len == 126) {
            uint8_t e[2];
            if (recv_exact(s, e, 2) < 0) break;
            len = (uint64_t)e[0] << 8 | e[1];
        } else if (len == 127) {
            uint8_t e[8];
            if (recv_exact(s, e, 8) < 0) break;
            len = 0;
            for (int i = 0; i < 8; i++) len = len << 8 | e[i];
        }
        if ((h[1] & 0x80) && recv_exact(s, mask, 4) < 0) break;
        if (len >= 8192 || (len && recv_exact(s, buf, (size_t)len) < 0)) break;
        for (uint64_t i = 0; i < len; i++) buf[i] ^= mask[i & 3];
        buf[len] = 0;
        if (op == 0x8) break;
        if (op == 0x9) { ws_send_to(c, 0xA, buf, (size_t)len); continue; }
        if (op == 0x1) {
            if (strstr((const char *)buf, "\"kf\"")) c->wait_kf = 1, c->force_kf = 1;
            // its decoder fell behind three times: this browser alone one level down (client_quality), the others not
            if (strstr((const char *)buf, "\"slow\"")) {
                StreamQuality top = quality(), was = stream_level(top, c->level), now = stream_level(top, c->level + 1);
                if (now.w != was.w || now.fps != was.fps) {
                    c->level++;
                    add(&c->gen, 1);
                    plat_event_set(&c->wake);
                    rt_log("stream: the browser of player %d falls behind: %dx%d, %d a second for it (level %d)",
                           c->player + 1, now.w, now.h, now.fps, c->level);
                }
            }
            if (strstr((const char *)buf, "\"type\":\"rumble\"")) {   // the page's rumble report, every 10 s
                char line[300];
                size_t n = 0;
                for (const char *q = (const char *)buf; *q && n < sizeof line - 1; q++)   // printable ASCII only
                    if (*q >= 32 && *q < 127) line[n++] = *q;
                line[n] = 0;
                rt_log("stream: the browser of player %d: rumble %s", c->player + 1, line);
                continue;
            }
            if (strstr((const char *)buf, "\"type\":\"view\"")) {   // its View button: {"type":"view","pick":N}
                const char *q = strstr((const char *)buf, "\"pick\":");
                int pick = q ? atoi(q + 7) : 0;
                c->view_pick = pick >= 0 && pick <= 5 ? pick : 0;
                if (c->view_pick == 5) rt_log("stream: the browser of player %d chose the whole screen", c->player + 1);
                else if (c->view_pick) rt_log("stream: the browser of player %d chose player %d's view", c->player + 1, c->view_pick);
                else rt_log("stream: the browser of player %d chose its own player's view", c->player + 1);
                continue;
            }
            if (strstr((const char *)buf, "\"caps\"")) {   // what the page's VideoDecoder takes
                c->h264 = strstr((const char *)buf, "\"h264\":1") != NULL;
                add(&c->gen, 1);
                plat_event_set(&c->wake);
                rt_log("stream: the browser of player %d %s H.264", c->player + 1, c->h264 ? "decodes" : "does not decode");
            }
            continue;
        }
        if ((op == 0x2 || op == 0x0) && len && buf[0] == 0x13) link_report(c, buf, (size_t)len);
        else if (op == 0x2 || op == 0x0) apply_input(c, buf, (size_t)len), pads_expire(c, 0);
    }
    free(buf);
    pads_expire(c, 1);
    int player = c->player;
    input_remote_detach(player);
    plat_mutex_lock(&g_send_lock);
    c->active = 0;
    plat_mutex_unlock(&g_send_lock);
    plat_event_set(&c->wake);   // its encoder sees it gone and ends
    if (c->vthread) plat_thread_join(c->vthread), c->vthread = NULL;
    plat_mutex_lock(&g_send_lock);
    closesocket(c->sock);
    c->sock = INVALID_SOCKET;
    c->used = 0;   // last: the slot may be taken again
    plat_mutex_unlock(&g_send_lock);
    rt_log("stream: the browser of player %d left", player + 1);
    notice_text(UI_NOTICE_STREAM_LEFT, NULL, 5);
}

static const char *find_ci(const char *hay, const char *needle) {
    for (size_t n = strlen(needle); *hay; hay++)
        if (!_strnicmp(hay, needle, n)) return hay;
    return NULL;
}

static void reply(SOCKET s, const char *status, const char *type, const char *body, size_t len) {
    char hdr[256];
    int n = snprintf(hdr, sizeof hdr, "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\nCache-Control: no-store\r\n"
                     "Connection: close\r\n\r\n", status, type, len);
    send_all(s, (const uint8_t *)hdr, (size_t)n);
    if (len) send_all(s, (const uint8_t *)body, len);
    closesocket(s);
}

static void handle_conn(SOCKET s) {
    DWORD to = 2000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&to, sizeof to);
    char req[4096];
    int total = 0;
    while (total < (int)sizeof req - 1) {
        int n = recv(s, req + total, (int)sizeof req - 1 - total, 0);
        if (n <= 0) break;
        req[total += n] = 0;
        if (strstr(req, "\r\n\r\n")) break;
    }
    if (total <= 0) { closesocket(s); return; }
    if (!find_ci(req, "Upgrade: websocket")) {
        reply(s, "200 OK", "text/html; charset=utf-8", k_page, sizeof k_page - 1);
        return;
    }
    const char *k = find_ci(req, "Sec-WebSocket-Key:");
    if (!k) { closesocket(s); return; }
    k += 18;
    while (*k == ' ' || *k == '\t') k++;
    char key[128];
    size_t ki = 0;
    while (k[ki] && k[ki] != '\r' && k[ki] != '\n' && ki < 64) key[ki] = k[ki], ki++;
    snprintf(key + ki, sizeof key - ki, "%s", "258EAFA5-E914-47DA-95CA-C5AB0DC85B11");
    uint8_t digest[20];
    char accept[64];
    sha1_digest((const uint8_t *)key, strlen(key), digest);
    base64_encode(digest, 20, accept);
    to = 0;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&to, sizeof to);
    to = 1500;
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char *)&to, sizeof to);
    int one = 1;
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char *)&one, sizeof one);
    char resp[256];
    int rl = snprintf(resp, sizeof resp, "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                      "Sec-WebSocket-Accept: %s\r\n\r\n", accept);
    send_all(s, (const uint8_t *)resp, (size_t)rl);
    Client *c = NULL;
    plat_mutex_lock(&g_send_lock);
    for (int i = 0; !c && i < MAX_CLIENTS; i++)
        if (!g_cl[i].used) c = &g_cl[i], c->used = 1;
    plat_mutex_unlock(&g_send_lock);
    // the first player without a controller (player 2 with one local controller), while a slot is free
    int p = c ? input_remote_attach() : -1;
    if (p < 0) {
        if (c) {
            plat_mutex_lock(&g_send_lock);
            c->used = 0;
            plat_mutex_unlock(&g_send_lock);
        }
        uint8_t full[2] = {4, 0};
        uint8_t hdr[10];
        size_t hl = ws_header(hdr, 0x2, sizeof full);
        send_all(s, hdr, hl);
        send_all(s, full, sizeof full);
        closesocket(s);
        rt_log("stream: a browser connected, but %s", c ? "the game has no free player (every player has a controller)"
                                                       : "three browsers are in already");
        notice_text(UI_NOTICE_STREAM_FULL, NULL, 8);
        return;
    }
    plat_mutex_lock(&g_send_lock);
    // its encoder's wake-up before it counts as in: a capture wakes every browser that is in
    if (!c->wake_init) plat_event_init(&c->wake, 0, 0), c->wake_init = 1;
    c->sock = s, c->active = 1, c->player = p, c->view = c->view_can = c->view_pick = c->view_sent = 0, c->wait_kf = 1, c->last_input_ns = plat_now_ns();
    c->h264 = c->level = c->drops = 0, c->rtt_ms = c->fps_rx = c->rtt_rest = 0, c->rum_dirty = 0, c->force_kf = 1;
    c->w_now = c->h_now = c->fps_now = c->kbps_now = 0;
    c->s_enc = c->s_enc_us = c->s_skip = c->s_rx = c->s_kfwait = c->s_dec = c->s_drawn = c->s_queue = c->s_ms = 0;
    add(&c->gen, 1);
    for (int k = 0; k < MAX_PADS; k++) c->pad_player[k] = -1, c->pad_seen_ns[k] = c->pad_refused_ns[k] = 0, c->pad_told[k] = 0;
    plat_mutex_unlock(&g_send_lock);
    g_joined_gen = g_gen;
    rt_log("stream: a browser joined as player %d", p + 1);
    notice_text(UI_NOTICE_STREAM_JOINED, NULL, 6);
    // its own encoder first (client_main joins it when the browser leaves), then the thread that reads the browser
    c->vthread = plat_thread_new(video_main, c, "stream video");
    if (!c->vthread || !plat_thread_spawn(client_main, c, "stream client", 0)) {
        rt_log("stream: no thread for the browser of player %d", p + 1);
        plat_mutex_lock(&g_send_lock);
        c->active = 0;
        plat_mutex_unlock(&g_send_lock);
        if (c->vthread) plat_event_set(&c->wake), plat_thread_join(c->vthread), c->vthread = NULL;
        input_remote_detach(p);
        plat_mutex_lock(&g_send_lock);
        closesocket(s);
        c->sock = INVALID_SOCKET, c->active = 0, c->used = 0;
        plat_mutex_unlock(&g_send_lock);
    }
}

static void server_main(void *arg) {
    (void)arg;
    while (g_running) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(g_listen, &fds);
        struct timeval tv = {0, 100000};
        if (select(0, &fds, NULL, NULL, &tv) > 0) {
            SOCKET c = accept(g_listen, NULL, NULL);
            if (c != INVALID_SOCKET) handle_conn(c);
        }
    }
}

// ---- the encoder: the newest picture as H.264 or VP8, the sound as 20 ms Opus frames

static void to_i420(const uint8_t *px, int stride, int w, int h, int rgba, vpx_image_t *img) {
    int ri = rgba ? 0 : 2, bi = rgba ? 2 : 0;
    uint8_t *Y = img->planes[VPX_PLANE_Y], *U = img->planes[VPX_PLANE_U], *V = img->planes[VPX_PLANE_V];
    for (int y = 0; y < h; y++) {
        const uint8_t *row = px + (size_t)y * stride;
        uint8_t *yr = Y + (size_t)y * img->stride[VPX_PLANE_Y];
        for (int x = 0; x < w; x++) {   // BT.601 full range, as MTF Recomp's
            int r = row[x * 4 + ri], g = row[x * 4 + 1], b = row[x * 4 + bi];
            yr[x] = (uint8_t)((77 * r + 150 * g + 29 * b + 128) >> 8);
        }
        if ((y & 1) || y + 1 >= h) continue;
        const uint8_t *r2 = row + stride;
        uint8_t *ur = U + (size_t)(y >> 1) * img->stride[VPX_PLANE_U], *vr = V + (size_t)(y >> 1) * img->stride[VPX_PLANE_V];
        for (int x = 0; x + 1 < w; x += 2) {
            int r = (row[x * 4 + ri] + row[x * 4 + 4 + ri] + r2[x * 4 + ri] + r2[x * 4 + 4 + ri]) >> 2;
            int g = (row[x * 4 + 1] + row[x * 4 + 5] + r2[x * 4 + 1] + r2[x * 4 + 5]) >> 2;
            int b = (row[x * 4 + bi] + row[x * 4 + 4 + bi] + r2[x * 4 + bi] + r2[x * 4 + 4 + bi]) >> 2;
            int u = ((-43 * r - 85 * g + 128 * b + 128) >> 8) + 128, v = ((128 * r - 107 * g - 21 * b + 128) >> 8) + 128;
            ur[x >> 1] = (uint8_t)(u < 0 ? 0 : u > 255 ? 255 : u);
            vr[x >> 1] = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v);
        }
    }
}

// Type 8 to one browser: the codec its next pictures come in, as WebCodecs names it ("vp8", "avc1.42E01F"): its page
// sets its decoder up again and waits for a key frame.
static void send_codec_to(Client *c, const char *codec) {
    uint8_t msg[40];
    size_t n = strlen(codec);
    if (n > sizeof msg - 3) return;
    msg[0] = 8, msg[1] = (uint8_t)(codec[0] == 'a'), msg[2] = (uint8_t)n;
    memcpy(msg + 3, codec, n);
    ws_send_to(c, 0x2, msg, 3 + n);
}

// A picture to one browser. A delta frame is dropped when its socket cannot take it at once (a slow link): that browser
// then waits for its next key frame, which its encoder makes next, so its picture catches up instead of falling behind.
static void send_video_to(Client *c, int kf, int w, int h, const uint8_t *data, size_t sz, int h264) {
    uint8_t *msg = malloc(10 + sz);
    if (!msg) return;
    uint16_t ww = (uint16_t)w, hh = (uint16_t)h;
    uint32_t ts = (uint32_t)(plat_now_ns() / 1000000ull);
    msg[0] = 1, msg[1] = (uint8_t)((kf ? 1 : 0) | (h264 ? 2 : 0));   // bit 1: H.264, else VP8
    memcpy(msg + 2, &ww, 2), memcpy(msg + 4, &hh, 2), memcpy(msg + 6, &ts, 4), memcpy(msg + 10, data, sz);
    uint8_t hdr[10];
    size_t hlen = ws_header(hdr, 0x2, 10 + sz);
    plat_mutex_lock(&g_send_lock);
    if (c->active && c->sock != INVALID_SOCKET && !(!kf && c->wait_kf)) {
        fd_set wr;
        struct timeval tv = {0, 0};
        FD_ZERO(&wr);
        FD_SET(c->sock, &wr);
        if (!kf && select(0, NULL, &wr, NULL, &tv) <= 0) c->wait_kf = 1, c->force_kf = 1, add(&c->drops, 1);
        else {
            ws_send_locked(c, hdr, hlen, msg, 10 + sz);
            if (kf) c->wait_kf = 0;
        }
    }
    plat_mutex_unlock(&g_send_lock);
    free(msg);
}

// H.264 access units from h264_encode: the codec line before the first key frame, nothing before it.
typedef struct { Client *c; int w, h, announce; } H264Send;
static void h264_send(void *user, int key, const uint8_t *data, size_t size) {
    H264Send *hs = user;
    if (hs->announce) {
        if (!key) return;
        char codec[16];
        if (!h264_codec_string(data, size, codec)) snprintf(codec, sizeof codec, "avc1.42E01F");
        send_codec_to(hs->c, codec);
        rt_log("stream: H.264 to the browser of player %d as %s", hs->c->player + 1, codec);
        hs->announce = 0;
    }
    send_video_to(hs->c, key, hs->w, hs->h, data, size, 1);
}

// The newest capture of picture view, held (refs) while an encoder reads it; -1 when there is none newer than seq (the
// captures of every picture count up together: a view taken again after the whole picture starts from a new one).
static int frame_take(uint64_t seq, int view) {
    if (view < 0 || view >= WEBPLAY_PICS) view = 0;
    plat_mutex_lock(&g_in_lock);
    int i = g_vf_new[view];
    if (i >= 0 && g_vf[i].seq > seq) g_vf[i].refs++;
    else i = -1;
    plat_mutex_unlock(&g_in_lock);
    return i;
}

static void frame_release(int i) {
    if (i < 0) return;
    plat_mutex_lock(&g_in_lock);
    g_vf[i].refs--;
    plat_mutex_unlock(&g_in_lock);
}

// One browser's encoder (its own thread, while it is in): the newest capture at its own frame rate (a cadence on the
// capture times), scaled to its own size, as H.264 when its page decodes it and the PC has a hardware encoder, VP8
// otherwise, at a rate that follows its own round trip (stream_rate.c). Every 10 s its "stream: player N:" lines.
static void video_main(void *arg) {
    Client *c = arg;
    vpx_codec_ctx_t vpx;
    vpx_image_t img;
    vpx_codec_enc_cfg_t cfg;
    int vpx_ok = 0, codec = 0, w = 0, h = 0, fps = 0, target = 0, gen = -1, asked_w = 0, asked_h = 0;
    int h264_off = !strcmp(cfg_value("MKW_STREAM_CODEC"), "vp8");
    uint64_t pts = 0, seq = 0, due = 0, next_rate_ns = 0, since_ns = plat_now_ns();
    H264Enc *h264 = NULL;
    H264Send hs = {c, 0, 0, 0};
    uint8_t *nv12 = NULL, *small = NULL;
    size_t nv12_cap = 0, small_cap = 0;
    StreamRate st = {0};
    int last_drops = 0, tick = 0, tick_drops = 0, logged = 0;
    while (g_running && c->active) {
        plat_event_wait_ns(&c->wake, 100000000ull);
        int tell = 1 + (c->view_can << 8 | c->view);   // its page's View button, told here: never on the present thread
        if (tell != c->view_sent) {
            uint8_t m[3] = {10, (uint8_t)(c->view_can != 0), (uint8_t)c->view};
            c->view_sent = tell;
            ws_send_to(c, 0x2, m, sizeof m);
        }
        StreamQuality top = quality();
        // a new size chosen in F1 > Multiplayer: the browser starts again from it, 60 a second tried again (at 720p Firefox
        // keeps up where it did not at 1080p; the owner's test of 24/12/2026 stayed at 30 after going down)
        if (asked_w && (top.w != asked_w || top.h != asked_h) && c->level) {
            c->level = 0;
            rt_log("stream: %dx%d chosen: the browser of player %d starts again from it", top.w, top.h, c->player + 1);
        }
        asked_w = top.w, asked_h = top.h;
        StreamQuality q = stream_level(top, c->level);
        int fi = frame_take(seq, c->view);
        if (fi < 0) continue;
        VFrame f = g_vf[fi];   // its size and buffer stay while it is held
        seq = f.seq;
        if (!stream_cadence_take(&due, f.at_ns, q.fps)) { frame_release(fi), add(&c->s_skip, 1); continue; }
        int want = !h264_off && c->h264 ? 2 : 1;
        int ow, oh;   // never larger than the capture, of its shape (an own view of two players is 8:9)
        stream_fit(f.w, f.h, q.w, q.h, &ow, &oh);
        // it joined (its page starts on VP8 and must hear the codec), said what it decodes, fell behind, a new size,
        // frame rate or rate chosen, or a failed encoder: a new encoder, its first picture a key frame
        if (codec != want || w != ow || h != oh || fps != q.fps || gen != c->gen) {
            gen = c->gen;
            if (vpx_ok) vpx_codec_destroy(&vpx), vpx_img_free(&img), vpx_ok = 0;
            h264_close(h264), h264 = NULL;
            codec = 0, w = ow, h = oh, fps = q.fps, target = q.kbps;
            if (want == 2) {
                char name[128];
                if ((h264 = h264_open(w, h, fps, target, name, sizeof name))) {
                    codec = 2, hs = (H264Send){c, w, h, 1};
                    rt_log("stream: player %d: H.264 %dx%d, %d a second, at %d kb/s, hardware encoder \"%s\"",
                           c->player + 1, w, h, fps, target, name);
                } else h264_off = 1;
            }
            if (!codec && vpx_codec_enc_config_default(vpx_codec_vp8_cx(), &cfg, 0) == VPX_CODEC_OK) {
                cfg.g_w = (unsigned)w, cfg.g_h = (unsigned)h;
                cfg.g_timebase.num = 1, cfg.g_timebase.den = fps;
                cfg.rc_target_bitrate = (unsigned)target;
                cfg.rc_min_quantizer = 4, cfg.rc_max_quantizer = 48;
                cfg.rc_end_usage = VPX_CBR;
                cfg.rc_buf_sz = 120, cfg.rc_buf_initial_sz = 60, cfg.rc_buf_optimal_sz = 60;
                cfg.g_lag_in_frames = 0;
                cfg.g_error_resilient = VPX_ERROR_RESILIENT_DEFAULT;
                cfg.kf_mode = VPX_KF_AUTO, cfg.kf_max_dist = 60;
                cfg.g_threads = 4;
                if (vpx_codec_enc_init(&vpx, vpx_codec_vp8_cx(), &cfg, 0) == VPX_CODEC_OK) {
                    if (vpx_img_alloc(&img, VPX_IMG_FMT_I420, (unsigned)w, (unsigned)h, 1)) {
                        vpx_codec_control(&vpx, VP8E_SET_CPUUSED, -8);
                        vpx_ok = 1, codec = 1, pts = 0;
                        send_codec_to(c, "vp8");
                        rt_log("stream: player %d: VP8 %dx%d, %d a second, at %d kb/s", c->player + 1, w, h, fps, target);
                    } else vpx_codec_destroy(&vpx);
                }
            }
            if (!codec) { frame_release(fi); continue; }
            c->w_now = w, c->h_now = h, c->fps_now = fps, c->kbps_now = target, c->force_kf = 1;
        }
        // once a second: the rate for its link (a rate chosen in F1 > Multiplayer applies at once), and every 10 s its lines
        uint64_t now = plat_now_ns();
        if (now >= next_rate_ns) {
            next_rate_ns = now + 1000000000ull;
            int cur = c->kbps_now, rate = cur, drops = c->drops - last_drops, rtt = c->rtt_ms;
            last_drops = c->drops, tick_drops += drops;
            if (q.kbps != target) rate = target = q.kbps;
            else {
                if (rtt > 0) c->rtt_rest = stream_rtt_rest(c->rtt_rest, rtt);
                int late = stream_rtt_late(c->rtt_rest, rtt), calm = stream_rtt_calm(c->rtt_rest, rtt);
                rate = stream_rate_next(&st, cur, target, drops, late, rtt > 0 && calm);
            }
            if (rate != cur) {
                int ok;
                if (codec == 2) ok = !h264_set_rate(h264, rate);
                else {
                    cfg.rc_target_bitrate = (unsigned)rate;
                    ok = vpx_codec_enc_config_set(&vpx, &cfg) == VPX_CODEC_OK;
                    if (!ok) cfg.rc_target_bitrate = (unsigned)cur;
                }
                if (ok) c->kbps_now = rate;
                if (ok && logged++ < 40)
                    rt_log("stream: player %d: rate %d -> %d kb/s (%d frames dropped, round trip %d ms, rest %d)",
                           c->player + 1, cur, rate, drops, rtt, c->rtt_rest);
            }
            if (++tick >= 10) {
                double secs = (now - since_ns) / 1e9;
                since_ns = now;
                if (secs <= 0) secs = 10;
                int enc = take(&c->s_enc), enc_us = take(&c->s_enc_us), skip = take(&c->s_skip);
                int rx = take(&c->s_rx), kfw = take(&c->s_kfwait), dec = take(&c->s_dec), drawn = take(&c->s_drawn);
                int qmax = take(&c->s_queue), bms = take(&c->s_ms);
                rt_log("stream: player %d: %dx%d, %d a second (level %d), %s at %d kb/s of %d, round trip %d ms (rest %d), "
                       "%d fps in the browser, %d frames dropped in 10 s", c->player + 1, w, h, fps, c->level,
                       codec == 2 ? "H.264" : "VP8", c->kbps_now, q.kbps, rtt, c->rtt_rest, c->fps_rx, tick_drops);
                rt_log("stream: player %d: frames/s: %.1f encoded (%.1f ms each), %.1f let go, %.1f dropped; browser %.1f "
                       "received, %.1f waiting for a key frame, %.1f decoded, %.1f drawn, decoder queue up to %d",
                       c->player + 1, enc / secs, enc ? enc_us / 1000.0 / enc : 0.0, skip / secs, tick_drops / secs,
                       stream_per_browser(rx, bms), stream_per_browser(kfw, bms), stream_per_browser(dec, bms),
                       stream_per_browser(drawn, bms), qmax);
                tick = tick_drops = 0;
            }
        }
        // its picture: the capture itself, or scaled to its size
        const uint8_t *px = f.px;
        int stride = f.stride;
        if (w != f.w || h != f.h) {
            size_t need = (size_t)w * h * 4;
            if (small_cap < need) {
                uint8_t *nb = realloc(small, need);
                if (!nb) { frame_release(fi); continue; }
                small = nb, small_cap = need;
            }
            stream_scale(f.px, f.stride, f.w, f.h, small, w, h);
            px = small, stride = w * 4;
        }
        uint64_t t0 = plat_now_ns();
        int kf = __atomic_exchange_n(&c->force_kf, 0, __ATOMIC_ACQ_REL);
        if (codec == 2) {
            size_t need = (size_t)w * h * 3 / 2;
            if (nv12_cap < need) {
                uint8_t *nb = realloc(nv12, need);
                if (!nb) { frame_release(fi); continue; }
                nv12 = nb, nv12_cap = need;
            }
            h264_nv12(px, stride, w, h, f.rgba, nv12);
            frame_release(fi);
            if (h264_encode(h264, nv12, kf, h264_send, &hs) < 0) {
                rt_log("stream: player %d: the H.264 encoder failed: VP8 for the rest of this stream", c->player + 1);
                h264_off = 1, codec = 0;   // the next picture opens VP8
                continue;
            }
            add(&c->s_enc, 1), add(&c->s_enc_us, (int)((plat_now_ns() - t0) / 1000));
            continue;
        }
        to_i420(px, stride, w, h, f.rgba, &img);
        frame_release(fi);
        if (vpx_codec_encode(&vpx, &img, (vpx_codec_pts_t)pts++, 1, kf ? VPX_EFLAG_FORCE_KF : 0, VPX_DL_REALTIME) !=
            VPX_CODEC_OK)
            continue;
        add(&c->s_enc, 1), add(&c->s_enc_us, (int)((plat_now_ns() - t0) / 1000));
        vpx_codec_iter_t it = NULL;
        const vpx_codec_cx_pkt_t *pkt;
        while ((pkt = vpx_codec_get_cx_data(&vpx, &it)))
            if (pkt->kind == VPX_CODEC_CX_FRAME_PKT)
                send_video_to(c, !!(pkt->data.frame.flags & VPX_FRAME_IS_KEY), w, h, pkt->data.frame.buf,
                              pkt->data.frame.sz, 0);
    }
    if (vpx_ok) vpx_codec_destroy(&vpx), vpx_img_free(&img);
    h264_close(h264);
    free(nv12), free(small);
}

// input_rumble's hook (input_remote_rumble_set): the player's browser and gamepad, the request noted for the shared
// thread. 0 when no browser has that player (a Remote Play guest's keyboard).
static int stream_rumble(int player, uint16_t low, uint16_t high, uint32_t ms) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        Client *c = &g_cl[i];
        if (!c->active) continue;
        for (int k = 0; k < MAX_PADS; k++) {
            if ((k ? c->pad_player[k] : c->player) != player) continue;
            c->rum_low[k] = low, c->rum_high[k] = high, c->rum_ms[k] = (uint16_t)(ms > 65535 ? 65535 : ms);
            __atomic_fetch_or(&c->rum_dirty, 1 << k, __ATOMIC_RELEASE);
            plat_event_set(&g_wake);
            return 1;
        }
    }
    return 0;
}

// Type 9 to each browser with a rumble noted: the pad, the heavy and light motors (0-65535) and how long (ms; 0 stops).
static void send_rumbles(void) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        Client *c = &g_cl[i];
        int dirty = __atomic_exchange_n(&c->rum_dirty, 0, __ATOMIC_ACQUIRE);
        for (int k = 0; dirty && c->active && k < MAX_PADS; k++) {
            if (!(dirty & 1 << k)) continue;
            uint8_t m[8] = {9, (uint8_t)k};
            memcpy(m + 2, &c->rum_low[k], 2), memcpy(m + 4, &c->rum_high[k], 2), memcpy(m + 6, &c->rum_ms[k], 2);
            ws_send_to(c, 0x2, m, sizeof m);
        }
    }
}

// The shared thread: the sound as 20 ms Opus frames to every browser, the rumbles, and every 10 s the captures' line.
static void encoder_main(void *arg) {
    (void)arg;
    int err = 0;
    OpusEncoder *opus = opus_encoder_create(48000, 2, OPUS_APPLICATION_RESTRICTED_LOWDELAY, &err);
    if (err != OPUS_OK) opus = NULL, rt_log("stream: no Opus encoder (%d): the stream has no sound", err);
    float frame[OPUS_FRAME * 2];
    uint64_t next_log = plat_now_ns() + 10000000000ull;
    while (g_running) {
        plat_event_wait_ns(&g_wake, 10000000ull);
        send_rumbles();
        for (;;) {   // every whole 20 ms the ring holds
            plat_mutex_lock(&g_in_lock);
            int have = g_awr - g_ard >= OPUS_FRAME * 2;
            if (have)
                for (int i = 0; i < OPUS_FRAME * 2; i++) frame[i] = g_aring[(g_ard + i) % AUDIO_RING];
            if (have) g_ard += OPUS_FRAME * 2;
            plat_mutex_unlock(&g_in_lock);
            if (!have) break;
            if (!opus || !any_active()) continue;
            uint8_t out[1500];
            int n = opus_encode_float(opus, frame, OPUS_FRAME, out + 8, (opus_int32)sizeof out - 8);
            if (n <= 0) continue;
            uint16_t r100 = 480;
            uint32_t ts = (uint32_t)(plat_now_ns() / 1000000ull);
            out[0] = 2, out[3] = 2;
            memcpy(out + 1, &r100, 2), memcpy(out + 4, &ts, 4);
            ws_send(0x2, out, (size_t)n + 8, 0);
        }
        uint64_t now = plat_now_ns();
        if (now >= next_log) {
            next_log = now + 10000000000ull;
            int cap = take(&s_cap), over = take(&s_over);
            if (any_active()) rt_log("stream: captured %.1f frames/s (%.1f lost for want of a free buffer)", cap / 10.0, over / 10.0);
        }
    }
    if (opus) opus_encoder_destroy(opus);
}

int webplay_video_wanted(int *w, int *h) {
    if (!g_running || !any_active()) return 0;
    StreamQuality q = quality();
    *w = q.w, *h = q.h;
    return 1;
}

// Each friend's own view: the picture each browser takes, said in the log when it changes. A browser with a second
// gamepad keeps the whole picture (two friends on one screen) and a player past the views (a fourth with three) too;
// a browser's View button picks another player's view or the whole screen.
unsigned webplay_views(int views) {
    if (!g_running) return 0;
    // the option on: each page shows its View button (before a race too, so the friends choose before it starts:
    // the first build showed it only in a split-screen race and the maintainer did not find it, 28/12/2026)
    int opt = cfg_int("MKW_STREAM_OWN_VIEW") == 1, split = views >= 2 && views <= 4;
    unsigned m = 0;
    for (int i = 0; i < MAX_CLIENTS; i++) {
        Client *c = &g_cl[i];
        if (!c->active) continue;
        int pick = c->view_pick, mine = c->player >= 0;
        for (int k = 1; mine && k < MAX_PADS; k++)
            if (c->pad_player[k] >= 0) mine = 0;   // two friends on its own gamepads: the whole screen unless chosen
        c->view_can = opt;
        int v = pick >= 1 && pick <= 4 ? pick : pick == 0 && mine ? c->player + 1 : 0;
        if (!opt || !split || v > views) v = 0;
        if (v != c->view) {
            c->view = v;
            if (v) rt_log("stream: player %d: their own view, %d of a split screen of %d", c->player + 1, v, views);
            else rt_log("stream: player %d: the whole picture", c->player + 1);
        }
        m |= 1u << v;
    }
    return m;
}

// A present's pictures for the browsers: kept at the F1 > Multiplayer frame rate (a cadence: the rule before, at least
// 0.9 / fps since the last capture, refused a frame presented soon after a late one; Orbitals Together b68d334), each
// copied into a buffer no encoder reads, made the newest of its picture, and each browser's encoder woken (each takes
// its own picture at its own rate).
void webplay_push_views(const WebplayPic pic[WEBPLAY_PICS], int rgba) {
    if (!g_running || !any_active()) return;
    int any = 0;
    for (int k = 0; k < WEBPLAY_PICS; k++) any |= pic[k].px && pic[k].w > 0 && pic[k].h > 0;
    if (!any) return;
    uint64_t now = plat_now_ns();
    if (!stream_cadence_take(&g_vid_due_ns, now, quality().fps == 60 ? 60 : 30)) return;
    for (int k = 0; k < WEBPLAY_PICS; k++) {
        const WebplayPic *p = &pic[k];
        if (!p->px || p->w <= 0 || p->h <= 0) continue;
        size_t need = (size_t)p->stride * p->h;
        plat_mutex_lock(&g_in_lock);
        int slot = -1;
        for (int i = 0; i < VBUF && slot < 0; i++) {
            int newest = 0;
            for (int n = 0; n < WEBPLAY_PICS; n++) newest |= g_vf_new[n] == i;
            if (!newest && !g_vf[i].refs && !g_vf[i].writing) slot = i;
        }
        if (slot >= 0) g_vf[slot].writing = 1;
        plat_mutex_unlock(&g_in_lock);
        add(&s_cap, 1);
        if (slot < 0) { add(&s_over, 1); continue; }   // every buffer read by an encoder: this one is lost
        VFrame *f = &g_vf[slot];
        if (f->cap < need) {
            uint8_t *nb = realloc(f->px, need);
            if (nb) f->px = nb, f->cap = need;
        }
        int ok = f->cap >= need;
        if (ok) memcpy(f->px, p->px, need), f->w = p->w, f->h = p->h, f->stride = p->stride, f->rgba = rgba, f->at_ns = now;
        plat_mutex_lock(&g_in_lock);
        f->writing = 0;
        if (ok) f->view = k, f->seq = ++g_vf_seq, g_vf_new[k] = slot;
        plat_mutex_unlock(&g_in_lock);
        if (!ok) add(&s_over, 1);
    }
    // a picture no browser takes now (a race's views once it ended) is not the newest any more: its buffer is free, and
    // a browser that takes it again later starts from a new capture, not one from the last race
    plat_mutex_lock(&g_in_lock);
    for (int k = 0; k < WEBPLAY_PICS; k++)
        if (!pic[k].px) g_vf_new[k] = -1;
    plat_mutex_unlock(&g_in_lock);
    for (int i = 0; i < MAX_CLIENTS; i++)
        if (g_cl[i].active) plat_event_set(&g_cl[i].wake);
}

void webplay_push_video(const uint8_t *px, int w, int h, int stride, int rgba) {
    WebplayPic pic[WEBPLAY_PICS] = {{px, w, h, stride}};
    webplay_push_views(pic, rgba);
}

int webplay_audio_wanted(void) { return g_running && any_active(); }

void webplay_push_audio(const float *pcm, uint32_t frames, int channels, int rate) {
    if (!g_running || !any_active() || !pcm || channels < 1 || rate != 48000) return;
    plat_mutex_lock(&g_in_lock);
    if (g_awr - g_ard + (uint64_t)frames * 2 > AUDIO_RING) g_ard = g_awr;   // the encoder fell behind: start over
    for (uint32_t i = 0; i < frames; i++) {
        float l = pcm[(size_t)i * channels], r = channels > 1 ? pcm[(size_t)i * channels + 1] : l;
        g_aring[g_awr++ % AUDIO_RING] = l;
        g_aring[g_awr++ % AUDIO_RING] = r;
    }
    plat_mutex_unlock(&g_in_lock);
}

// ---- cloudflared: found or downloaded next to the executable, started, its https address read from its output

static int to_wide(const char *s, wchar_t *w, int cap) { return MultiByteToWideChar(CP_UTF8, 0, s, -1, w, cap) > 0; }

static int exe_dir(char *out, size_t cap) {
    if (!plat_exe_path(out, cap)) return 0;
    char *cut = plat_last_sep(out);
    if (cut) *cut = 0;
    return 1;
}

static int sha256_file(const wchar_t *path, char hex[65]) {
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_HASH_HANDLE hh = NULL;
    int ok = BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, NULL, 0) == 0 &&
             BCryptCreateHash(alg, &hh, NULL, 0, NULL, 0, 0) == 0;
    static uint8_t buf[1 << 16];
    DWORD n;
    while (ok && ReadFile(f, buf, sizeof buf, &n, NULL) && n) ok = BCryptHashData(hh, buf, n, 0) == 0;
    uint8_t d[32];
    ok = ok && BCryptFinishHash(hh, d, 32, 0) == 0;
    if (hh) BCryptDestroyHash(hh);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    CloseHandle(f);
    for (int i = 0; ok && i < 32; i++) snprintf(hex + i * 2, 3, "%02x", d[i]);
    return ok;
}

// curl.exe ships with Windows 10 (1803) and 11; a hidden child with no console window.
static int run_hidden(wchar_t *cmd, DWORD wait_ms, DWORD *code) {
    STARTUPINFOW si = {sizeof si};
    si.dwFlags = STARTF_USESHOWWINDOW, si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi = {0};
    if (!CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) return 0;
    WaitForSingleObject(pi.hProcess, wait_ms);
    GetExitCodeProcess(pi.hProcess, code);
    CloseHandle(pi.hThread), CloseHandle(pi.hProcess);
    return 1;
}

static int ensure_cloudflared(wchar_t *exe, size_t cap) {
    char dir[1024];
    wchar_t wdir[1024], tmp[1100], cmd[2600];
    if (!exe_dir(dir, sizeof dir) || !to_wide(dir, wdir, 1024)) { fail("the program's folder is unknown"); return 0; }
    _snwprintf(exe, cap, L"%ls\\cloudflared.exe", wdir);
    exe[cap - 1] = 0;
    if (GetFileAttributesW(exe) != INVALID_FILE_ATTRIBUTES) return 1;
    rt_log("stream: downloading cloudflared (%s)", CF_URL);
    _snwprintf(tmp, 1100, L"%ls\\cloudflared.exe.part", wdir);
    tmp[1099] = 0;
    DeleteFileW(tmp);
    _snwprintf(cmd, 2600, L"curl.exe -fsSL --retry 2 -o \"%ls\" \"" CF_URL "\"", tmp);
    cmd[2599] = 0;
    DWORD code = 1;
    if (!run_hidden(cmd, 300000, &code) || code) {
        DeleteFileW(tmp);
        fail(code == 1 ? "curl.exe is missing" : "cloudflared could not be downloaded (no internet?)");
        return 0;
    }
    char hex[65] = "";
    if (!sha256_file(tmp, hex) || strcmp(hex, CF_SHA256)) {
        DeleteFileW(tmp);
        rt_log("stream: cloudflared came with sha256 %s, not %s: refused", hex, CF_SHA256);
        fail("cloudflared came damaged: try again");
        return 0;
    }
    if (!MoveFileExW(tmp, exe, MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW(tmp);
        fail("cloudflared could not be saved next to the program");
        return 0;
    }
    rt_log("stream: cloudflared 2026.11.2 saved next to the program (sha256 checked)");
    return 1;
}

// The link goes to the player (clipboard, notice, menu) once Cloudflare has registered the tunnel, not when cloudflared
// prints the address before it. Then its name is checked in the background: on 22/12/2026 Cloudflare's quick tunnels
// registered but their names never resolved for hours (ERR_NAME_NOT_RESOLVED in every browser), and nothing on the host
// said so. Waiting for the name before giving the link held it back 41 s once Cloudflare worked again (Orbitals
// Together, 22/12/2026), so the link comes at once and a notice says when the name still does not resolve after
// LINK_CHECK_S. Ported from Orbitals Together (6533089), with one change: no notice once a browser has joined, since
// the link works then (Orbitals' AMD test of 24/12/2026 warned with a friend already in: this PC's DNS server may not
// see a name its friends' servers already have).
static void announce_link(int gen, const char *link) {
    plat_mutex_lock(&g_lock);
    if (gen != g_gen || !g_running || g_link[0]) { plat_mutex_unlock(&g_lock); return; }
    snprintf(g_link, sizeof g_link, "%s", link);
    g_state = WEBPLAY_READY;
    g_reason[0] = 0;
    int announce = g_announce;
    plat_mutex_unlock(&g_lock);
    // Not the address: it is the room's secret (whoever has it can take a free player), and the log is what players
    // attach to public issues (Orbitals Together c5c5378). The notice and the clipboard have it.
    rt_log("stream: link ready (the address is not logged: it is the room's secret)");
    if (announce) {
        plat_clipboard_set(link);
        notice_text(UI_NOTICE_STREAM_LINK, link, 20);
    }
}

typedef struct { int gen; char link[256]; } LinkCheck;

#define LINK_WAIT_REG_S 20   // cloudflared prints "Registered tunnel connection" a second or two after the address
#define LINK_CHECK_S 60      // a working quick tunnel's name resolved within 41 s of its registration (22/12/2026)
static volatile int g_cf_registered;   // the g_gen whose tunnel cloudflared registered

// Waits for the registration (LINK_WAIT_REG_S at most: another cloudflared wording), gives the link, then asks the DNS
// server for its name once a second, past this PC's cache, for LINK_CHECK_S or until a browser joins: a log line
// either way, and a notice when it never resolves and nobody came.
static void link_check_main(void *arg) {
    LinkCheck *lc = arg;
    wchar_t host[256];
    const char *h = strstr(lc->link, "://");
    h = h ? h + 3 : lc->link;
    size_t k = 0;
    for (; h[k] && h[k] != '/' && k < 255; k++) host[k] = (wchar_t)(unsigned char)h[k];
    host[k] = 0;
    for (int w = 0; w < LINK_WAIT_REG_S * 4 && g_cf_registered != lc->gen && g_running && lc->gen == g_gen; w++) Sleep(250);
    announce_link(lc->gen, lc->link);
    int secs = 0, resolved = 0;
    for (; secs < LINK_CHECK_S && g_running && lc->gen == g_gen && g_joined_gen != lc->gen; secs++) {
        PDNS_RECORD rec = NULL;
        DNS_STATUS st = DnsQuery_W(host, DNS_TYPE_A, DNS_QUERY_BYPASS_CACHE | DNS_QUERY_NO_HOSTS_FILE, NULL, &rec, NULL);
        if (rec) DnsRecordListFree(rec, DnsFreeRecordList);
        if (st == 0) { resolved = 1; break; }
        Sleep(1000);
    }
    if (g_running && lc->gen == g_gen) {
        if (resolved) rt_log("stream: the link's name resolves after %d s", secs);
        else if (g_joined_gen == lc->gen) rt_log("stream: a browser joined %d s after the link: it works", secs);
        else {
            rt_log("stream: the link's name still does not resolve after %d s: Cloudflare has not published it", secs);
            notice_text(UI_NOTICE_STREAM_NO_DNS, NULL, 12);
        }
    }
    free(lc);
}

static void tunnel_reader(void *arg) {
    int gen = (int)(intptr_t)arg;
    char buf[512], line[1024], pending[256] = "";
    size_t li = 0;
    DWORD n;
    int registered = 0, errors = 0;
    uint64_t t0 = plat_now_ns();
    while (g_running && ReadFile(g_cf_pipe, buf, sizeof buf, &n, NULL) && n) {
        for (DWORD i = 0; i < n; i++) {
            if (buf[i] != '\n' && buf[i] != '\r' && li < sizeof line - 1) { line[li++] = buf[i]; continue; }
            line[li] = 0, li = 0;
            const char *u = strstr(line, "https://"), *e = u ? strstr(u, ".trycloudflare.com") : NULL;
            if (e && e - u <= 200) {
                if (pending[0]) continue;
                snprintf(pending, sizeof pending, "%.*s", (int)(e + 18 - u), u);
                LinkCheck *lc = malloc(sizeof *lc);
                if (lc) lc->gen = gen, snprintf(lc->link, sizeof lc->link, "%s", pending);
                if (!lc || !plat_thread_spawn(link_check_main, lc, "stream link check", 0)) free(lc), announce_link(gen, pending);
                continue;
            }
            // cloudflared's own errors (no address in them), so a link that never works says why
            if (strstr(line, " ERR ") && errors < 10) errors++, rt_log("stream: cloudflared: %.300s", line);
            if (registered || !strstr(line, "Registered tunnel connection")) continue;
            registered = 1;
            g_cf_registered = gen;
            rt_log("stream: tunnel registered %.1f s after start", (double)(plat_now_ns() - t0) / 1e9);
        }
    }
    if (g_running && gen == g_gen) fail("the Cloudflare tunnel stopped");
}

static int start_tunnel(const wchar_t *cf) {
    SECURITY_ATTRIBUTES sa = {sizeof sa, NULL, TRUE};
    HANDLE r = NULL, w = NULL;
    if (!CreatePipe(&r, &w, &sa, 0)) return 0;
    SetHandleInformation(r, HANDLE_FLAG_INHERIT, 0);
    // a job that kills cloudflared with the game, however the game ends
    g_cf_job = CreateJobObjectW(NULL, NULL);
    if (g_cf_job) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION j = {0};
        j.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(g_cf_job, JobObjectExtendedLimitInformation, &j, sizeof j);
    }
    wchar_t cmd[1400];
    _snwprintf(cmd, 1400, L"\"%ls\" tunnel --no-autoupdate --url http://127.0.0.1:%d", cf, g_port);
    cmd[1399] = 0;
    STARTUPINFOW si = {sizeof si};
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW, si.wShowWindow = SW_HIDE;
    si.hStdOutput = si.hStdError = w;
    PROCESS_INFORMATION pi = {0};
    BOOL ok = CreateProcessW(NULL, cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    CloseHandle(w);
    if (!ok) {
        CloseHandle(r);
        return 0;
    }
    if (g_cf_job) AssignProcessToJobObject(g_cf_job, pi.hProcess);
    CloseHandle(pi.hThread);
    g_cf_proc = pi.hProcess, g_cf_pipe = r;
    return plat_thread_spawn(tunnel_reader, (void *)(intptr_t)g_gen, "stream tunnel", 0);
}

static int open_server(void) {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa)) return 0;
    SOCKET ls = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (ls == INVALID_SOCKET) return 0;
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);   // only cloudflared reaches it
    a.sin_port = 0;                               // any free port: cloudflared is told which
    int len = sizeof a;
    if (bind(ls, (struct sockaddr *)&a, sizeof a) || getsockname(ls, (struct sockaddr *)&a, &len) || listen(ls, 8)) {
        closesocket(ls);
        return 0;
    }
    g_port = ntohs(a.sin_port);
    g_listen = ls;
    return 1;
}

static void start_main(void *arg) {
    (void)arg;
    wchar_t cf[1100];
    if (!ensure_cloudflared(cf, 1100)) return;
    if (!open_server()) { fail("no local port for the stream"); return; }
    g_running = 1;
    input_remote_rumble_set(stream_rumble);   // the browsers' players rumble on the friends' side
    if (!plat_thread_spawn(server_main, NULL, "stream server", 0) ||
        !plat_thread_spawn(encoder_main, NULL, "stream encoder", 0) || !start_tunnel(cf)) {
        g_running = 0;
        fail("cloudflared could not be started");
        return;
    }
    rt_log("stream: server on 127.0.0.1:%d, waiting for the Cloudflare link", g_port);
}

int webplay_start(void) {
    plat_mutex_lock(&g_lock);
    int s = g_state;
    char link[256];
    snprintf(link, sizeof link, "%s", g_link);
    if (s == WEBPLAY_STARTING) { plat_mutex_unlock(&g_lock); return 1; }
    if (s == WEBPLAY_READY) {
        plat_mutex_unlock(&g_lock);
        plat_clipboard_set(link);
        notice_text(UI_NOTICE_STREAM_LINK, link, 20);
        return 1;
    }
    g_state = WEBPLAY_STARTING, g_reason[0] = 0, g_link[0] = 0, g_announce = 1, g_gen++;
    if (!g_wake_init) plat_event_init(&g_wake, 0, 0), g_wake_init = 1;
    plat_mutex_unlock(&g_lock);
    notice_text(UI_NOTICE_STREAM_STARTING, NULL, 8);
    if (!plat_thread_spawn(start_main, NULL, "stream start", 0)) { fail("no thread for the stream"); return 0; }
    return 1;
}

void webplay_stop(void) {
    if (g_state == WEBPLAY_OFF) return;
    g_running = 0;
    if (g_listen != INVALID_SOCKET) closesocket(g_listen), g_listen = INVALID_SOCKET;
    plat_mutex_lock(&g_send_lock);
    for (int i = 0; i < MAX_CLIENTS; i++)   // each client_main wakes, frees its player and its slot
        if (g_cl[i].sock != INVALID_SOCKET) g_cl[i].active = 0, shutdown(g_cl[i].sock, SD_BOTH);
    plat_mutex_unlock(&g_send_lock);
    if (g_cf_proc) TerminateProcess(g_cf_proc, 0), CloseHandle(g_cf_proc), g_cf_proc = NULL;
    if (g_cf_job) CloseHandle(g_cf_job), g_cf_job = NULL;
    if (g_cf_pipe) CloseHandle(g_cf_pipe), g_cf_pipe = NULL;
    if (g_wake_init) plat_event_set(&g_wake);
    set_state(WEBPLAY_OFF, NULL);
    plat_mutex_lock(&g_lock);
    g_link[0] = 0;
    plat_mutex_unlock(&g_lock);
    rt_log("stream: stopped");
}

// One start, or one copy of the link, per burst of online calls: the game makes several in a row.
void webplay_online(const char *what) {
    static volatile int32_t last_s;
    int32_t now_s = (int32_t)(plat_now_ns() / 1000000000ull), was = plat_cas32(&last_s, 0, 0);
    if (was && now_s - was < 10) return;
    plat_xchg32(&last_s, now_s ? now_s : 1);
    rt_log("stream: the game asked for online play (%s): the browser stream", what);
    webplay_start();
}

int webplay_state(void) { return g_state; }
int webplay_available(void) { return 1; }
int webplay_clients(void) {
    int n = 0;
    for (int i = 0; g_running && i < MAX_CLIENTS; i++) n += g_cl[i].active != 0;
    return n;
}

void webplay_link(char *out, size_t cap) {
    plat_mutex_lock(&g_lock);
    snprintf(out, cap, "%s", g_link);
    plat_mutex_unlock(&g_lock);
}

const char *webplay_reason(void) { return g_reason; }
