#ifndef SCREENS_H
#define SCREENS_H

#include "app.h"
#include "game.h"

/* Opening crawl: story text flying away into space. */
void intro_enter(App *app);
void intro_update(App *app, float dt);
void intro_render(App *app);
void intro_free(void);

/* Perspective story crawl, also used for the ending. */
SDL_Texture *crawl_make(App *app, const char *text, int *h);
void crawl_render(SDL_Renderer *r, SDL_Texture *tex, int h, float travel);
float crawl_duration(int h);   /* seconds until the text is gone */
#define CRAWL_SPEED 0.38f      /* units of travel per second */

void menu_enter(App *app);
void menu_update(App *app, float dt);
void menu_render(App *app);

/* Pick a war: Clone Wars or Empire era. */
void era_select_enter(App *app);
void era_select_update(App *app, float dt);
void era_select_render(App *app);

/* Pick one of the era's three pilots. */
void pilot_select_enter(App *app);
void pilot_select_update(App *app, float dt);
void pilot_select_render(App *app);

void pause_update(App *app, float dt);
void pause_render(App *app, Game *g);

void gameover_enter(App *app, const Game *g);
void gameover_update(App *app, Game *g, float dt);
void gameover_render(App *app, Game *g);

/* Survival leaderboard from the main menu. */
void records_screen_enter(App *app);
void records_screen_update(App *app, float dt);
void records_screen_render(App *app);

/* shop.c: the hangar between planets. */
void shop_enter(App *app, Game *g);
void shop_update(App *app, Game *g, float dt);
void shop_render(App *app, Game *g);

/* victory.c: the ending after the last boss of a war. */
void victory_enter(App *app, const Game *g);
void victory_update(App *app, float dt);
void victory_render(App *app);
void victory_free(void);

#endif
