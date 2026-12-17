#include <string.h>
#include "input.h"

void input_handle_event(Input *in, const SDL_Event *e)
{
    switch (e->type) {
    case SDL_QUIT:
        in->quit = true;
        break;
    case SDL_KEYDOWN:
        if (!e->key.repeat)
            in->pressed[e->key.keysym.scancode] = true;
        in->down[e->key.keysym.scancode] = true;
        break;
    case SDL_KEYUP:
        in->down[e->key.keysym.scancode] = false;
        break;
    default:
        break;
    }
}

void input_clear_pressed(Input *in)
{
    memset(in->pressed, 0, sizeof in->pressed);
}

bool input_down(const Input *in, SDL_Scancode a, SDL_Scancode b)
{
    return in->down[a] || (b != SDL_SCANCODE_UNKNOWN && in->down[b]);
}

bool input_pressed(const Input *in, SDL_Scancode a, SDL_Scancode b)
{
    return in->pressed[a] || (b != SDL_SCANCODE_UNKNOWN && in->pressed[b]);
}

bool input_any_pressed(const Input *in)
{
    for (int i = 1; i < SDL_NUM_SCANCODES; i++)
        if (in->pressed[i])
            return true;
    return false;
}
