#include "controls.h"

#include "driver/gpio.h"

static const uint32_t DEBOUNCE_RESET_MS  = 600;
static const uint32_t DEBOUNCE_PAUSE_MS  = 300;
static const uint32_t REPEAT_MOVE_MS     = 120;
static const uint32_t DEBOUNCE_ROTATE_MS = 200;
static const uint32_t DEBOUNCE_DROP_MS   = 300;

static const gpio_num_t PIN_JOY_LEFT   = GPIO_NUM_18; // Сигнал "Влево"
static const gpio_num_t PIN_JOY_RIGHT  = GPIO_NUM_19; // Сигнал "Вправо"
static const gpio_num_t PIN_JOY_UP     = GPIO_NUM_21; // Сигнал "Вверх / Поворот"
static const gpio_num_t PIN_JOY_DOWN   = GPIO_NUM_22; // Сигнал "Вниз / Сброс"
static const gpio_num_t PIN_JOY_CENTER = GPIO_NUM_23; // Сигнал "Пауза"
static const gpio_num_t PIN_JOY_RESET  = GPIO_NUM_27; // Сигнал "Перезапуск (RST)"

esp_err_t controls_init(struct controls *const ctrl) {
    ctrl->pin_left = PIN_JOY_LEFT;
    ctrl->pin_right = PIN_JOY_RIGHT;
    ctrl->pin_up = PIN_JOY_UP;
    ctrl->pin_down = PIN_JOY_DOWN;
    ctrl->pin_center = PIN_JOY_CENTER;
    ctrl->pin_reset = PIN_JOY_RESET;

    ctrl->last_move_ms = 0;
    ctrl->last_rot_ms = 0;
    ctrl->last_drop_ms = 0;
    ctrl->last_pause_ms = 0;
    ctrl->last_reset_ms = 0;

    const uint64_t pin_mask = (1ULL << ctrl->pin_left)   |
                              (1ULL << ctrl->pin_right)  |
                              (1ULL << ctrl->pin_up)     |
                              (1ULL << ctrl->pin_down)   |
                              (1ULL << ctrl->pin_center) |
                              (1ULL << ctrl->pin_reset);

    const gpio_config_t config = {
        .pin_bit_mask = pin_mask,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    return gpio_config(&config);
}

enum control_action controls_poll(struct controls *const ctrl, uint32_t const now_ms) {
    if (gpio_get_level(ctrl->pin_reset) == 0) {
        if (now_ms - ctrl->last_reset_ms > DEBOUNCE_RESET_MS) {
            ctrl->last_reset_ms = now_ms;
            return ACTION_RESET;
        }
    }

    if (gpio_get_level(ctrl->pin_center) == 0) {
        if (now_ms - ctrl->last_pause_ms > DEBOUNCE_PAUSE_MS) {
            ctrl->last_pause_ms = now_ms;
            return ACTION_PAUSE;
        }
    }

    if (now_ms - ctrl->last_move_ms > REPEAT_MOVE_MS) {
        if (gpio_get_level(ctrl->pin_left) == 0) {
            ctrl->last_move_ms = now_ms;
            return ACTION_LEFT;
        }
        if (gpio_get_level(ctrl->pin_right) == 0) {
            ctrl->last_move_ms = now_ms;
            return ACTION_RIGHT;
        }
    }

    if (gpio_get_level(ctrl->pin_up) == 0) {
        if (now_ms - ctrl->last_rot_ms > DEBOUNCE_ROTATE_MS) {
            ctrl->last_rot_ms = now_ms;
            return ACTION_ROTATE;
        }
    }

    if (gpio_get_level(ctrl->pin_down) == 0) {
        if (now_ms - ctrl->last_drop_ms > DEBOUNCE_DROP_MS) {
            ctrl->last_drop_ms = now_ms;
            return ACTION_HARD_DROP;
        }
    }

    return ACTION_NONE;
}