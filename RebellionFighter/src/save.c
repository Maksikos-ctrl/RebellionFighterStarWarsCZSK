#include <stdio.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "save.h"

static void save_path(char *out, size_t n)
{
    char *pref = SDL_GetPrefPath("RebellionFighter", "RebellionFighter");
    snprintf(out, n, "%ssave.txt", pref ? pref : "");
    SDL_free(pref);
}

void save_load(SaveData *s)
{
    memset(s, 0, sizeof *s);
    char path[1024];
    save_path(path, sizeof path);
    FILE *f = fopen(path, "r");
    if (!f)
        return;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        unsigned won;
        int era, pilot, wave, score, kills;
        if (sscanf(line, "won %u", &won) == 1) {
            s->won = won;
        } else if (sscanf(line, "checkpoint %d %d %d %d %d", &era, &pilot, &wave, &score, &kills) == 5) {
            /* Ignore anything out of range instead of trusting the file. */
            if (era >= 0 && era < 16 && pilot >= 0 && pilot < 16 && wave >= 1 && wave < 1000 &&
                score >= 0 && kills >= 0) {
                s->has_checkpoint = true;
                s->era = era;
                s->pilot = pilot;
                s->wave = wave;
                s->score = score;
                s->kills = kills;
            }
        }
    }
    fclose(f);
}

void save_write(const SaveData *s)
{
    char path[1024];
    save_path(path, sizeof path);
    FILE *f = fopen(path, "w");
    if (!f)
        return;
    fprintf(f, "RFSAVE 1\nwon %u\n", s->won);
    if (s->has_checkpoint)
        fprintf(f, "checkpoint %d %d %d %d %d\n", s->era, s->pilot, s->wave, s->score, s->kills);
    fclose(f);
}
