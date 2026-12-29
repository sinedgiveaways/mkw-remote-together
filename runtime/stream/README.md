# runtime/stream

Online play in a browser (MKW Together): F1 > Multiplayer > **Online play in a browser** streams the picture and the sound
to friends' browsers through a Cloudflare quick tunnel, and each friend's gamepad, keyboard or touch controls drive the
first player without a controller: up to three browsers, players 2 to 4 with one local controller. The friend needs only a recent browser
(Chrome, Edge or Firefox: WebCodecs); the host needs nothing set up: the first start downloads `cloudflared` next to
the executable. Steam Remote Play Together ([../steam/](../steam/README.md)) stays as it was. Taken from Orbitals
Together (sinedgiveaways/Orbitals-Together @ 9294b3b), which adapted it from MTF Recomp (MIT).

| File | What it is |
|---|---|
| `stream.h` | The interface (`webplay_*`): start, stop, state and link for the menu; the hand-over of frames (`gfx/nvn/host/gfx_present.c`) and samples (`audio/audio_mixer.c`) |
| `stream_win.c` | Windows: HTTP and WebSocket server on 127.0.0.1, `cloudflared` (pinned 2026.11.2, sha256 checked) and its `trycloudflare.com` address, H.264 or VP8 (libvpx) and Opus on a thread of their own, the browser page and its input as a player (`input_remote_pad`) |
| `h264_mf_win.c`, `h264_mf_win.h` | Windows: H.264 from the GPU's own encoder (NVENC, AMF, Quick Sync) through Media Foundation, `mfplat.dll` loaded at run time (Windows N editions have none: VP8) |
| `h264_annexb.c`, `h264_annexb.h` | The picture as NV12 for that encoder (BT.601 limited range) and WebCodecs' codec string from an access unit's SPS |
| `stream_scale.c`, `stream_scale.h` | The picture made smaller for one browser (bilinear), the level a browser that fell behind steps down to, and a player's own view: its part of the picture and its size |
| `stream_rate.c`, `stream_rate.h` | The rate against the link (a browser's resting round trip, late or calm, the rate for the next second) and the capture cadence |
| `linux_stream.c` | Linux: the menu's Start says the browser stream is Windows only |

How it flows:

- Start (F1 > Multiplayer) starts the stream, and so does **Friend in a browser (copy a link)** in the question local
  multiplayer asks (with too few controllers, and in MKW Together with one for every player too) (`steam/steam_rpt.c` `steam_rpt_multiplayer`, Steam or not). Once Cloudflare has registered the tunnel (20 s at most
  after `cloudflared` prints its address), the link goes to the clipboard and a notice shows it; then its name is
  asked of the DNS server once a second for a minute, and a notice says when it never resolves and no browser came
  (Cloudflare's quick tunnels registered without publishing their names for hours on 22/12/2026).
- The friend opens the link: the page connects back over a WebSocket; `input_remote_attach` gives them the first free
  player, or the notice says every player already has a controller. The host then picks local multiplayer: the
  friend counts as a connected controller (`input_player_mask`).
- While the browser is connected, each present blits the swapchain image to the stream's size (F1 > Multiplayer: 480p, 720p by default, 900p or 1080p) and reads it back
  (`gfx_present.c`; a new size waits for the GPU once and makes its buffers again); `webplay_push_video` copies the newest one into a buffer no encoder reads and wakes each browser's encoder, 30 or 60 a second (the Frames per second row) kept as a cadence: a frame up to a quarter period before its due time is taken, and the next is due one period after that time, so a present that comes early after a late one is not lost. The
  mixer's output (`output_push`, a 5.1 mix folded to stereo) is handed over with `webplay_push_audio`.
  **Each friend sees their own view** (F1 > Multiplayer, `MKW_STREAM_OWN_VIEW`, off by default): in a split-screen
  race (`vk_exec_player_views`: the shadow-map passes, 2 with two players, 4 with four) `webplay_views` gives each
  browser its player's view, and the present blits that part of the swapchain image at its own resolution into a
  band of its own (`stream_view_rect`: halves with two players, quarters with three or four; `stream_fit` keeps its
  shape, 8:9 with two). Menus, a browser with a second gamepad and a player past the views keep the whole picture;
  the host's own screen does not change. The players' views are taken after 60 frames in a row with
  the same count (a menu's few frames with 4 passes do not switch). The page's **View** button (shown while the host's
  option is on, before a race too: type 10 from the host) picks, at each press, the browser's own player's view, the
  whole screen, or player 1 to 4's view: the browser's player is its first gamepad, and friends who watch one browser
  while one of them plays on a controller of the host's PC are not that player. Steam Remote Play streams the screen itself and has no such option. **Each browser has its own encoder**, on
  a thread of its own (`video_main`): it takes the newest capture at its own frame rate, scaled to its own size
  (`stream_scale.c`), as H.264 from the GPU's encoder when its page decodes it (its "caps" message) and the PC has one,
  VP8 otherwise, after any encoder error, or with `MKW_STREAM_CODEC=vp8` in `mkw.ini` (type 8 tells its page the
  codec). The Bit rate row (2 to 12 Mb/s, 4.5 by default; a change applies to the running encoders) is the most each
  sends: once a second a browser's rate goes down a quarter when its round trip grows well past its resting value
  (cloudflared buffers on this PC, so a slow link shows as a delay, not as dropped frames) or its frames were dropped,
  and back up a tenth after 5 calm seconds, never below a third (`stream_rate.c`). One Opus encoder, 20 ms frames, for
  every browser. Two friends on one browser (two gamepads) share its picture.
- Each page reports its link once a second (0x13: round trip, frames drawn, and the frames received, skipped, decoded
  and drawn with the decoder's longest queue); its **Stats** button shows round trip, frames a second, rate, size and
  codec. Every 10 s `logs/mkw.log` has a `stream: captured` line (and the captures lost for want of a free buffer), and
  for each browser a `stream: player N:` line (its size, frame rate, level, codec, rate, round trip) and a `stream:
  player N: frames/s:` line: encoded (and the time each took), let go (its frame rate), dropped, then received, waiting
  for a key frame, decoded and drawn in that browser: where the frames that do not arrive go.
- A browser whose decoder falls behind (more than 20 frames queued) skips to the next key frame, which it asks for;
  after three such skips it says "slow" and **that browser alone** goes one level down (`stream_level`): 30 a second when
  it was 60, then one resolution lower at a time down to 480 lines; three more skips, one more level. The others keep
  their quality. A new size chosen in F1 > Multiplayer starts every browser again from it.
- The page turns its sound on at the friend's first click, touch (when the finger lifts) or key that the browser counts
  as a gesture, trying again at each one until the sound plays; a gamepad button never counts, so until then a notice
  in the picture asks for a click or a touch. The Sound button still turns it off and on. Firefox's H.264 decoder does not keep up with 1080p at 60 (24/12/2026: 320 frames, 5 s late).
- The game's rumble for a browser's player (`input_rumble` hands it to `stream_rumble` through
  `input_remote_rumble_set`) goes to that browser (type 9: the pad, the heavy and light motors, how long), sent by the
  shared thread (sound, rumble) so the game never waits on a socket. The page plays it on that gamepad (`vibrationActuator` in Chrome
  and Edge, `hapticActuators` in Firefox, which has it only behind a setting), or, with the touch controls and no
  gamepad, as the phone's vibration. An effect starts again only 150 ms after the last or for a change of a quarter
  (each one cuts the one before), and every 10 s the page reports what it did: `stream: the browser of player N:
  rumble {...}` in the log (messages received, effects played, completed, cut, failed and why, the actuator, the pad).
- A gamepad the browser maps as non-standard (Firefox, some DirectInput pads) gives its triggers as axes resting at -1:
  the page reads them as ZL and ZR and takes the sticks from the other axes.
- A browser sends each of its gamepads (3 at most): the first one, with the keyboard and touch controls, is the
  browser's player; a second or third one gets the next free player at its first button (the game's 4 at most) and
  frees it after 2 s without input (unplugged). The page shows every player it has.
- Each browser's upload is its own rate (4.5 Mb/s by default). A browser that cannot take a frame at once skips the
  rest until its next key frame, which its encoder makes next. H.264 takes one session of the GPU's encoder per browser
  (three at most here; an NVIDIA consumer card allows eight); VP8 takes the processor once per browser.
- The address is the room's secret: anyone with it can join while the stream runs. Stop ends it.
