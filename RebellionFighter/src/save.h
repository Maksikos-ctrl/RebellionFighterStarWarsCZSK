#ifndef SAVE_H
#define SAVE_H

#include <stdbool.h>

#define SAVE_UPGRADES 6   /* must match UPG_COUNT in game.h */

/* Campaign progress: a checkpoint at the start of every planet, plus the
 * wars already won. Stored as text in the user's preferences folder. */
typedef struct {
    bool has_checkpoint;
    int era, pilot;
    int wave;          /* first wave of the planet to start from */
    int score;
    int kills;
    int credits;
    int upg[SAVE_UPGRADES];   /* hangar upgrade levels */
    unsigned won;      /* bit per era: campaign completed */
} SaveData;

void save_load(SaveData *s);
void save_write(const SaveData *s);

#endif
