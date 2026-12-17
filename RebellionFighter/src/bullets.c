#include "game.h"
#include "util.h"

void bullet_fire(Game *g, float x, float y, float vx, float vy, bool from_player)
{
    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &g->bullets[i];
        if (!b->active) {
            *b = (Bullet){x, y, vx, vy, from_player, true};
            return;
        }
    }
}

void bullets_update(Game *g, float dt)
{
    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &g->bullets[i];
        if (!b->active)
            continue;
        b->x += b->vx * dt;
        b->y += b->vy * dt;
        if (b->y < -60 || b->y > SCREEN_H + 60 || b->x < -60 || b->x > SCREEN_W + 60)
            b->active = false;
    }
}

/* A laser bolt is a stretched glow with a bright core, rotated along its flight direction. */
void bullets_render(App *app, const Game *g, float ox, float oy)
{
    SDL_Renderer *r = app->renderer;
    SDL_Texture *glow = app->assets.glow;
    SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD);

    for (int i = 0; i < MAX_BULLETS; i++) {
        const Bullet *b = &g->bullets[i];
        if (!b->active)
            continue;
        Uint8 cr = b->from_player ? 255 : 90;
        Uint8 cg = b->from_player ? 50 : 255;
        Uint8 cb = b->from_player ? 40 : 100;
        double angle = SDL_atan2(b->vy, b->vx) * 180.0 / PI_F + 90.0;
        float x = b->x + ox, y = b->y + oy;

        SDL_SetTextureColorMod(glow, cr, cg, cb);
        SDL_SetTextureAlphaMod(glow, 200);
        SDL_Rect outer = {(int)(x - 14), (int)(y - 36), 28, 72};
        SDL_RenderCopyEx(r, glow, NULL, &outer, angle, NULL, SDL_FLIP_NONE);

        SDL_SetTextureColorMod(glow, 255, 255, 255);
        SDL_SetTextureAlphaMod(glow, 255);
        SDL_Rect core = {(int)(x - 5), (int)(y - 24), 10, 48};
        SDL_RenderCopyEx(r, glow, NULL, &core, angle, NULL, SDL_FLIP_NONE);
        SDL_RenderCopyEx(r, glow, NULL, &core, angle, NULL, SDL_FLIP_NONE);
    }
    SDL_SetTextureColorMod(glow, 255, 255, 255);
}
