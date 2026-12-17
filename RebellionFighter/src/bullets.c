#include "game.h"
#include "util.h"
#include "era.h"

void bullet_fire(Game *g, float x, float y, float vx, float vy, float size, bool from_player)
{
    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &g->bullets[i];
        if (!b->active) {
            *b = (Bullet){x, y, vx, vy, size, from_player, true};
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
        /* Laser colours depend on the era (e.g. red rebels vs. green imperials). */
        bool heavy = !b->from_player && b->size > 1.2f;
        SDL_Color c = b->from_player ? g->era->player_laser : heavy ? g->era->heavy_laser
                                                                     : g->era->enemy_laser;
        Uint8 cr = c.r, cg = c.g, cb = c.b;
        double angle = SDL_atan2(b->vy, b->vx) * 180.0 / PI_F + 90.0;
        float x = b->x + ox, y = b->y + oy;

        SDL_SetTextureColorMod(glow, cr, cg, cb);
        SDL_SetTextureAlphaMod(glow, 200);
        float s = b->size;
        SDL_Rect outer = {(int)(x - 14 * s), (int)(y - 36 * s), (int)(28 * s), (int)(72 * s)};
        SDL_RenderCopyEx(r, glow, NULL, &outer, angle, NULL, SDL_FLIP_NONE);

        SDL_SetTextureColorMod(glow, 255, 255, 255);
        SDL_SetTextureAlphaMod(glow, 255);
        SDL_Rect core = {(int)(x - 5 * s), (int)(y - 24 * s), (int)(10 * s), (int)(48 * s)};
        SDL_RenderCopyEx(r, glow, NULL, &core, angle, NULL, SDL_FLIP_NONE);
        SDL_RenderCopyEx(r, glow, NULL, &core, angle, NULL, SDL_FLIP_NONE);
    }
    SDL_SetTextureColorMod(glow, 255, 255, 255);
}
