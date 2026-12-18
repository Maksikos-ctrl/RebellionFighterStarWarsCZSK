#include <string.h>
#include "input.h"

static SDL_GameController *pad;

static void open_first_pad(void)
{
    if (pad)
        return;
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        if (SDL_IsGameController(i)) {
            pad = SDL_GameControllerOpen(i);
            if (pad) {
                SDL_Log("Gamepad: %s", SDL_GameControllerName(pad));
                return;
            }
        }
    }
}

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
    case SDL_CONTROLLERDEVICEADDED:
        open_first_pad();
        break;
    case SDL_CONTROLLERDEVICEREMOVED:
        if (pad && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad)) == e->cdevice.which) {
            SDL_GameControllerClose(pad);
            pad = NULL;
            memset(in->pad_down, 0, sizeof in->pad_down);
            open_first_pad();   /* another one may still be plugged in */
        }
        break;
    default:
        break;
    }
}

/* Sets a virtual key from the gamepad, with a press edge when it goes down. */
static void pad_set(Input *in, SDL_Scancode sc, bool on)
{
    if (on && !in->pad_down[sc] && !in->down[sc])
        in->pressed[sc] = true;
    in->pad_down[sc] = on;
}

/* Stick direction with hysteresis so it doesn't flicker around the threshold. */
static bool stick_dir(bool was, float v)
{
    return was ? v > 0.35f : v > 0.5f;
}

void input_poll_gamepad(Input *in)
{
    if (!pad)
        return;
    float lx = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
    float ly = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
    float rt = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) / 32767.0f;
#define BTN(b) SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_##b)

    pad_set(in, SDL_SCANCODE_LEFT, BTN(DPAD_LEFT) || stick_dir(in->pad_down[SDL_SCANCODE_LEFT], -lx));
    pad_set(in, SDL_SCANCODE_RIGHT, BTN(DPAD_RIGHT) || stick_dir(in->pad_down[SDL_SCANCODE_RIGHT], lx));
    pad_set(in, SDL_SCANCODE_UP, BTN(DPAD_UP) || stick_dir(in->pad_down[SDL_SCANCODE_UP], -ly));
    pad_set(in, SDL_SCANCODE_DOWN, BTN(DPAD_DOWN) || stick_dir(in->pad_down[SDL_SCANCODE_DOWN], ly));
    pad_set(in, SDL_SCANCODE_SPACE, BTN(A) || rt > 0.4f);
    pad_set(in, SDL_SCANCODE_LSHIFT, BTN(X) || BTN(Y) || BTN(RIGHTSHOULDER) || BTN(LEFTSHOULDER));
    pad_set(in, SDL_SCANCODE_BACKSPACE, BTN(B));
    pad_set(in, SDL_SCANCODE_ESCAPE, BTN(START));
#undef BTN
}

void input_clear_pressed(Input *in)
{
    memset(in->pressed, 0, sizeof in->pressed);
}

void input_shutdown(void)
{
    if (pad)
        SDL_GameControllerClose(pad);
    pad = NULL;
}

bool input_down(const Input *in, SDL_Scancode a, SDL_Scancode b)
{
    return in->down[a] || in->pad_down[a] ||
           (b != SDL_SCANCODE_UNKNOWN && (in->down[b] || in->pad_down[b]));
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

bool input_has_gamepad(void)
{
    return pad != NULL;
}

void input_rumble(float strength, int ms)
{
#if SDL_VERSION_ATLEAST(2, 0, 9)
    if (pad) {
        Uint16 s = (Uint16)(strength < 0 ? 0 : strength > 1 ? 65535 : strength * 65535);
        SDL_GameControllerRumble(pad, s, s, (Uint32)ms);
    }
#else
    (void)strength;
    (void)ms;
#endif
}
