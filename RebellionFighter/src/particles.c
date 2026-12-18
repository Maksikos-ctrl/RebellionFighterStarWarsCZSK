#include "particles.h"
#include "util.h"

#define MAX_PARTICLES 3000

typedef struct {
    float x, y, vx, vy;
    float life, max_life;
    float size0, size1;   /* size at birth and at death */
    float drag;
    Uint8 r, g, b;
    bool additive;        /* glowing (fire, sparks) vs. normal (smoke) */
    bool active;
} Particle;

static Particle parts[MAX_PARTICLES];
static int next_slot;

static Particle *spawn(void)
{
    /* Ring buffer: when full, the oldest particle is reused. */
    Particle *p = &parts[next_slot];
    next_slot = (next_slot + 1) % MAX_PARTICLES;
    *p = (Particle){0};
    p->active = true;
    return p;
}

void particles_clear(void)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
        parts[i].active = false;
}

void particles_update(float dt)
{
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &parts[i];
        if (!p->active)
            continue;
        p->life -= dt;
        if (p->life <= 0) {
            p->active = false;
            continue;
        }
        float k = 1.0f - p->drag * dt;
        if (k < 0)
            k = 0;
        p->vx *= k;
        p->vy *= k;
        p->x += p->vx * dt;
        p->y += p->vy * dt;
    }
}

static void draw(App *app, const Particle *p, float ox, float oy)
{
    float t = 1.0f - p->life / p->max_life; /* 0 at birth, 1 at death */
    float size = p->size0 + (p->size1 - p->size0) * t;
    float alpha = 1.0f - t;
    SDL_Texture *g = app->assets.glow;
    SDL_SetTextureColorMod(g, p->r, p->g, p->b);
    SDL_SetTextureAlphaMod(g, (Uint8)(alpha * 255));
    SDL_Rect dst = {(int)(p->x + ox - size / 2), (int)(p->y + oy - size / 2), (int)size, (int)size};
    SDL_RenderCopy(app->renderer, g, NULL, &dst);
}

void particles_render(App *app, float ox, float oy)
{
    SDL_Texture *g = app->assets.glow;

    /* Smoke first, with normal blending, then the glowing parts on top. */
    SDL_SetTextureBlendMode(g, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < MAX_PARTICLES; i++)
        if (parts[i].active && !parts[i].additive)
            draw(app, &parts[i], ox, oy);

    SDL_SetTextureBlendMode(g, SDL_BLENDMODE_ADD);
    for (int i = 0; i < MAX_PARTICLES; i++)
        if (parts[i].active && parts[i].additive)
            draw(app, &parts[i], ox, oy);

    SDL_SetTextureColorMod(g, 255, 255, 255);
    SDL_SetTextureAlphaMod(g, 255);
}

void particles_explosion(float x, float y, float scale)
{
    /* Bright white flash in the centre. */
    Particle *f = spawn();
    f->x = x; f->y = y;
    f->life = f->max_life = 0.25f;
    f->size0 = 60 * scale; f->size1 = 220 * scale;
    f->r = 255; f->g = 240; f->b = 210;
    f->additive = true;

    /* Fireballs. */
    for (int i = 0; i < 40; i++) {
        Particle *p = spawn();
        float a = frand(0, 2 * PI_F), s = frand(40, 260) * scale;
        p->x = x + frand(-8, 8); p->y = y + frand(-8, 8);
        p->vx = SDL_cosf(a) * s; p->vy = SDL_sinf(a) * s;
        p->life = p->max_life = frand(0.35f, 0.9f);
        p->size0 = frand(24, 48) * scale; p->size1 = 6;
        p->drag = 3.0f;
        p->r = 255; p->g = (Uint8)frand(120, 200); p->b = 40;
        p->additive = true;
    }
    /* Sparks fly further. */
    for (int i = 0; i < 30; i++) {
        Particle *p = spawn();
        float a = frand(0, 2 * PI_F), s = frand(250, 600) * scale;
        p->x = x; p->y = y;
        p->vx = SDL_cosf(a) * s; p->vy = SDL_sinf(a) * s;
        p->life = p->max_life = frand(0.3f, 0.7f);
        p->size0 = 8; p->size1 = 2;
        p->drag = 2.0f;
        p->r = 255; p->g = 230; p->b = 150;
        p->additive = true;
    }
    /* Lingering smoke. */
    for (int i = 0; i < 18; i++) {
        Particle *p = spawn();
        float a = frand(0, 2 * PI_F), s = frand(20, 90) * scale;
        p->x = x; p->y = y;
        p->vx = SDL_cosf(a) * s; p->vy = SDL_sinf(a) * s + 30;
        p->life = p->max_life = frand(0.8f, 1.6f);
        p->size0 = 30 * scale; p->size1 = 90 * scale;
        p->drag = 1.5f;
        p->r = p->g = p->b = (Uint8)frand(40, 70);
        p->additive = false;
    }
}

void particles_sparks(float x, float y, Uint8 r, Uint8 g, Uint8 b)
{
    for (int i = 0; i < 12; i++) {
        Particle *p = spawn();
        float a = frand(0, 2 * PI_F), s = frand(80, 320);
        p->x = x; p->y = y;
        p->vx = SDL_cosf(a) * s; p->vy = SDL_sinf(a) * s;
        p->life = p->max_life = frand(0.15f, 0.4f);
        p->size0 = 12; p->size1 = 2;
        p->drag = 4.0f;
        p->r = r; p->g = g; p->b = b;
        p->additive = true;
    }
}

void particles_firework(float x, float y, SDL_Color c)
{
    for (int i = 0; i < 48; i++) {
        Particle *p = spawn();
        float a = frand(0, 2 * PI_F), s = frand(60, 300);
        p->x = x; p->y = y;
        p->vx = SDL_cosf(a) * s; p->vy = SDL_sinf(a) * s;
        p->life = p->max_life = frand(0.7f, 1.4f);
        p->size0 = frand(10, 16); p->size1 = 2;
        p->drag = 1.6f;
        p->r = c.r; p->g = c.g; p->b = c.b;
        p->additive = true;
    }
}

void particles_engine(float x, float y, float vx, float vy, SDL_Color c)
{
    Particle *p = spawn();
    p->x = x + frand(-3, 3); p->y = y;
    p->vx = vx + frand(-20, 20); p->vy = vy + frand(160, 260);
    p->life = p->max_life = frand(0.12f, 0.25f);
    p->size0 = frand(18, 26); p->size1 = 4;
    p->drag = 1.0f;
    p->r = c.r; p->g = (Uint8)clampf(c.g + frand(-25, 25), 0, 255); p->b = c.b;
    p->additive = true;
}
