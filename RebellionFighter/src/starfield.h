#ifndef STARFIELD_H
#define STARFIELD_H

#include "app.h"

void starfield_init(void);
/* Background for a location: a nebula image and a slowly drifting planet.
 * Pass NULL for the default menu background. */
void starfield_set_location(SDL_Texture *nebula, SDL_Texture *planet, float planet_x, float planet_scale);
/* speed_mul: 1 = normal flight, higher values stretch stars into hyperspace streaks. */
void starfield_update(float dt, float speed_mul);
void starfield_render(App *app, float ox, float oy);

#endif
