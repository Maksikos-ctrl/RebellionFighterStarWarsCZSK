#include "text.h"

static SDL_Texture *make(SDL_Renderer *r, TTF_Font *font, const char *str, int *w, int *h)
{
    SDL_Color white = {255, 255, 255, 255};
    SDL_Surface *s = TTF_RenderUTF8_Blended(font, str, white);
    if (!s)
        return NULL;
    SDL_Texture *t = SDL_CreateTextureFromSurface(r, s);
    *w = s->w;
    *h = s->h;
    SDL_FreeSurface(s);
    return t;
}

static int aligned_x(int x, int w, TextAlign align)
{
    if (align == ALIGN_CENTER)
        return x - w / 2;
    if (align == ALIGN_RIGHT)
        return x - w;
    return x;
}

void text_draw(SDL_Renderer *r, TTF_Font *font, const char *str, int x, int y,
               SDL_Color c, TextAlign align)
{
    int w, h;
    SDL_Texture *t = make(r, font, str, &w, &h);
    if (!t)
        return;
    SDL_SetTextureColorMod(t, c.r, c.g, c.b);
    SDL_SetTextureAlphaMod(t, c.a);
    SDL_Rect dst = {aligned_x(x, w, align), y, w, h};
    SDL_RenderCopy(r, t, NULL, &dst);
    SDL_DestroyTexture(t);
}

void text_draw_glow(SDL_Renderer *r, TTF_Font *font, const char *str, int x, int y,
                    SDL_Color c, SDL_Color glow, TextAlign align)
{
    int w, h;
    SDL_Texture *t = make(r, font, str, &w, &h);
    if (!t)
        return;
    int x0 = aligned_x(x, w, align);

    /* Several offset copies added on top of each other make a soft halo. */
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_ADD);
    SDL_SetTextureColorMod(t, glow.r, glow.g, glow.b);
    SDL_SetTextureAlphaMod(t, glow.a / 12);
    for (int ring = 1; ring <= 3; ring++) {
        int d = ring * 2;
        for (int i = 0; i < 8; i++) {
            static const int ox[8] = {1, 1, 0, -1, -1, -1, 0, 1};
            static const int oy[8] = {0, 1, 1, 1, 0, -1, -1, -1};
            SDL_Rect dst = {x0 + ox[i] * d, y + oy[i] * d, w, h};
            SDL_RenderCopy(r, t, NULL, &dst);
        }
    }

    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(t, c.r, c.g, c.b);
    SDL_SetTextureAlphaMod(t, c.a);
    SDL_Rect dst = {x0, y, w, h};
    SDL_RenderCopy(r, t, NULL, &dst);
    SDL_DestroyTexture(t);
}
