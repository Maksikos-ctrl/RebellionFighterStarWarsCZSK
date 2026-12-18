#include "game.h"
#include "era.h"
#include "particles.h"
#include "util.h"
#include "audio.h"

#define PLAYER_SPEED 520.0f
#define PLAYER_W 96
#define PLAYER_H 90
#define FIRE_COOLDOWN 0.14f

void player_reset(Player *p, const Pilot *pilot)
{
    *p = (Player){0};
    p->max_hp = pilot->hull;
    p->speed = pilot->speed;
    p->firepower = pilot->firepower;
    p->x = SCREEN_W / 2.0f;
    p->y = SCREEN_H - 110.0f;
    p->lives = p->max_hp;
    p->alive = true;
    p->invuln = 1.5f;
}

void player_update(App *app, Game *g, float dt)
{
    Player *p = &g->player;
    if (!p->alive)
        return;
    const Input *in = &app->input;

    float tx = 0, ty = 0;
    if (input_down(in, SDL_SCANCODE_LEFT, SDL_SCANCODE_A)) tx -= 1;
    if (input_down(in, SDL_SCANCODE_RIGHT, SDL_SCANCODE_D)) tx += 1;
    if (input_down(in, SDL_SCANCODE_UP, SDL_SCANCODE_W)) ty -= 1;
    if (input_down(in, SDL_SCANCODE_DOWN, SDL_SCANCODE_S)) ty += 1;
    if (tx && ty) { tx *= 0.7071f; ty *= 0.7071f; }

    /* Smooth acceleration feels like a ship with mass instead of an instant cursor. */
    float speed = PLAYER_SPEED * p->speed;
    p->vx = approachf(p->vx, tx * speed, 10.0f, dt);
    p->vy = approachf(p->vy, ty * speed, 10.0f, dt);
    p->x = clampf(p->x + p->vx * dt, PLAYER_W / 2.0f, SCREEN_W - PLAYER_W / 2.0f);
    p->y = clampf(p->y + p->vy * dt, SCREEN_H * 0.35f, SCREEN_H - PLAYER_H / 2.0f);
    p->bank = approachf(p->bank, clampf(p->vx / PLAYER_SPEED, -1, 1), 8.0f, dt);

    if (p->invuln > 0) p->invuln -= dt;
    if (p->fire_cd > 0) p->fire_cd -= dt;

    if (input_down(in, SDL_SCANCODE_SPACE, SDL_SCANCODE_J) && p->fire_cd <= 0 && g->jump <= 0) {
        float side = p->gun ? 1.0f : -1.0f;
        float wing = PLAYER_W * 0.46f * (1.0f - 0.3f * SDL_fabsf(p->bank));
        bullet_fire(g, p->x + side * wing, p->y - 10, 0, -950, 1.0f, true);
        if (p->double_time > 0) {
            /* Triple laser: a centre shot plus two angled ones. */
            bullet_fire(g, p->x, p->y - 40, 0, -1000, 1.0f, true);
            bullet_fire(g, p->x - side * wing, p->y - 10, -side * 170, -930, 1.0f, true);
        }
        audio_play(SFX_LASER_PLAYER);
        p->gun ^= 1;
        float rapid = 1.0f + 0.15f * g->upg[UPG_RAPID_FIRE];
        p->fire_cd = FIRE_COOLDOWN / (p->firepower * rapid * ability_fire_rate(g));
    }

    /* Two engines leave a trail in the era's engine colour. */
    float spread = PLAYER_W * 0.12f * (1.0f - 0.3f * SDL_fabsf(p->bank));
    particles_engine(p->x - spread, p->y + PLAYER_H * 0.45f, p->vx * 0.3f, 0, g->era->engine);
    particles_engine(p->x + spread, p->y + PLAYER_H * 0.45f, p->vx * 0.3f, 0, g->era->engine);
}

/* Fake 3D roll: when the ship banks it gets narrower and tilts a little. */
void player_draw_ship(App *app, SDL_Texture *t, SDL_Color engine, float x, float y, float bank,
                      float scale, Uint8 alpha)
{
    SDL_Renderer *r = app->renderer;
    int tw, th;
    SDL_QueryTexture(t, NULL, NULL, &tw, &th);
    float w = PLAYER_W * scale * (1.0f - 0.32f * SDL_fabsf(bank));
    float h = PLAYER_W * scale * th / tw;

    /* Engine glow behind the ship. */
    SDL_Texture *glow = app->assets.glow;
    SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD);
    SDL_SetTextureColorMod(glow, engine.r, engine.g, engine.b);
    SDL_SetTextureAlphaMod(glow, (Uint8)(alpha * 0.8f));
    SDL_Rect eg = {(int)(x - w * 0.4f), (int)(y + h * 0.2f), (int)(w * 0.8f), (int)(h * 0.6f)};
    SDL_RenderCopy(r, glow, NULL, &eg);
    SDL_SetTextureColorMod(glow, 255, 255, 255);
    SDL_SetTextureAlphaMod(glow, 255);

    SDL_SetTextureAlphaMod(t, alpha);
    SDL_Rect dst = {(int)(x - w / 2), (int)(y - h / 2), (int)w, (int)h};
    SDL_RenderCopyEx(r, t, NULL, &dst, bank * 10.0, NULL, SDL_FLIP_NONE);
    SDL_SetTextureAlphaMod(t, 255);
}

void player_render(App *app, const Game *g, float ox, float oy)
{
    const Player *p = &g->player;
    if (!p->alive)
        return;
    /* Blink while invulnerable. */
    if (p->invuln > 0 && ((int)(p->invuln * 12) & 1))
        return;
    player_draw_ship(app, app->assets.ships[g->era->player_ship], g->era->engine,
                     p->x + ox, p->y + oy, p->bank, 1.0f, 255);
}
