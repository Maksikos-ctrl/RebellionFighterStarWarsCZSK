#ifndef ERA_H
#define ERA_H

#include "app.h"
#include "audio.h"
#include "game.h"

#define LOCATIONS_PER_ERA 3
#define PILOTS_PER_ERA 3
#define WAVES_PER_LOCATION 3

typedef struct {
    const char *name;
    const char *desc;
    LocationId bg;
    float planet_x;     /* 0..1 across the screen */
    float planet_scale;
} Location;

typedef enum {
    ABILITY_MISSILES,    /* volley of homing missiles */
    ABILITY_FORCE_PUSH,  /* shockwave that wipes out nearby lasers and fighters */
    ABILITY_OVERDRIVE,   /* much faster fire for a few seconds */
    ABILITY_SLOW_TIME,   /* the enemy slows down, the pilot does not */
    ABILITY_WINGMEN,     /* two allied fighters join for a while */
    ABILITY_COUNT
} Ability;

/* A playable pilot: stats and a special ability. */
typedef struct Pilot {
    const char *name;
    const char *role;
    PortraitId portrait;
    float speed;        /* multiplier on flying speed */
    float firepower;    /* multiplier on fire rate */
    int hull;           /* hit points (2 per heart) */
    Ability ability;
} Pilot;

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
    ShipSprite boss_ship;
    const char *boss_name;
    float boss_width;     /* on-screen width in pixels */
    float boss_aspect;    /* sprite height / width */
    float boss_gun_x;     /* side turrets, as a fraction of the width from the centre */
    Sfx vo_boss;
    Location locations[LOCATIONS_PER_ERA];
    Pilot pilots[PILOTS_PER_ERA];
    /* Ending after the last boss. */
    const char *victory_line;   /* headline under VICTORY */
    const char *hero_title;     /* on the medal screen */
    const char *epilogue;       /* closing story crawl */
    SDL_Color ribbon[2];        /* medal ribbon stripes */
} Era;

typedef struct {
    const char *name;
    const char *desc;
    float cooldown;   /* seconds to recharge */
    float duration;   /* seconds active (0 = instant) */
} AbilityInfo;

extern const AbilityInfo ABILITIES[ABILITY_COUNT];

#define ERA_COUNT 3
extern const Era ERAS[ERA_COUNT];

#endif
