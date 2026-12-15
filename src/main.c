#include "app.h"

#include <stdio.h>

void app_main(void) {
    struct app app;

    if (app_init(&app) != ESP_OK) {
        (void)fprintf(stderr, "Fatal error: Application failed to start\n");
        return;
    }

    while (1) {
        app_step(&app);
    }
}