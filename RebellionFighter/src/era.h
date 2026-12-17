#ifndef ERA_H
#define ERA_H

#include "app.h"
#include "audio.h"
#include "game.h"

#define LOCATIONS_PER_ERA 3
#define WAVES_PER_LOCATION 3

typedef struct {
    const char *name;
    const char *desc;
    LocationId bg;
    float planet_x;     /* 0..1 across the screen */
    float planet_scale;
} Location;

/* An era is a whole campaign: which sides fight, their ships, lasers,
 * music and the planets the battle moves through. */
typedef struct Era {
    const char *title;
    const char *sides;
    const char *blurb;
    ShipSprite player_ship;
    SDL_Color engine;
    SDL_Color player_laser;
    SDL_Color enemy_laser;
    SDL_Color heavy_laser;
    ShipSprite enemy_ship[ENEMY_TYPE_COUNT];
    SDL_Color enemy_tint[ENEMY_TYPE_COUNT];
    Music music_a, music_b;
    Sfx vo_start;
    Location locations[LOCATIONS_PER_ERA];
} Era;

#define ERA_COUNT 2
extern const Era ERAS[ERA_COUNT];

#endif
