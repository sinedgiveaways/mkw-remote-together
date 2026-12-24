# runtime/stream

Online play in a browser (MKW Together): F1 > General > **Online play in a browser** streams the picture and the sound
to friends' browsers through a Cloudflare quick tunnel, and each friend's gamepad, keyboard or touch controls drive the
first player without a controller: up to three browsers, players 2 to 4 with one local controller. The friend needs only a recent browser
(Chrome, Edge or Firefox: WebCodecs); the host needs nothing set up: the first start downloads `cloudflared` next to
the executable. Steam Remote Play Together ([../steam/](../steam/README.md)) stays as it was. Taken from Orbitals
Together (sinedgiveaways/Orbitals-Together @ 9294b3b), which adapted it from MTF Recomp (MIT).

| File | What it is |
|---|---|
| `stream.h` | The interface (`webplay_*`): start, stop, state and link for the menu; the hand-over of frames (`gfx/nvn/host/gfx_present.c`) and samples (`audio/audio_mixer.c`) |
| `stream_win.c` | Windows: HTTP and WebSocket server on 127.0.0.1, `cloudflared` (pinned 2026.11.2, sha256 checked) and its `trycloudflare.com` address, VP8 (libvpx) and Opus on a thread of their own, the browser page and its input as a player (`input_remote_pad`) |
| `linux_stream.c` | Linux: the menu's Start says the browser stream is Windows only |

How it flows:

- Start (F1 > General) starts the stream, and so does **Friend in a browser (copy a link)** in the question local
  multiplayer asks (with too few controllers, and in MKW Together with one for every player too) (`steam/steam_rpt.c` `steam_rpt_multiplayer`, Steam or not). When `cloudflared` prints its address, the link goes to the clipboard and a
  notice shows it.
- The friend opens the link: the page connects back over a WebSocket; `input_remote_attach` gives them the first free
  player, or the notice says every player already has a controller. The host then picks local multiplayer: the
  friend counts as a connected controller (`input_player_mask`).
- While the browser is connected, each present blits the swapchain image to the stream's size (F1 > General: 480p, 720p by default, 900p or 1080p) and reads it back
  (`gfx_present.c`; a new size waits for the GPU once and makes its buffers again); `webplay_push_video` copies the newest one for the encoder thread (30 or 60 per second at most, the Frames per second row). The
  mixer's output (`output_push`, a 5.1 mix folded to stereo) is handed over with `webplay_push_audio`. VP8 at
  the Bit rate row's rate (2 to 12 Mb/s, 4.5 by default; a change applies to the running encoder), Opus 20 ms frames.
- A browser sends each of its gamepads (3 at most): the first one, with the keyboard and touch controls, is the
  browser's player; a second or third one gets the next free player at its first button (the game's 4 at most) and
  frees it after 2 s without input (unplugged). The page shows every player it has.
- Every browser gets the same picture and sound: one VP8 and one Opus encoder for all, the bit rate (4.5 Mb/s by default) of upload per
  browser. A browser that cannot take a frame at once skips the rest until the next key frame, which it asks for.
- The address is the room's secret: anyone with it can join while the stream runs. Stop ends it.
