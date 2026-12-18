#ifndef PARTICLES_H
#define PARTICLES_H

#include "app.h"

void particles_clear(void);
void particles_update(float dt);
void particles_render(App *app, float ox, float oy);

/* Big fiery explosion with sparks and smoke. */
void particles_explosion(float x, float y, float scale);
/* Small burst of sparks where a laser hits something. */
void particles_sparks(float x, float y, Uint8 r, Uint8 g, Uint8 b);
/* One puff of engine exhaust. */
/* Big slow burst of coloured sparks for the victory celebration. */
void particles_firework(float x, float y, SDL_Color color);

void particles_engine(float x, float y, float vx, float vy, SDL_Color color);

#endif
