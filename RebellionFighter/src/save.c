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
        int era, pilot, wave, score, kills, credits = 0, u[SAVE_UPGRADES] = {0};
        int players = 1, pilot2 = 0;
        if (sscanf(line, "won %u", &won) == 1) {
            s->won = won;
        } else if (sscanf(line, "checkpoint %d %d %d %d %d %d %d %d %d %d %d %d %d %d", &era, &pilot,
                          &wave, &score, &kills, &credits, &u[0], &u[1], &u[2], &u[3], &u[4], &u[5],
                          &players, &pilot2) >= 5) {
            /* Older saves stop early: no credits, upgrades or co-op then. */
            /* Ignore anything out of range instead of trusting the file. */
            if (era >= 0 && era < 16 && pilot >= 0 && pilot < 16 && wave >= 1 && wave < 1000 &&
                score >= 0 && kills >= 0) {
                s->has_checkpoint = true;
                s->era = era;
                s->pilot = pilot;
                s->wave = wave;
                s->score = score;
                s->kills = kills;
                s->credits = credits > 0 ? credits : 0;
                s->players = players == 2 ? 2 : 1;
                s->pilot2 = pilot2 >= 0 && pilot2 < 16 ? pilot2 : 0;
                for (int i = 0; i < SAVE_UPGRADES; i++)
                    s->upg[i] = u[i] < 0 ? 0 : u[i] > 3 ? 3 : u[i];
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
        fprintf(f, "checkpoint %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n", s->era, s->pilot, s->wave,
                s->score, s->kills, s->credits, s->upg[0], s->upg[1], s->upg[2], s->upg[3], s->upg[4],
                s->upg[5], s->players, s->pilot2);
    fclose(f);
}
