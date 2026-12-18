/*
 * Rebellion Fighter: a 2D space shooter written in C with SDL2.
 *
 * Main loop: events -> fixed-step updates -> render.
 * Each screen (intro, menu, play, pause, game over) is a state with its own
 * update and render functions, see screens.c and game.c.
 */
#include <stdio.h>
#include <time.h>
#include <SDL2/SDL_image.h>

#include "app.h"
#include "assets.h"
#include "audio.h"
#include "era.h"
#include "game.h"
#include "particles.h"
#include "screens.h"
#include "starfield.h"
#include "text.h"

static Game game;
/* The save format lists every upgrade: fails to compile if the counts differ. */
typedef char upgrade_count_matches_save[(UPG_COUNT == SAVE_UPGRADES) ? 1 : -1];

/* ------------------------------------------------------------ high score */

static void highscore_path(char *out, size_t n)
{
    char *pref = SDL_GetPrefPath("RebellionFighter", "RebellionFighter");
    snprintf(out, n, "%shighscore.txt", pref ? pref : "");
    SDL_free(pref);
}

static int highscore_load(void)
{
    char path[1024];
    highscore_path(path, sizeof path);
    FILE *f = fopen(path, "r");
    int v = 0;
    if (f) {
        if (fscanf(f, "%d", &v) != 1)
            v = 0;
        fclose(f);
    }
    return v;
}

static void highscore_save(int v)
{
    char path[1024];
    highscore_path(path, sizeof path);
    FILE *f = fopen(path, "w");
    if (f) {
        fprintf(f, "%d\n", v);
        fclose(f);
    }
}

/* ----------------------------------------------------------------- states */

void app_set_state(App *app, GameState next)
{
    GameState prev = app->state;
    app->state = next;
    switch (next) {
    case STATE_INTRO:
        intro_enter(app);
        audio_music(MUSIC_TITLE);
        break;
    case STATE_MENU:
        menu_enter(app);
        audio_music(MUSIC_TITLE);
        break;
    case STATE_ERA_SELECT:
        era_select_enter(app);
        break;
    case STATE_PILOT_SELECT:
        pilot_select_enter(app);
        break;
    case STATE_PLAY:
        if (prev != STATE_PAUSE && prev != STATE_SHOP) {
            starfield_init();
            int start_wave = app->resume ? app->save.wave : 1;
            const Era *era = &ERAS[app->era];
            const Pilot *pilots[MAX_PLAYERS] = {&era->pilots[app->pilot], &era->pilots[app->pilot2]};
            game_reset(app, &game, era, pilots, app->players, start_wave);
            if (app->resume) {
                game.score = app->save.score;
                game.kills = app->save.kills;
                game.credits = app->save.credits;
                for (int i = 0; i < UPG_COUNT; i++)
                    game.upg[i] = app->save.upg[i];
                game_apply_upgrades(&game);
                for (int i = 0; i < game.player_count; i++) {
                    game.players[i].lives = game.players[i].max_hp;
                    game.players[i].shield_hits = game.upg[UPG_SHIELD];
                }
            }
            app->resume = false;
            game.survival = app->survival;
        }
        break;
    case STATE_VICTORY:
        victory_enter(app, &game);
        app->save.won |= 1u << app->era;
        app->save.has_checkpoint = false;   /* the war is over: next time starts fresh */
        save_write(&app->save);
        if (game.score > app->high_score)
            app->high_score = game.score;
        highscore_save(app->high_score);
        break;
    case STATE_SHOP:
        shop_enter(app, &game);
        break;
    case STATE_RECORDS:
        records_screen_enter(app);
        break;
    case STATE_GAMEOVER:
        audio_music(MUSIC_NONE);
        gameover_enter(app, &game);
        highscore_save(app->high_score);
        break;
    default:
        break;
    }
}

static void update(App *app, float dt)
{
    Input *in = &app->input;
    if (input_pressed(in, SDL_SCANCODE_F1, SDL_SCANCODE_UNKNOWN))
        app->show_fps = !app->show_fps;
    if (input_pressed(in, SDL_SCANCODE_M, SDL_SCANCODE_UNKNOWN))
        audio_toggle_mute();
    if (input_pressed(in, SDL_SCANCODE_F11, SDL_SCANCODE_UNKNOWN)) {
        bool fs = SDL_GetWindowFlags(app->window) & SDL_WINDOW_FULLSCREEN_DESKTOP;
        SDL_SetWindowFullscreen(app->window, fs ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
    }

    switch (app->state) {
    case STATE_INTRO:
        intro_update(app, dt);
        break;
    case STATE_MENU:
        menu_update(app, dt);
        break;
    case STATE_ERA_SELECT:
        era_select_update(app, dt);
        break;
    case STATE_PILOT_SELECT:
        pilot_select_update(app, dt);
        break;
    case STATE_PLAY:
        if (input_pressed(in, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_P)) {
            app_set_state(app, STATE_PAUSE);
            break;
        }
        game_update(app, &game, dt);
        if (game.checkpoint && game.survival) {
            game.checkpoint = false;   /* survival runs aren't saved */
        } else if (game.checkpoint) {
            /* Autosave at the start of every planet. */
            game.checkpoint = false;
            app->save.has_checkpoint = true;
            app->save.era = app->era;
            app->save.pilot = app->pilot;
            app->save.players = app->players;
            app->save.pilot2 = app->pilot2;
            app->save.wave = game.wave;
            app->save.score = game.score;
            app->save.kills = game.kills;
            app->save.credits = game.credits;
            for (int i = 0; i < UPG_COUNT; i++)
                app->save.upg[i] = game.upg[i];
            save_write(&app->save);
            game.saved_toast = 2.5f;
        }
        if (game_finished(&game))
            app_set_state(app, STATE_GAMEOVER);
        else if (game.victory && game.victory_time > 3.0f)
            app_set_state(app, STATE_VICTORY);
        else if (game.want_shop)
            app_set_state(app, STATE_SHOP);
        break;
    case STATE_PAUSE:
        pause_update(app, dt);
        break;
    case STATE_GAMEOVER:
        gameover_update(app, &game, dt);
        break;
    case STATE_VICTORY:
        victory_update(app, dt);
        break;
    case STATE_SHOP:
        shop_update(app, &game, dt);
        break;
    case STATE_RECORDS:
        records_screen_update(app, dt);
        break;
    default:
        break;
    }
}

static void render(App *app)
{
    SDL_Renderer *r = app->renderer;
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);

    switch (app->state) {
    case STATE_INTRO:    intro_render(app); break;
    case STATE_MENU:     menu_render(app); break;
    case STATE_ERA_SELECT: era_select_render(app); break;
    case STATE_PILOT_SELECT: pilot_select_render(app); break;
    case STATE_PLAY:     game_render(app, &game); break;
    case STATE_PAUSE:    pause_render(app, &game); break;
    case STATE_GAMEOVER: gameover_render(app, &game); break;
    case STATE_VICTORY:  victory_render(app); break;
    case STATE_SHOP:     shop_render(app, &game); break;
    case STATE_RECORDS:  records_screen_render(app); break;
    default: break;
    }

    if (app->show_fps) {
        char buf[32];
        snprintf(buf, sizeof buf, "FPS: %d", app->fps);
        text_draw(r, app->assets.font_small, buf, 10, SCREEN_H - 28, (SDL_Color){0, 255, 0, 255},
                  ALIGN_LEFT);
    }
    SDL_RenderPresent(r);
}

/* ------------------------------------------------------------------- main */

static bool init(App *app)
{
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return false;
    }
    /* Gamepads are optional: keep going if the subsystem is missing. */
    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0)
        fprintf(stderr, "No gamepad support: %s\n", SDL_GetError());
    if (!(IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG) & IMG_INIT_PNG)) {
        fprintf(stderr, "IMG_Init: %s\n", IMG_GetError());
        return false;
    }
    if (TTF_Init() != 0) {
        fprintf(stderr, "TTF_Init: %s\n", TTF_GetError());
        return false;
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
    app->window = SDL_CreateWindow("Star Wars: Rebellion Fighter", SDL_WINDOWPOS_CENTERED,
                                   SDL_WINDOWPOS_CENTERED, SCREEN_W, SCREEN_H, SDL_WINDOW_RESIZABLE);
    if (!app->window) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        return false;
    }
    app->renderer = SDL_CreateRenderer(app->window, -1,
                                       SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!app->renderer) /* e.g. no GPU: fall back to the software renderer */
        app->renderer = SDL_CreateRenderer(app->window, -1, SDL_RENDERER_SOFTWARE);
    if (!app->renderer) {
        fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError());
        return false;
    }
    /* Draw at 1280x720 and let SDL scale to any window size. */
    SDL_RenderSetLogicalSize(app->renderer, SCREEN_W, SCREEN_H);
    SDL_ShowCursor(SDL_DISABLE);
    SDL_SetRenderDrawBlendMode(app->renderer, SDL_BLENDMODE_BLEND);

    if (!assets_load(app)) {
        fprintf(stderr, "Could not load assets. Is the assets folder next to the executable?\n");
        return false;
    }
    audio_init(); /* the game still runs without sound */
    return true;
}

static void shutdown_app(App *app)
{
    audio_quit();
    input_shutdown();
    intro_free();
    victory_free();
    assets_free(&app->assets);
    if (app->renderer) SDL_DestroyRenderer(app->renderer);
    if (app->window) SDL_DestroyWindow(app->window);
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
}

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;
    static App app;
    srand((unsigned)time(NULL));

    if (!init(&app)) {
        shutdown_app(&app);
        return 1;
    }

    app.high_score = highscore_load();
    save_load(&app.save);
    records_load(&app.records);
    app.players = 1;
    if (app.save.era >= ERA_COUNT || app.save.pilot >= PILOTS_PER_ERA || app.save.pilot2 >= PILOTS_PER_ERA)
        app.save.has_checkpoint = false;
    if (app.save.has_checkpoint) {
        app.era = app.save.era;
        app.pilot = app.save.pilot;
        app.pilot2 = app.save.pilot2;
        app.players = app.save.players;
    }
    starfield_init();
    app_set_state(&app, STATE_INTRO);

    /* Optional: quit automatically after N seconds (used for automated smoke tests). */
    const char *auto_quit = SDL_getenv("RF_AUTOQUIT");
    float quit_after = auto_quit ? (float)SDL_atof(auto_quit) : 0;

    Uint64 freq = SDL_GetPerformanceFrequency();
    Uint64 prev = SDL_GetPerformanceCounter();
    float acc = 0, fps_timer = 0;
    int frames = 0;

    while (app.state != STATE_QUIT) {
        SDL_Event e;
        while (SDL_PollEvent(&e))
            input_handle_event(&app.input, &e);
        input_poll_gamepad(&app.input);
        if (app.input.quit)
            break;

        Uint64 now = SDL_GetPerformanceCounter();
        float frame_dt = (float)(now - prev) / (float)freq;
        prev = now;
        if (frame_dt > 0.25f)
            frame_dt = 0.25f; /* avoid a huge jump after a stall */

        acc += frame_dt;
        bool first = true;
        while (acc >= FIXED_DT && app.state != STATE_QUIT) {
            update(&app, FIXED_DT);
            if (first) {
                input_clear_pressed(&app.input); /* key presses count once */
                first = false;
            }
            acc -= FIXED_DT;
            app.time += FIXED_DT;
        }

        audio_update();
        render(&app);

        frames++;
        fps_timer += frame_dt;
        if (fps_timer >= 0.5f) {
            app.fps = (int)(frames / fps_timer + 0.5f);
            frames = 0;
            fps_timer = 0;
        }
        if (quit_after > 0 && app.time > quit_after)
            break;
    }

    if (app.state == STATE_PLAY || app.state == STATE_PAUSE || app.state == STATE_GAMEOVER) {
        if (game.score > app.high_score)
            app.high_score = game.score;
    }
    highscore_save(app.high_score);
    shutdown_app(&app);
    return 0;
}
