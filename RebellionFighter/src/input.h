#ifndef INPUT_H
#define INPUT_H

#include <SDL2/SDL.h>
#include <stdbool.h>

typedef struct {
    bool down[SDL_NUM_SCANCODES];     /* held right now */
    bool pressed[SDL_NUM_SCANCODES];  /* went down since the last update */
    bool quit;
} Input;

void input_handle_event(Input *in, const SDL_Event *e);
void input_clear_pressed(Input *in);

bool input_down(const Input *in, SDL_Scancode a, SDL_Scancode b);
bool input_pressed(const Input *in, SDL_Scancode a, SDL_Scancode b);
bool input_any_pressed(const Input *in);

#endif
