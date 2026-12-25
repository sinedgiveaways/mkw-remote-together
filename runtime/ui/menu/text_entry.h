// The overlay's text entry (text_entry.cpp) for the software keyboard (swkbd_sdl.c): the request a guest thread waits
// on, and its front end on the present path: the menu (menu.cpp) draws a numeric keypad of Dear ImGui's own widgets,
// used with a controller, the mouse or the keyboard.
#pragma once
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { TEXT_ENTRY_DIGITS = 0, TEXT_ENTRY_TEXT = 1 };   // what is asked for: digits alone (a number pad), or any text
#define TEXT_ENTRY_PROMPT_BYTES (0x101 * 3 + 1)        // a prompt of 0x100 UTF-16 units as UTF-8
#define TEXT_ENTRY_TEXT_BYTES (500 * 3 + 1)            // the software keyboard's longest text (500 units) as UTF-8

// Shows the entry and waits for the player, on the calling thread (any thread but the present path's). prompt and
// initial are UTF-8; of a request for digits only the digits of initial are kept. max_len counts characters. Returns 1
// with the text in out (UTF-8, NUL-terminated), 0 when cancelled, -1 when nothing draws it (no window, no frame
// presented within 3 s, or a request for text with no front end that has a keyboard): the caller answers otherwise.
int text_entry_ask(int kind, const char *prompt, const char *initial, int min_len, int max_len, int password, char *out,
                   size_t cap);
// The same for digits alone.
int text_entry_keypad(const char *prompt, const char *initial, int min_len, int max_len, int password, char *out,
                      size_t cap);

// ---- for menu.cpp, present path
int text_entry_up(void);                                   // an entry is waiting: lay out a frame, give it the input
// The keypad in the current ImGui frame.
void text_entry_draw(float width, float height, float scale);
// 1 in the poll where it went up (menu.cpp drops stale input then)
int text_entry_opened(void);
void text_entry_test(uint64_t frame);   // MKW_KEYPAD_TEST=<frame>: asks for a code at that frame (each presented frame)

#ifdef __cplusplus
}
#endif
