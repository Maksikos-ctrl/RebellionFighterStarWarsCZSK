#ifndef SAVE_H
#define SAVE_H

#include <stdbool.h>

/* Campaign progress: a checkpoint at the start of every planet, plus the
 * wars already won. Stored as text in the user's preferences folder. */
typedef struct {
    bool has_checkpoint;
    int era, pilot;
    int wave;          /* first wave of the planet to start from */
    int score;
    int kills;
    unsigned won;      /* bit per era: campaign completed */
} SaveData;

void save_load(SaveData *s);
void save_write(const SaveData *s);

#endif
