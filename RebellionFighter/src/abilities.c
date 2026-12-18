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

static Ability current(const Player *p)
{
    return p->pilot->ability;
}

static bool active(const Player *p, Ability a)
{
    return current(p) == a && p->ability_time > 0;
}

static void force_push(Game *g, Player *p)
{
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
        if (!e->active || e->type == ENEMY_OBSTACLE)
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
    p->shockwave = SHOCK_TIME;
    p->shock_x = p->x;
    p->shock_y = p->y;
    game_add_shake(g, 14);
    input_rumble(0.5f, 250);
}

static void activate(Game *g, Player *p)
{
    Ability a = current(p);
    p->ability_cd = ABILITIES[a].cooldown * (1.0f - 0.15f * g->upg[UPG_ABILITY]);
    p->ability_time = ABILITIES[a].duration;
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
        force_push(g, p);
        break;
    case ABILITY_WINGMEN:
        for (int i = 0; i < 2; i++) {
            p->wing_x[i] = p->x + (i ? 1 : -1) * 400.0f;
            p->wing_y[i] = SCREEN_H + 80.0f;
        }
        p->wing_fire = WING_FIRE;
        break;
    default:
        break;
    }
}

void ability_update(App *app, Game *g, Player *p, float dt)
{
    if (p->shockwave > 0) p->shockwave -= dt;
    if (p->ability_cd > 0) p->ability_cd -= dt;
    if (p->ability_time > 0) p->ability_time -= dt;
    if (!p->alive)
        return;

    Controls c;
    player_controls(app, g, p, &c);
    if (c.ability && p->ability_cd <= 0 && g->jump <= 0)
        activate(g, p);

    if (active(p, ABILITY_WINGMEN)) {
        for (int i = 0; i < 2; i++) {
            float tx = clampf(p->x + (i ? 1 : -1) * WING_OFFSET_X, 40, SCREEN_W - 40);
            p->wing_x[i] = approachf(p->wing_x[i], tx, 5.0f, dt);
            p->wing_y[i] = approachf(p->wing_y[i], p->y + WING_OFFSET_Y, 5.0f, dt);
            particles_engine(p->wing_x[i], p->wing_y[i] + 32, 0, 0, g->era->engine);
        }
        p->wing_fire -= dt;
        if (p->wing_fire <= 0 && g->jump <= 0) {
            p->wing_fire = WING_FIRE;
            for (int i = 0; i < 2; i++)
                bullet_fire(g, p->wing_x[i], p->wing_y[i] - 30, 0, -950, 0.9f, true);
        }
    }
}

float ability_enemy_time_scale(const Game *g)
{
    for (int i = 0; i < g->player_count; i++)
        if (active(&g->players[i], ABILITY_SLOW_TIME))
            return 0.35f;
    return 1.0f;
}

float ability_fire_rate(const Player *p)
{
    return active(p, ABILITY_OVERDRIVE) ? 3.0f : 1.0f;
}

void ability_render(App *app, const Game *g, const Player *p, float ox, float oy)
{
    SDL_Renderer *r = app->renderer;
    SDL_Texture *glow = app->assets.glow;

    if (active(p, ABILITY_WINGMEN)) {
        /* Fade out in the last second. */
        Uint8 a = (Uint8)(clampf(p->ability_time, 0, 1) * 255);
        for (int i = 0; i < 2; i++)
            player_draw_ship(app, app->assets.ships[g->era->player_ship], g->era->engine,
                             p->wing_x[i] + ox, p->wing_y[i] + oy, p->bank, 0.65f, a);
    }

    if (active(p, ABILITY_OVERDRIVE) && p->alive) {
        /* Hot glow around the ship. */
        float pulse = 0.6f + 0.4f * SDL_sinf(p->ability_time * 18);
        SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD);
        SDL_SetTextureColorMod(glow, 255, 150, 60);
        SDL_SetTextureAlphaMod(glow, (Uint8)(220 * pulse));
        SDL_Rect d = {(int)(p->x + ox - 80), (int)(p->y + oy - 80), 160, 160};
        SDL_RenderCopy(r, glow, NULL, &d);
        SDL_SetTextureColorMod(glow, 255, 255, 255);
        SDL_SetTextureAlphaMod(glow, 255);
    }

    if (active(p, ABILITY_SLOW_TIME)) {
        /* Blue tint over the battlefield. */
        float in_ = clampf((ABILITIES[ABILITY_SLOW_TIME].duration - p->ability_time) * 5, 0, 1);
        float f = clampf(p->ability_time, 0, 1) * in_;
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 40, 90, 200, (Uint8)(f * 75));
        SDL_RenderFillRect(r, NULL);
    }

    if (p->shockwave > 0) {
        /* Expanding ring of glow dots. */
        float t = 1.0f - p->shockwave / SHOCK_TIME;
        float radius = PUSH_RADIUS * (0.15f + 0.85f * t);
        Uint8 a = (Uint8)((1.0f - t) * 255);
        SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD);
        SDL_SetTextureColorMod(glow, 150, 210, 255);
        SDL_SetTextureAlphaMod(glow, a);
        int dots = 72;
        int sz = (int)(46 * (1.0f - 0.5f * t));
        for (int i = 0; i < dots; i++) {
            float ang = i * 2 * PI_F / dots;
            SDL_Rect d = {(int)(p->shock_x + ox + SDL_cosf(ang) * radius - sz / 2),
                          (int)(p->shock_y + oy + SDL_sinf(ang) * radius - sz / 2), sz, sz};
            SDL_RenderCopy(r, glow, NULL, &d);
        }
        SDL_SetTextureColorMod(glow, 255, 255, 255);
        SDL_SetTextureAlphaMod(glow, 255);
    }
}

/* Bottom-left for player 1, bottom-right for player 2. */
void ability_render_hud(App *app, const Game *g, const Player *p)
{
    SDL_Renderer *r = app->renderer;
    const AbilityInfo *info = &ABILITIES[current(p)];
    int w = 220, h = 10, y = SCREEN_H - 62;
    int x = p->id ? SCREEN_W - 20 - w : 20;
    TextAlign al = p->id ? ALIGN_RIGHT : ALIGN_LEFT;
    int tx = p->id ? SCREEN_W - 20 : 20;

    char name[64];
    if (g->player_count > 1)
        snprintf(name, sizeof name, "P%d  %s", p->id + 1, p->pilot->name);
    else
        snprintf(name, sizeof name, "%s", p->pilot->name);
    text_draw(r, app->assets.font_small, name, tx, y - 26,
              p->alive ? (SDL_Color){180, 180, 200, 255} : (SDL_Color){120, 80, 80, 255}, al);

    bool ready = p->ability_cd <= 0;
    SDL_Color col = ready ? (SDL_Color){120, 220, 255, 255} : (SDL_Color){150, 150, 170, 255};
    char buf[64];
    const char *keyname = g->player_count == 1 ? (input_has_gamepad() ? "X" : "SHIFT")
                          : p->id == 0 ? "L-SHIFT" : "R-SHIFT";
    snprintf(buf, sizeof buf, "%s  [%s]", info->name, keyname);
    text_draw(r, app->assets.font_small, buf, tx, y, col, al);

    float full_cd = info->cooldown * (1.0f - 0.15f * g->upg[UPG_ABILITY]);
    float fill = ready ? 1.0f : 1.0f - p->ability_cd / full_cd;
    if (p->ability_time > 0 && info->duration > 0)
        fill = p->ability_time / info->duration;   /* show time left while it runs */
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
