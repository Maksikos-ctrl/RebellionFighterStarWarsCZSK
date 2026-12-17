#ifndef ASSETS_H
#define ASSETS_H

#include <stdbool.h>
#include "app.h"

bool assets_load(App *app);
/* Full path of a file in the assets folder (valid until the next call). */
const char *asset_path(const char *name);
void assets_free(Assets *a);

#endif
