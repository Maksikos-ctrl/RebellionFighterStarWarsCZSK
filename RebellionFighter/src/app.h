#ifndef APP_H
#define APP_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdbool.h>

#include "input.h"
#include "save.h"
#include "records.h"

/* Logical resolution. The window can be resized; SDL scales everything. */
#define SCREEN_W 1280
#define SCREEN_H 720

/* Game logic runs at a fixed rate, independent of the monitor refresh rate. */
#define FIXED_DT (1.0f / 120.0f)

typedef enum {
    STATE_INTRO,
    STATE_MENU,
    STATE_ERA_SELECT,
    STATE_PILOT_SELECT,
    STATE_PLAY,
    STATE_PAUSE,
    STATE_GAMEOVER,
    STATE_VICTORY,
    STATE_SHOP,
    STATE_RECORDS,
    STATE_QUIT
} GameState;

typedef enum {
    SHIP_XWING,
    SHIP_TIE,
    SHIP_REPUBLIC,
    SHIP_DROID_FIGHTER,
    SHIP_DROID_GUNSHIP,
    SHIP_DROID_BOMBER,
    SHIP_IMPERIAL_BOMBER,
    SHIP_BOSS_CARRIER,
    SHIP_BOSS_DREADNOUGHT,
    SHIP_JEDI_FIGHTER,
    SHIP_SITH_FIGHTER,
    SHIP_SITH_GUNSHIP,
    SHIP_SITH_BOMBER,
    SHIP_BOSS_SITH_WARSHIP,
    SHIP_SPEEDER,          /* ground runs */
    SHIP_SPEEDER_ENEMY,
    SHIP_TURRET,
    SHIP_ROCK,
    SHIP_TREE,
    SHIP_COUNT
} ShipSprite;

typedef enum {
    LOC_DESERT,
    LOC_OCEAN,
    LOC_FOUNDRY,
    LOC_ICE,
    LOC_FOREST,
    LOC_IMPERIAL,
    LOC_JUNGLE,
    LOC_CRYSTAL,
    LOC_TOMB,
    LOC_COUNT
} LocationId;

typedef enum {
    PORTRAIT_VARRO, PORTRAIT_AELA, PORTRAIT_DAX,
    PORTRAIT_KAEL, PORTRAIT_JESSA, PORTRAIT_LIRA,
    PORTRAIT_OREN, PORTRAIT_NYLA, PORTRAIT_TOMAS,
    PORTRAIT_COUNT
} PortraitId;

typedef struct {
    SDL_Texture *ships[SHIP_COUNT];
    SDL_Texture *portraits[PORTRAIT_COUNT];
    SDL_Texture *nebula[LOC_COUNT];
    SDL_Texture *planet[LOC_COUNT];
    SDL_Texture *ground[LOC_COUNT];   /* surface for the low-level ground run */
    SDL_Texture *heart;
    SDL_Texture *heart_half;
    SDL_Texture *background;
    SDL_Texture *glow;      /* generated soft radial sprite used for lights */
    TTF_Font *font_small;
    TTF_Font *font_medium;
    TTF_Font *font_big;
    TTF_Font *font_crawl;
} Assets;

typedef struct App {
    SDL_Window *window;
    SDL_Renderer *renderer;
    Assets assets;
    Input input;
    GameState state;
    float time;       /* seconds since start, advances with FIXED_DT */
    int fps;
    bool show_fps;
    int high_score;
    int era;          /* index into ERAS */
    int pilot;        /* index into ERAS[era].pilots */
    int pilot2;       /* player 2's pilot in co-op */
    int players;      /* 1, or 2 for co-op */
    SaveData save;    /* checkpoint and won wars */
    bool resume;      /* next game starts from the checkpoint */
    bool survival;    /* endless survival mode instead of the campaign */
    Records records;  /* survival leaderboard */
} App;

/* Switch state; runs the enter hook of the new state. */
void app_set_state(App *app, GameState state);

#endif
