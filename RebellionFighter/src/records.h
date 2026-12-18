#ifndef RECORDS_H
#define RECORDS_H

#include <stdbool.h>
#include <SDL2/SDL.h>

/* Survival mode leaderboard: the ten best runs, kept in records.txt. */
#define RECORDS_MAX 10

typedef struct {
    char name[4];       /* three arcade initials */
    int score;
    int wave;
    int era;
    char pilot[32];
} Record;

typedef struct {
    Record list[RECORDS_MAX];
    int count;
    char last_name[4];  /* initials used last time, offered again */
} Records;

void records_load(Records *r);
void records_save(const Records *r);
/* Place the score would take (0 = best), or -1 if it doesn't make the table. */
int records_rank(const Records *r, int score);
/* Inserts a run; returns its place or -1. */
int records_insert(Records *r, const Record *rec);

struct App;
/* Draws the table; highlight is a place to make blink, or -1. */
void records_render(struct App *app, const Records *r, int y, int highlight, float t);

#endif
