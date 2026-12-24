// What the H.264 browser stream needs besides the encoder (h264_mf_win.c), apart from Windows so it is tested on any
// system (tests/runtime/stream/test_h264_annexb.py). From Orbitals Together's h264_mf_win.c
// (sinedgiveaways/Orbitals-Together @ 6f6f6d9, 22/12/2026).
#pragma once
#include <stddef.h>
#include <stdint.h>

// BGRA or RGBA (rgba) to NV12, BT.601 limited range (H.264's default colours, as a decoder shows them without a VUI):
// w * h luma, then w * h / 2 interleaved chroma.
void h264_nv12(const uint8_t *px, int stride, int w, int h, int rgba, uint8_t *out);
// WebCodecs' codec string ("avc1.PPCCLL") from the SPS of an Annex B access unit; 0 when it has none.
int h264_codec_string(const uint8_t *au, size_t size, char out[16]);
// 1 when the access unit carries an SPS (a key frame without one gets the encoder's sequence header first).
int h264_has_sps(const uint8_t *au, size_t size);
