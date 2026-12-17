#ifndef GAME_H
#define GAME_H

#include "app.h"

#define MAX_BULLETS 256
#define MAX_ENEMIES 48

typedef struct {
    float x, y, vx, vy;
    bool from_player;
    bool active;
} Bullet;

typedef enum {
    ENEMY_DIVER,   /* dives straight down, slightly homing */
    ENEMY_WEAVER,  /* zig-zags in a sine wave and shoots straight down */
    ENEMY_GUNNER   /* stops near the top and fires aimed shots */
} EnemyType;

typedef struct {
    EnemyType type;
    float x, y, vx, vy;
    float t;            /* seconds alive */
    float base_x;
    float hold_y;
    float fire_timer;
    float flash;        /* white flash after being hit */
    int hp;
    bool active;
} Enemy;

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
} Game;

/* game.c */
void game_reset(Game *g);
void game_update(App *app, Game *g, float dt);
void game_render(App *app, Game *g);
bool game_finished(const Game *g);
void game_add_shake(Game *g, float amount);

/* player.c */
void player_reset(Player *p);
void player_update(App *app, Game *g, float dt);
void player_render(App *app, const Player *p, float ox, float oy);
void player_draw_ship(App *app, float x, float y, float bank, float scale, Uint8 alpha);

/* bullets.c */
void bullet_fire(Game *g, float x, float y, float vx, float vy, bool from_player);
void bullets_update(Game *g, float dt);
void bullets_render(App *app, const Game *g, float ox, float oy);

/* enemies.c */
void enemy_spawn(Game *g);
void enemies_update(Game *g, float dt);
void enemies_render(App *app, const Game *g, float ox, float oy);
int enemy_score(EnemyType type);

#endif
