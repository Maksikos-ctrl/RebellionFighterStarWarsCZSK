/* Pilot special abilities: one per pilot, fired with SHIFT (or K / E),
 * then it recharges. */
#include <stdio.h>
#include "game.h"
#include "era.h"
#include "particles.h"
#include "text.h"
#include "util.h"
#include "audio.h"

#define PUSH_RADIUS 450.0f
#define SHOCK_TIME 0.45f
#define WING_OFFSET_X 110.0f
#define WING_OFFSET_Y 30.0f
#define WING_FIRE 0.22f

static Ability current(const Game *g)
{
    return g->pilot->ability;
}

static bool active(const Game *g, Ability a)
{
    return current(g) == a && g->ability_time > 0;
}

static void force_push(Game *g)
{
    const Player *p = &g->player;
    float r2 = PUSH_RADIUS * PUSH_RADIUS;

    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &g->bullets[i];
        if (!b->active || b->from_player)
            continue;
        float dx = b->x - p->x, dy = b->y - p->y;
        if (dx * dx + dy * dy < r2) {
            b->active = false;
            particles_sparks(b->x, b->y, 140, 200, 255);
        }
    }
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &g->enemies[i];
        if (!e->active)
            continue;
        float dx = e->x - p->x, dy = e->y - p->y;
        if (dx * dx + dy * dy < r2) {
            e->hp -= 3;
            if (e->hp <= 0)
                game_kill_enemy(g, e);
        }
    }
    if (g->boss.active && !g->boss.dying) {
        float dx = g->boss.x - p->x, dy = g->boss.y - p->y;
        if (dx * dx + dy * dy < (PUSH_RADIUS + 200) * (PUSH_RADIUS + 200))
            game_hit_boss(g, 10, g->boss.x, g->boss.y);
    }
    g->shockwave = SHOCK_TIME;
    g->shock_x = p->x;
    g->shock_y = p->y;
    game_add_shake(g, 14);
    input_rumble(0.5f, 250);
}

static void activate(Game *g)
{
    const Player *p = &g->player;
    Ability a = current(g);
    g->ability_cd = ABILITIES[a].cooldown * (1.0f - 0.15f * g->upg[UPG_ABILITY]);
    g->ability_time = ABILITIES[a].duration;
    audio_play(a == ABILITY_MISSILES ? SFX_LASER_HEAVY : SFX_WHOOSH);

    switch (a) {
    case ABILITY_MISSILES:
        for (int i = 0; i < 6; i++) {
            float side = i < 3 ? -1.0f : 1.0f;
            float k = (float)(i % 3);
            bullet_fire_missile(g, p->x + side * (20 + k * 12), p->y - 10,
                                side * (160 + k * 90), -220 - k * 40);
        }
        break;
    case ABILITY_FORCE_PUSH:
        force_push(g);
        break;
    case ABILITY_WINGMEN:
        for (int i = 0; i < 2; i++) {
            g->wing_x[i] = p->x + (i ? 1 : -1) * 400.0f;
            g->wing_y[i] = SCREEN_H + 80.0f;
        }
        g->wing_fire = WING_FIRE;
        break;
    default:
        break;
    }
}

void ability_update(App *app, Game *g, float dt)
{
    if (g->shockwave > 0) g->shockwave -= dt;
    if (g->ability_cd > 0) g->ability_cd -= dt;
    if (g->ability_time > 0) g->ability_time -= dt;

    const Player *p = &g->player;
    if (!p->alive)
        return;

    const Input *in = &app->input;
    bool pressed = input_pressed(in, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT) ||
                   input_pressed(in, SDL_SCANCODE_K, SDL_SCANCODE_E);
    if (pressed && g->ability_cd <= 0 && g->jump <= 0)
        activate(g);

    if (active(g, ABILITY_WINGMEN)) {
        for (int i = 0; i < 2; i++) {
            float tx = clampf(p->x + (i ? 1 : -1) * WING_OFFSET_X, 40, SCREEN_W - 40);
            g->wing_x[i] = approachf(g->wing_x[i], tx, 5.0f, dt);
            g->wing_y[i] = approachf(g->wing_y[i], p->y + WING_OFFSET_Y, 5.0f, dt);
            particles_engine(g->wing_x[i], g->wing_y[i] + 32, 0, 0, g->era->engine);
        }
        g->wing_fire -= dt;
        if (g->wing_fire <= 0 && g->jump <= 0) {
            g->wing_fire = WING_FIRE;
            for (int i = 0; i < 2; i++)
                bullet_fire(g, g->wing_x[i], g->wing_y[i] - 30, 0, -950, 0.9f, true);
        }
    }
}

float ability_enemy_time_scale(const Game *g)
{
    return active(g, ABILITY_SLOW_TIME) ? 0.35f : 1.0f;
}

float ability_fire_rate(const Game *g)
{
    return active(g, ABILITY_OVERDRIVE) ? 3.0f : 1.0f;
}

void ability_render(App *app, const Game *g, float ox, float oy)
{
    SDL_Renderer *r = app->renderer;
    SDL_Texture *glow = app->assets.glow;

    if (active(g, ABILITY_WINGMEN)) {
        /* Fade out in the last second. */
        Uint8 a = (Uint8)(clampf(g->ability_time, 0, 1) * 255);
        for (int i = 0; i < 2; i++)
            player_draw_ship(app, app->assets.ships[g->era->player_ship], g->era->engine,
                             g->wing_x[i] + ox, g->wing_y[i] + oy, g->player.bank, 0.65f, a);
    }

    if (active(g, ABILITY_OVERDRIVE) && g->player.alive) {
        /* Hot glow around the ship. */
        float pulse = 0.6f + 0.4f * SDL_sinf(g->ability_time * 18);
        SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD);
        SDL_SetTextureColorMod(glow, 255, 150, 60);
        SDL_SetTextureAlphaMod(glow, (Uint8)(220 * pulse));
        SDL_Rect d = {(int)(g->player.x + ox - 80), (int)(g->player.y + oy - 80), 160, 160};
        SDL_RenderCopy(r, glow, NULL, &d);
        SDL_SetTextureColorMod(glow, 255, 255, 255);
        SDL_SetTextureAlphaMod(glow, 255);
    }

    if (active(g, ABILITY_SLOW_TIME)) {
        /* Blue tint over the battlefield. */
        float in_ = clampf((ABILITIES[ABILITY_SLOW_TIME].duration - g->ability_time) * 5, 0, 1);
        float f = clampf(g->ability_time, 0, 1) * in_;
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 40, 90, 200, (Uint8)(f * 75));
        SDL_RenderFillRect(r, NULL);
    }

    if (g->shockwave > 0) {
        /* Expanding ring of glow dots. */
        float t = 1.0f - g->shockwave / SHOCK_TIME;
        float radius = PUSH_RADIUS * (0.15f + 0.85f * t);
        Uint8 a = (Uint8)((1.0f - t) * 255);
        SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD);
        SDL_SetTextureColorMod(glow, 150, 210, 255);
        SDL_SetTextureAlphaMod(glow, a);
        int dots = 72;
        int sz = (int)(46 * (1.0f - 0.5f * t));
        for (int i = 0; i < dots; i++) {
            float ang = i * 2 * PI_F / dots;
            SDL_Rect d = {(int)(g->shock_x + ox + SDL_cosf(ang) * radius - sz / 2),
                          (int)(g->shock_y + oy + SDL_sinf(ang) * radius - sz / 2), sz, sz};
            SDL_RenderCopy(r, glow, NULL, &d);
        }
        SDL_SetTextureColorMod(glow, 255, 255, 255);
        SDL_SetTextureAlphaMod(glow, 255);
    }
}

void ability_render_hud(App *app, const Game *g)
{
    SDL_Renderer *r = app->renderer;
    const AbilityInfo *info = &ABILITIES[current(g)];
    int x = 20, y = SCREEN_H - 62, w = 220, h = 10;

    text_draw(r, app->assets.font_small, g->pilot->name, x, y - 26,
              (SDL_Color){180, 180, 200, 255}, ALIGN_LEFT);

    bool ready = g->ability_cd <= 0;
    SDL_Color col = ready ? (SDL_Color){120, 220, 255, 255} : (SDL_Color){150, 150, 170, 255};
    char buf[64];
    snprintf(buf, sizeof buf, "%s  [%s]", info->name, input_has_gamepad() ? "X" : "SHIFT");
    text_draw(r, app->assets.font_small, buf, x, y, col, ALIGN_LEFT);

    float full_cd = info->cooldown * (1.0f - 0.15f * g->upg[UPG_ABILITY]);
    float fill = ready ? 1.0f : 1.0f - g->ability_cd / full_cd;
    if (g->ability_time > 0 && info->duration > 0)
        fill = g->ability_time / info->duration;   /* show time left while it runs */
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 255, 255, 255, 40);
    SDL_Rect bg = {x, y + 28, w, h};
    SDL_RenderFillRect(r, &bg);
    if (ready) {
        Uint8 a = (Uint8)(180 + 75 * SDL_sinf(SDL_GetTicks() / 150.0f));
        SDL_SetRenderDrawColor(r, 120, 220, 255, a);
    } else {
        SDL_SetRenderDrawColor(r, 255, 170, 60, 220);
    }
    SDL_Rect fg = {x, y + 28, (int)(w * clampf(fill, 0, 1)), h};
    SDL_RenderFillRect(r, &fg);
}
