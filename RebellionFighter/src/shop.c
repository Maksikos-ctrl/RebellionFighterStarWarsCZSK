/* The hangar: after each planet's capital ship falls, spend credits on
 * upgrades before jumping to the next planet. */
#include <stdio.h>
#include "screens.h"
#include "particles.h"
#include "starfield.h"
#include "text.h"
#include "util.h"
#include "audio.h"
#include "era.h"

typedef struct {
    const char *name;
    const char *desc;
    int base_cost;   /* level n costs base_cost * (n + 1) */
} UpgradeInfo;

static const UpgradeInfo UPGRADES[UPG_COUNT] = {
    [UPG_RAPID_FIRE]  = {"RAPID FIRE", "Lasers fire 15% faster per level", 300},
    [UPG_LASER_POWER] = {"LASER POWER", "Each bolt hits 50% harder per level", 400},
    [UPG_SHIELD]      = {"SHIELD GENERATOR", "Start every planet with 1 / 2 / 3 shield hits", 350},
    [UPG_HULL]        = {"HULL PLATING", "One more heart per level", 350},
    [UPG_ENGINES]     = {"ENGINES", "Fly 8% faster per level", 250},
    [UPG_ABILITY]     = {"ABILITY CORE", "Special ability recharges 15% faster per level", 300},
};

#define REPAIR_COST 200
enum { ROW_REPAIR = UPG_COUNT, ROW_LAUNCH, ROW_COUNT };

static int sel;
static float shop_t;
static float deny_flash;   /* red flash on the credits when you can't afford it */
static float buy_flash;

void shop_enter(App *app, Game *g)
{
    (void)app;
    (void)g;
    sel = ROW_LAUNCH;
    shop_t = 0;
    deny_flash = 0;
    buy_flash = 0;
    audio_play(SFX_MENU_SELECT);
}

static int cost_of(const Game *g, int row)
{
    if (row == ROW_REPAIR)
        return REPAIR_COST;
    if (row < UPG_COUNT && g->upg[row] < UPGRADE_MAX)
        return UPGRADES[row].base_cost * (g->upg[row] + 1);
    return 0;
}

/* Repair fixes every ship, so it's worth buying if anyone is damaged. */
static bool needs_repair(const Game *g)
{
    for (int i = 0; i < g->player_count; i++)
        if (g->players[i].alive && g->players[i].lives < g->players[i].max_hp)
            return true;
    return false;
}

static bool can_buy(const Game *g, int row)
{
    if (row == ROW_REPAIR)
        return needs_repair(g) && g->credits >= REPAIR_COST;
    if (row < UPG_COUNT)
        return g->upg[row] < UPGRADE_MAX && g->credits >= cost_of(g, row);
    return false;
}

static void buy(Game *g, int row)
{
    if (!can_buy(g, row)) {
        deny_flash = 0.4f;
        audio_play(SFX_SHIELD_HIT);
        return;
    }
    g->credits -= cost_of(g, row);
    if (row == ROW_REPAIR) {
        for (int i = 0; i < g->player_count; i++)
            if (g->players[i].alive)
                g->players[i].lives = g->players[i].max_hp;
    } else {
        g->upg[row]++;
        game_apply_upgrades(g);
        if (row == UPG_HULL)
            for (int i = 0; i < g->player_count; i++)
                g->players[i].lives += 2;   /* the new plating comes ready */
    }
    buy_flash = 0.4f;
    audio_play(SFX_POWERUP);
}

void shop_update(App *app, Game *g, float dt)
{
    const Input *in = &app->input;
    shop_t += dt;
    if (deny_flash > 0) deny_flash -= dt;
    if (buy_flash > 0) buy_flash -= dt;
    starfield_update(dt, 0.4f);
    particles_update(dt);

    if (input_pressed(in, SDL_SCANCODE_UP, SDL_SCANCODE_W)) {
        sel = (sel + ROW_COUNT - 1) % ROW_COUNT;
        audio_play(SFX_MENU_MOVE);
    }
    if (input_pressed(in, SDL_SCANCODE_DOWN, SDL_SCANCODE_S)) {
        sel = (sel + 1) % ROW_COUNT;
        audio_play(SFX_MENU_MOVE);
    }
    if (shop_t < 0.4f)
        return;   /* don't buy by accident with a key still held from the fight */
    bool launch = input_pressed(in, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_BACKSPACE);
    if (input_pressed(in, SDL_SCANCODE_RETURN, SDL_SCANCODE_SPACE)) {
        if (sel == ROW_LAUNCH)
            launch = true;
        else
            buy(g, sel);
    }
    if (launch) {
        audio_play(SFX_MENU_SELECT);
        game_leave_shop(g);
        app_set_state(app, STATE_PLAY);
    }
}

static void draw_pips(SDL_Renderer *r, int x, int y, int level, bool selected)
{
    for (int i = 0; i < UPGRADE_MAX; i++) {
        SDL_Rect pip = {x + i * 26, y, 20, 14};
        if (i < level)
            SDL_SetRenderDrawColor(r, 255, 200, 80, 255);
        else
            SDL_SetRenderDrawColor(r, 255, 255, 255, selected ? 60 : 35);
        SDL_RenderFillRect(r, &pip);
    }
}

void shop_render(App *app, Game *g)
{
    SDL_Renderer *r = app->renderer;
    starfield_render(app, 0, 0);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 0, 0, 12, 170);
    SDL_RenderFillRect(r, NULL);
    particles_render(app, 0, 0);

    const SDL_Color white = {255, 255, 255, 255}, gold = {255, 220, 90, 255};
    const SDL_Color grey = {160, 160, 180, 255}, green = {120, 255, 160, 255};
    const SDL_Color red = {255, 90, 80, 255};
    char buf[128];

    text_draw_glow(r, app->assets.font_big, "HANGAR", 80, 24, gold, (SDL_Color){255, 140, 0, 255},
                   ALIGN_LEFT);
    int next = ((g->wave) / WAVES_PER_LOCATION) % LOCATIONS_PER_ERA;
    snprintf(buf, sizeof buf, "%s secured.  Next jump: %s", g->era->locations[g->location].name,
             g->era->locations[next].name);
    text_draw(r, app->assets.font_small, buf, 82, 112, grey, ALIGN_LEFT);

    snprintf(buf, sizeof buf, "CREDITS %d", g->credits);
    SDL_Color cc = deny_flash > 0 ? red : buy_flash > 0 ? white : green;
    text_draw_glow(r, app->assets.font_medium, buf, SCREEN_W - 80, 40, cc,
                   (SDL_Color){cc.r / 2, cc.g / 2, cc.b / 2, 255}, ALIGN_RIGHT);

    /* Upgrade list. */
    const int x0 = 70, w = 760, row_h = 62, y0 = 160;
    for (int row = 0; row < ROW_COUNT; row++) {
        int y = y0 + row * row_h + (row == ROW_LAUNCH ? 14 : 0);
        bool s = row == sel;
        SDL_Rect box = {x0, y, w, row_h - 8};
        if (s) {
            float pulse = 0.6f + 0.4f * SDL_sinf(shop_t * 5);
            SDL_SetRenderDrawColor(r, 80, 160, 255, (Uint8)(50 + 30 * pulse));
            SDL_RenderFillRect(r, &box);
            SDL_SetRenderDrawColor(r, 120, 200, 255, (Uint8)(150 + 100 * pulse));
            SDL_RenderDrawRect(r, &box);
        }
        if (row == ROW_LAUNCH) {
            text_draw(r, app->assets.font_medium, "LAUNCH  -  JUMP TO HYPERSPACE", x0 + w / 2, y + 8,
                      s ? white : grey, ALIGN_CENTER);
            continue;
        }
        const char *name = row == ROW_REPAIR ? "REPAIR HULL" : UPGRADES[row].name;
        const char *desc = row == ROW_REPAIR ? "Restore every heart" : UPGRADES[row].desc;
        text_draw(r, app->assets.font_small, name, x0 + 16, y + 4, s ? white : gold, ALIGN_LEFT);
        text_draw(r, app->assets.font_small, desc, x0 + 16, y + 26, grey, ALIGN_LEFT);

        bool maxed = row < UPG_COUNT && g->upg[row] >= UPGRADE_MAX;
        bool full = row == ROW_REPAIR && !needs_repair(g);
        if (row < UPG_COUNT)
            draw_pips(r, x0 + w - 250, y + 18, g->upg[row], s);
        if (maxed)
            snprintf(buf, sizeof buf, "MAX");
        else if (full)
            snprintf(buf, sizeof buf, "FULL");
        else
            snprintf(buf, sizeof buf, "%d cr", cost_of(g, row));
        SDL_Color pc = maxed || full ? grey : g->credits >= cost_of(g, row) ? green : red;
        text_draw(r, app->assets.font_small, buf, x0 + w - 16, y + 14, pc, ALIGN_RIGHT);
    }

    /* Ship preview and pilot on the right. */
    int px = 1040;
    SDL_Texture *glow = app->assets.glow;
    SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD);
    SDL_SetTextureColorMod(glow, g->era->engine.r, g->era->engine.g, g->era->engine.b);
    SDL_SetTextureAlphaMod(glow, 90);
    SDL_Rect gl = {px - 170, 170, 340, 300};
    SDL_RenderCopy(r, glow, NULL, &gl);
    SDL_SetTextureColorMod(glow, 255, 255, 255);
    SDL_SetTextureAlphaMod(glow, 255);
    player_draw_ship(app, app->assets.ships[g->era->player_ship], g->era->engine, px,
                     310 + SDL_sinf(shop_t * 1.8f) * 8, SDL_sinf(shop_t * 0.8f) * 0.4f, 2.0f, 255);

    int ty = 450;
    for (int k = 0; k < g->player_count; k++) {
        const Player *pl = &g->players[k];
        char name[64];
        if (g->player_count > 1)
            snprintf(name, sizeof name, "P%d  %s", k + 1, pl->pilot->name);
        else
            snprintf(name, sizeof name, "%s", pl->pilot->name);
        text_draw(r, app->assets.font_small, name, px, ty, gold, ALIGN_CENTER);
        int hearts = pl->max_hp / 2;
        for (int i = 0; i < hearts; i++) {
            int left = pl->alive ? pl->lives - 2 * i : 0;
            SDL_Texture *t = left == 1 ? app->assets.heart_half : app->assets.heart;
            SDL_SetTextureAlphaMod(t, left > 0 ? 255 : 50);
            SDL_Rect dst = {px - hearts * 15 + i * 30, ty + 30, 26, 26};
            SDL_RenderCopy(r, t, NULL, &dst);
            SDL_SetTextureAlphaMod(t, 255);
        }
        ty += 66;
    }
    if (g->upg[UPG_SHIELD] > 0) {
        snprintf(buf, sizeof buf, "SHIELD %d HITS EACH PLANET", g->upg[UPG_SHIELD]);
        text_draw(r, app->assets.font_small, buf, px, ty + 4, (SDL_Color){80, 200, 255, 255}, ALIGN_CENTER);
    }

    text_draw(r, app->assets.font_small, "Up/Down - choose     Enter - buy     Esc - launch",
              SCREEN_W / 2, SCREEN_H - 40, grey, ALIGN_CENTER);
}
