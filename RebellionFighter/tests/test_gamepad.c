#include <stdio.h>
#include <SDL2/SDL.h>
#include "input.h"

/* Checks the gamepad -> key mapping with an SDL virtual controller (SDL 2.24+).
 * Run with: make test */

#if SDL_VERSION_ATLEAST(2, 24, 0)
static Input in;
static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

static void pump(void)
{
    SDL_Event e;
    SDL_GameControllerUpdate();
    while (SDL_PollEvent(&e)) input_handle_event(&in, &e);
    input_poll_gamepad(&in);
}

#endif

int main(void)
{
#if !SDL_VERSION_ATLEAST(2, 24, 0)
    printf("SDL older than 2.24: no virtual gamepads, skipping\n");
    return 0;
#else
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (SDL_Init(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0) { printf("init: %s\n", SDL_GetError()); return 1; }
    SDL_VirtualJoystickDesc d;
    SDL_zero(d);
    d.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
    d.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
    d.naxes = SDL_CONTROLLER_AXIS_MAX;
    d.nbuttons = SDL_CONTROLLER_BUTTON_MAX;
    d.name = "Virtual Pad";
    int idx = SDL_JoystickAttachVirtualEx(&d);
    if (idx < 0) { printf("attach: %s\n", SDL_GetError()); return 1; }
    SDL_Joystick *j = SDL_JoystickOpen(idx);
    pump();
    CHECK(input_has_gamepad());

    SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_A, 1);
    pump();
    CHECK(input_down(&in, SDL_SCANCODE_SPACE, SDL_SCANCODE_UNKNOWN));
    CHECK(input_pressed(&in, SDL_SCANCODE_SPACE, SDL_SCANCODE_UNKNOWN));
    CHECK(in.pads[0].connected && in.pads[0].fire);   /* per-pad state for co-op */
    input_clear_pressed(&in);
    pump();
    CHECK(!input_pressed(&in, SDL_SCANCODE_SPACE, SDL_SCANCODE_UNKNOWN));  /* held: no new press */
    SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_A, 0);
    pump();
    CHECK(!input_down(&in, SDL_SCANCODE_SPACE, SDL_SCANCODE_UNKNOWN));

    SDL_JoystickSetVirtualAxis(j, SDL_CONTROLLER_AXIS_LEFTX, -30000);
    pump();
    CHECK(input_down(&in, SDL_SCANCODE_LEFT, SDL_SCANCODE_A));
    CHECK(input_pressed(&in, SDL_SCANCODE_LEFT, SDL_SCANCODE_A));
    CHECK(in.pads[0].x < -0.5f);
    input_clear_pressed(&in);
    SDL_JoystickSetVirtualAxis(j, SDL_CONTROLLER_AXIS_LEFTX, -13000);   /* inside hysteresis: stays */
    pump();
    CHECK(input_down(&in, SDL_SCANCODE_LEFT, SDL_SCANCODE_UNKNOWN));
    SDL_JoystickSetVirtualAxis(j, SDL_CONTROLLER_AXIS_LEFTX, 0);
    pump();
    CHECK(!input_down(&in, SDL_SCANCODE_LEFT, SDL_SCANCODE_UNKNOWN));

    SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, 1);
    SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_B, 1);
    SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_START, 1);
    SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_DPAD_DOWN, 1);
    pump();
    CHECK(input_pressed(&in, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT));
    CHECK(in.pads[0].ability_pressed && in.pads[0].y > 0.5f);
    CHECK(input_pressed(&in, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_BACKSPACE));
    CHECK(input_pressed(&in, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_P));
    CHECK(input_pressed(&in, SDL_SCANCODE_DOWN, SDL_SCANCODE_S));

    SDL_JoystickSetVirtualAxis(j, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 32767);
    pump();
    CHECK(input_down(&in, SDL_SCANCODE_SPACE, SDL_SCANCODE_J));
    input_rumble(0.5f, 100);   /* must not crash without rumble support */

    SDL_JoystickClose(j);
    SDL_JoystickDetachVirtual(idx);
    pump();
    CHECK(!input_has_gamepad());
    CHECK(!input_down(&in, SDL_SCANCODE_SPACE, SDL_SCANCODE_UNKNOWN));
    printf(fails ? "%d FAILED\n" : "all gamepad checks passed\n", fails);
    input_shutdown();
    SDL_Quit();
    return fails != 0;
#endif
}
