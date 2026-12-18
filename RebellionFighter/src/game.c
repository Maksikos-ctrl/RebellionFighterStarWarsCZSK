#include <stdio.h>
#include "game.h"
#include "particles.h"
#include "starfield.h"
#include "text.h"
#include "util.h"
#include "audio.h"
#include "era.h"

#define PLAYER_RADIUS 26.0f
#define JUMP_TIME 3.0f   /* hyperspace jump between locations */

static int kills_for_wave(int wave)
{
    /* For testing: RF_QUICK_WAVES=1 ends each wave after 3 kills. */
    if (SDL_getenv("RF_QUICK_WAVES"))
        return 3;
    return 8 + wave * 4;
}

static float spawn_interval(int wave)
{
    float t = 1.3f - 0.11f * (wave - 1);
    return t < 0.32f ? 0.32f : t;
}

static int location_for_wave(int wave)
{
    return ((wave - 1) / WAVES_PER_LOCATION) % LOCATIONS_PER_ERA;
}

static void enter_location(App *app, Game *g, int index)
{
    const Location *loc = &g->era->locations[index];
    g->location = index;
    starfield_set_location(app->assets.nebula[loc->bg], app->assets.planet[loc->bg], loc->planet_x,
                           loc->planet_scale);
    audio_music(index % 2 ? g->era->music_b : g->era->music_a);
}

void game_reset(App *app, Game *g, const Era *era, const Pilot *const *pilots, int count,
                int start_wave)
{
    *g = (Game){0};
    g->era = era;
    g->player_count = count < 1 ? 1 : count > MAX_PLAYERS ? MAX_PLAYERS : count;
    for (int i = 0; i < g->player_count; i++)
        player_reset(&g->players[i], pilots[i], i, g->player_count);
    g->wave = start_wave > 1 ? start_wave : 1;
    /* For testing: RF_START_WAVE=5 starts at wave 5. */
    const char *start = SDL_getenv("RF_START_WAVE");
    if (start && SDL_atoi(start) > 1)
        g->wave = SDL_atoi(start);
    g->banner = 3.0f;
    g->spawn_timer = 1.5f;
    particles_clear();
    enter_location(app, g, location_for_wave(g->wave));
    g->checkpoint = true;
    /* For testing: RF_CREDITS=5000 starts with money for the hangar. */
    const char *cr = SDL_getenv("RF_CREDITS");
    if (cr)
        g->credits = SDL_atoi(cr);
    audio_play(era->vo_start);
}

void game_add_shake(Game *g, float amount)
{
    g->shake = SDL_min(g->shake + amount, 28.0f);
}

Player *game_nearest_player(Game *g, float x, float y)
{
    Player *best = NULL;
    float best_d = 1e12f;
    for (int i = 0; i < g->player_count; i++) {
        Player *p = &g->players[i];
        float d = (p->x - x) * (p->x - x) + (p->y - y) * (p->y - y);
        if (p->alive && d < best_d) {
            best = p;
            best_d = d;
        }
    }
    return best;
}

bool game_any_alive(const Game *g)
{
    for (int i = 0; i < g->player_count; i++)
        if (g->players[i].alive)
            return true;
    return false;
}

void game_apply_upgrades(Game *g)
{
    for (int i = 0; i < g->player_count; i++) {
        Player *p = &g->players[i];
        p->speed = p->pilot->speed * (1.0f + 0.08f * g->upg[UPG_ENGINES]);
        p->max_hp = p->pilot->hull + 2 * g->upg[UPG_HULL];
        if (p->lives > p->max_hp)
            p->lives = p->max_hp;
    }
}

static void recharge_shield(Game *g)
{
    for (int i = 0; i < g->player_count; i++) {
        Player *p = &g->players[i];
        if (p->shield_hits < g->upg[UPG_SHIELD])
            p->shield_hits = g->upg[UPG_SHIELD];
    }
}

static void advance_wave(Game *g);

void game_leave_shop(Game *g)
{
    g->want_shop = false;
    g->shop_timer = 0;
    recharge_shield(g);
    advance_wave(g);
}

bool game_is_ground_wave(int wave)
{
    return (wave - 1) % WAVES_PER_LOCATION == 1;
}

bool game_finished(const Game *g)
{
    /* Winning beats dying: if the last boss went down, the ending plays. */
    return !game_any_alive(g) && g->death_timer > 2.2f && !g->victory;
}

static bool hit(float ax, float ay, float bx, float by, float r)
{
    float dx = ax - bx, dy = ay - by;
    return dx * dx + dy * dy < r * r;
}

void game_damage_player(Game *g, Player *p)
{
    if (g->victory)
        return;
    if (!p->alive || p->invuln > 0)
        return;
    if (p->shield_hits > 0) {
        /* The shield takes the hit instead of the hull. */
        p->shield_hits--;
        p->invuln = 0.3f;
        particles_sparks(p->x, p->y, 80, 200, 255);
        game_add_shake(g, 4);
        audio_play(SFX_SHIELD_HIT);
        input_rumble(0.25f, 120);
        return;
    }
    p->lives--;
    g->hurt_flash = 0.35f;
    game_add_shake(g, 14);
    particles_explosion(p->x, p->y, 0.5f);
    if (p->lives <= 0) {
        p->alive = false;
        p->ability_time = 0;   /* wingmen and overdrive end with the pilot */
        g->death_timer = 0;
        particles_explosion(p->x, p->y, 1.6f);
        game_add_shake(g, 26);
        audio_play(SFX_EXPLOSION_BIG);
        /* In co-op the partner flies on; the fallen pilot returns at the next planet. */
        audio_play(game_any_alive(g) ? VO_HIT : VO_GAME_OVER);
        input_rumble(1.0f, 700);
    } else {
        p->invuln = 2.0f;
        audio_play(SFX_HURT);
        audio_play(VO_HIT);
        input_rumble(0.6f, 250);
    }
}

static void kill_enemy(Game *g, Enemy *e);

static void advance_wave(Game *g)
{
    g->wave++;
    g->wave_kills = 0;
    audio_play(VO_WAVE_CLEARED);
    if (location_for_wave(g->wave) != g->location) {
        /* Sector cleared: jump to the next planet. */
        g->jump = JUMP_TIME;
        g->jump_swapped = false;
        audio_play(SFX_WHOOSH);
    } else {
        g->banner = 2.5f;
        audio_play(SFX_ALARM);
    }
}

void game_hit_boss(Game *g, float damage, float x, float y)
{
    if (boss_damage(g, damage, x, y)) {
        int planet = (g->wave - 1) / WAVES_PER_LOCATION + 1;
        g->score += 5000 * planet;
        g->credits += 300 * planet;
        input_rumble(0.9f, 900);
        audio_play(VO_BOSS_DOWN);
    }
}

void game_kill_enemy(Game *g, Enemy *e)
{
    kill_enemy(g, e);
}

static void kill_enemy(Game *g, Enemy *e)
{
    e->active = false;
    g->score += enemy_score(e->type) * g->wave;
    g->credits += enemy_score(e->type) / 10;
    g->kills++;
    g->wave_kills++;
    bool big = e->type == ENEMY_GUNNER || e->type == ENEMY_BOMBER;
    particles_explosion(e->x, e->y, e->type == ENEMY_BOMBER ? 1.8f : big ? 1.3f : 0.9f);
    game_add_shake(g, big ? 12 : 5);
    audio_play(big ? SFX_EXPLOSION_BIG : SFX_EXPLOSION);
    powerup_maybe_drop(g, e->x, e->y, big);

    /* During a boss fight, escort kills don't move the waves on. */
    if (g->boss.active)
        return;
    if (g->wave_kills >= kills_for_wave(g->wave)) {
        g->wave_kills = 0;
        if (g->wave % WAVES_PER_LOCATION == 0)
            boss_start(g);      /* last wave of a planet: its capital ship arrives */
        else
            advance_wave(g);
    }
}

/* The last boss is gone: the rest of the enemy fleet blows up or flees. */
static void win_campaign(Game *g)
{
    g->victory = true;
    g->victory_time = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &g->enemies[i];
        if (e->active) {
            particles_explosion(e->x, e->y, 1.0f);
            e->active = false;
        }
    }
    for (int i = 0; i < MAX_BULLETS; i++)
        if (!g->bullets[i].from_player)
            g->bullets[i].active = false;
    audio_music(MUSIC_NONE);
}

static void collisions(Game *g)
{
    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet *b = &g->bullets[i];
        if (!b->active)
            continue;
        if (b->from_player) {
            for (int j = 0; j < MAX_ENEMIES; j++) {
                Enemy *e = &g->enemies[j];
                float rad = enemy_radius(e->type);
                if (e->active && e->type == ENEMY_OBSTACLE && hit(b->x, b->y, e->x, e->y, rad * 0.8f)) {
                    b->active = false;   /* rocks just eat lasers */
                    particles_sparks(b->x, b->y, 200, 180, 150);
                    break;
                }
                if (e->active && e->type != ENEMY_OBSTACLE && hit(b->x, b->y, e->x, e->y, rad)) {
                    b->active = false;
                    particles_sparks(b->x, b->y, 255, 120, 80);
                    e->flash = 0.08f;
                    audio_play(SFX_HIT);
                    e->hp -= b->damage;
                    if (b->homing)
                        particles_explosion(b->x, b->y, 0.4f);
                    if (e->hp <= 0)
                        kill_enemy(g, e);
                    break;
                }
            }
            if (b->active && boss_hit_test(g, b->x, b->y, 0)) {
                b->active = false;
                audio_play(SFX_HIT);
                game_hit_boss(g, b->damage, b->x, b->y);
            }
        } else {
            for (int k = 0; k < g->player_count; k++) {
                Player *p = &g->players[k];
                if (p->alive && hit(b->x, b->y, p->x, p->y, PLAYER_RADIUS)) {
                    b->active = false;
                    particles_sparks(b->x, b->y, g->era->enemy_laser.r, g->era->enemy_laser.g,
                                     g->era->enemy_laser.b);
                    game_damage_player(g, p);
                    break;
                }
            }
        }
    }

    for (int k = 0; k < g->player_count; k++) {
        Player *p = &g->players[k];
        if (p->alive && p->invuln <= 0 && boss_hit_test(g, p->x, p->y, PLAYER_RADIUS * 0.5f))
            game_damage_player(g, p);

        /* Ramming an enemy hurts both. */
        for (int j = 0; j < MAX_ENEMIES; j++) {
            Enemy *e = &g->enemies[j];
            if (e->active && p->alive && p->invuln <= 0 &&
                hit(e->x, e->y, p->x, p->y, PLAYER_RADIUS + enemy_radius(e->type) * 0.7f)) {
                if (e->type != ENEMY_OBSTACLE)
                    kill_enemy(g, e);
                game_damage_player(g, p);
            }
        }
    }
}

static void update_jump(App *app, Game *g, float dt)
{
    g->jump -= dt;
    float t = 1.0f - g->jump / JUMP_TIME;   /* 0 -> 1 over the jump */
    if (t >= 0.5f && !g->jump_swapped) {
        /* Middle of the jump: the screen flashes white and we arrive somewhere new. */
        g->jump_swapped = true;
        for (int i = 0; i < MAX_ENEMIES; i++)
            g->enemies[i].active = false;
        for (int i = 0; i < MAX_BULLETS; i++)
            g->bullets[i].active = false;
        enter_location(app, g, location_for_wave(g->wave));
        g->checkpoint = true;   /* autosave at every new planet */
        /* A co-op pilot shot down on the last planet rejoins with half the hull. */
        for (int i = 0; i < g->player_count; i++) {
            Player *p = &g->players[i];
            if (!p->alive) {
                p->alive = true;
                p->lives = SDL_max(2, p->max_hp / 2);
                p->invuln = 3.0f;
                p->x = SCREEN_W / 2.0f + (p->id ? 130.0f : -130.0f);
                p->y = SCREEN_H - 110.0f;
                p->vx = p->vy = 0;
            }
        }
        audio_play(VO_JUMP);
    }
    if (g->jump <= 0) {
        g->jump = 0;
        g->banner = 3.5f;
        g->spawn_timer = 1.0f;
        audio_play(VO_CHECKPOINT);
    }
}

static float jump_speed(const Game *g)
{
    if (g->jump <= 0)
        return 1.0f;
    float t = 1.0f - g->jump / JUMP_TIME;
    float s = SDL_sinf(t * PI_F);
    return 1.0f + 22.0f * s * s;
}

void game_update(App *app, Game *g, float dt)
{
    if (g->jump > 0)
        update_jump(app, g, dt);
    starfield_update(dt, (1.0f + 0.1f * (g->wave - 1)) * jump_speed(g));
    for (int i = 0; i < g->player_count; i++) {
        player_update(app, g, &g->players[i], dt);
        ability_update(app, g, &g->players[i], dt);
    }
    /* Force focus slows everything hostile, but not the pilot. */
    float edt = dt * ability_enemy_time_scale(g);

    g->spawn_timer -= edt;
    if (g->spawn_timer <= 0 && g->banner < 2.0f && g->jump <= 0 && !g->boss.active &&
        game_any_alive(g) && !g->victory && g->shop_timer <= 0 &&
        (!game_is_ground_wave(g->wave) || g->ground > 0.9f)) {
        enemy_spawn(g);
        g->spawn_timer = spawn_interval(g->wave) * frand(0.7f, 1.3f);
    }

    bool boss_was_active = g->boss.active;
    boss_update(g, edt);
    if (boss_was_active && !g->boss.active) {
        if (g->survival)
            advance_wave(g);   /* survival never ends: straight on to the next planet */
        else if (g->wave >= LOCATIONS_PER_ERA * WAVES_PER_LOCATION)
            win_campaign(g);   /* the last capital ship: the war is won */
        else
            g->shop_timer = 2.5f;   /* capital ship destroyed: visit the hangar, then jump */
    }
    if (g->shop_timer > 0) {
        g->shop_timer -= dt;
        if (g->shop_timer <= 0)
            g->want_shop = true;
    }
    /* Descend to the surface for a ground run and climb back after it. */
    bool want_ground = game_is_ground_wave(g->wave) && g->jump <= 0 && !g->boss.active;
    g->ground = approachf(g->ground, want_ground ? 1.0f : 0.0f, 1.6f, dt);
    if (g->ground < 0.01f && !want_ground) g->ground = 0;
    if (g->ground > 0) g->ground_scroll += GROUND_SPEED * dt * g->ground;
    if (g->victory) g->victory_time += dt;
    if (g->saved_toast > 0) g->saved_toast -= dt;
    enemies_update(g, edt);
    bullets_update(g, dt, edt);
    powerups_update(g, dt);
    collisions(g);
    particles_update(dt);

    if (!game_any_alive(g)) g->death_timer += dt;
    if (g->banner > 0) g->banner -= dt;
    if (g->hurt_flash > 0) g->hurt_flash -= dt;
    g->shake = approachf(g->shake, 0, 6.0f, dt);
}

/* The planet surface under a ground run: tiles scrolling down, zooming in while
 * the squadron descends from orbit. */
static void render_ground(App *app, const Game *g, float ox, float oy)
{
    if (g->ground <= 0)
        return;
    SDL_Renderer *r = app->renderer;
    SDL_Texture *t = app->assets.ground[g->era->locations[g->location].bg];
    float k = g->ground;
    float zoom = 0.55f + 0.45f * k;
    float w = SCREEN_W * zoom, h = SCREEN_H * zoom;
    float x = (SCREEN_W - w) / 2 + ox;
    float off = SDL_fmodf(g->ground_scroll * zoom, h);
    SDL_SetTextureAlphaMod(t, (Uint8)(clampf(k * 1.4f, 0, 1) * 255));
    SDL_SetTextureColorMod(t, 200, 200, 200);   /* a bit darker so lasers stand out */
    for (float y = off - h; y < SCREEN_H; y += h) {
        SDL_Rect dst = {(int)x, (int)(y + oy), (int)w + 1, (int)h + 1};
        SDL_RenderCopy(r, t, NULL, &dst);
    }
    SDL_SetTextureAlphaMod(t, 255);
    SDL_SetTextureColorMod(t, 255, 255, 255);
}

/* Dark bands behind the HUD so the text stays readable over bright ground. */
static void render_hud_backdrop(App *app, const Game *g)
{
    if (g->ground <= 0)
        return;
    SDL_Renderer *r = app->renderer;
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < 24; i++) {
        Uint8 a = (Uint8)(g->ground * 140 * (1.0f - i / 24.0f));
        SDL_SetRenderDrawColor(r, 0, 0, 0, a);
        SDL_Rect top = {0, i * 5, SCREEN_W, 5};
        SDL_Rect bottom = {0, SCREEN_H - (i + 1) * 5, SCREEN_W, 5};
        SDL_RenderFillRect(r, &top);
        SDL_RenderFillRect(r, &bottom);
    }
}

static void render_hud(App *app, const Game *g)
{
    SDL_Renderer *r = app->renderer;
    SDL_Color white = {255, 255, 255, 255};
    SDL_Color gold = {255, 220, 90, 255};
    SDL_Color cyan = {80, 200, 255, 255};
    char buf[128];

    snprintf(buf, sizeof buf, "SCORE %07d", g->score);
    text_draw_glow(r, app->assets.font_medium, buf, 20, 14, white, cyan, ALIGN_LEFT);
    snprintf(buf, sizeof buf, "HI %07d", SDL_max(app->high_score, g->score));
    text_draw(r, app->assets.font_small, buf, 22, 52, (SDL_Color){180, 180, 200, 255}, ALIGN_LEFT);
    if (!g->survival) {   /* survival has no hangar to spend credits in */
        snprintf(buf, sizeof buf, "CREDITS %d", g->credits);
        text_draw(r, app->assets.font_small, buf, 22, 76, (SDL_Color){120, 255, 160, 255}, ALIGN_LEFT);
    }

    snprintf(buf, sizeof buf, "%sWAVE %d  -  %s", g->survival ? "SURVIVAL  -  " : "", g->wave,
             g->era->locations[g->location].name);
    text_draw(r, app->assets.font_small, buf, SCREEN_W / 2, 18, gold, ALIGN_CENTER);

    /* Hearts top right, one row per player, with active power-ups under them. */
    int py = 16;
    for (int k = 0; k < g->player_count; k++) {
        const Player *pl = &g->players[k];
        int hearts = pl->max_hp / 2;
        if (g->player_count > 1)
            text_draw(r, app->assets.font_small, k ? "P2" : "P1", SCREEN_W - 58 - hearts * 40, py + 4,
                      k ? (SDL_Color){255, 170, 70, 255} : (SDL_Color){90, 200, 255, 255}, ALIGN_RIGHT);
        for (int i = 0; i < hearts; i++) {
            /* Hearts fill from the left; each one is worth two hits. */
            int left = pl->lives - 2 * i;
            if (!pl->alive)
                left = 0;
            SDL_Rect dst = {SCREEN_W - 50 - (hearts - 1 - i) * 40, py, 32, 32};
            SDL_Texture *t = left == 1 ? app->assets.heart_half : app->assets.heart;
            SDL_SetTextureAlphaMod(t, left > 0 ? 255 : 50);
            SDL_RenderCopy(r, t, NULL, &dst);
            SDL_SetTextureAlphaMod(t, 255);
        }
        py += 40;
        if (pl->shield_hits > 0) {
            snprintf(buf, sizeof buf, "SHIELD x%d", pl->shield_hits);
            text_draw(r, app->assets.font_small, buf, SCREEN_W - 20, py,
                      (SDL_Color){80, 200, 255, 255}, ALIGN_RIGHT);
            py += 24;
        }
        if (pl->double_time > 0) {
            snprintf(buf, sizeof buf, "TRIPLE LASER %ds", (int)pl->double_time + 1);
            text_draw(r, app->assets.font_small, buf, SCREEN_W - 20, py,
                      (SDL_Color){255, 140, 80, 255}, ALIGN_RIGHT);
            py += 24;
        }
        if (!pl->alive && g->player_count > 1 && game_any_alive(g)) {
            text_draw(r, app->assets.font_small, "DOWN - back at the next planet", SCREEN_W - 20, py,
                      (SDL_Color){255, 110, 90, 255}, ALIGN_RIGHT);
            py += 24;
        }
        py += 6;
    }

    boss_render_bar(app, g);
    for (int i = 0; i < g->player_count; i++)
        ability_render_hud(app, g, &g->players[i]);

    if (g->saved_toast > 0) {
        Uint8 a = (Uint8)(clampf(g->saved_toast, 0, 1) * 255);
        text_draw(r, app->assets.font_small, "PROGRESS SAVED", SCREEN_W - 20, SCREEN_H - 40,
                  (SDL_Color){120, 255, 160, a}, ALIGN_RIGHT);
    }
    if (g->victory) {
        Uint8 a = (Uint8)(clampf(g->victory_time, 0, 1) * 255);
        text_draw_glow(r, app->assets.font_big, "VICTORY!", SCREEN_W / 2, SCREEN_H / 2 - 80,
                       (SDL_Color){255, 230, 120, a}, (SDL_Color){255, 140, 0, a}, ALIGN_CENTER);
    }

    if (g->banner > 0 && g->jump <= 0) {
        Uint8 a = (Uint8)(clampf(g->banner, 0, 1) * 255);
        bool new_place = (g->wave - 1) % WAVES_PER_LOCATION == 0;
        if (new_place) {
            /* Arriving at a new planet: show its name and the mission. */
            const Location *loc = &g->era->locations[g->location];
            text_draw_glow(r, app->assets.font_big, loc->name, SCREEN_W / 2, SCREEN_H / 2 - 110,
                           (SDL_Color){255, 230, 120, a}, (SDL_Color){255, 140, 0, a}, ALIGN_CENTER);
            text_draw(r, app->assets.font_medium, loc->desc, SCREEN_W / 2, SCREEN_H / 2 - 20,
                      (SDL_Color){230, 230, 240, a}, ALIGN_CENTER);
            snprintf(buf, sizeof buf, "WAVE %d", g->wave);
            text_draw(r, app->assets.font_small, buf, SCREEN_W / 2, SCREEN_H / 2 + 30,
                      (SDL_Color){255, 220, 90, a}, ALIGN_CENTER);
        } else if (game_is_ground_wave(g->wave)) {
            text_draw_glow(r, app->assets.font_big, "GROUND RUN", SCREEN_W / 2, SCREEN_H / 2 - 110,
                           (SDL_Color){255, 230, 120, a}, (SDL_Color){255, 140, 0, a}, ALIGN_CENTER);
            snprintf(buf, sizeof buf, "Speeders down to the surface of %s",
                     g->era->locations[g->location].name);
            text_draw(r, app->assets.font_medium, buf, SCREEN_W / 2, SCREEN_H / 2 - 20,
                      (SDL_Color){230, 230, 240, a}, ALIGN_CENTER);
            snprintf(buf, sizeof buf, "WAVE %d  -  shoot the speeders and turrets, steer around the rocks",
                     g->wave);
            text_draw(r, app->assets.font_small, buf, SCREEN_W / 2, SCREEN_H / 2 + 30,
                      (SDL_Color){255, 220, 90, a}, ALIGN_CENTER);
        } else {
            snprintf(buf, sizeof buf, "WAVE %d", g->wave);
            text_draw_glow(r, app->assets.font_big, buf, SCREEN_W / 2, SCREEN_H / 2 - 60,
                           (SDL_Color){255, 230, 120, a}, (SDL_Color){255, 140, 0, a}, ALIGN_CENTER);
        }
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
    render_ground(app, g, ox, oy);
    boss_render(app, g, ox, oy);
    enemies_render(app, g, ox, oy);
    powerups_render(app, g, ox, oy);
    bullets_render(app, g, ox, oy);
    for (int i = 0; i < g->player_count; i++) {
        const Player *p = &g->players[i];
        player_render(app, g, p, ox, oy);
        player_render_shield(app, p, ox, oy);
        ability_render(app, g, p, ox, oy);
    }
    particles_render(app, ox, oy);

    /* Hyperspace flash in the middle of a jump. */
    if (g->jump > 0) {
        float t = 1.0f - g->jump / JUMP_TIME;
        float f = clampf(1.0f - SDL_fabsf(t - 0.5f) * 8.0f, 0, 1);
        if (f > 0) {
            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
            SDL_SetRenderDrawColor(r, 200, 220, 255, (Uint8)(f * 255));
            SDL_RenderFillRect(r, NULL);
            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        }
    }

    if (g->hurt_flash > 0) {
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 255, 0, 0, (Uint8)(g->hurt_flash / 0.35f * 90));
        SDL_RenderFillRect(r, NULL);
    }

    render_hud_backdrop(app, g);
    render_hud(app, g);
}
