#include <stdio.h>
#include "game.h"
#include "particles.h"
#include "starfield.h"
#include "text.h"
#include "util.h"
#include "audio.h"

#define PLAYER_RADIUS 26.0f

static int kills_for_wave(int wave) { return 8 + wave * 4; }

static float spawn_interval(int wave)
{
    float t = 1.3f - 0.11f * (wave - 1);
    return t < 0.32f ? 0.32f : t;
}

void game_reset(Game *g)
{
    *g = (Game){0};
    player_reset(&g->player);
    g->wave = 1;
    /* For testing: RF_START_WAVE=5 starts at wave 5. */
    const char *start = SDL_getenv("RF_START_WAVE");
    if (start && SDL_atoi(start) > 1)
        g->wave = SDL_atoi(start);
    g->banner = 2.5f;
    g->spawn_timer = 1.5f;
    particles_clear();
    audio_play(VO_START);
}

void game_add_shake(Game *g, float amount)
{
    g->shake = SDL_min(g->shake + amount, 28.0f);
}

bool game_finished(const Game *g)
{
    return !g->player.alive && g->death_timer > 2.2f;
}

static bool hit(float ax, float ay, float bx, float by, float r)
{
    float dx = ax - bx, dy = ay - by;
    return dx * dx + dy * dy < r * r;
}

static void damage_player(Game *g)
{
    Player *p = &g->player;
    if (!p->alive || p->invuln > 0)
        return;
    p->lives--;
    g->hurt_flash = 0.35f;
    game_add_shake(g, 14);
    particles_explosion(p->x, p->y, 0.5f);
    if (p->lives <= 0) {
        p->alive = false;
        g->death_timer = 0;
        particles_explosion(p->x, p->y, 1.6f);
        game_add_shake(g, 26);
        audio_play(SFX_EXPLOSION_BIG);
        audio_play(VO_GAME_OVER);
    } else {
        p->invuln = 2.0f;
        audio_play(SFX_HURT);
        audio_play(VO_HIT);
    }
}

static void kill_enemy(Game *g, Enemy *e)
{
    e->active = false;
    g->score += enemy_score(e->type) * g->wave;
    g->kills++;
    g->wave_kills++;
    bool big = e->type == ENEMY_GUNNER || e->type == ENEMY_BOMBER;
    particles_explosion(e->x, e->y, e->type == ENEMY_BOMBER ? 1.8f : big ? 1.3f : 0.9f);
    game_add_shake(g, big ? 12 : 5);
    audio_play(big ? SFX_EXPLOSION_BIG : SFX_EXPLOSION);

    if (g->wave_kills >= kills_for_wave(g->wave)) {
        g->wave++;
        g->wave_kills = 0;
        g->banner = 2.5f;
        audio_play(VO_WAVE_CLEARED);
        audio_play(SFX_ALARM);
        audio_music(g->wave >= 4 ? MUSIC_BATTLE_2 : MUSIC_BATTLE_1);
    }
}

static void collisions(Game *g)
{
    Player *p = &g->player;

    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &g->bullets[i];
        if (!b->active)
            continue;
        if (b->from_player) {
            for (int j = 0; j < MAX_ENEMIES; j++) {
                Enemy *e = &g->enemies[j];
                float rad = enemy_radius(e->type);
                if (e->active && hit(b->x, b->y, e->x, e->y, rad)) {
                    b->active = false;
                    particles_sparks(b->x, b->y, 255, 120, 80);
                    e->flash = 0.08f;
                    audio_play(SFX_HIT);
                    if (--e->hp <= 0)
                        kill_enemy(g, e);
                    break;
                }
            }
        } else if (p->alive && hit(b->x, b->y, p->x, p->y, PLAYER_RADIUS)) {
            b->active = false;
            particles_sparks(b->x, b->y, 120, 255, 120);
            damage_player(g);
        }
    }

    /* Ramming an enemy hurts both. */
    for (int j = 0; j < MAX_ENEMIES; j++) {
        Enemy *e = &g->enemies[j];
        if (e->active && p->alive && p->invuln <= 0 &&
            hit(e->x, e->y, p->x, p->y, PLAYER_RADIUS + enemy_radius(e->type) * 0.8f)) {
            kill_enemy(g, e);
            damage_player(g);
        }
    }
}

void game_update(App *app, Game *g, float dt)
{
    starfield_update(dt, 1.0f + 0.1f * (g->wave - 1));
    player_update(app, g, dt);

    g->spawn_timer -= dt;
    if (g->spawn_timer <= 0 && g->banner < 1.5f && g->player.alive) {
        enemy_spawn(g);
        g->spawn_timer = spawn_interval(g->wave) * frand(0.7f, 1.3f);
    }

    enemies_update(g, dt);
    bullets_update(g, dt);
    collisions(g);
    particles_update(dt);

    if (!g->player.alive) g->death_timer += dt;
    if (g->banner > 0) g->banner -= dt;
    if (g->hurt_flash > 0) g->hurt_flash -= dt;
    g->shake = approachf(g->shake, 0, 6.0f, dt);
}

static void render_hud(App *app, const Game *g)
{
    SDL_Renderer *r = app->renderer;
    SDL_Color white = {255, 255, 255, 255};
    SDL_Color gold = {255, 220, 90, 255};
    SDL_Color cyan = {80, 200, 255, 255};
    char buf[64];

    snprintf(buf, sizeof buf, "SCORE %07d", g->score);
    text_draw_glow(r, app->assets.font_medium, buf, 20, 14, white, cyan, ALIGN_LEFT);
    snprintf(buf, sizeof buf, "HI %07d", SDL_max(app->high_score, g->score));
    text_draw(r, app->assets.font_small, buf, 22, 52, (SDL_Color){180, 180, 200, 255}, ALIGN_LEFT);

    snprintf(buf, sizeof buf, "WAVE %d", g->wave);
    text_draw(r, app->assets.font_small, buf, SCREEN_W / 2, 18, gold, ALIGN_CENTER);

    for (int i = 0; i < PLAYER_MAX_HP / 2; i++) {
        /* Hearts fill from the left; each one is worth two hits. */
        int left = g->player.lives - 2 * i;
        SDL_Rect dst = {SCREEN_W - 50 - (PLAYER_MAX_HP / 2 - 1 - i) * 40, 16, 32, 32};
        SDL_Texture *t = left == 1 ? app->assets.heart_half : app->assets.heart;
        SDL_SetTextureAlphaMod(t, left > 0 ? 255 : 50);
        SDL_RenderCopy(r, t, NULL, &dst);
        SDL_SetTextureAlphaMod(t, 255);
    }

    if (g->banner > 0) {
        float a = clampf(g->banner, 0, 1);
        snprintf(buf, sizeof buf, "WAVE %d", g->wave);
        text_draw_glow(r, app->assets.font_big, buf, SCREEN_W / 2, SCREEN_H / 2 - 60,
                       (SDL_Color){255, 230, 120, (Uint8)(a * 255)},
                       (SDL_Color){255, 140, 0, (Uint8)(a * 255)}, ALIGN_CENTER);
    }
}

void game_render(App *app, Game *g)
{
    SDL_Renderer *r = app->renderer;
    float ox = 0, oy = 0;
    if (g->shake > 0.3f) {
        ox = frand(-g->shake, g->shake);
        oy = frand(-g->shake, g->shake);
    }

    starfield_render(app, ox, oy);
    enemies_render(app, g, ox, oy);
    bullets_render(app, g, ox, oy);
    player_render(app, &g->player, ox, oy);
    particles_render(app, ox, oy);

    if (g->hurt_flash > 0) {
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 255, 0, 0, (Uint8)(g->hurt_flash / 0.35f * 90));
        SDL_RenderFillRect(r, NULL);
    }

    render_hud(app, g);
}
