#ifndef APP_H
#define APP_H

#include <stdint.h>

#include "esp_err.h"

#include "audio.h"
#include "controls.h"
#include "display.h"
#include "game.h"

struct app {
    struct game game;
    struct display disp;
    struct audio audio;
    struct controls ctrl;
    uint32_t last_gravity_ms;
    uint32_t last_render_ms;
};

esp_err_t app_init(struct app *const app);
void app_step(struct app *const app);

#endif 