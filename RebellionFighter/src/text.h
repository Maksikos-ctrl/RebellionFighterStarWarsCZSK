#ifndef TEXT_H
#define TEXT_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

typedef enum { ALIGN_LEFT, ALIGN_CENTER, ALIGN_RIGHT } TextAlign;

/* Draws one line of UTF-8 text. */
void text_draw(SDL_Renderer *r, TTF_Font *font, const char *str, int x, int y,
               SDL_Color color, TextAlign align);

/* Same, with a coloured neon glow around the letters. */
void text_draw_glow(SDL_Renderer *r, TTF_Font *font, const char *str, int x, int y,
                    SDL_Color color, SDL_Color glow, TextAlign align);

#endif
