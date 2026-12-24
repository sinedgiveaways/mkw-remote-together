// The start screen's background (launcher_backdrop.h): a flat dark window, with MKW Together's picture (ui/branding/background.jpg,
// built into the program) as the main page's picture, or the player's splash.png when there is one. Split from
// launcher.cpp, which keeps the pages.
#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "imgui.h"
#include "ui/launcher/launcher_backdrop.h"
#include "ui/launcher/launcher_look.h"
#include "../../third_party/stb/stb_image.h"   // its implementation is in mods_browse.cpp

extern "C" {
#include "platform/platform.h"
}

// MKW Together's start screen picture, built into the program: #embed is relative to this file (menu_look.cpp says why)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc23-extensions"   // #embed in C++
static const unsigned char background_jpg[] = {
#embed "../branding/background.jpg"
};
#pragma clang diagnostic pop
static_assert(sizeof background_jpg > 10000, "ui/branding/background.jpg not embedded");

SDL_Texture *launcher_jpeg_texture(SDL_Renderer *ren, const unsigned char *data, size_t n, int halvings, int *w, int *h) {
    int iw, ih, comp;
    unsigned char *px = stbi_load_from_memory(data, (int)n, &iw, &ih, &comp, 4);
    if (!px) return nullptr;
    // halved by 2x2 means first: drawn much smaller than the file, a linear filter alone would alias
    for (int k = 0; k < halvings && iw >= 2 && ih >= 2; k++) {
        int nw = iw / 2, nh = ih / 2;
        for (int y = 0; y < nh; y++)
            for (int x = 0; x < nw; x++)
                for (int c = 0; c < 4; c++) {
                    const unsigned char *a = px + ((size_t)(2 * y) * iw + 2 * x) * 4 + c, *b = a + (size_t)iw * 4;
                    px[((size_t)y * nw + x) * 4 + c] = (unsigned char)((a[0] + a[4] + b[0] + b[4] + 2) / 4);
                }
        iw = nw, ih = nh;
    }
    SDL_Texture *t = nullptr;
    if (SDL_Surface *s = SDL_CreateSurfaceFrom(iw, ih, SDL_PIXELFORMAT_RGBA32, px, iw * 4)) {
        t = SDL_CreateTextureFromSurface(ren, s);
        SDL_DestroySurface(s);
    }
    stbi_image_free(px);
    if (t && w) *w = iw;
    if (t && h) *h = ih;
    return t;
}

static SDL_Texture *g_splash;   // the player's splash.png next to the executable, else MKW Together's picture
static int g_splash_w, g_splash_h;

void backdrop_load(SDL_Renderer *ren, const char *exe_dir) {
    char path[1100];
    snprintf(path, sizeof path, "%s/splash.png", exe_dir);
    if (plat_file_exists(path))
        if (SDL_Surface *s = SDL_LoadPNG(path)) {
            g_splash = SDL_CreateTextureFromSurface(ren, s);
            g_splash_w = s->w, g_splash_h = s->h;
            SDL_DestroySurface(s);
        }
    if (!g_splash) g_splash = launcher_jpeg_texture(ren, background_jpg, sizeof background_jpg, 0, &g_splash_w, &g_splash_h);
}

void backdrop_free(void) {
    if (g_splash) SDL_DestroyTexture(g_splash);
    g_splash = nullptr;
}

bool backdrop_has_picture(void) { return g_splash != nullptr; }

// ---- the background: the window's flat colour. picture (the main page): MKW Together's picture (or the player's
// splash.png) over the whole window, darkened on the left under the menu.
void backdrop_draw(ImDrawList *dl, float w, float h, bool picture) {
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(w, h), LOOK_BG);
    if (!picture) return;
    if (!g_splash) return;   // the picture could not be decoded: the flat colour
    float k = fmaxf(w / g_splash_w, h / g_splash_h), sw = g_splash_w * k, sh = g_splash_h * k;
    dl->AddImage((ImTextureID)(intptr_t)g_splash, ImVec2((w - sw) / 2, (h - sh) / 2), ImVec2((w + sw) / 2, (h + sh) / 2));
    ImU32 dark = IM_COL32(18, 21, 27, 235), none = IM_COL32(18, 21, 27, 0);
    dl->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(w * 0.62f, h), dark, none, none, dark);
    dl->AddRectFilledMultiColor(ImVec2(0, h * 0.75f), ImVec2(w, h), none, none, dark, dark);
}
