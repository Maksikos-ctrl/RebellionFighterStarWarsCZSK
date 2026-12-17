#ifndef GAME_H
#define GAME_H

#include "app.h"

struct Era;

#define MAX_BULLETS 256
#define MAX_ENEMIES 48

typedef struct {
    float x, y, vx, vy;
    float size;         /* 1 = normal laser, bigger = heavy bolt */
    bool from_player;
    bool active;
} Bullet;

typedef enum {
    ENEMY_DIVER,   /* dives straight down, slightly homing */
    ENEMY_WEAVER,  /* zig-zags in a sine wave and shoots straight down */
    ENEMY_GUNNER,      /* stops near the top and fires aimed bursts */
    ENEMY_INTERCEPTOR, /* fast, swoops in from the side, fires 3-shot bursts */
    ENEMY_BOMBER,      /* big and slow, fires spreads of heavy bolts */
    ENEMY_TYPE_COUNT
} EnemyType;

typedef struct {
    EnemyType type;
    float x, y, vx, vy;
    float t;            /* seconds alive */
    float base_x;
    float hold_y;
    float fire_timer;
    float flash;        /* white flash after being hit */
    int burst;          /* shots left in the current burst */
    int dir;            /* -1 or 1: side an interceptor comes from */
    bool fired_once;
    int hp;
    bool active;
} Enemy;

#define PLAYER_MAX_HP 6   /* shown as 3 hearts, each hit takes half a heart */

typedef struct {
    float x, y, vx, vy;
    float bank;         /* -1..1, how much the ship rolls while strafing */
    float fire_cd;
    float invuln;       /* blink time after being hit */
    int lives;
    int gun;            /* alternates left/right cannon */
    bool alive;
} Player;

typedef struct {
    Player player;
    Bullet bullets[MAX_BULLETS];
    Enemy enemies[MAX_ENEMIES];
    int score;
    int kills;
    int wave;
    int wave_kills;
    float spawn_timer;
    float banner;       /* "WAVE N" banner time left */
    float shake;        /* camera shake strength in pixels */
    float hurt_flash;   /* red screen flash */
    float death_timer;  /* time since the player died */
    bool seen[ENEMY_TYPE_COUNT]; /* for "first time you meet this enemy" radio calls */
    const struct Era *era;
    int location;       /* index into era->locations */
    float jump;         /* hyperspace jump time left, 0 = not jumping */
    bool jump_swapped;  /* new location already shown during this jump */
} Game;

/* game.c */
void game_reset(App *app, Game *g, const struct Era *era);
void game_update(App *app, Game *g, float dt);
void game_render(App *app, Game *g);
bool game_finished(const Game *g);
void game_add_shake(Game *g, float amount);

/* player.c */
void player_reset(Player *p);
void player_update(App *app, Game *g, float dt);
void player_render(App *app, const Game *g, float ox, float oy);
/* Draws a player ship sprite with engine glow; width in pixels, height from the sprite. */
void player_draw_ship(App *app, SDL_Texture *tex, SDL_Color engine, float x, float y, float bank,
                      float scale, Uint8 alpha);

/* bullets.c */
void bullet_fire(Game *g, float x, float y, float vx, float vy, float size, bool from_player);
void bullets_update(Game *g, float dt);
void bullets_render(App *app, const Game *g, float ox, float oy);

/* enemies.c */
void enemy_spawn(Game *g);
void enemies_update(Game *g, float dt);
void enemies_render(App *app, const Game *g, float ox, float oy);
int enemy_score(EnemyType type);
float enemy_radius(EnemyType type);

#endif
