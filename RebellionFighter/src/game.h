#ifndef GAME_H
#define GAME_H

#include "app.h"

struct Era;

#define MAX_BULLETS 256
#define MAX_ENEMIES 48
#define MAX_POWERUPS 8

typedef struct {
    float x, y, vx, vy;
    float size;         /* 1 = normal laser, bigger = heavy bolt */
    bool from_player;
    bool active;
    bool homing;        /* missile: steers toward the nearest target */
    float damage;
} Bullet;

typedef enum {
    ENEMY_DIVER,   /* dives straight down, slightly homing */
    ENEMY_WEAVER,  /* zig-zags in a sine wave and shoots straight down */
    ENEMY_GUNNER,      /* stops near the top and fires aimed bursts */
    ENEMY_INTERCEPTOR, /* fast, swoops in from the side, fires 3-shot bursts */
    ENEMY_BOMBER,      /* big and slow, fires spreads of heavy bolts */
    /* Ground runs only: */
    ENEMY_SPEEDER,     /* enemy speeder bike, weaves and shoots straight ahead */
    ENEMY_TURRET,      /* gun emplacement on the ground, scrolls past and aims */
    ENEMY_OBSTACLE,    /* rock or tree: can't be destroyed, don't fly into it */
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
    float hp;
    bool active;
} Enemy;

#define PLAYER_MAX_HP 8   /* most hull any pilot has; 2 points per heart */

/* Upgrades bought in the hangar between planets; each has levels 0..UPGRADE_MAX. */
typedef enum {
    UPG_RAPID_FIRE,   /* +15% fire rate per level */
    UPG_LASER_POWER,  /* +50% laser damage per level */
    UPG_SHIELD,       /* start every planet with 1/2/3 shield hits */
    UPG_HULL,         /* +1 heart per level */
    UPG_ENGINES,      /* +8% speed per level */
    UPG_ABILITY,      /* -15% ability recharge per level */
    UPG_COUNT
} Upgrade;
#define UPGRADE_MAX 3

typedef enum {
    POWER_SHIELD,   /* absorbs the next 3 hits */
    POWER_DOUBLE,   /* triple laser spread for a while */
    POWER_REPAIR,   /* restores one heart */
    POWER_COUNT
} PowerType;

typedef struct {
    PowerType type;
    float x, y, t;
    bool active;
} PowerUp;

/* Capital ship at the end of every location. */
typedef struct {
    bool active;
    bool dying;
    float x, y, vx;
    float target_y;
    float t;
    float hp, max_hp;
    float fire_timer;   /* aimed bursts */
    float fire_timer2;  /* heavy fans / spiral */
    float spawn_timer;  /* escort fighters */
    float smoke_timer;
    float flash;
    float death_timer;
    float spiral;
    int burst;
    int phase;          /* 0, 1, 2: gets angrier as it loses hull */
} Boss;

typedef struct {
    float x, y, vx, vy;
    float bank;         /* -1..1, how much the ship rolls while strafing */
    float fire_cd;
    float invuln;       /* blink time after being hit */
    int lives;
    int gun;            /* alternates left/right cannon */
    int max_hp;         /* depends on the pilot */
    float speed;        /* pilot multipliers */
    float firepower;
    int shield_hits;    /* hits the shield can still absorb */
    float double_time;  /* seconds of triple laser left */
    bool alive;
    int id;             /* 0 = player 1, 1 = player 2 */
    const struct Pilot *pilot;
    float ability_cd;   /* seconds until the special ability is ready */
    float ability_time; /* seconds the current ability still runs */
    float shockwave;    /* force push ring age, 0 = none */
    float shock_x, shock_y;
    float wing_fire;    /* wingmen fire timer */
    float wing_x[2], wing_y[2];
    const char *popup;  /* short text over the ship after a pickup */
    float popup_time;
} Player;

#define MAX_PLAYERS 2

typedef struct {
    Player players[MAX_PLAYERS];
    int player_count;   /* 1, or 2 in co-op */
    Bullet bullets[MAX_BULLETS];
    Enemy enemies[MAX_ENEMIES];
    PowerUp powerups[MAX_POWERUPS];
    Boss boss;
    float boss_banner;  /* "WARNING" banner time left */
    int score;
    int kills;
    int wave;
    int wave_kills;
    float spawn_timer;
    float banner;       /* "WAVE N" banner time left */
    float shake;        /* camera shake strength in pixels */
    float hurt_flash;   /* red screen flash */
    float death_timer;  /* time since the last player died */
    bool seen[ENEMY_TYPE_COUNT]; /* for "first time you meet this enemy" radio calls */
    const struct Era *era;
    int location;       /* index into era->locations */
    float jump;         /* hyperspace jump time left, 0 = not jumping */
    bool jump_swapped;  /* new location already shown during this jump */
    bool checkpoint;    /* a new planet started: main.c saves progress */
    int credits;        /* earned from kills, spent in the hangar */
    int upg[UPG_COUNT]; /* upgrade levels */
    float shop_timer;   /* > 0: planet cleared, the hangar opens when it runs out */
    bool want_shop;     /* main.c switches to the hangar screen */
    float saved_toast;  /* "PROGRESS SAVED" text time left */
    bool victory;       /* last boss destroyed: the campaign is won */
    bool survival;      /* endless mode: no hangar, no saves, planets repeat */
    float ground;       /* 0 = in space, 1 = skimming the surface (blends during descent) */
    float ground_scroll;/* how far the surface has scrolled, in pixels */
    float victory_time; /* seconds since the victory */
} Game;

/* game.c */
/* start_wave is 1 for a new campaign, or the checkpoint wave when continuing. */
/* pilots[i] flies for player i; count is 1, or 2 in co-op. */
void game_reset(App *app, Game *g, const struct Era *era, const struct Pilot *const *pilots, int count,
                int start_wave);
/* Closest living player to a point (for enemy aim), or NULL if everyone is down. */
Player *game_nearest_player(Game *g, float x, float y);
bool game_any_alive(const Game *g);
/* The middle wave of every planet is a low-level run over its surface. */
bool game_is_ground_wave(int wave);
#define GROUND_SPEED 420.0f   /* pixels per second the surface scrolls by */
void game_update(App *app, Game *g, float dt);
void game_render(App *app, Game *g);
bool game_finished(const Game *g);
void game_add_shake(Game *g, float amount);
/* Recomputes speed and hull from the pilot and upgrades. */
void game_apply_upgrades(Game *g);
/* Back from the hangar: recharge the shield and jump to the next planet. */
void game_leave_shop(Game *g);

/* player.c */
typedef struct {
    float dx, dy;       /* -1..1 */
    bool fire;          /* held */
    bool ability;       /* pressed this update */
} Controls;
void player_controls(const App *app, const Game *g, const Player *p, Controls *c);
void player_reset(Player *p, const struct Pilot *pilot, int id, int count);
void player_update(App *app, Game *g, Player *p, float dt);
void player_render(App *app, const Game *g, const Player *p, float ox, float oy);
/* Draws a player ship sprite with engine glow; width in pixels, height from the sprite. */
void player_draw_ship(App *app, SDL_Texture *tex, SDL_Color engine, float x, float y, float bank,
                      float scale, Uint8 alpha);

/* bullets.c */
void bullet_fire(Game *g, float x, float y, float vx, float vy, float size, bool from_player);
void bullet_fire_missile(Game *g, float x, float y, float vx, float vy);
/* enemy_dt is the slowed-down time step for enemy shots. */
void bullets_update(Game *g, float dt, float enemy_dt);
void bullets_render(App *app, const Game *g, float ox, float oy);

/* powerups.c */
void powerup_maybe_drop(Game *g, float x, float y, bool big_enemy);
void powerups_update(Game *g, float dt);
void powerups_render(App *app, const Game *g, float ox, float oy);
void player_render_shield(App *app, const Player *p, float ox, float oy);

/* abilities.c */
void ability_update(App *app, Game *g, Player *p, float dt);
float ability_enemy_time_scale(const Game *g);
float ability_fire_rate(const Player *p);
void ability_render(App *app, const Game *g, const Player *p, float ox, float oy);
void ability_render_hud(App *app, const Game *g, const Player *p);

/* boss.c */
void boss_start(Game *g);
void boss_update(Game *g, float dt);
void boss_render(App *app, const Game *g, float ox, float oy);
void boss_render_bar(App *app, const Game *g);
bool boss_hit_test(const Game *g, float x, float y, float extra);
/* Returns true when this hit destroyed it. */
bool boss_damage(Game *g, float amount, float x, float y);

/* game.c */
void game_damage_player(Game *g, Player *p);
void game_kill_enemy(Game *g, Enemy *e);
void game_hit_boss(Game *g, float damage, float x, float y);

/* enemies.c */
void enemy_spawn(Game *g);
void enemy_spawn_type(Game *g, EnemyType type, float x);
void enemies_update(Game *g, float dt);
void enemies_render(App *app, const Game *g, float ox, float oy);
int enemy_score(EnemyType type);
float enemy_radius(EnemyType type);

#endif
