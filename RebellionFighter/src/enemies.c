#include "game.h"
#include "util.h"

#define ENEMY_W 110
#define ENEMY_H 68

int enemy_score(EnemyType type)
{
    switch (type) {
    case ENEMY_DIVER:  return 100;
    case ENEMY_WEAVER: return 150;
    case ENEMY_GUNNER: return 300;
    }
    return 0;
}

void enemy_spawn(Game *g)
{
    Enemy *e = NULL;
    for (int i = 0; i < MAX_ENEMIES; i++)
        if (!g->enemies[i].active) { e = &g->enemies[i]; break; }
    if (!e)
        return;

    /* Harder enemy types appear as the waves go on. */
    int roll = rand() % 100;
    EnemyType type = ENEMY_DIVER;
    if (g->wave >= 2 && roll < 35) type = ENEMY_WEAVER;
    if (g->wave >= 3 && roll >= 80) type = ENEMY_GUNNER;

    float speed = 1.0f + 0.08f * (g->wave - 1);
    *e = (Enemy){0};
    e->type = type;
    e->active = true;
    e->x = e->base_x = frand(ENEMY_W, SCREEN_W - ENEMY_W);
    e->y = -ENEMY_H;
    e->fire_timer = frand(0.8f, 2.0f);

    switch (type) {
    case ENEMY_DIVER:
        e->vy = frand(180, 260) * speed;
        e->hp = 1;
        break;
    case ENEMY_WEAVER:
        e->base_x = frand(220, SCREEN_W - 220);
        e->vy = 120 * speed;
        e->hp = 2;
        break;
    case ENEMY_GUNNER:
        e->vy = 200;
        e->hold_y = frand(90, 230);
        e->vx = frand(0, 1) < 0.5f ? -90 : 90;
        e->hp = 4;
        break;
    }
}

static void shoot_at_player(Game *g, Enemy *e, float speed)
{
    float dx = g->player.x - e->x, dy = g->player.y - e->y;
    float len = SDL_sqrtf(dx * dx + dy * dy);
    if (len < 1) len = 1;
    bullet_fire(g, e->x, e->y + ENEMY_H / 2.0f, dx / len * speed, dy / len * speed, false);
}

void enemies_update(Game *g, float dt)
{
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *e = &g->enemies[i];
        if (!e->active)
            continue;
        e->t += dt;
        if (e->flash > 0) e->flash -= dt;
        e->fire_timer -= dt;

        switch (e->type) {
        case ENEMY_DIVER:
            /* Gently steer toward the player. */
            if (g->player.alive)
                e->vx = approachf(e->vx, (g->player.x - e->x) * 0.6f, 1.5f, dt);
            e->x += e->vx * dt;
            e->y += e->vy * dt;
            break;
        case ENEMY_WEAVER:
            e->y += e->vy * dt;
            e->x = e->base_x + SDL_sinf(e->t * 2.2f) * 170.0f;
            if (e->fire_timer <= 0 && g->player.alive) {
                bullet_fire(g, e->x, e->y + ENEMY_H / 2.0f, 0, 420, false);
                e->fire_timer = frand(1.6f, 2.8f);
            }
            break;
        case ENEMY_GUNNER:
            if (e->t < 7.0f) {
                e->y = approachf(e->y, e->hold_y, 2.0f, dt);
                e->x += e->vx * dt;
                if (e->x < ENEMY_W || e->x > SCREEN_W - ENEMY_W)
                    e->vx = -e->vx;
                if (e->fire_timer <= 0 && g->player.alive) {
                    shoot_at_player(g, e, 430);
                    e->fire_timer = frand(1.0f, 1.8f);
                }
            } else {
                e->y += 260 * dt; /* leaves the screen */
            }
            break;
        }

        if (e->y > SCREEN_H + ENEMY_H)
            e->active = false;
    }
}

void enemies_render(App *app, const Game *g, float ox, float oy)
{
    SDL_Renderer *r = app->renderer;
    SDL_Texture *t = app->assets.enemy;

    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *e = &g->enemies[i];
        if (!e->active)
            continue;

        /* Gunners are bigger; weavers roll with their sideways motion. */
        float scale = e->type == ENEMY_GUNNER ? 1.25f : 1.0f;
        float roll = 0;
        if (e->type == ENEMY_WEAVER)
            roll = SDL_cosf(e->t * 2.2f);
        else if (e->type == ENEMY_DIVER)
            roll = clampf(e->vx / 200.0f, -1, 1);
        float w = ENEMY_W * scale * (1.0f - 0.35f * SDL_fabsf(roll));
        float h = ENEMY_H * scale;
        SDL_Rect dst = {(int)(e->x + ox - w / 2), (int)(e->y + oy - h / 2), (int)w, (int)h};

        if (e->type == ENEMY_GUNNER)
            SDL_SetTextureColorMod(t, 255, 190, 190);
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
        SDL_RenderCopyEx(r, t, NULL, &dst, roll * -8.0, NULL, SDL_FLIP_NONE);
        SDL_SetTextureColorMod(t, 255, 255, 255);

        /* Hit flash: draw the sprite again, added on top, so it lights up white. */
        if (e->flash > 0) {
            SDL_SetTextureBlendMode(t, SDL_BLENDMODE_ADD);
            SDL_RenderCopyEx(r, t, NULL, &dst, roll * -8.0, NULL, SDL_FLIP_NONE);
            SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
        }
    }
}
