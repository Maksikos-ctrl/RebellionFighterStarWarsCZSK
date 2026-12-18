#include "game.h"
#include "util.h"
#include "era.h"
#include "particles.h"

void bullet_fire(Game *g, float x, float y, float vx, float vy, float size, bool from_player)
{
    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &g->bullets[i];
        if (!b->active) {
            float dmg = from_player ? 1.0f + 0.5f * g->upg[UPG_LASER_POWER] : 1.0f;
            *b = (Bullet){x, y, vx, vy, size, from_player, true, false, dmg};
            return;
        }
    }
}

void bullet_fire_missile(Game *g, float x, float y, float vx, float vy)
{
    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &g->bullets[i];
        if (!b->active) {
            *b = (Bullet){x, y, vx, vy, 1.3f, true, true, true, 3.0f};
            return;
        }
    }
}

/* Missiles turn toward the closest enemy (or the boss). */
static void steer(Game *g, Bullet *b, float dt)
{
    float best = 1e9f, tx = 0, ty = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *e = &g->enemies[i];
        if (!e->active || e->y < 0 || e->type == ENEMY_OBSTACLE)
            continue;
        float d = (e->x - b->x) * (e->x - b->x) + (e->y - b->y) * (e->y - b->y);
        if (d < best) { best = d; tx = e->x; ty = e->y; }
    }
    if (g->boss.active && !g->boss.dying) {
        float d = (g->boss.x - b->x) * (g->boss.x - b->x) + (g->boss.y - b->y) * (g->boss.y - b->y);
        if (d < best) { best = d; tx = g->boss.x; ty = g->boss.y; }
    }
    if (best < 1e9f) {
        float want = SDL_atan2f(ty - b->y, tx - b->x);
        float have = SDL_atan2f(b->vy, b->vx);
        float diff = want - have;
        while (diff > PI_F) diff -= 2 * PI_F;
        while (diff < -PI_F) diff += 2 * PI_F;
        float turn = clampf(diff, -6.0f * dt, 6.0f * dt);
        have += turn;
        float speed = SDL_min(SDL_sqrtf(b->vx * b->vx + b->vy * b->vy) + 900 * dt, 760);
        b->vx = SDL_cosf(have) * speed;
        b->vy = SDL_sinf(have) * speed;
    }
    particles_engine(b->x, b->y, -b->vx * 0.2f, -b->vy * 0.2f - 200, (SDL_Color){255, 160, 80, 255});
}

void bullets_update(Game *g, float dt, float enemy_dt)
{
    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &g->bullets[i];
        if (!b->active)
            continue;
        if (b->homing)
            steer(g, b, dt);
        float step = b->from_player ? dt : enemy_dt;
        b->x += b->vx * step;
        b->y += b->vy * step;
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
        if (b->homing)
            c = (SDL_Color){255, 170, 60, 255};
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
