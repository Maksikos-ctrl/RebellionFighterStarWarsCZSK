#include <stdio.h>
#include <SDL2/SDL_image.h>
#include "assets.h"

static char base_path[1024];

/* Assets live in "assets/" next to the executable, so the game runs from any folder. */
const char *asset_path(const char *name)
{
    static char buf[1200];
    snprintf(buf, sizeof buf, "%sassets/%s", base_path, name);
    return buf;
}

static SDL_Texture *load_texture(SDL_Renderer *r, const char *name)
{
    SDL_Texture *t = IMG_LoadTexture(r, asset_path(name));
    if (!t)
        fprintf(stderr, "Failed to load %s: %s\n", name, IMG_GetError());
    return t;
}

static TTF_Font *load_font(const char *name, int size)
{
    TTF_Font *f = TTF_OpenFont(asset_path(name), size);
    if (!f)
        fprintf(stderr, "Failed to load font %s: %s\n", name, TTF_GetError());
    return f;
}

/* A soft white dot with smooth falloff. Drawn with additive blending and a
 * colour tint, it gives lasers, engines and explosions their glow. */
static SDL_Texture *make_glow(SDL_Renderer *r)
{
    const int size = 64;
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, size, size, 32, SDL_PIXELFORMAT_RGBA32);
    if (!s)
        return NULL;
    Uint32 *px = s->pixels;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            float dx = (x + 0.5f) / size * 2.0f - 1.0f;
            float dy = (y + 0.5f) / size * 2.0f - 1.0f;
            float d = SDL_sqrtf(dx * dx + dy * dy);
            float a = d >= 1.0f ? 0.0f : (1.0f - d);
            a = a * a;
            px[y * (s->pitch / 4) + x] = SDL_MapRGBA(s->format, 255, 255, 255, (Uint8)(a * 255));
        }
    }
    SDL_Texture *t = SDL_CreateTextureFromSurface(r, s);
    SDL_FreeSurface(s);
    if (t)
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_ADD);
    return t;
}

static const char *SHIP_FILES[SHIP_COUNT] = {
    "sprites/player.png", "sprites/enemy.png", "sprites/republic_fighter.png",
    "sprites/droid_fighter.png", "sprites/droid_gunship.png", "sprites/droid_bomber.png",
    "sprites/imperial_bomber.png", "sprites/boss_droid_carrier.png", "sprites/boss_dreadnought.png",
    "sprites/jedi_fighter.png", "sprites/sith_fighter.png", "sprites/sith_gunship.png",
    "sprites/sith_bomber.png", "sprites/boss_sith_warship.png", "sprites/speeder.png",
    "sprites/speeder_enemy.png", "sprites/turret.png", "sprites/rock.png", "sprites/tree.png",
};

static const char *NEBULA_FILES[LOC_COUNT] = {
    "locations/neb_desert.jpg", "locations/neb_ocean.jpg", "locations/neb_foundry.jpg",
    "locations/neb_ice.jpg", "locations/neb_forest.jpg", "locations/neb_imperial.jpg",
    "locations/neb_jungle.jpg", "locations/neb_crystal.jpg", "locations/neb_tomb.jpg",
};

static const char *PLANET_FILES[LOC_COUNT] = {
    "locations/planet_desert.png", "locations/planet_ocean.png", "locations/planet_lava.png",
    "locations/planet_ice.png", "locations/planet_gasgiant.png", "locations/planet_moon.png",
    "locations/planet_jungle.png", "locations/planet_crystal.png", "locations/planet_tomb.png",
};

static const char *GROUND_FILES[LOC_COUNT] = {
    "locations/ground_desert.jpg", "locations/ground_ocean.jpg", "locations/ground_lava.jpg",
    "locations/ground_ice.jpg", "locations/ground_clouds.jpg", "locations/ground_metal.jpg",
    "locations/ground_jungle.jpg", "locations/ground_crystal.jpg", "locations/ground_tomb.jpg",
};

static const char *PORTRAIT_FILES[PORTRAIT_COUNT] = {
    "sprites/pilots/varro.png", "sprites/pilots/aela.png", "sprites/pilots/dax.png",
    "sprites/pilots/kael.png", "sprites/pilots/jessa.png", "sprites/pilots/lira.png",
    "sprites/pilots/oren.png", "sprites/pilots/nyla.png", "sprites/pilots/tomas.png",
};

bool assets_load(App *app)
{
    char *bp = SDL_GetBasePath();
    snprintf(base_path, sizeof base_path, "%s", bp ? bp : "./");
    SDL_free(bp);

    Assets *a = &app->assets;
    SDL_Renderer *r = app->renderer;

    bool ok = true;
    for (int i = 0; i < SHIP_COUNT; i++)
        ok &= (a->ships[i] = load_texture(r, SHIP_FILES[i])) != NULL;
    for (int i = 0; i < PORTRAIT_COUNT; i++)
        ok &= (a->portraits[i] = load_texture(r, PORTRAIT_FILES[i])) != NULL;
    for (int i = 0; i < LOC_COUNT; i++) {
        ok &= (a->nebula[i] = load_texture(r, NEBULA_FILES[i])) != NULL;
        ok &= (a->planet[i] = load_texture(r, PLANET_FILES[i])) != NULL;
        ok &= (a->ground[i] = load_texture(r, GROUND_FILES[i])) != NULL;
    }
    a->heart = load_texture(r, "fullHeart.png");
    a->heart_half = load_texture(r, "sprites/heart_half.png");
    a->background = load_texture(r, "pikrepo.jpg");
    a->glow = make_glow(r);
    a->font_small = load_font("arial.ttf", 18);
    a->font_medium = load_font("bold.ttf", 30);
    a->font_big = load_font("bold.ttf", 72);
    a->font_crawl = load_font("bold.ttf", 48);

    return ok && a->heart && a->heart_half && a->background && a->glow &&
           a->font_small && a->font_medium && a->font_big && a->font_crawl;
}

void assets_free(Assets *a)
{
    for (int i = 0; i < SHIP_COUNT; i++)
        if (a->ships[i])
            SDL_DestroyTexture(a->ships[i]);
    for (int i = 0; i < PORTRAIT_COUNT; i++)
        if (a->portraits[i])
            SDL_DestroyTexture(a->portraits[i]);
    for (int i = 0; i < LOC_COUNT; i++) {
        if (a->nebula[i])
            SDL_DestroyTexture(a->nebula[i]);
        if (a->planet[i])
            SDL_DestroyTexture(a->planet[i]);
        if (a->ground[i])
            SDL_DestroyTexture(a->ground[i]);
    }
    SDL_Texture *tex[] = {a->heart, a->heart_half, a->background, a->glow};
    for (size_t i = 0; i < sizeof tex / sizeof tex[0]; i++)
        if (tex[i])
            SDL_DestroyTexture(tex[i]);
    TTF_Font *fonts[] = {a->font_small, a->font_medium, a->font_big, a->font_crawl};
    for (size_t i = 0; i < sizeof fonts / sizeof fonts[0]; i++)
        if (fonts[i])
            TTF_CloseFont(fonts[i]);
}
