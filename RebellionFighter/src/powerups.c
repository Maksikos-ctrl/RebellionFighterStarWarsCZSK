#include "game.h"
#include "audio.h"
#include "particles.h"
#include "text.h"
#include "util.h"

#define PICKUP_RADIUS 44.0f

typedef struct {
    const char *label;   /* drawn on the capsule */
    const char *popup;   /* shown over the player on pickup */
    SDL_Color color;
} PowerInfo;

static const PowerInfo INFO[POWER_COUNT] = {
    [POWER_SHIELD] = {"S", "SHIELD UP", {80, 200, 255, 255}},
    [POWER_DOUBLE] = {"3x", "TRIPLE LASER", {255, 120, 60, 255}},
    [POWER_REPAIR] = {"+", "HULL REPAIRED", {90, 255, 120, 255}},
};

void powerup_maybe_drop(Game *g, float x, float y, bool big_enemy)
{
    float chance = big_enemy ? 0.35f : 0.07f;
    if (frand(0, 1) > chance)
        return;

    PowerType type;
    int roll = rand() % 100;
    if (roll < 35) type = POWER_SHIELD;
    else if (roll < 70) type = POWER_DOUBLE;
    else type = POWER_REPAIR;
    /* No point dropping a repair kit when the hull is fine. */
    bool hurt = false;
    for (int i = 0; i < g->player_count; i++)
        hurt |= g->players[i].alive && g->players[i].lives < g->players[i].max_hp;
    if (type == POWER_REPAIR && !hurt)
        type = rand() % 2 ? POWER_SHIELD : POWER_DOUBLE;

    for (int i = 0; i < MAX_POWERUPS; i++) {
        PowerUp *p = &g->powerups[i];
        if (!p->active) {
            *p = (PowerUp){type, x, y, 0, true};
            return;
        }
    }
}

static void apply(Player *pl, PowerType type)
{
    switch (type) {
    case POWER_SHIELD:
        pl->shield_hits = 3;
        break;
    case POWER_DOUBLE:
        pl->double_time = 12.0f;
        break;
    case POWER_REPAIR:
        pl->lives = SDL_min(pl->max_hp, pl->lives + 2);
        break;
    default:
        break;
    }
    pl->popup = INFO[type].popup;
    pl->popup_time = 1.4f;
    SDL_Color c = INFO[type].color;
    particles_sparks(pl->x, pl->y, c.r, c.g, c.b);
    audio_play(SFX_POWERUP);
}

void powerups_update(Game *g, float dt)
{
    for (int i = 0; i < g->player_count; i++) {
        Player *pl = &g->players[i];
        if (pl->double_time > 0)
            pl->double_time -= dt;
        if (pl->popup_time > 0)
            pl->popup_time -= dt;
    }

    for (int i = 0; i < MAX_POWERUPS; i++) {
        PowerUp *p = &g->powerups[i];
        if (!p->active)
            continue;
        p->t += dt;
        p->y += 110 * dt;
        p->x += SDL_sinf(p->t * 3) * 40 * dt;
        for (int k = 0; k < g->player_count && p->active; k++) {
            Player *pl = &g->players[k];
            float dx = p->x - pl->x, dy = p->y - pl->y;
            if (pl->alive && dx * dx + dy * dy < PICKUP_RADIUS * PICKUP_RADIUS) {
                p->active = false;
                apply(pl, p->type);
            }
        }
        if (p->active && p->y > SCREEN_H + 40) {
            p->active = false;
        }
    }
}

void powerups_render(App *app, const Game *g, float ox, float oy)
{
    SDL_Renderer *r = app->renderer;
    SDL_Texture *glow = app->assets.glow;
    for (int i = 0; i < MAX_POWERUPS; i++) {
        const PowerUp *p = &g->powerups[i];
        if (!p->active)
            continue;
        SDL_Color c = INFO[p->type].color;
        float pulse = 0.8f + 0.2f * SDL_sinf(p->t * 8);
        float x = p->x + ox, y = p->y + oy;

        /* Big additive halo, then a solid coloured core drawn twice for density. */
        SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD);
        SDL_SetTextureColorMod(glow, c.r, c.g, c.b);
        SDL_SetTextureAlphaMod(glow, (Uint8)(255 * pulse));
        int s = (int)(130 * pulse);
        SDL_Rect outer = {(int)x - s / 2, (int)y - s / 2, s, s};
        SDL_RenderCopy(r, glow, NULL, &outer);
        SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_BLEND);
        SDL_SetTextureAlphaMod(glow, 255);
        SDL_Rect core = {(int)x - 30, (int)y - 30, 60, 60};
        SDL_RenderCopy(r, glow, NULL, &core);
        SDL_RenderCopy(r, glow, NULL, &core);
        SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD);
        SDL_SetTextureColorMod(glow, 255, 255, 255);

        /* Capsule ring and label. */
        SDL_SetRenderDrawColor(r, c.r, c.g, c.b, 255);
        for (int k = 0; k < 24; k++) {
            float a = k * 2 * PI_F / 24 + p->t * 2;
            SDL_Rect dot = {(int)(x + SDL_cosf(a) * 22) - 1, (int)(y + SDL_sinf(a) * 22) - 1, 3, 3};
            SDL_RenderFillRect(r, &dot);
        }
        text_draw(r, app->assets.font_medium, INFO[p->type].label, (int)x, (int)y - 19,
                  (SDL_Color){255, 255, 255, 255}, ALIGN_CENTER);
    }

    for (int i = 0; i < g->player_count; i++) {
        const Player *pl = &g->players[i];
        if (pl->popup_time <= 0 || !pl->alive)
            continue;
        Uint8 a = (Uint8)(clampf(pl->popup_time, 0, 1) * 255);
        float rise = (1.4f - pl->popup_time) * 40;
        text_draw(r, app->assets.font_small, pl->popup, (int)(pl->x + ox),
                  (int)(pl->y - 80 - rise + oy), (SDL_Color){255, 255, 255, a}, ALIGN_CENTER);
    }
}

void player_render_shield(App *app, const Player *p, float ox, float oy)
{
    if (!p->alive || p->shield_hits <= 0)
        return;
    SDL_Texture *glow = app->assets.glow;
    float pulse = 0.75f + 0.25f * SDL_sinf(app->time * 6);
    SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD);
    SDL_SetTextureColorMod(glow, 70, 170, 255);
    SDL_SetTextureAlphaMod(glow, (Uint8)((60 + 30 * p->shield_hits) * pulse));
    SDL_Rect dst = {(int)(p->x + ox - 75), (int)(p->y + oy - 75), 150, 150};
    SDL_RenderCopy(app->renderer, glow, NULL, &dst);
    SDL_SetTextureColorMod(glow, 255, 255, 255);
    SDL_SetTextureAlphaMod(glow, 255);
}
