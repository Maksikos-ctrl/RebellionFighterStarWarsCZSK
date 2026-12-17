#ifndef SCREENS_H
#define SCREENS_H

#include "app.h"
#include "game.h"

/* Opening crawl: story text flying away into space. */
void intro_enter(App *app);
void intro_update(App *app, float dt);
void intro_render(App *app);
void intro_free(void);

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

void gameover_enter(App *app, int score);
void gameover_update(App *app, Game *g, float dt);
void gameover_render(App *app, Game *g);

#endif
