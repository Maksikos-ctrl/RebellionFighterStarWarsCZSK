#include <string.h>
#include "input.h"

static SDL_GameController *pads[MAX_PADS];

static void open_pads(void)
{
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        if (!SDL_IsGameController(i))
            continue;
        SDL_JoystickID id = SDL_JoystickGetDeviceInstanceID(i);
        bool open = false;
        for (int k = 0; k < MAX_PADS; k++)
            if (pads[k] && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pads[k])) == id)
                open = true;
        if (open)
            continue;
        for (int k = 0; k < MAX_PADS; k++) {
            if (!pads[k]) {
                pads[k] = SDL_GameControllerOpen(i);
                if (pads[k])
                    SDL_Log("Gamepad %d: %s", k + 1, SDL_GameControllerName(pads[k]));
                break;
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
        open_pads();
        break;
    case SDL_CONTROLLERDEVICEREMOVED:
        for (int k = 0; k < MAX_PADS; k++) {
            if (pads[k] && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pads[k])) == e->cdevice.which) {
                SDL_GameControllerClose(pads[k]);
                pads[k] = NULL;
            }
        }
        /* Keep the remaining pad as pad 1. */
        if (!pads[0] && pads[1]) {
            pads[0] = pads[1];
            pads[1] = NULL;
        }
        memset(in->pad_down, 0, sizeof in->pad_down);
        memset(in->pads, 0, sizeof in->pads);
        open_pads();   /* another one may still be plugged in */
        break;
    default:
        break;
    }
}

/* Stick direction with hysteresis so it doesn't flicker around the threshold. */
static bool stick_dir(bool was, float v)
{
    return was ? v > 0.35f : v > 0.5f;
}

void input_poll_gamepad(Input *in)
{
    bool vk[SDL_NUM_SCANCODES] = {0};   /* virtual keys from all pads, for menus */
    static const SDL_Scancode USED[] = {SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_UP,
                                        SDL_SCANCODE_DOWN, SDL_SCANCODE_SPACE, SDL_SCANCODE_LSHIFT,
                                        SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_ESCAPE};

    for (int k = 0; k < MAX_PADS; k++) {
        PadState *ps = &in->pads[k];
        SDL_GameController *pad = pads[k];
        if (!pad) {
            *ps = (PadState){0};
            continue;
        }
        float lx = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
        float ly = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
        float rt = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) / 32767.0f;
#define BTN(b) SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_##b)
        bool left = BTN(DPAD_LEFT) || stick_dir(ps->x < -0.1f, -lx);
        bool right = BTN(DPAD_RIGHT) || stick_dir(ps->x > 0.1f, lx);
        bool up = BTN(DPAD_UP) || stick_dir(ps->y < -0.1f, -ly);
        bool down = BTN(DPAD_DOWN) || stick_dir(ps->y > 0.1f, ly);
        bool fire = BTN(A) || rt > 0.4f;
        bool ability = BTN(X) || BTN(Y) || BTN(RIGHTSHOULDER) || BTN(LEFTSHOULDER);

        ps->connected = true;
        ps->x = (float)right - (float)left;
        ps->y = (float)down - (float)up;
        ps->fire = fire;
        if (ability && !ps->ability)
            ps->ability_pressed = true;
        ps->ability = ability;

        vk[SDL_SCANCODE_LEFT] |= left;
        vk[SDL_SCANCODE_RIGHT] |= right;
        vk[SDL_SCANCODE_UP] |= up;
        vk[SDL_SCANCODE_DOWN] |= down;
        vk[SDL_SCANCODE_SPACE] |= fire;
        vk[SDL_SCANCODE_LSHIFT] |= ability;
        vk[SDL_SCANCODE_BACKSPACE] |= BTN(B);
        vk[SDL_SCANCODE_ESCAPE] |= BTN(START);
#undef BTN
    }

    for (size_t i = 0; i < sizeof USED / sizeof USED[0]; i++) {
        SDL_Scancode sc = USED[i];
        if (vk[sc] && !in->pad_down[sc] && !in->down[sc])
            in->pressed[sc] = true;
        in->pad_down[sc] = vk[sc];
    }
}

void input_clear_pressed(Input *in)
{
    memset(in->pressed, 0, sizeof in->pressed);
    for (int k = 0; k < MAX_PADS; k++)
        in->pads[k].ability_pressed = false;
}

void input_shutdown(void)
{
    for (int k = 0; k < MAX_PADS; k++) {
        if (pads[k])
            SDL_GameControllerClose(pads[k]);
        pads[k] = NULL;
    }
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

int input_gamepad_count(void)
{
    int n = 0;
    for (int k = 0; k < MAX_PADS; k++)
        n += pads[k] != NULL;
    return n;
}

bool input_has_gamepad(void)
{
    return input_gamepad_count() > 0;
}

void input_rumble(float strength, int ms)
{
#if SDL_VERSION_ATLEAST(2, 0, 9)
    Uint16 s = (Uint16)(strength < 0 ? 0 : strength > 1 ? 65535 : strength * 65535);
    for (int k = 0; k < MAX_PADS; k++)
        if (pads[k])
            SDL_GameControllerRumble(pads[k], s, s, (Uint32)ms);
#else
    (void)strength;
    (void)ms;
#endif
}
