#ifndef ASSETS_H
#define ASSETS_H

#include <stdbool.h>
#include "app.h"

bool assets_load(App *app);
void assets_free(Assets *a);

#endif
