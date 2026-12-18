#include <stdio.h>
#include <string.h>
#include "screens.h"
#include "particles.h"
#include "starfield.h"
#include "text.h"
#include "util.h"
#include "audio.h"
#include "era.h"

static const SDL_Color WHITE = {255, 255, 255, 255};
static const SDL_Color GOLD = {255, 220, 90, 255};
static const SDL_Color ORANGE_GLOW = {255, 140, 0, 255};
static const SDL_Color GREY = {170, 170, 190, 255};

static void dim_screen(SDL_Renderer *r, Uint8 alpha)
{
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 0, 0, 10, alpha);
    SDL_RenderFillRect(r, NULL);
}

/* ------------------------------------------------------------------ intro */

static const char *CRAWL_TEXT =
    "REBELLION FIGHTER\n\n"
    "The Empire tightens its grip on the outer systems. "
    "Squadrons of imperial fighters patrol every hyperspace lane, "
    "and no rebel ship has slipped through in months.\n\n"
    "One pilot volunteers to break the blockade and draw the enemy away, "
    "buying precious time for the fleet to escape.\n\n"
    "Wave after wave of fighters stand in the way. "
    "Only quick reflexes and a steady trigger finger "
    "can bring the pilot home...";

static SDL_Texture *crawl_tex;
static int crawl_h;
static float intro_t;

/* The crawl plane: distance 0 is the bottom edge of the screen, CRAWL_DEPTH is the horizon. */
#define CRAWL_DEPTH 10.0f
#define CRAWL_PPU 520.0f   /* texture pixels per unit of distance */
#define CRAWL_DELAY 3.5f   /* opening line shown before the crawl */

void intro_enter(App *app)
{
    intro_t = 0;
    if (crawl_tex)
        return;
    crawl_tex = crawl_make(app, CRAWL_TEXT, &crawl_h);
}

SDL_Texture *crawl_make(App *app, const char *text, int *h)
{
#if SDL_TTF_VERSION_ATLEAST(2, 20, 0)
    TTF_SetFontWrappedAlign(app->assets.font_crawl, TTF_WRAPPED_ALIGN_CENTER);
#endif
    SDL_Surface *s = TTF_RenderUTF8_Blended_Wrapped(app->assets.font_crawl, text,
                                                    (SDL_Color){255, 215, 60, 255}, 1000);
    if (!s)
        return NULL;
    SDL_Texture *t = SDL_CreateTextureFromSurface(app->renderer, s);
    *h = s->h;
    SDL_FreeSurface(s);
    if (t)
        SDL_SetTextureScaleMode(t, SDL_ScaleModeLinear);
    return t;
}

float crawl_duration(int h)
{
    /* The text is unreadably small long before it reaches the horizon. */
    return (h / CRAWL_PPU + CRAWL_DEPTH * 0.6f) / CRAWL_SPEED;
}

void intro_free(void)
{
    if (crawl_tex)
        SDL_DestroyTexture(crawl_tex);
    crawl_tex = NULL;
}

void intro_update(App *app, float dt)
{
    intro_t += dt;
    starfield_update(dt, 0.25f);
    float travel = (intro_t - CRAWL_DELAY) * CRAWL_SPEED;
    if (input_any_pressed(&app->input) || travel > crawl_h / CRAWL_PPU + CRAWL_DEPTH || !crawl_tex)
        app_set_state(app, STATE_MENU);
}

/* Perspective plane drawn as many thin strips with SDL_RenderGeometry:
 * each strip is narrower and higher on screen the further away it is. */
void crawl_render(SDL_Renderer *r, SDL_Texture *crawl_tex, int crawl_h, float travel)
{
    const int strips = 120;
    const float horizon = 110.0f, bottom = SCREEN_H + 40.0f;
    const float near_half_w = 560.0f;

    for (int i = 0; i < strips; i++) {
        float d0 = CRAWL_DEPTH * i / strips;
        float d1 = CRAWL_DEPTH * (i + 1) / strips;
        float v0 = (travel - d0) * CRAWL_PPU;   /* texture row at this distance */
        float v1 = (travel - d1) * CRAWL_PPU;
        if (v0 < 0 || v1 > crawl_h)
            continue;

        /* z goes from 1 (near) to 1 + depth; projection divides by z. */
        float z0 = 1.0f + d0 * 0.9f, z1 = 1.0f + d1 * 0.9f;
        float y0 = horizon + (bottom - horizon) / z0;
        float y1 = horizon + (bottom - horizon) / z1;
        float hw0 = near_half_w / z0, hw1 = near_half_w / z1;
        Uint8 a0 = (Uint8)(255 * clampf(1.6f - d0 / CRAWL_DEPTH * 1.6f, 0, 1));
        Uint8 a1 = (Uint8)(255 * clampf(1.6f - d1 / CRAWL_DEPTH * 1.6f, 0, 1));
        const float u_l = 0.0f, u_r = 1.0f;
        float tv0 = clampf(v0 / crawl_h, 0, 1), tv1 = clampf(v1 / crawl_h, 0, 1);

        SDL_Vertex v[4] = {
            {{SCREEN_W / 2.0f - hw0, y0}, {255, 255, 255, a0}, {u_l, tv0}},
            {{SCREEN_W / 2.0f + hw0, y0}, {255, 255, 255, a0}, {u_r, tv0}},
            {{SCREEN_W / 2.0f + hw1, y1}, {255, 255, 255, a1}, {u_r, tv1}},
            {{SCREEN_W / 2.0f - hw1, y1}, {255, 255, 255, a1}, {u_l, tv1}},
        };
        const int idx[6] = {0, 1, 2, 0, 2, 3};
        SDL_RenderGeometry(r, crawl_tex, v, 4, idx, 6);
    }
}

void intro_render(App *app)
{
    SDL_Renderer *r = app->renderer;
    starfield_render(app, 0, 0);
    dim_screen(r, 120);

    if (intro_t < CRAWL_DELAY) {
        float a = clampf(SDL_min(intro_t, CRAWL_DELAY - intro_t), 0, 1);
        text_draw(r, app->assets.font_medium, "Far away, on the edge of a war-torn galaxy...",
                  SCREEN_W / 2, SCREEN_H / 2 - 20, (SDL_Color){80, 170, 255, (Uint8)(a * 255)},
                  ALIGN_CENTER);
    } else if (crawl_tex) {
        SDL_SetTextureScaleMode(crawl_tex, SDL_ScaleModeLinear);
        crawl_render(r, crawl_tex, crawl_h, (intro_t - CRAWL_DELAY) * CRAWL_SPEED);
    }
    text_draw(r, app->assets.font_small, "Press any key to skip", SCREEN_W - 20, SCREEN_H - 34,
              (SDL_Color){150, 150, 170, 180}, ALIGN_RIGHT);
}

/* ------------------------------------------------------------------- menu */

static int menu_sel;
static float menu_t;

typedef enum { ITEM_CONTINUE, ITEM_NEW, ITEM_COOP, ITEM_SURVIVAL, ITEM_RECORDS, ITEM_QUIT } MenuItem;

/* "CONTINUE" only shows up when there is a checkpoint. */
static int menu_items(const App *app, MenuItem *out)
{
    int n = 0;
    if (app->save.has_checkpoint)
        out[n++] = ITEM_CONTINUE;
    out[n++] = ITEM_NEW;
    out[n++] = ITEM_COOP;
    out[n++] = ITEM_SURVIVAL;
    out[n++] = ITEM_RECORDS;
    out[n++] = ITEM_QUIT;
    return n;
}

void menu_enter(App *app)
{
    (void)app;
    menu_sel = 0;
    menu_t = 0;
    particles_clear();
    starfield_set_location(NULL, NULL, 0, 0);
}

void menu_update(App *app, float dt)
{
    const Input *in = &app->input;
    menu_t += dt;
    starfield_update(dt, 1.0f);

    float sx = SCREEN_W / 2.0f, sy = SCREEN_H - 118 + SDL_sinf(menu_t * 2) * 6;
    SDL_Color engine = ERAS[app->era].engine;
    particles_engine(sx - 11, sy + 40, 0, 0, engine);
    particles_engine(sx + 11, sy + 40, 0, 0, engine);
    particles_update(dt);

    MenuItem items[6];
    int n = menu_items(app, items);
    if (menu_sel >= n)
        menu_sel = 0;
    if (input_pressed(in, SDL_SCANCODE_UP, SDL_SCANCODE_W)) {
        menu_sel = (menu_sel + n - 1) % n;
        audio_play(SFX_MENU_MOVE);
    }
    if (input_pressed(in, SDL_SCANCODE_DOWN, SDL_SCANCODE_S)) {
        menu_sel = (menu_sel + 1) % n;
        audio_play(SFX_MENU_MOVE);
    }
    if (input_pressed(in, SDL_SCANCODE_RETURN, SDL_SCANCODE_SPACE)) {
        audio_play(SFX_MENU_SELECT);
        switch (items[menu_sel]) {
        case ITEM_CONTINUE:
            audio_play(SFX_WHOOSH);
            app->era = app->save.era;
            app->pilot = app->save.pilot;
            app->pilot2 = app->save.pilot2;
            app->players = app->save.players;
            app->survival = false;
            app->resume = true;
            app_set_state(app, STATE_PLAY);
            break;
        case ITEM_NEW:
        case ITEM_COOP:
            audio_play(SFX_WHOOSH);
            app->players = items[menu_sel] == ITEM_COOP ? 2 : 1;
            app->survival = false;
            app_set_state(app, STATE_ERA_SELECT);
            break;
        case ITEM_SURVIVAL:
            audio_play(SFX_WHOOSH);
            app->players = 1;
            app->survival = true;
            app_set_state(app, STATE_ERA_SELECT);
            break;
        case ITEM_RECORDS:
            app_set_state(app, STATE_RECORDS);
            break;
        case ITEM_QUIT:
            app_set_state(app, STATE_QUIT);
            break;
        }
    }
    else if (input_pressed(in, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_UNKNOWN))
        app_set_state(app, STATE_QUIT);
}

void menu_render(App *app)
{
    SDL_Renderer *r = app->renderer;
    starfield_render(app, 0, 0);
    particles_render(app, 0, 0);

    float pulse = 0.75f + 0.25f * SDL_sinf(menu_t * 3);
    text_draw_glow(r, app->assets.font_big, "REBELLION FIGHTER", SCREEN_W / 2, 110, GOLD,
                   (SDL_Color){255, 140, 0, (Uint8)(pulse * 255)}, ALIGN_CENTER);
    text_draw(r, app->assets.font_small, "a space shooter in C + SDL2", SCREEN_W / 2, 200, GREY,
              ALIGN_CENTER);

    static const char *NAMES[] = {"CONTINUE", "NEW CAMPAIGN", "CO-OP CAMPAIGN (2 PLAYERS)",
                                  "SURVIVAL MODE", "SURVIVAL RECORDS", "QUIT"};
    MenuItem ids[6];
    int n = menu_items(app, ids);
    for (int i = 0; i < n; i++) {
        const char *item = NAMES[ids[i]];
        int y = 236 + i * 44;
        if (i == menu_sel) {
            char buf[64];
            snprintf(buf, sizeof buf, "> %s <", item);
            text_draw_glow(r, app->assets.font_medium, buf, SCREEN_W / 2, y, WHITE,
                           (SDL_Color){80, 200, 255, 255}, ALIGN_CENTER);
        } else {
            text_draw(r, app->assets.font_medium, item, SCREEN_W / 2, y, GREY, ALIGN_CENTER);
        }
    }

    int y = 236 + n * 44 + 6;
    if (app->save.has_checkpoint) {
        /* What CONTINUE will load. */
        const SaveData *s = &app->save;
        const Era *e = &ERAS[s->era];
        char cp[160];
        char who[80];
        if (s->players > 1)
            snprintf(who, sizeof who, "%s & %s", e->pilots[s->pilot].name, e->pilots[s->pilot2].name);
        else
            snprintf(who, sizeof who, "%s", e->pilots[s->pilot].name);
        snprintf(cp, sizeof cp, "Saved: %s  -  %s  -  %s, wave %d", e->title, who,
                 e->locations[((s->wave - 1) / WAVES_PER_LOCATION) % LOCATIONS_PER_ERA].name, s->wave);
        text_draw(r, app->assets.font_small, cp, SCREEN_W / 2, y, GREY, ALIGN_CENTER);
        y += 32;
    }
    char hs[64];
    snprintf(hs, sizeof hs, "HIGH SCORE  %07d", app->high_score);
    text_draw(r, app->assets.font_small, hs, SCREEN_W / 2, y, GOLD, ALIGN_CENTER);

    player_draw_ship(app, app->assets.ships[ERAS[app->era].player_ship], ERAS[app->era].engine,
                     SCREEN_W / 2.0f, SCREEN_H - 118 + SDL_sinf(menu_t * 2) * 6,
                     SDL_sinf(menu_t * 0.9f) * 0.5f, 1.0f, 255);

    if (input_has_gamepad())
        text_draw(r, app->assets.font_small,
                  "Gamepad:  stick/d-pad - fly    A/RT - fire    X/Y/LB/RB - ability    B - back    Start - pause",
                  SCREEN_W / 2, SCREEN_H - 40, GREY, ALIGN_CENTER);
    else
        text_draw(r, app->assets.font_small,
                  "Arrows/WASD - fly    Space - fire    Shift - ability    Esc - pause    M - sound    F11 - fullscreen",
                  SCREEN_W / 2, SCREEN_H - 40, GREY, ALIGN_CENTER);
}

/* ------------------------------------------------------------- era select */

static float era_t;

void era_select_enter(App *app)
{
    (void)app;
    era_t = 0;
}

void era_select_update(App *app, float dt)
{
    const Input *in = &app->input;
    era_t += dt;
    starfield_update(dt, 1.0f);
    particles_update(dt);
    if (input_pressed(in, SDL_SCANCODE_LEFT, SDL_SCANCODE_A)) {
        app->era = (app->era + ERA_COUNT - 1) % ERA_COUNT;
        audio_play(SFX_MENU_MOVE);
    }
    if (input_pressed(in, SDL_SCANCODE_RIGHT, SDL_SCANCODE_D)) {
        app->era = (app->era + 1) % ERA_COUNT;
        audio_play(SFX_MENU_MOVE);
    }
    if (input_pressed(in, SDL_SCANCODE_RETURN, SDL_SCANCODE_SPACE)) {
        audio_play(SFX_MENU_SELECT);
        app_set_state(app, STATE_PILOT_SELECT);
    } else if (input_pressed(in, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_BACKSPACE)) {
        app_set_state(app, STATE_MENU);
    }
}

static void draw_ship_fit(App *app, SDL_Texture *t, float cx, float cy, float w)
{
    int tw, th;
    SDL_QueryTexture(t, NULL, NULL, &tw, &th);
    float h = w * th / tw;
    SDL_Rect dst = {(int)(cx - w / 2), (int)(cy - h / 2), (int)w, (int)h};
    SDL_RenderCopy(app->renderer, t, NULL, &dst);
}

#define CARD_W 380
#define CARD_GAP 30

static void draw_era_card(App *app, int index, int x, bool selected)
{
    SDL_Renderer *r = app->renderer;
    const Era *era = &ERAS[index];
    const int w = CARD_W, h = 500, y = 130;
    float pulse = 0.6f + 0.4f * SDL_sinf(era_t * 4);

    /* Card background shows the era's first planet. */
    SDL_Rect card = {x, y, w, h};
    SDL_Texture *neb = app->assets.nebula[era->locations[0].bg];
    SDL_SetTextureColorMod(neb, selected ? 255 : 120, selected ? 255 : 120, selected ? 255 : 120);
    SDL_RenderCopy(r, neb, NULL, &card);
    SDL_SetTextureColorMod(neb, 255, 255, 255);
    SDL_Texture *pl = app->assets.planet[era->locations[0].bg];
    SDL_SetTextureAlphaMod(pl, selected ? 255 : 110);
    SDL_Rect prect = {x + w - 200, y + 50, 260, 260};
    SDL_RenderSetClipRect(r, &card);
    SDL_RenderCopy(r, pl, NULL, &prect);
    SDL_RenderSetClipRect(r, NULL);
    SDL_SetTextureAlphaMod(pl, 255);

    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 0, 0, 10, 110);
    SDL_RenderFillRect(r, &card);

    if (selected) {
        SDL_SetRenderDrawColor(r, 255, 210, 80, (Uint8)(160 + 95 * pulse));
        for (int k = 0; k < 3; k++) {
            SDL_Rect b = {x - k, y - k, w + 2 * k, h + 2 * k};
            SDL_RenderDrawRect(r, &b);
        }
    } else {
        SDL_SetRenderDrawColor(r, 120, 120, 140, 160);
        SDL_RenderDrawRect(r, &card);
    }

    SDL_Color gold = {255, 220, 90, (Uint8)(selected ? 255 : 150)};
    SDL_Color text = {230, 230, 240, (Uint8)(selected ? 255 : 150)};
    int cx = x + w / 2;
    if (selected)
        text_draw_glow(r, app->assets.font_medium, era->title, cx, y + 20, gold,
                       (SDL_Color){255, 140, 0, 255}, ALIGN_CENTER);
    else
        text_draw(r, app->assets.font_medium, era->title, cx, y + 20, gold, ALIGN_CENTER);
    text_draw(r, app->assets.font_small, era->sides, cx, y + 62, text, ALIGN_CENTER);

    /* Your ship vs. their ships. */
    float bob = selected ? SDL_sinf(era_t * 2) * 6 : 0;
    player_draw_ship(app, app->assets.ships[era->player_ship], era->engine, x + 90, y + 220 + bob, 0,
                     1.1f, selected ? 255 : 140);
    text_draw(r, app->assets.font_small, "VS", x + 170, y + 205, text, ALIGN_CENTER);
    SDL_Texture *e1 = app->assets.ships[era->enemy_ship[ENEMY_DIVER]];
    SDL_Texture *e2 = app->assets.ships[era->enemy_ship[ENEMY_BOMBER]];
    SDL_SetTextureAlphaMod(e1, selected ? 255 : 140);
    SDL_SetTextureAlphaMod(e2, selected ? 255 : 140);
    draw_ship_fit(app, e1, x + 250, y + 170 - bob, 85);
    draw_ship_fit(app, e2, x + 290, y + 265 + bob, 125);
    SDL_SetTextureAlphaMod(e1, 255);
    SDL_SetTextureAlphaMod(e2, 255);

    if (app->save.won & (1u << index))
        text_draw_glow(r, app->assets.font_small, "CAMPAIGN WON", cx, y + 300, gold,
                       (SDL_Color){255, 140, 0, gold.a}, ALIGN_CENTER);
    text_draw(r, app->assets.font_small, era->blurb, cx, y + 340, text, ALIGN_CENTER);
    for (int i = 0; i < LOCATIONS_PER_ERA; i++) {
        char buf[96];
        snprintf(buf, sizeof buf, "%d.  %s", i + 1, era->locations[i].name);
        text_draw(r, app->assets.font_small, buf, x + 30, y + 385 + i * 32, gold, ALIGN_LEFT);
    }
}

void era_select_render(App *app)
{
    SDL_Renderer *r = app->renderer;
    starfield_render(app, 0, 0);
    text_draw_glow(r, app->assets.font_medium, "CHOOSE YOUR WAR", SCREEN_W / 2, 50, WHITE,
                   (SDL_Color){80, 200, 255, 255}, ALIGN_CENTER);
    int total = ERA_COUNT * CARD_W + (ERA_COUNT - 1) * CARD_GAP;
    for (int i = 0; i < ERA_COUNT; i++)
        draw_era_card(app, i, (SCREEN_W - total) / 2 + i * (CARD_W + CARD_GAP), i == app->era);
    text_draw(r, app->assets.font_small, "Left/Right - choose     Enter - launch     Esc - back",
              SCREEN_W / 2, SCREEN_H - 50, GREY, ALIGN_CENTER);
}

/* ----------------------------------------------------------- pilot select */

static float pilot_t;
static int pilot_stage;   /* 0: player 1 picks, 1: player 2 picks (co-op) */

void pilot_select_enter(App *app)
{
    pilot_t = 0;
    pilot_stage = 0;
    if (app->pilot < 0 || app->pilot >= PILOTS_PER_ERA)
        app->pilot = 0;
}

/* Moves a choice left or right; player 2 skips the pilot player 1 took. */
static int step_pilot(const App *app, int cur, int dir)
{
    int n = (cur + dir + PILOTS_PER_ERA) % PILOTS_PER_ERA;
    if (pilot_stage == 1 && n == app->pilot)
        n = (n + dir + PILOTS_PER_ERA) % PILOTS_PER_ERA;
    return n;
}

void pilot_select_update(App *app, float dt)
{
    const Input *in = &app->input;
    pilot_t += dt;
    starfield_update(dt, 1.0f);
    particles_update(dt);
    int *cur = pilot_stage == 0 ? &app->pilot : &app->pilot2;
    if (input_pressed(in, SDL_SCANCODE_LEFT, SDL_SCANCODE_A)) {
        *cur = step_pilot(app, *cur, -1);
        audio_play(SFX_MENU_MOVE);
    }
    if (input_pressed(in, SDL_SCANCODE_RIGHT, SDL_SCANCODE_D)) {
        *cur = step_pilot(app, *cur, 1);
        audio_play(SFX_MENU_MOVE);
    }
    if (input_pressed(in, SDL_SCANCODE_RETURN, SDL_SCANCODE_SPACE)) {
        audio_play(SFX_MENU_SELECT);
        if (app->players > 1 && pilot_stage == 0) {
            /* Now player 2 picks a different pilot. */
            pilot_stage = 1;
            if (app->pilot2 == app->pilot || app->pilot2 < 0 || app->pilot2 >= PILOTS_PER_ERA)
                app->pilot2 = (app->pilot + 1) % PILOTS_PER_ERA;
        } else {
            audio_play(SFX_WHOOSH);
            app_set_state(app, STATE_PLAY);
        }
    } else if (input_pressed(in, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_BACKSPACE)) {
        if (pilot_stage == 1)
            pilot_stage = 0;
        else
            app_set_state(app, STATE_ERA_SELECT);
    }
}

/* One stat as a row of segments; value is a multiplier around 1.0. */
static void draw_stat(SDL_Renderer *r, TTF_Font *font, const char *label, float fill, int x, int y,
                      Uint8 alpha)
{
    text_draw(r, font, label, x, y - 4, (SDL_Color){170, 170, 190, alpha}, ALIGN_LEFT);
    int segs = 10, sw = 18, gap = 4, bx = x + 120;
    int on = (int)(clampf(fill, 0, 1) * segs + 0.5f);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < segs; i++) {
        if (i < on)
            SDL_SetRenderDrawColor(r, 255, 200, 80, alpha);
        else
            SDL_SetRenderDrawColor(r, 255, 255, 255, (Uint8)(alpha / 6));
        SDL_Rect s = {bx + i * (sw + gap), y + 4, sw, 12};
        SDL_RenderFillRect(r, &s);
    }
}

static void draw_pilot_card(App *app, const Era *era, int index, int x, bool selected)
{
    SDL_Renderer *r = app->renderer;
    const Pilot *p = &era->pilots[index];
    const AbilityInfo *ab = &ABILITIES[p->ability];
    const int w = CARD_W, h = 520, y = 120;
    float pulse = 0.6f + 0.4f * SDL_sinf(pilot_t * 4);
    Uint8 alpha = selected ? 255 : 140;

    SDL_Rect card = {x, y, w, h};
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 10, 14, 30, 200);
    SDL_RenderFillRect(r, &card);
    if (selected) {
        SDL_SetRenderDrawColor(r, 255, 210, 80, (Uint8)(160 + 95 * pulse));
        for (int k = 0; k < 3; k++) {
            SDL_Rect b = {x - k, y - k, w + 2 * k, h + 2 * k};
            SDL_RenderDrawRect(r, &b);
        }
    } else {
        SDL_SetRenderDrawColor(r, 120, 120, 140, 160);
        SDL_RenderDrawRect(r, &card);
    }

    /* Portrait with a soft light behind it. */
    int cx = x + w / 2;
    SDL_Texture *glow = app->assets.glow;
    SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD);
    SDL_SetTextureColorMod(glow, era->engine.r, era->engine.g, era->engine.b);
    SDL_SetTextureAlphaMod(glow, selected ? 140 : 50);
    SDL_Rect gl = {cx - 150, y + 10, 300, 230};
    SDL_RenderCopy(r, glow, NULL, &gl);
    SDL_SetTextureColorMod(glow, 255, 255, 255);
    SDL_SetTextureAlphaMod(glow, 255);

    SDL_Texture *por = app->assets.portraits[p->portrait];
    float bob = selected ? SDL_sinf(pilot_t * 2) * 3 : 0;
    SDL_SetTextureAlphaMod(por, alpha);
    SDL_Rect pd = {cx - 80, (int)(y + 20 + bob), 160, 200};
    SDL_RenderCopy(r, por, NULL, &pd);
    SDL_SetTextureAlphaMod(por, 255);

    SDL_Color gold = {255, 220, 90, alpha};
    SDL_Color text = {230, 230, 240, alpha};
    if (selected)
        text_draw_glow(r, app->assets.font_medium, p->name, cx, y + 232, gold,
                       (SDL_Color){255, 140, 0, 255}, ALIGN_CENTER);
    else
        text_draw(r, app->assets.font_medium, p->name, cx, y + 232, gold, ALIGN_CENTER);
    text_draw(r, app->assets.font_small, p->role, cx, y + 274, text, ALIGN_CENTER);

    int sx = x + 30;
    draw_stat(r, app->assets.font_small, "SPEED", (p->speed - 0.7f) / 0.6f, sx, y + 320, alpha);
    draw_stat(r, app->assets.font_small, "FIREPOWER", (p->firepower - 0.7f) / 0.6f, sx, y + 352,
              alpha);
    draw_stat(r, app->assets.font_small, "HULL", p->hull / 10.0f, sx, y + 384, alpha);

    text_draw(r, app->assets.font_small, "SPECIAL", cx, y + 430, (SDL_Color){170, 170, 190, alpha},
              ALIGN_CENTER);
    text_draw(r, app->assets.font_small, ab->name, cx, y + 456,
              (SDL_Color){120, 220, 255, alpha}, ALIGN_CENTER);
    text_draw(r, app->assets.font_small, ab->desc, cx, y + 482, text, ALIGN_CENTER);
}

void pilot_select_render(App *app)
{
    SDL_Renderer *r = app->renderer;
    const Era *era = &ERAS[app->era];
    starfield_render(app, 0, 0);
    const char *title = app->players == 1 ? "CHOOSE YOUR PILOT"
                        : pilot_stage == 0 ? "PLAYER 1 - CHOOSE YOUR PILOT"
                                           : "PLAYER 2 - CHOOSE YOUR PILOT";
    SDL_Color glow = pilot_stage ? (SDL_Color){255, 150, 60, 255} : (SDL_Color){80, 200, 255, 255};
    text_draw_glow(r, app->assets.font_medium, title, SCREEN_W / 2, 36, WHITE, glow, ALIGN_CENTER);
    text_draw(r, app->assets.font_small, era->title, SCREEN_W / 2, 80, GOLD, ALIGN_CENTER);
    int total = PILOTS_PER_ERA * CARD_W + (PILOTS_PER_ERA - 1) * CARD_GAP;
    int cur = pilot_stage == 0 ? app->pilot : app->pilot2;
    for (int i = 0; i < PILOTS_PER_ERA; i++) {
        int x = (SCREEN_W - total) / 2 + i * (CARD_W + CARD_GAP);
        draw_pilot_card(app, era, i, x, i == cur);
        if (pilot_stage == 1 && i == app->pilot)
            text_draw_glow(r, app->assets.font_medium, "P1", x + 30, 130, WHITE,
                           (SDL_Color){80, 200, 255, 255}, ALIGN_LEFT);
    }
    text_draw(r, app->assets.font_small, "Left/Right - choose     Enter - launch     Esc - back",
              SCREEN_W / 2, SCREEN_H - 50, GREY, ALIGN_CENTER);
    if (app->players > 1)
        text_draw(r, app->assets.font_small,
                  "P1: WASD, Space fire, Left Shift ability     P2: arrows, Right Ctrl or Enter fire, "
                  "Right Shift ability     Gamepads work too",
                  SCREEN_W / 2, SCREEN_H - 24, (SDL_Color){120, 200, 255, 255}, ALIGN_CENTER);
}

/* ------------------------------------------------------------------ pause */

static int pause_sel;

void pause_update(App *app, float dt)
{
    (void)dt;
    const Input *in = &app->input;
    if (input_pressed(in, SDL_SCANCODE_UP, SDL_SCANCODE_W) ||
        input_pressed(in, SDL_SCANCODE_DOWN, SDL_SCANCODE_S)) {
        pause_sel ^= 1;
        audio_play(SFX_MENU_MOVE);
    }
    if (input_pressed(in, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_P)) {
        pause_sel = 0;
        app_set_state(app, STATE_PLAY);
    } else if (input_pressed(in, SDL_SCANCODE_RETURN, SDL_SCANCODE_SPACE)) {
        app_set_state(app, pause_sel == 0 ? STATE_PLAY : STATE_MENU);
        pause_sel = 0;
    }
}

void pause_render(App *app, Game *g)
{
    SDL_Renderer *r = app->renderer;
    game_render(app, g);
    dim_screen(r, 160);
    text_draw_glow(r, app->assets.font_big, "PAUSED", SCREEN_W / 2, 200, WHITE,
                   (SDL_Color){80, 200, 255, 255}, ALIGN_CENTER);
    const char *items[2] = {"RESUME", "MAIN MENU"};
    for (int i = 0; i < 2; i++)
        text_draw(r, app->assets.font_medium, items[i], SCREEN_W / 2, 330 + i * 56,
                  i == pause_sel ? GOLD : GREY, ALIGN_CENTER);
}

/* --------------------------------------------------------------- game over */

static bool new_record;
static float over_t;
/* Survival: arcade initials for the leaderboard. */
static bool entering;
static int letter_pos;
static char initials[4];
static int record_place;   /* place in the table after entering, or -1 */

void gameover_enter(App *app, const Game *g)
{
    over_t = 0;
    new_record = g->score > app->high_score;
    if (new_record)
        app->high_score = g->score;
    record_place = -1;
    entering = g->survival && records_rank(&app->records, g->score) >= 0;
    letter_pos = 0;
    memcpy(initials, app->records.last_name, 4);
}

static void finish_entry(App *app, const Game *g)
{
    Record rec = {0};
    memcpy(rec.name, initials, 4);
    rec.score = g->score;
    rec.wave = g->wave;
    rec.era = app->era;
    snprintf(rec.pilot, sizeof rec.pilot, "%s", g->players[0].pilot->name);
    memcpy(app->records.last_name, initials, 4);
    record_place = records_insert(&app->records, &rec);
    records_save(&app->records);
    entering = false;
    over_t = 0.5f;
    audio_play(SFX_POWERUP);
}

void gameover_update(App *app, Game *g, float dt)
{
    const Input *in = &app->input;
    over_t += dt;
    game_update(app, g, dt); /* the world keeps moving behind the overlay */
    if (over_t < 0.8f)
        return;
    if (entering) {
        /* Up/Down change the letter, Left/Right move, Enter confirms. */
        if (input_pressed(in, SDL_SCANCODE_UP, SDL_SCANCODE_W)) {
            initials[letter_pos] = initials[letter_pos] == 'Z' ? 'A' : initials[letter_pos] + 1;
            audio_play(SFX_MENU_MOVE);
        }
        if (input_pressed(in, SDL_SCANCODE_DOWN, SDL_SCANCODE_S)) {
            initials[letter_pos] = initials[letter_pos] == 'A' ? 'Z' : initials[letter_pos] - 1;
            audio_play(SFX_MENU_MOVE);
        }
        if (input_pressed(in, SDL_SCANCODE_LEFT, SDL_SCANCODE_A) && letter_pos > 0)
            letter_pos--;
        if (input_pressed(in, SDL_SCANCODE_RIGHT, SDL_SCANCODE_D) && letter_pos < 2)
            letter_pos++;
        if (input_pressed(in, SDL_SCANCODE_RETURN, SDL_SCANCODE_SPACE)) {
            if (letter_pos < 2) {
                letter_pos++;
                audio_play(SFX_MENU_SELECT);
            } else {
                finish_entry(app, g);
            }
        }
        return;
    }
    if (input_pressed(in, SDL_SCANCODE_RETURN, SDL_SCANCODE_SPACE)) {
        /* Campaign: retry from the start of the planet where the pilot fell.
         * Survival: a fresh run. */
        app->resume = !g->survival && app->save.has_checkpoint;
        app_set_state(app, STATE_PLAY);
    } else if (input_pressed(in, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_BACKSPACE))
        app_set_state(app, STATE_MENU);
}

void gameover_render(App *app, Game *g)
{
    SDL_Renderer *r = app->renderer;
    game_render(app, g);
    bool table = g->survival && !entering;
    dim_screen(r, (Uint8)(clampf(over_t * 2, 0, 1) * (table || entering ? 200 : 150)));

    int top = table ? 40 : 180;
    text_draw_glow(r, app->assets.font_big, "GAME OVER", SCREEN_W / 2, top,
                   (SDL_Color){255, 90, 70, 255}, (SDL_Color){255, 30, 0, 255}, ALIGN_CENTER);
    char buf[96];
    snprintf(buf, sizeof buf, "SCORE  %07d", g->score);
    text_draw(r, app->assets.font_medium, buf, SCREEN_W / 2, top + 120, WHITE, ALIGN_CENTER);
    snprintf(buf, sizeof buf, "%s   -   WAVE %d   -   KILLS %d", g->era->locations[g->location].name,
             g->wave, g->kills);
    text_draw(r, app->assets.font_small, buf, SCREEN_W / 2, top + 165, GREY, ALIGN_CENTER);

    if (entering && over_t > 0.8f) {
        text_draw_glow(r, app->assets.font_medium, "NEW SURVIVAL RECORD!  ENTER YOUR INITIALS", SCREEN_W / 2,
                       top + 215, GOLD, ORANGE_GLOW, ALIGN_CENTER);
        for (int i = 0; i < 3; i++) {
            char ch[2] = {initials[i], 0};
            int x = SCREEN_W / 2 - 70 + i * 70;
            bool cur = i == letter_pos;
            if (cur) {
                SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(r, 80, 160, 255, (Uint8)(120 + 100 * SDL_sinf(over_t * 8)));
                SDL_Rect box = {x - 28, top + 262, 56, 76};
                SDL_RenderFillRect(r, &box);
            }
            text_draw_glow(r, app->assets.font_big, ch, x, top + 262, cur ? WHITE : GOLD,
                           (SDL_Color){80, 200, 255, 255}, ALIGN_CENTER);
        }
        text_draw(r, app->assets.font_small, "Up/Down - letter     Left/Right - move     Enter - next / done",
                  SCREEN_W / 2, top + 370, GREY, ALIGN_CENTER);
        return;
    }
    if (table) {
        text_draw_glow(r, app->assets.font_medium, "SURVIVAL RECORDS", SCREEN_W / 2, top + 210, GOLD,
                       ORANGE_GLOW, ALIGN_CENTER);
        records_render(app, &app->records, top + 255, record_place, over_t);
    } else if (new_record && ((int)(over_t * 3) & 1) == 0) {
        text_draw_glow(r, app->assets.font_medium, "NEW HIGH SCORE!", SCREEN_W / 2, 390, GOLD,
                       ORANGE_GLOW, ALIGN_CENTER);
    }
    if (over_t > 0.8f) {
        if (g->survival)
            snprintf(buf, sizeof buf, "Enter - new survival run        Esc - main menu");
        else if (app->save.has_checkpoint)
            snprintf(buf, sizeof buf, "Enter - retry from %s        Esc - main menu",
                     g->era->locations[g->location].name);
        else
            snprintf(buf, sizeof buf, "Enter - fly again        Esc - main menu");
        text_draw(r, app->assets.font_small, buf, SCREEN_W / 2, table ? SCREEN_H - 44 : 470, WHITE,
                  ALIGN_CENTER);
    }
}

/* ------------------------------------------------------------ records */

static float records_t;

void records_screen_enter(App *app)
{
    (void)app;
    records_t = 0;
}

void records_screen_update(App *app, float dt)
{
    records_t += dt;
    starfield_update(dt, 1.0f);
    particles_update(dt);
    const Input *in = &app->input;
    if (input_pressed(in, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_BACKSPACE) ||
        input_pressed(in, SDL_SCANCODE_RETURN, SDL_SCANCODE_SPACE))
        app_set_state(app, STATE_MENU);
}

void records_screen_render(App *app)
{
    SDL_Renderer *r = app->renderer;
    starfield_render(app, 0, 0);
    dim_screen(r, 120);
    text_draw_glow(r, app->assets.font_big, "SURVIVAL RECORDS", SCREEN_W / 2, 50, GOLD, ORANGE_GLOW,
                   ALIGN_CENTER);
    text_draw(r, app->assets.font_small, "Endless waves, no hangar, no saves: how long can you last?",
              SCREEN_W / 2, 140, GREY, ALIGN_CENTER);
    records_render(app, &app->records, 200, -1, records_t);
    text_draw(r, app->assets.font_small, "Enter / Esc - back", SCREEN_W / 2, SCREEN_H - 50, GREY,
              ALIGN_CENTER);
}
