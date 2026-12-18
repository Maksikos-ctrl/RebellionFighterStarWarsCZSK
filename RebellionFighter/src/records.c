#include <stdio.h>
#include <string.h>
#include "records.h"
#include "app.h"
#include "era.h"
#include "text.h"

static void records_path(char *out, size_t n)
{
    char *pref = SDL_GetPrefPath("RebellionFighter", "RebellionFighter");
    snprintf(out, n, "%srecords.txt", pref ? pref : "");
    SDL_free(pref);
}

static void clean_name(char *name)
{
    for (int i = 0; i < 3; i++)
        if (name[i] < 'A' || name[i] > 'Z')
            name[i] = 'A';
    name[3] = 0;
}

void records_load(Records *r)
{
    memset(r, 0, sizeof *r);
    strcpy(r->last_name, "AAA");
    char path[1024];
    records_path(path, sizeof path);
    FILE *f = fopen(path, "r");
    if (!f)
        return;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        Record rec = {0};
        char name[8] = {0};
        if (sscanf(line, "last %3s", name) == 1) {
            memcpy(r->last_name, name, 3);
            clean_name(r->last_name);
        } else if (r->count < RECORDS_MAX &&
                   sscanf(line, "run %3s %d %d %d %31[^\n]", name, &rec.score, &rec.wave, &rec.era,
                          rec.pilot) == 5) {
            memcpy(rec.name, name, 3);
            clean_name(rec.name);
            if (rec.score < 0 || rec.wave < 1 || rec.era < 0 || rec.era >= ERA_COUNT)
                continue;
            records_insert(r, &rec);
        }
    }
    fclose(f);
}

void records_save(const Records *r)
{
    char path[1024];
    records_path(path, sizeof path);
    FILE *f = fopen(path, "w");
    if (!f)
        return;
    fprintf(f, "last %s\n", r->last_name);
    for (int i = 0; i < r->count; i++) {
        const Record *e = &r->list[i];
        fprintf(f, "run %s %d %d %d %s\n", e->name, e->score, e->wave, e->era, e->pilot);
    }
    fclose(f);
}

int records_rank(const Records *r, int score)
{
    if (score <= 0)
        return -1;
    for (int i = 0; i < r->count; i++)
        if (score > r->list[i].score)
            return i;
    return r->count < RECORDS_MAX ? r->count : -1;
}

int records_insert(Records *r, const Record *rec)
{
    int place = records_rank(r, rec->score);
    if (place < 0)
        return -1;
    int last = r->count < RECORDS_MAX ? r->count : RECORDS_MAX - 1;
    memmove(&r->list[place + 1], &r->list[place], (size_t)(last - place) * sizeof(Record));
    r->list[place] = *rec;
    if (r->count < RECORDS_MAX)
        r->count++;
    return place;
}

void records_render(App *app, const Records *r, int y, int highlight, float t)
{
    SDL_Renderer *rd = app->renderer;
    const SDL_Color gold = {255, 220, 90, 255}, grey = {170, 170, 190, 255};
    const SDL_Color white = {235, 235, 245, 255};
    int cols[5] = {SCREEN_W / 2 - 380, SCREEN_W / 2 - 300, SCREEN_W / 2 - 190, SCREEN_W / 2 - 40,
                   SCREEN_W / 2 + 120};
    const char *heads[5] = {"#", "NAME", "SCORE", "WAVE", "PILOT"};
    for (int c = 0; c < 5; c++)
        text_draw(rd, app->assets.font_small, heads[c], cols[c], y, grey, ALIGN_LEFT);
    y += 32;
    if (r->count == 0) {
        text_draw(rd, app->assets.font_small, "No runs yet. Fly a survival run to set the first record!",
                  SCREEN_W / 2, y + 20, grey, ALIGN_CENTER);
        return;
    }
    for (int i = 0; i < r->count; i++) {
        const Record *e = &r->list[i];
        bool hi = i == highlight;
        if (hi && ((int)(t * 4) & 1))
            continue;   /* blink the new entry */
        SDL_Color c = hi ? gold : i == 0 ? (SDL_Color){255, 240, 180, 255} : white;
        char buf[64];
        snprintf(buf, sizeof buf, "%d", i + 1);
        text_draw(rd, app->assets.font_small, buf, cols[0], y, c, ALIGN_LEFT);
        text_draw(rd, app->assets.font_small, e->name, cols[1], y, c, ALIGN_LEFT);
        snprintf(buf, sizeof buf, "%07d", e->score);
        text_draw(rd, app->assets.font_small, buf, cols[2], y, c, ALIGN_LEFT);
        snprintf(buf, sizeof buf, "%d", e->wave);
        text_draw(rd, app->assets.font_small, buf, cols[3], y, c, ALIGN_LEFT);
        snprintf(buf, sizeof buf, "%s  (%s)", e->pilot, ERAS[e->era].title);
        text_draw(rd, app->assets.font_small, buf, cols[4], y, c, ALIGN_LEFT);
        y += 28;
    }
}
