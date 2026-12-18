/* The ending after the last boss of a war: the fleet celebrates with
 * fireworks, jumps home in formation, an epilogue crawl tells what happened
 * next and the pilot gets a medal. */
#include <stdio.h>
#include "screens.h"
#include "particles.h"
#include "starfield.h"
#include "text.h"
#include "util.h"
#include "audio.h"
#include "era.h"

/* Scene timeline in seconds. */
#define T_JUMP     8.0f    /* hyperspace jump home */
#define T_FLASH    9.5f
#define T_HOME    10.5f    /* flying home in formation */
#define T_CRAWL   19.0f    /* epilogue crawl */
#define MAX_FLEET 40

typedef struct {
    float x, y, vx, vy, scale;
    bool active;
} FleetShip;

static struct {
    const Era *era;
    const Pilot *pilots[MAX_PLAYERS];
    int pilot_count;
    int score, kills, wave;
    bool new_record;
    float t;
    float firework_timer;
    float wave_timer;
    float medal_t;           /* time on the medal screen, < 0 = not there yet */
    bool switched_home;
    float px, py;            /* the hero's ship */
    FleetShip fleet[MAX_FLEET];
    SDL_Texture *crawl;
    int crawl_h;
    float crawl_t;
} V;

void victory_free(void)
{
    if (V.crawl)
        SDL_DestroyTexture(V.crawl);
    V.crawl = NULL;
}

void victory_enter(App *app, const Game *g)
{
    victory_free();
    SDL_memset(&V, 0, sizeof V);
    V.era = g->era;
    V.pilot_count = g->player_count;
    for (int i = 0; i < g->player_count; i++)
        V.pilots[i] = g->players[i].pilot;
    V.score = g->score;
    V.kills = g->kills;
    V.wave = g->wave;
    V.new_record = g->score > app->high_score;
    V.medal_t = -1;
    V.px = g->players[0].x;
    V.py = g->players[0].y;
    V.crawl = crawl_make(app, V.era->epilogue, &V.crawl_h);
    audio_music(MUSIC_VICTORY);
    audio_play(VO_VICTORY);
}

static SDL_Color firework_color(void)
{
    const SDL_Color gold = {255, 210, 90, 255}, white = {235, 240, 255, 255};
    switch (rand() % 4) {
    case 0: return V.era->engine;
    case 1: return V.era->player_laser;
    case 2: return gold;
    default: return white;
    }
}

static void spawn_ship(float x, float y, float vx, float vy, float scale)
{
    for (int i = 0; i < MAX_FLEET; i++) {
        if (!V.fleet[i].active) {
            V.fleet[i] = (FleetShip){x, y, vx, vy, scale, true};
            return;
        }
    }
}

/* A V of five allied fighters climbing across the screen. */
static void spawn_formation(void)
{
    float x = frand(200, SCREEN_W - 200);
    float vx = frand(-60, 60);
    float scale = frand(0.45f, 0.6f);
    for (int k = -2; k <= 2; k++)
        spawn_ship(x + k * 70 * scale * 1.6f, SCREEN_H + 60 + SDL_abs(k) * 50 * scale, vx, -300,
                   scale);
}

/* Formation slots around the hero for the flight home. */
static const float HOME_SLOTS[][2] = {
    {-120, 60}, {120, 60}, {-240, 120}, {240, 120}, {-360, 180}, {360, 180},
    {-60, 200}, {60, 200}, {-180, 260}, {180, 260},
};
#define HOME_SLOT_COUNT (int)(sizeof HOME_SLOTS / sizeof HOME_SLOTS[0])

/* Flying home: everybody shrinks toward the planet, which feels like depth. */
static float home_progress(void)
{
    return clampf((V.t - T_HOME) / (T_CRAWL - T_HOME), 0, 1);
}

static float home_scale(void)
{
    float p = home_progress();
    return 1.0f - 0.75f * p * p;
}

/* Plain starry sky behind the medal, so the planet does not cover the text. */
static void start_medal_screen(void)
{
    V.medal_t = 0;
    starfield_set_location(NULL, NULL, 0, 0);
}

static void skip_scene(void)
{
    if (V.t < T_CRAWL)
        V.t = T_CRAWL;
    else if (V.medal_t < 0)
        start_medal_screen();
}

void victory_update(App *app, float dt)
{
    V.t += dt;
    const Input *in = &app->input;

    /* Scenes. */
    float speed = 1.0f;
    if (V.t < T_JUMP) {
        /* Celebration over the battlefield. */
        V.px = approachf(V.px, SCREEN_W / 2.0f, 1.5f, dt);
        V.py = approachf(V.py, SCREEN_H * 0.62f, 1.5f, dt);
        V.wave_timer -= dt;
        if (V.wave_timer <= 0 && V.t < T_JUMP - 2.0f) {
            spawn_formation();
            V.wave_timer = 1.5f;
        }
    } else if (V.t < T_HOME) {
        /* Hyperspace: stars stretch, flash, arrive at the home world. */
        float k = (V.t - T_JUMP) / (T_HOME - T_JUMP);
        speed = 1.0f + 40.0f * SDL_sinf(k * PI_F);
        V.py = approachf(V.py, SCREEN_H * 0.7f, 2.0f, dt);
        if (V.t >= T_FLASH && !V.switched_home) {
            V.switched_home = true;
            const Location *home = &V.era->locations[0];
            starfield_set_location(app->assets.nebula[home->bg], app->assets.planet[home->bg],
                                   0.5f, home->planet_scale * 1.25f);
            for (int i = 0; i < MAX_FLEET; i++)
                V.fleet[i].active = false;
            particles_clear();
            audio_play(SFX_WHOOSH);
        }
    } else if (V.t < T_CRAWL) {
        /* Formation flying into the distance toward the home planet. */
        float p = home_progress();
        V.px = SCREEN_W / 2.0f;
        V.py = SCREEN_H * 0.7f - p * p * SCREEN_H * 0.45f;
    } else if (V.medal_t < 0) {
        V.crawl_t += dt;
        if (!V.crawl || V.crawl_t > crawl_duration(V.crawl_h))
            start_medal_screen();
    } else {
        V.medal_t += dt;
    }
    starfield_update(dt, speed);

    /* Fireworks everywhere except during the jump and the crawl. */
    bool fireworks = V.t < T_JUMP || (V.t > T_HOME && V.t < T_CRAWL) || V.medal_t >= 0;
    V.firework_timer -= dt;
    if (fireworks && V.firework_timer <= 0) {
        float y_max = V.medal_t >= 0 ? SCREEN_H - 80.0f : SCREEN_H * 0.45f;
        float x = frand(80, SCREEN_W - 80), y = frand(80, y_max);
        if (V.medal_t >= 0 && x > SCREEN_W * 0.3f && x < SCREEN_W * 0.7f)
            x = x < SCREEN_W / 2.0f ? x - SCREEN_W * 0.25f : x + SCREEN_W * 0.25f;
        particles_firework(x, y, firework_color());
        if (rand() % 3 == 0)
            audio_play(SFX_EXPLOSION);
        V.firework_timer = V.medal_t >= 0 ? frand(0.4f, 0.9f) : frand(0.15f, 0.4f);
    }

    /* Fleet ships and engine trails. */
    for (int i = 0; i < MAX_FLEET; i++) {
        FleetShip *s = &V.fleet[i];
        if (!s->active)
            continue;
        s->x += s->vx * dt;
        s->y += s->vy * dt;
        particles_engine(s->x, s->y + 45 * s->scale, 0, 0, V.era->engine);
        if (s->y < -100)
            s->active = false;
    }
    if (V.t < T_CRAWL && V.medal_t < 0) {
        float sc = V.t > T_HOME ? home_scale() : 1.0f;
        particles_engine(V.px, V.py + 45 * sc, 0, 0, V.era->engine);
        if (V.t > T_HOME) {
            for (int i = 0; i < HOME_SLOT_COUNT; i++)
                particles_engine(V.px + HOME_SLOTS[i][0] * sc, V.py + (HOME_SLOTS[i][1] + 30) * sc, 0, 0,
                                 V.era->engine);
        }
    }
    particles_update(dt);

    if (input_pressed(in, SDL_SCANCODE_RETURN, SDL_SCANCODE_SPACE) ||
        input_pressed(in, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_BACKSPACE)) {
        if (V.medal_t > 1.0f)
            app_set_state(app, STATE_MENU);
        else
            skip_scene();
    }
}

/* ------------------------------------------------------------------ medal */

static void fill_fan(SDL_Renderer *r, float cx, float cy, const float *xs, const float *ys, int n,
                     SDL_Color centre, SDL_Color edge)
{
    SDL_Vertex v[64];
    int idx[192];
    if (n > 62) n = 62;
    v[0] = (SDL_Vertex){{cx, cy}, centre, {0, 0}};
    for (int i = 0; i < n; i++)
        v[i + 1] = (SDL_Vertex){{xs[i], ys[i]}, edge, {0, 0}};
    for (int i = 0; i < n; i++) {
        idx[i * 3] = 0;
        idx[i * 3 + 1] = 1 + i;
        idx[i * 3 + 2] = 1 + (i + 1) % n;
    }
    SDL_RenderGeometry(r, NULL, v, n + 1, idx, n * 3);
}

static void draw_quad(SDL_Renderer *r, float x0, float y0, float x1, float y1, float x2, float y2,
                      float x3, float y3, SDL_Color c)
{
    SDL_Vertex v[4] = {{{x0, y0}, c, {0, 0}}, {{x1, y1}, c, {0, 0}},
                       {{x2, y2}, c, {0, 0}}, {{x3, y3}, c, {0, 0}}};
    const int idx[6] = {0, 1, 2, 0, 2, 3};
    SDL_RenderGeometry(r, NULL, v, 4, idx, 6);
}

static void draw_medal(App *app, float cx, float cy, float size, float swing)
{
    SDL_Renderer *r = app->renderer;
    SDL_Color a = V.era->ribbon[0], b = V.era->ribbon[1];

    /* Ribbon: three vertical stripes hanging from the top, swinging a little. */
    float top = cy - size * 1.9f, w = size * 0.9f, sx = swing * size * 0.3f;
    float xs[4] = {-w / 2, -w / 6, w / 6, w / 2};
    for (int i = 0; i < 3; i++) {
        SDL_Color c = i == 1 ? b : a;
        draw_quad(r, cx + xs[i], top, cx + xs[i + 1], top, cx + xs[i + 1] * 0.6f + sx, cy - size * 0.6f,
                  cx + xs[i] * 0.6f + sx, cy - size * 0.6f, c);
    }

    float mx = cx + sx, my = cy;
    /* Glow behind the medal. */
    SDL_Texture *glow = app->assets.glow;
    SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD);
    SDL_SetTextureColorMod(glow, 255, 200, 90);
    SDL_SetTextureAlphaMod(glow, (Uint8)(150 + 60 * SDL_sinf(V.medal_t * 3)));
    SDL_Rect gd = {(int)(mx - size * 2), (int)(my - size * 2), (int)(size * 4), (int)(size * 4)};
    SDL_RenderCopy(r, glow, NULL, &gd);
    SDL_SetTextureColorMod(glow, 255, 255, 255);
    SDL_SetTextureAlphaMod(glow, 255);

    /* Gold disc with a rim and a raised star. */
    float px[48], py[48];
    for (int i = 0; i < 48; i++) {
        float ang = i * 2 * PI_F / 48;
        px[i] = mx + SDL_cosf(ang) * size;
        py[i] = my + SDL_sinf(ang) * size;
    }
    fill_fan(r, mx, my, px, py, 48, (SDL_Color){200, 140, 40, 255}, (SDL_Color){150, 95, 20, 255});
    for (int i = 0; i < 48; i++) {
        float ang = i * 2 * PI_F / 48;
        px[i] = mx + SDL_cosf(ang) * size * 0.84f;
        py[i] = my + SDL_sinf(ang) * size * 0.84f;
    }
    fill_fan(r, mx - size * 0.2f, my - size * 0.2f, px, py, 48, (SDL_Color){255, 230, 140, 255},
             (SDL_Color){215, 160, 50, 255});
    for (int i = 0; i < 10; i++) {
        float ang = -PI_F / 2 + i * PI_F / 5;
        float rad = (i % 2 ? 0.28f : 0.66f) * size;
        px[i] = mx + SDL_cosf(ang) * rad;
        py[i] = my + SDL_sinf(ang) * rad;
    }
    fill_fan(r, mx, my, px, py, 10, (SDL_Color){255, 250, 220, 255}, (SDL_Color){230, 175, 60, 255});
}

static void render_medal_screen(App *app)
{
    SDL_Renderer *r = app->renderer;
    float a = clampf(V.medal_t * 1.5f, 0, 1);
    Uint8 al = (Uint8)(a * 255);
    SDL_Color gold = {255, 220, 90, al}, text = {230, 230, 240, al}, grey = {170, 170, 190, al};

    text_draw_glow(r, app->assets.font_big, "CAMPAIGN COMPLETE", SCREEN_W / 2, 40, gold,
                   (SDL_Color){255, 140, 0, al}, ALIGN_CENTER);
    text_draw(r, app->assets.font_small, V.era->title, SCREEN_W / 2, 125, grey, ALIGN_CENTER);

    /* Portraits in gold frames on the left, the medal on the right. */
    for (int i = 0; i < V.pilot_count; i++) {
        int fx = SCREEN_W / 2 - (V.pilot_count > 1 ? 400 : 300) + i * 200, fy = 190;
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 255, 210, 80, al);
        for (int k = 0; k < 4; k++) {
            SDL_Rect fr = {fx - 8 - k, fy - 8 - k, 176 + 2 * k, 216 + 2 * k};
            SDL_RenderDrawRect(r, &fr);
        }
        SDL_Texture *por = app->assets.portraits[V.pilots[i]->portrait];
        SDL_SetTextureAlphaMod(por, al);
        SDL_Rect pd = {fx, fy, 160, 200};
        SDL_RenderCopy(r, por, NULL, &pd);
        SDL_SetTextureAlphaMod(por, 255);
    }

    float drop = (1.0f - clampf(V.medal_t * 1.2f, 0, 1));
    float swing = SDL_sinf(V.medal_t * 2.5f) * SDL_expf(-V.medal_t * 0.5f);
    draw_medal(app, SCREEN_W / 2 + 230, 330 - drop * 300, 60, swing);

    char names[96];
    if (V.pilot_count > 1)
        snprintf(names, sizeof names, "%s  &  %s", V.pilots[0]->name, V.pilots[1]->name);
    else
        snprintf(names, sizeof names, "%s", V.pilots[0]->name);
    text_draw_glow(r, app->assets.font_medium, names, SCREEN_W / 2, 440, gold,
                   (SDL_Color){255, 140, 0, al}, ALIGN_CENTER);
    text_draw(r, app->assets.font_medium, V.era->hero_title, SCREEN_W / 2, 485, text, ALIGN_CENTER);

    char buf[96];
    snprintf(buf, sizeof buf, "SCORE %07d      KILLS %d      WAVES %d", V.score, V.kills, V.wave);
    text_draw(r, app->assets.font_small, buf, SCREEN_W / 2, 545, text, ALIGN_CENTER);
    if (V.new_record && ((int)(V.medal_t * 3) & 1) == 0)
        text_draw_glow(r, app->assets.font_small, "NEW HIGH SCORE!", SCREEN_W / 2, 580, gold,
                       (SDL_Color){255, 140, 0, al}, ALIGN_CENTER);
    if (V.medal_t > 1.0f)
        text_draw(r, app->assets.font_small, "Enter - main menu", SCREEN_W / 2, SCREEN_H - 60,
                  (SDL_Color){255, 255, 255, 255}, ALIGN_CENTER);
}

/* ----------------------------------------------------------------- render */

void victory_render(App *app)
{
    SDL_Renderer *r = app->renderer;
    starfield_render(app, 0, 0);

    if (V.medal_t >= 0) {
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 0, 0, 10, 140);
        SDL_RenderFillRect(r, NULL);
        particles_render(app, 0, 0);
        render_medal_screen(app);
        return;
    }

    if (V.t >= T_CRAWL) {
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 0, 0, 10, 120);
        SDL_RenderFillRect(r, NULL);
        if (V.crawl)
            crawl_render(r, V.crawl, V.crawl_h, V.crawl_t * CRAWL_SPEED);
        text_draw(r, app->assets.font_small, "Enter - skip", SCREEN_W - 20, SCREEN_H - 34,
                  (SDL_Color){150, 150, 170, 180}, ALIGN_RIGHT);
        return;
    }

    SDL_Texture *ship = app->assets.ships[V.era->player_ship];
    for (int i = 0; i < MAX_FLEET; i++) {
        const FleetShip *s = &V.fleet[i];
        if (s->active)
            player_draw_ship(app, ship, V.era->engine, s->x, s->y, s->vx / 300.0f, s->scale, 255);
    }
    particles_render(app, 0, 0);

    if (V.t > T_HOME) {
        float sc = home_scale();
        for (int i = 0; i < HOME_SLOT_COUNT; i++)
            player_draw_ship(app, ship, V.era->engine, V.px + HOME_SLOTS[i][0] * sc,
                             V.py + HOME_SLOTS[i][1] * sc, 0, 0.7f * sc, 255);
        player_draw_ship(app, ship, V.era->engine, V.px, V.py, 0, sc, 255);
    } else {
        float bank = V.t < T_JUMP ? SDL_sinf(V.t * 1.7f) * 0.5f : 0;
        player_draw_ship(app, ship, V.era->engine, V.px, V.py, bank, 1.0f, 255);
    }

    /* Jump flash. */
    float f = clampf(1.0f - SDL_fabsf(V.t - T_FLASH) * 2.5f, 0, 1);
    if (f > 0) {
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
        SDL_SetRenderDrawColor(r, 200, 220, 255, (Uint8)(f * 255));
        SDL_RenderFillRect(r, NULL);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    }

    /* Captions. */
    if (V.t < T_JUMP) {
        Uint8 a = (Uint8)(clampf(SDL_min(V.t * 1.5f, T_JUMP - V.t), 0, 1) * 255);
        text_draw_glow(r, app->assets.font_big, "VICTORY!", SCREEN_W / 2, 70,
                       (SDL_Color){255, 230, 120, a}, (SDL_Color){255, 140, 0, a}, ALIGN_CENTER);
        text_draw(r, app->assets.font_medium, V.era->victory_line, SCREEN_W / 2, 160,
                  (SDL_Color){230, 230, 240, a}, ALIGN_CENTER);
    } else if (V.t > T_HOME) {
        float k = V.t - T_HOME;
        Uint8 a = (Uint8)(clampf(SDL_min(k, T_CRAWL - V.t), 0, 1) * 255);
        char buf[96];
        snprintf(buf, sizeof buf, "RETURNING HOME TO %s", V.era->locations[0].name);
        text_draw_glow(r, app->assets.font_medium, buf, SCREEN_W / 2, 60,
                       (SDL_Color){255, 230, 120, a}, (SDL_Color){255, 140, 0, a}, ALIGN_CENTER);
        text_draw(r, app->assets.font_small, "The whole fleet flies with you", SCREEN_W / 2, 110,
                  (SDL_Color){230, 230, 240, a}, ALIGN_CENTER);
    }
    text_draw(r, app->assets.font_small, "Enter - skip", SCREEN_W - 20, SCREEN_H - 34,
              (SDL_Color){150, 150, 170, 180}, ALIGN_RIGHT);
}
