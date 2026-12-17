#include <stdio.h>
#include "game.h"
#include "audio.h"
#include "era.h"
#include "particles.h"
#include "text.h"
#include "util.h"

static void boss_size(const Game *g, SDL_Texture *t, float *w, float *h)
{
    int tw, th;
    SDL_QueryTexture(t, NULL, NULL, &tw, &th);
    *w = g->era->boss_width;
    *h = *w * th / tw;
}

/* Sprite size without a texture handy: both bosses are drawn with known aspect ratios. */
static float boss_h(const Game *g)
{
    return g->era->boss_ship == SHIP_BOSS_CARRIER ? g->era->boss_width * 300.0f / 520.0f
                                                  : g->era->boss_width * 520.0f / 380.0f;
}

void boss_start(Game *g)
{
    Boss *b = &g->boss;
    int cycle = (g->wave - 1) / WAVES_PER_LOCATION;  /* how many bosses came before */
    *b = (Boss){0};
    b->active = true;
    b->max_hp = b->hp = 140.0f + 45.0f * cycle;
    if (SDL_getenv("RF_QUICK_WAVES"))
        b->max_hp = b->hp = 20.0f;   /* testing: short boss fights */
    b->x = SCREEN_W / 2.0f;
    b->y = -boss_h(g) / 2;
    b->target_y = SDL_min(boss_h(g) / 2 + 40, 230);
    b->vx = 110;
    b->fire_timer = 2.5f;
    b->fire_timer2 = 4.0f;
    b->spawn_timer = 5.0f;
    g->boss_banner = 3.5f;
    audio_play(SFX_ALARM);
    audio_play(g->era->vo_boss);
}

bool boss_hit_test(const Game *g, float x, float y, float extra)
{
    const Boss *b = &g->boss;
    if (!b->active || b->dying)
        return false;
    float rx = g->era->boss_width * 0.45f + extra, ry = boss_h(g) * 0.42f + extra;
    float dx = (x - b->x) / rx, dy = (y - b->y) / ry;
    return dx * dx + dy * dy < 1.0f;
}

bool boss_damage(Game *g, float amount, float x, float y)
{
    Boss *b = &g->boss;
    if (!b->active || b->dying)
        return false;
    b->hp -= amount;
    b->flash = 0.06f;
    particles_sparks(x, y, 255, 200, 120);
    if (b->hp <= 0) {
        b->hp = 0;
        b->dying = true;
        b->death_timer = 0;
        audio_play(SFX_EXPLOSION_BIG);
        return true;
    }
    return false;
}

static void shoot(Game *g, float x, float y, float angle, float speed, float size)
{
    bullet_fire(g, x, y, SDL_cosf(angle) * speed, SDL_sinf(angle) * speed, size, false);
    SDL_Color c = size > 1.2f ? g->era->heavy_laser : g->era->enemy_laser;
    particles_sparks(x, y, c.r, c.g, c.b);
}

static void random_hull_point(const Game *g, float *x, float *y)
{
    float a = frand(0, 2 * PI_F), d = SDL_sqrtf(frand(0, 1));
    *x = g->boss.x + SDL_cosf(a) * d * g->era->boss_width * 0.4f;
    *y = g->boss.y + SDL_sinf(a) * d * boss_h(g) * 0.35f;
}

void boss_update(Game *g, float dt)
{
    Boss *b = &g->boss;
    if (!b->active)
        return;
    b->t += dt;
    if (b->flash > 0) b->flash -= dt;
    if (g->boss_banner > 0) g->boss_banner -= dt;

    if (b->dying) {
        /* A chain of explosions across the hull, then one huge blast. */
        b->death_timer += dt;
        b->y += 25 * dt;
        b->smoke_timer -= dt;
        if (b->smoke_timer <= 0) {
            float x, y;
            random_hull_point(g, &x, &y);
            particles_explosion(x, y, frand(0.6f, 1.2f));
            audio_play(SFX_EXPLOSION);
            game_add_shake(g, 6);
            b->smoke_timer = 0.14f;
        }
        if (b->death_timer > 2.6f) {
            particles_explosion(b->x, b->y, 3.5f);
            particles_explosion(b->x - 80, b->y + 20, 2.0f);
            particles_explosion(b->x + 80, b->y - 20, 2.0f);
            audio_play(SFX_EXPLOSION_BOSS);
            game_add_shake(g, 30);
            b->active = false;
        }
        return;
    }

    /* Fly in, then sweep left and right. */
    float half = g->era->boss_width / 2;
    b->y = approachf(b->y, b->target_y, 1.2f, dt);
    float speed_mul = b->phase == 2 ? 1.7f : 1.0f;
    b->x += b->vx * speed_mul * dt;
    if (b->x < half * 0.6f + 40 || b->x > SCREEN_W - half * 0.6f - 40)
        b->vx = -b->vx;
    b->x = clampf(b->x, half * 0.6f + 40, SCREEN_W - half * 0.6f - 40);

    float frac = b->hp / b->max_hp;
    b->phase = frac > 0.66f ? 0 : frac > 0.33f ? 1 : 2;
    bool can_shoot = g->player.alive && b->y > b->target_y - 40;
    float bottom = b->y + boss_h(g) * 0.35f;

    /* Damage smoke once the hull is below half. */
    if (frac < 0.5f) {
        b->smoke_timer -= dt;
        if (b->smoke_timer <= 0) {
            float x, y;
            random_hull_point(g, &x, &y);
            particles_sparks(x, y, 255, 150, 60);
            b->smoke_timer = 0.25f;
        }
    }
    if (!can_shoot)
        return;

    /* Side turrets: aimed bursts. */
    b->fire_timer -= dt;
    if (b->fire_timer <= 0) {
        for (int side = -1; side <= 1; side += 2) {
            float gx = b->x + side * g->era->boss_width * g->era->boss_gun_x;
            float a = SDL_atan2f(g->player.y - bottom, g->player.x - gx) + frand(-0.05f, 0.05f);
            shoot(g, gx, bottom, a, 400, 1.15f);
        }
        audio_play(SFX_LASER_ENEMY);
        if (b->burst <= 0)
            b->burst = b->phase == 2 ? 4 : 3;
        b->burst--;
        b->fire_timer = b->burst > 0 ? 0.13f : (b->phase == 2 ? 0.9f : 1.4f);
    }

    /* Main gun: heavy fans in phase 1, a rotating spiral in phase 2. */
    b->fire_timer2 -= dt;
    if (b->phase == 1 && b->fire_timer2 <= 0) {
        for (int k = 0; k < 9; k++) {
            float a = PI_F / 2 + (k - 4) * 0.17f;
            shoot(g, b->x, bottom, a, 300, 1.8f);
        }
        audio_play(SFX_LASER_HEAVY);
        b->fire_timer2 = 2.2f;
    } else if (b->phase == 2 && b->fire_timer2 <= 0) {
        b->spiral += 0.42f;
        shoot(g, b->x, b->y, b->spiral, 250, 1.6f);
        shoot(g, b->x, b->y, b->spiral + PI_F, 250, 1.6f);
        if ((int)(b->t * 10) % 3 == 0)
            audio_play(SFX_LASER_HEAVY);
        b->fire_timer2 = 0.16f;
    }

    /* Escorts launch from the hangars once it is damaged. */
    if (b->phase >= 1) {
        b->spawn_timer -= dt;
        if (b->spawn_timer <= 0) {
            enemy_spawn_type(g, ENEMY_DIVER, b->x - half * 0.5f);
            enemy_spawn_type(g, ENEMY_DIVER, b->x + half * 0.5f);
            b->spawn_timer = b->phase == 2 ? 3.5f : 5.0f;
        }
    }
}

void boss_render(App *app, const Game *g, float ox, float oy)
{
    const Boss *b = &g->boss;
    if (!b->active)
        return;
    SDL_Texture *t = app->assets.ships[g->era->boss_ship];
    float w, h;
    boss_size(g, t, &w, &h);
    /* Slight sway gives the huge ship some weight. */
    double angle = SDL_sinf(b->t * 0.8f) * 2.0;
    SDL_Rect dst = {(int)(b->x - w / 2 + ox), (int)(b->y - h / 2 + oy), (int)w, (int)h};

    Uint8 dim = b->dying ? (Uint8)(255 - SDL_min(150, b->death_timer * 60)) : 255;
    SDL_SetTextureColorMod(t, dim, dim, dim);
    SDL_RenderCopyEx(app->renderer, t, NULL, &dst, angle, NULL, SDL_FLIP_NONE);
    SDL_SetTextureColorMod(t, 255, 255, 255);
    if (b->flash > 0) {
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_ADD);
        SDL_SetTextureAlphaMod(t, 120);
        SDL_RenderCopyEx(app->renderer, t, NULL, &dst, angle, NULL, SDL_FLIP_NONE);
        SDL_SetTextureAlphaMod(t, 255);
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    }
}

void boss_render_bar(App *app, const Game *g)
{
    SDL_Renderer *r = app->renderer;
    const Boss *b = &g->boss;

    if (g->boss_banner > 0) {
        Uint8 a = (Uint8)(clampf(g->boss_banner, 0, 1) * 255);
        if (((int)(g->boss_banner * 4)) % 2 == 0)
            text_draw_glow(r, app->assets.font_big, "WARNING", SCREEN_W / 2, SCREEN_H / 2 - 110,
                           (SDL_Color){255, 80, 60, a}, (SDL_Color){255, 0, 0, a}, ALIGN_CENTER);
        text_draw(r, app->assets.font_medium, g->era->boss_name, SCREEN_W / 2, SCREEN_H / 2 - 20,
                  (SDL_Color){255, 230, 200, a}, ALIGN_CENTER);
    }

    if (!b->active || b->dying)
        return;
    const int w = 560, h = 12, x = SCREEN_W / 2 - w / 2, y = 46;
    SDL_Rect back = {x - 2, y - 2, w + 4, h + 4};
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 0, 0, 0, 170);
    SDL_RenderFillRect(r, &back);
    float frac = b->hp / b->max_hp;
    SDL_Rect fill = {x, y, (int)(w * frac), h};
    Uint8 gcol = (Uint8)(60 + 160 * frac);
    SDL_SetRenderDrawColor(r, 255, gcol, 40, 230);
    SDL_RenderFillRect(r, &fill);
    SDL_SetRenderDrawColor(r, 255, 255, 255, 120);
    SDL_RenderDrawRect(r, &back);
    text_draw(r, app->assets.font_small, g->era->boss_name, SCREEN_W / 2, y + 14,
              (SDL_Color){255, 220, 200, 230}, ALIGN_CENTER);
}
