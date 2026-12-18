#include "game.h"
#include "era.h"
#include "particles.h"
#include "util.h"
#include "audio.h"
#include "text.h"

#define PLAYER_SPEED 520.0f
#define PLAYER_W 96
#define PLAYER_H 90
#define FIRE_COOLDOWN 0.14f

void player_reset(Player *p, const Pilot *pilot, int id, int count)
{
    *p = (Player){0};
    p->id = id;
    p->pilot = pilot;
    p->max_hp = pilot->hull;
    p->speed = pilot->speed;
    p->firepower = pilot->firepower;
    p->x = SCREEN_W / 2.0f + (count > 1 ? (id ? 130.0f : -130.0f) : 0.0f);
    p->y = SCREEN_H - 110.0f;
    p->lives = p->max_hp;
    p->alive = true;
    p->invuln = 1.5f;
}

/* Which pad belongs to this player: in co-op with one pad it goes to player 2,
 * so player 1 keeps the keyboard. */
static const PadState *player_pad(const Input *in, const Game *g, int id)
{
    int pads = input_gamepad_count();
    int k = -1;
    if (g->player_count == 1)
        k = id == 0 && pads > 0 ? 0 : -1;
    else if (pads >= 2)
        k = id;
    else if (pads == 1)
        k = id == 1 ? 0 : -1;
    return k >= 0 ? &in->pads[k] : NULL;
}

static bool key(const Input *in, SDL_Scancode a, SDL_Scancode b)
{
    return in->down[a] || (b != SDL_SCANCODE_UNKNOWN && in->down[b]);
}

static bool key_pressed(const Input *in, SDL_Scancode a, SDL_Scancode b)
{
    return in->pressed[a] || (b != SDL_SCANCODE_UNKNOWN && in->pressed[b]);
}

/* Keyboard layout: alone, arrows or WASD + Space + Shift. In co-op player 1 has
 * WASD + Space + Left Shift, player 2 has arrows + Right Ctrl or Enter + Right Shift. */
void player_controls(const App *app, const Game *g, const Player *p, Controls *c)
{
    const Input *in = &app->input;
    bool l, r, u, d;
    *c = (Controls){0};
    if (g->player_count == 1) {
        l = key(in, SDL_SCANCODE_LEFT, SDL_SCANCODE_A);
        r = key(in, SDL_SCANCODE_RIGHT, SDL_SCANCODE_D);
        u = key(in, SDL_SCANCODE_UP, SDL_SCANCODE_W);
        d = key(in, SDL_SCANCODE_DOWN, SDL_SCANCODE_S);
        c->fire = key(in, SDL_SCANCODE_SPACE, SDL_SCANCODE_J);
        c->ability = key_pressed(in, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT) ||
                     key_pressed(in, SDL_SCANCODE_K, SDL_SCANCODE_E);
    } else if (p->id == 0) {
        l = key(in, SDL_SCANCODE_A, SDL_SCANCODE_UNKNOWN);
        r = key(in, SDL_SCANCODE_D, SDL_SCANCODE_UNKNOWN);
        u = key(in, SDL_SCANCODE_W, SDL_SCANCODE_UNKNOWN);
        d = key(in, SDL_SCANCODE_S, SDL_SCANCODE_UNKNOWN);
        c->fire = key(in, SDL_SCANCODE_SPACE, SDL_SCANCODE_F);
        c->ability = key_pressed(in, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_E);
    } else {
        l = key(in, SDL_SCANCODE_LEFT, SDL_SCANCODE_UNKNOWN);
        r = key(in, SDL_SCANCODE_RIGHT, SDL_SCANCODE_UNKNOWN);
        u = key(in, SDL_SCANCODE_UP, SDL_SCANCODE_UNKNOWN);
        d = key(in, SDL_SCANCODE_DOWN, SDL_SCANCODE_UNKNOWN);
        c->fire = key(in, SDL_SCANCODE_RCTRL, SDL_SCANCODE_RETURN) ||
                  key(in, SDL_SCANCODE_KP_0, SDL_SCANCODE_KP_ENTER);
        c->ability = key_pressed(in, SDL_SCANCODE_RSHIFT, SDL_SCANCODE_KP_PERIOD);
    }
    c->dx = (float)r - (float)l;
    c->dy = (float)d - (float)u;

    const PadState *pad = player_pad(in, g, p->id);
    if (pad && pad->connected) {
        if (pad->x) c->dx = pad->x;
        if (pad->y) c->dy = pad->y;
        c->fire |= pad->fire;
        c->ability |= pad->ability_pressed;
    }
}

void player_update(App *app, Game *g, Player *p, float dt)
{
    if (!p->alive)
        return;
    Controls c;
    player_controls(app, g, p, &c);

    float tx = c.dx, ty = c.dy;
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

    if (c.fire && p->fire_cd <= 0 && g->jump <= 0) {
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
        p->fire_cd = FIRE_COOLDOWN / (p->firepower * rapid * ability_fire_rate(p));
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

void player_render(App *app, const Game *g, const Player *p, float ox, float oy)
{
    if (!p->alive)
        return;
    /* Blink while invulnerable. */
    if (p->invuln > 0 && ((int)(p->invuln * 12) & 1))
        return;
    if (g->ground > 0.5f) {
        /* Ground run: a speeder bike with its shadow on the surface. */
        SDL_Texture *glow = app->assets.glow;
        SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_BLEND);
        SDL_SetTextureColorMod(glow, 0, 0, 0);
        SDL_SetTextureAlphaMod(glow, 120);
        SDL_Rect sh = {(int)(p->x + ox - 40 + 16), (int)(p->y + oy - 70 + 26), 80, 150};
        SDL_RenderCopy(app->renderer, glow, NULL, &sh);
        SDL_SetTextureColorMod(glow, 255, 255, 255);
        SDL_SetTextureAlphaMod(glow, 255);
        SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD);
        player_draw_ship(app, app->assets.ships[SHIP_SPEEDER], (SDL_Color){255, 150, 60, 255},
                         p->x + ox, p->y + oy, p->bank, 0.82f, 255);
    } else {
        player_draw_ship(app, app->assets.ships[g->era->player_ship], g->era->engine,
                         p->x + ox, p->y + oy, p->bank, 1.0f, 255);
    }
    if (g->player_count > 1) {
        /* Tag the ships so the two players can tell them apart. */
        SDL_Color col = p->id ? (SDL_Color){255, 170, 70, 255} : (SDL_Color){90, 200, 255, 255};
        text_draw(app->renderer, app->assets.font_small, p->id ? "P2" : "P1", (int)(p->x + ox),
                  (int)(p->y + oy + 46), col, ALIGN_CENTER);
    }
}
