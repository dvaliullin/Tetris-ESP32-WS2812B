#ifndef CONTROLS_H
#define CONTROLS_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "hal/gpio_types.h"

enum control_action {
    ACTION_NONE = 0,
    ACTION_LEFT,
    ACTION_RIGHT,
    ACTION_ROTATE,
    ACTION_HARD_DROP,
    ACTION_PAUSE,
    ACTION_RESET
};

struct controls {
    gpio_num_t pin_left;
    gpio_num_t pin_right;
    gpio_num_t pin_up;
    gpio_num_t pin_down;
    gpio_num_t pin_center;
    gpio_num_t pin_reset;
    uint32_t last_move_ms;
    uint32_t last_rot_ms;
    uint32_t last_drop_ms;
    uint32_t last_pause_ms;
    uint32_t last_reset_ms;
};

esp_err_t controls_init(struct controls *const ctrl);
enum control_action controls_poll(struct controls *const ctrl, uint32_t const now_ms);

#endif 