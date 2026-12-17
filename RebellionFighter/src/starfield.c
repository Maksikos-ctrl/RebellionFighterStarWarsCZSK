#include "starfield.h"
#include "util.h"

/* Three layers of stars moving at different speeds give the feeling of depth (parallax). */
#define STAR_COUNT 260

typedef struct {
    float x, y;
    float speed;
    float size;
    Uint8 bright;
} Star;

static Star stars[STAR_COUNT];
static float bg_scroll;
static float speed_mul_now = 1.0f;

static SDL_Texture *nebula_tex;   /* NULL: use the default background */
static SDL_Texture *planet_tex;
static float planet_x, planet_y, planet_size;

static void reset_star(Star *s, bool anywhere)
{
    int layer = rand() % 3;
    s->x = frand(0, SCREEN_W);
    s->y = anywhere ? frand(0, SCREEN_H) : frand(-40, 0);
    s->speed = layer == 0 ? frand(30, 60) : layer == 1 ? frand(90, 150) : frand(220, 340);
    s->size = layer == 0 ? 1 : layer == 1 ? 2 : 3;
    s->bright = (Uint8)(layer == 0 ? frand(90, 150) : layer == 1 ? frand(150, 210) : 255);
}

void starfield_init(void)
{
    for (int i = 0; i < STAR_COUNT; i++)
        reset_star(&stars[i], true);
    bg_scroll = 0;
}

void starfield_set_location(SDL_Texture *nebula, SDL_Texture *planet, float px, float scale)
{
    nebula_tex = nebula;
    planet_tex = planet;
    if (planet) {
        int w, h;
        SDL_QueryTexture(planet, NULL, NULL, &w, &h);
        planet_size = w * scale;
        planet_x = px * SCREEN_W;
        planet_y = SCREEN_H * 0.25f;
    }
}

void starfield_update(float dt, float speed_mul)
{
    speed_mul_now = speed_mul;
    /* The planet drifts by slowly: it is far away, so it moves less than the stars. */
    if (planet_tex) {
        planet_y += 7.0f * speed_mul * dt;
        if (planet_y - planet_size / 2 > SCREEN_H)
            planet_y = -planet_size / 2;
    }
    bg_scroll += 12.0f * speed_mul * dt;
    for (int i = 0; i < STAR_COUNT; i++) {
        stars[i].y += stars[i].speed * speed_mul * dt;
        if (stars[i].y > SCREEN_H + 40)
            reset_star(&stars[i], false);
    }
}

void starfield_render(App *app, float ox, float oy)
{
    SDL_Renderer *r = app->renderer;

    /* Far background: a dim, slowly scrolling nebula image, tiled vertically. */
    SDL_Texture *bg = nebula_tex ? nebula_tex : app->assets.background;
    int bh = SCREEN_H + 120;
    int off = (int)bg_scroll % bh;
    if (nebula_tex)
        SDL_SetTextureColorMod(bg, 255, 255, 255);
    else
        SDL_SetTextureColorMod(bg, 110, 110, 140);
    for (int k = -1; k <= 0; k++) {
        SDL_Rect dst = {(int)(ox * 0.2f) - 30, off + k * bh + (int)(oy * 0.2f) - 60, SCREEN_W + 60, bh};
        SDL_RenderCopyEx(r, bg, NULL, &dst, 0, NULL, k ? SDL_FLIP_VERTICAL : SDL_FLIP_NONE);
    }

    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_ADD);
    /* Stars only stretch into streaks at hyperspace speeds. */
    float streak = speed_mul_now > 2.0f ? (speed_mul_now - 2.0f) * 0.08f : 0.0f;
    for (int i = 0; i < STAR_COUNT; i++) {
        Star *s = &stars[i];
        float depth = s->speed / 340.0f;
        int len = (int)(s->size + s->speed * streak);
        SDL_SetRenderDrawColor(r, s->bright, s->bright, (Uint8)SDL_min(255, s->bright + 30), 255);
        SDL_Rect rc = {(int)(s->x + ox * depth), (int)(s->y + oy * depth), (int)s->size, len};
        SDL_RenderFillRect(r, &rc);
    }
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);

    if (planet_tex) {
        int w, h;
        SDL_QueryTexture(planet_tex, NULL, NULL, &w, &h);
        float pw = planet_size, ph = planet_size * h / w;
        SDL_Rect dst = {(int)(planet_x - pw / 2 + ox * 0.3f), (int)(planet_y - ph / 2 + oy * 0.3f),
                        (int)pw, (int)ph};
        /* Slightly dimmed so ships and lasers stand out against it. */
        SDL_SetTextureColorMod(planet_tex, 190, 190, 190);
        SDL_RenderCopy(r, planet_tex, NULL, &dst);
    }
}
