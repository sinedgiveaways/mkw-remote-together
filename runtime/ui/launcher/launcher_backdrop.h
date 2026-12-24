// The start screen's background (ui/launcher/launcher_backdrop.cpp).
#pragma once
#include <SDL3/SDL.h>

struct ImDrawList;
void backdrop_load(SDL_Renderer *ren, const char *exe_dir);   // splash.png next to the program, else MKW Together's
// A JPEG in memory (stb_image) as a texture of ren, halved halvings times first (2x2 means); its size in *w, *h
SDL_Texture *launcher_jpeg_texture(SDL_Renderer *ren, const unsigned char *data, size_t n, int halvings, int *w, int *h);
// The window's flat colour; picture: the splash over all of it (the main page)
void backdrop_draw(ImDrawList *dl, float w, float h, bool picture);
void backdrop_free(void);
bool backdrop_has_picture(void);   // there is a picture (splash.png or MKW Together's)
