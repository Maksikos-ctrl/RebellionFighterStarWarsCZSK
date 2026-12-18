#include "game.h"
#include "audio.h"
#include "particles.h"
#include "util.h"
#include "era.h"

#define ENEMY_W 110
#define ENEMY_H 68

/* Per-type size and stats. The sprite and tint come from the current era. */
typedef struct {
    float scale;
    int hp;
    int score;
    int min_wave;   /* first wave where this type can appear */
    int weight;     /* how often it is picked */
} EnemyInfo;

static const EnemyInfo INFO[ENEMY_TYPE_COUNT] = {
    [ENEMY_DIVER]       = {1.00f, 1, 100, 1, 40},
    [ENEMY_WEAVER]      = {1.00f, 2, 150, 1, 35},
    [ENEMY_GUNNER]      = {1.25f, 4, 300, 3, 14},
    [ENEMY_INTERCEPTOR] = {0.80f, 1, 200, 2, 22},
    [ENEMY_BOMBER]      = {1.60f, 9, 600, 4, 8},
    /* Ground runs pick from these instead (min_wave 999 keeps them out of space). */
    [ENEMY_SPEEDER]     = {0.72f, 2, 150, 999, 45},
    [ENEMY_TURRET]      = {0.85f, 4, 250, 999, 25},
    [ENEMY_OBSTACLE]    = {1.00f, 99999, 0, 999, 30},
};

static bool is_ground_type(EnemyType t)
{
    return t >= ENEMY_SPEEDER && t <= ENEMY_OBSTACLE;
}

/* Rocks take the colour of the planet: sand, ice, lava rock, crystal... */
static const SDL_Color OBSTACLE_TINT[LOC_COUNT] = {
    [LOC_DESERT] = {190, 150, 105, 255}, [LOC_OCEAN] = {110, 110, 120, 255},
    [LOC_FOUNDRY] = {90, 65, 55, 255},   [LOC_ICE] = {215, 230, 250, 255},
    [LOC_FOREST] = {235, 220, 195, 255}, [LOC_IMPERIAL] = {120, 122, 130, 255},
    [LOC_JUNGLE] = {255, 255, 255, 255}, [LOC_CRYSTAL] = {150, 225, 255, 255},
    [LOC_TOMB] = {140, 75, 65, 255},
};

int enemy_score(EnemyType type)
{
    return INFO[type].score;
}

float enemy_radius(EnemyType type)
{
    return 36.0f * INFO[type].scale;
}

static EnemyType pick_ground_type(void)
{
    int roll = rand() % 100;
    if (roll < INFO[ENEMY_SPEEDER].weight)
        return ENEMY_SPEEDER;
    roll -= INFO[ENEMY_SPEEDER].weight;
    return roll < INFO[ENEMY_TURRET].weight ? ENEMY_TURRET : ENEMY_OBSTACLE;
}

static EnemyType pick_type(int wave)
{
    int total = 0;
    for (int t = 0; t < ENEMY_TYPE_COUNT; t++)
        if (wave >= INFO[t].min_wave)
            total += INFO[t].weight;
    int roll = rand() % total;
    for (int t = 0; t < ENEMY_TYPE_COUNT; t++) {
        if (wave < INFO[t].min_wave)
            continue;
        if (roll < INFO[t].weight)
            return (EnemyType)t;
        roll -= INFO[t].weight;
    }
    return ENEMY_DIVER;
}

void enemy_spawn(Game *g)
{
    if (game_is_ground_wave(g->wave)) {
        enemy_spawn_type(g, pick_ground_type(), -1);
        if (rand() % 3 == 0)
            enemy_spawn_type(g, ENEMY_OBSTACLE, -1);   /* the ground is full of rocks */
    } else {
        enemy_spawn_type(g, pick_type(g->wave), -1);
    }
}

/* x < 0 picks a random column. */
void enemy_spawn_type(Game *g, EnemyType type, float x)
{
    if ((unsigned)type >= ENEMY_TYPE_COUNT)
        return;
    Enemy *e = NULL;
    for (int i = 0; i < MAX_ENEMIES; i++)
        if (!g->enemies[i].active) { e = &g->enemies[i]; break; }
    if (!e)
        return;

    float speed = 1.0f + 0.07f * (g->wave - 1);
    *e = (Enemy){0};
    e->type = type;
    e->active = true;
    e->hp = INFO[type].hp + (g->wave >= 6 ? 1 : 0);
    if (g->wave > 9 && type != ENEMY_OBSTACLE)
        e->hp += (g->wave - 9) / 4;   /* survival: enemies keep getting tougher */
    e->x = e->base_x = frand(ENEMY_W, SCREEN_W - ENEMY_W);
    e->y = -ENEMY_H * INFO[type].scale;
    e->fire_timer = frand(0.4f, 1.4f);
    if (x >= 0)
        e->x = e->base_x = x;

    switch (type) {
    case ENEMY_DIVER:
        e->vy = frand(170, 240) * speed;
        e->hold_y = frand(120, 320);   /* fires once when it reaches this height */
        break;
    case ENEMY_WEAVER:
        e->base_x = frand(220, SCREEN_W - 220);
        e->vy = 110 * speed;
        break;
    case ENEMY_GUNNER:
        e->vy = 200;
        e->hold_y = frand(90, 230);
        e->vx = frand(0, 1) < 0.5f ? -90 : 90;
        break;
    case ENEMY_INTERCEPTOR:
        e->dir = rand() % 2 ? 1 : -1;
        e->x = e->dir > 0 ? -60 : SCREEN_W + 60;
        e->y = frand(60, 200);
        e->vx = e->dir * 520 * speed;
        e->vy = 40;
        e->fire_timer = 0.35f;
        break;
    case ENEMY_BOMBER:
        e->vy = 55 * speed;
        e->x = frand(250, SCREEN_W - 250);
        e->fire_timer = 1.2f;
        break;
    case ENEMY_SPEEDER:
        e->vy = frand(200, 260) * speed;
        e->base_x = frand(160, SCREEN_W - 160);
        e->fire_timer = frand(0.3f, 0.9f);
        break;
    case ENEMY_TURRET:
    case ENEMY_OBSTACLE:
        e->vy = GROUND_SPEED;   /* fixed to the ground, which scrolls by */
        e->y = -70;
        e->fire_timer = frand(0.5f, 1.0f);
        e->dir = rand() % 2;   /* obstacle: which rock shape / rotation */
        break;
    default:
        break;
    }

    /* The first time a dangerous enemy shows up, the radio warns the pilot. */
    if (!g->seen[type]) {
        g->seen[type] = true;
        if (type == ENEMY_GUNNER)
            audio_play(VO_GUNSHIP);
        else if (type == ENEMY_BOMBER)
            audio_play(VO_BOMBER);
    }
}

static void muzzle(const Game *g, float x, float y, bool heavy)
{
    SDL_Color c = heavy ? g->era->heavy_laser : g->era->enemy_laser;
    particles_sparks(x, y, c.r, c.g, c.b);
}

static void fire(Game *g, Enemy *e, float vx, float vy, float size)
{
    float y = e->y + ENEMY_H * INFO[e->type].scale * 0.4f;
    bullet_fire(g, e->x, y, vx, vy, size, false);
    muzzle(g, e->x, y, size > 1.2f);
}

static void fire_at_player(Game *g, Enemy *e, float speed, float spread_deg)
{
    const Player *p = game_nearest_player(g, e->x, e->y);
    if (!p)
        return;
    float dx = p->x - e->x, dy = p->y - e->y;
    float a = SDL_atan2f(dy, dx) + frand(-spread_deg, spread_deg) * PI_F / 180.0f;
    fire(g, e, SDL_cosf(a) * speed, SDL_sinf(a) * speed, 1.15f);
}

void enemies_update(Game *g, float dt)
{
    bool can_shoot = game_any_alive(g);
    float shot_speed = 380 + 12 * (g->wave - 1);

    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &g->enemies[i];
        if (!e->active)
            continue;
        e->t += dt;
        if (e->flash > 0) e->flash -= dt;
        e->fire_timer -= dt;
        bool on_screen = e->y > 0 && e->y < SCREEN_H * 0.75f && e->x > 0 && e->x < SCREEN_W;
        bool shoot = can_shoot && on_screen && e->fire_timer <= 0;

        switch (e->type) {
        case ENEMY_DIVER: {
            const Player *target = game_nearest_player(g, e->x, e->y);
            if (target)
                e->vx = approachf(e->vx, (target->x - e->x) * 0.6f, 1.5f, dt);
            e->x += e->vx * dt;
            e->y += e->vy * dt;
            if (can_shoot && !e->fired_once && e->y >= e->hold_y) {
                fire_at_player(g, e, shot_speed, 4);
                audio_play(SFX_LASER_ENEMY);
                e->fired_once = true;
            }
            break;
        }

        case ENEMY_WEAVER:
            e->y += e->vy * dt;
            e->x = e->base_x + SDL_sinf(e->t * 2.2f) * 170.0f;
            if (shoot) {
                fire(g, e, 0, shot_speed, 1.15f);
                audio_play(SFX_LASER_ENEMY);
                e->fire_timer = frand(1.2f, 2.2f);
            }
            break;

        case ENEMY_GUNNER:
            if (e->t < 8.0f) {
                e->y = approachf(e->y, e->hold_y, 2.0f, dt);
                e->x += e->vx * dt;
                if (e->x < ENEMY_W || e->x > SCREEN_W - ENEMY_W)
                    e->vx = -e->vx;
                if (shoot) {
                    /* Bursts of three aimed shots. */
                    fire_at_player(g, e, shot_speed + 40, 3);
                    audio_play(SFX_LASER_ENEMY);
                    if (e->burst <= 0)
                        e->burst = 3;
                    e->burst--;
                    e->fire_timer = e->burst > 0 ? 0.16f : frand(1.0f, 1.6f);
                }
            } else {
                e->y += 260 * dt;
            }
            break;

        case ENEMY_INTERCEPTOR:
            /* Fast pass across the screen, curving downward. */
            e->x += e->vx * dt;
            e->vy += 90 * dt;
            e->y += e->vy * dt;
            if (shoot) {
                fire(g, e, e->vx * 0.15f, shot_speed + 80, 1.15f);
                audio_play(SFX_LASER_ENEMY);
                if (e->burst <= 0)
                    e->burst = 3;
                e->burst--;
                e->fire_timer = e->burst > 0 ? 0.1f : 0.9f;
            }
            if (e->x < -120 || e->x > SCREEN_W + 120)
                e->active = false;
            break;

        case ENEMY_BOMBER:
            e->y += e->vy * dt;
            e->x += SDL_sinf(e->t * 0.7f) * 30 * dt;
            if (shoot) {
                /* Fan of heavy bolts. */
                int n = g->wave >= 7 ? 7 : 5;
                for (int k = 0; k < n; k++) {
                    float a = PI_F / 2 + (k - (n - 1) / 2.0f) * 0.22f;
                    fire(g, e, SDL_cosf(a) * shot_speed * 0.8f, SDL_sinf(a) * shot_speed * 0.8f, 1.8f);
                }
                audio_play(SFX_LASER_HEAVY);
                e->fire_timer = frand(1.8f, 2.6f);
            }
            break;

        case ENEMY_SPEEDER:
            e->y += e->vy * dt;
            e->x = e->base_x + SDL_sinf(e->t * 1.7f) * 120.0f;
            if (shoot) {
                fire(g, e, 0, shot_speed + 120, 1.0f);
                audio_play(SFX_LASER_ENEMY);
                if (e->burst <= 0)
                    e->burst = 2;
                e->burst--;
                e->fire_timer = e->burst > 0 ? 0.14f : frand(0.9f, 1.5f);
            }
            break;

        case ENEMY_TURRET:
            e->y += e->vy * dt;
            if (shoot && e->y < SCREEN_H * 0.6f) {
                fire_at_player(g, e, shot_speed + 40, 2);
                audio_play(SFX_LASER_HEAVY);
                e->fire_timer = frand(0.8f, 1.3f);
            }
            break;

        case ENEMY_OBSTACLE:
            e->y += e->vy * dt;
            break;

        default:
            break;
        }

        if (e->y > SCREEN_H + ENEMY_H * 2)
            e->active = false;
    }
}

void enemies_render(App *app, const Game *g, float ox, float oy)
{
    SDL_Renderer *r = app->renderer;

    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *e = &g->enemies[i];
        if (!e->active)
            continue;
        const EnemyInfo *info = &INFO[e->type];
        SDL_Texture *t;
        SDL_Color tint = {255, 255, 255, 255};
        LocationId loc = g->era->locations[g->location].bg;
        if (e->type == ENEMY_SPEEDER) {
            t = app->assets.ships[SHIP_SPEEDER_ENEMY];
        } else if (e->type == ENEMY_TURRET) {
            t = app->assets.ships[SHIP_TURRET];
        } else if (e->type == ENEMY_OBSTACLE) {
            t = app->assets.ships[loc == LOC_JUNGLE ? SHIP_TREE : SHIP_ROCK];
            tint = OBSTACLE_TINT[loc];
        } else {
            t = app->assets.ships[g->era->enemy_ship[e->type]];
            tint = g->era->enemy_tint[e->type];
        }
        int tw, th;
        SDL_QueryTexture(t, NULL, NULL, &tw, &th);

        float roll = 0;
        if (e->type == ENEMY_WEAVER)
            roll = SDL_cosf(e->t * 2.2f);
        else if (e->type == ENEMY_SPEEDER)
            roll = SDL_cosf(e->t * 1.7f) * 0.6f;
        else if (e->type == ENEMY_DIVER)
            roll = clampf(e->vx / 200.0f, -1, 1);
        else if (e->type == ENEMY_INTERCEPTOR)
            roll = (float)e->dir * 0.8f;
        float w = ENEMY_W * info->scale * (1.0f - 0.35f * SDL_fabsf(roll));
        float h = ENEMY_W * info->scale * th / tw;
        SDL_Rect dst = {(int)(e->x + ox - w / 2), (int)(e->y + oy - h / 2), (int)w, (int)h};
        double angle = roll * -8.0;
        if (e->type == ENEMY_INTERCEPTOR)
            angle = SDL_atan2(e->vy, e->vx) * 180.0 / PI_F - 90.0;
        else if (e->type == ENEMY_OBSTACLE)
            angle = e->dir ? 180.0 : 0.0;
        else if (e->type == ENEMY_TURRET) {
            /* The turret turns its barrels toward the nearest ship. */
            const Player *p = game_nearest_player((Game *)g, e->x, e->y);
            if (p)
                angle = SDL_atan2(p->y - e->y, p->x - e->x) * 180.0 / PI_F - 90.0;
        }
        if (is_ground_type(e->type)) {
            /* Soft shadow on the ground for depth. */
            SDL_Texture *glow = app->assets.glow;
            SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_BLEND);
            SDL_SetTextureColorMod(glow, 0, 0, 0);
            SDL_SetTextureAlphaMod(glow, 110);
            SDL_Rect sh = {(int)(e->x + ox - w * 0.55f + 10), (int)(e->y + oy - h * 0.5f + 14), (int)(w * 1.1f),
                           (int)(h)};
            SDL_RenderCopy(r, glow, NULL, &sh);
            SDL_SetTextureColorMod(glow, 255, 255, 255);
            SDL_SetTextureAlphaMod(glow, 255);
            SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD);
        }

        SDL_SetTextureColorMod(t, tint.r, tint.g, tint.b);
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
        SDL_RenderCopyEx(r, t, NULL, &dst, angle, NULL, SDL_FLIP_NONE);
        SDL_SetTextureColorMod(t, 255, 255, 255);

        if (e->flash > 0) {
            SDL_SetTextureBlendMode(t, SDL_BLENDMODE_ADD);
            SDL_RenderCopyEx(r, t, NULL, &dst, angle, NULL, SDL_FLIP_NONE);
            SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
        }
    }
}
