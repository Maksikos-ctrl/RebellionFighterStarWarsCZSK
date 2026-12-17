#ifndef UTIL_H
#define UTIL_H

#include <stdlib.h>

#define PI_F 3.14159265f

static inline float frand(float lo, float hi)
{
    return lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
}

static inline float clampf(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

/* Frame-rate independent smoothing: moves a toward b. */
static inline float approachf(float a, float b, float rate, float dt)
{
    float k = rate * dt;
    if (k > 1.0f)
        k = 1.0f;
    return a + (b - a) * k;
}

#endif
