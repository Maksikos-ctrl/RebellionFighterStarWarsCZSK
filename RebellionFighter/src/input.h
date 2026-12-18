#ifndef INPUT_H
#define INPUT_H

#include <SDL2/SDL.h>
#include <stdbool.h>

/* Keyboard state. A gamepad is read every frame and "presses" the same keys,
 * so the rest of the game only ever asks about keys:
 *   stick / d-pad -> arrows, A / RT -> Space, X / Y / RB / LB -> Shift,
 *   B -> Backspace (back in menus), Start -> Escape (pause). */
typedef struct {
    bool down[SDL_NUM_SCANCODES];     /* held on the keyboard */
    bool pad_down[SDL_NUM_SCANCODES]; /* held through the gamepad */
    bool pressed[SDL_NUM_SCANCODES];  /* went down since the last update */
    bool quit;
} Input;

void input_handle_event(Input *in, const SDL_Event *e);
/* Reads the gamepad; call once per frame after the events. */
void input_poll_gamepad(Input *in);
void input_clear_pressed(Input *in);
void input_shutdown(void);

bool input_down(const Input *in, SDL_Scancode a, SDL_Scancode b);
bool input_pressed(const Input *in, SDL_Scancode a, SDL_Scancode b);
bool input_any_pressed(const Input *in);

bool input_has_gamepad(void);
/* Shakes the gamepad, if it can; strength 0..1. */
void input_rumble(float strength, int ms);

#endif
