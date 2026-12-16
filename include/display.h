#ifndef DISPLAY_H
#define DISPLAY_H

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"
#include "hal/gpio_types.h"
#include "driver/rmt_tx.h"
#include "driver/rmt_encoder.h"
#include "game.h"

struct rgb_color {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

struct display {
    rmt_channel_handle_t rmt_chan;
    rmt_encoder_handle_t rmt_encoder;
    uint8_t grb_buffer[FIELD_WIDTH * FIELD_HEIGHT * 3];
};

esp_err_t display_init(struct display *const disp, gpio_num_t const gpio_pin);
void display_render_game(struct display *const disp, const struct game *const game);
void display_fill_row(struct display *const disp, size_t const row, uint8_t const color_id);
void display_clear_row(struct display *const disp, size_t const row);
void display_show(struct display *const disp);

#endif 