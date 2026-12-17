#ifndef STARFIELD_H
#define STARFIELD_H

#include "app.h"

void starfield_init(void);
/* speed_mul: 1 = normal flight, higher values stretch stars into hyperspace streaks. */
void starfield_update(float dt, float speed_mul);
void starfield_render(App *app, float ox, float oy);

#endif
