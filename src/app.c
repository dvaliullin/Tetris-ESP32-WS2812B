#include "app.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

#include "esp_timer.h"

static const gpio_num_t HARDWARE_PIN_LED_STRIP = GPIO_NUM_4;
static const gpio_num_t HARDWARE_PIN_BUZZER    = GPIO_NUM_25;

static const uint32_t INTERVAL_GRAVITY_MS = 400;
static const uint32_t INTERVAL_RENDER_MS  = 25;

static const useconds_t SLEEP_SUPER_LOOP_US         = 10000;  // 10 мс
static const useconds_t SLEEP_CURTAIN_ROW_US        = 25000;  // 25 мс
static const useconds_t SLEEP_CURTAIN_HOLD_US       = 100000; // 100 мс
static const useconds_t SLEEP_GAME_OVER_SEQUENCE_US = 400000; // 400 мс

static const uint32_t TONE_CURTAIN_FILL_BASE_HZ  = 220;
static const uint32_t TONE_CURTAIN_FILL_STEP_HZ  = 20;
static const uint32_t TONE_CURTAIN_CLEAR_BASE_HZ = 850;
static const uint32_t TONE_CURTAIN_CLEAR_STEP_HZ = 18;

static const uint32_t TONE_PAUSE_LOW_HZ      = 300;
static const uint32_t TONE_PAUSE_HIGH_HZ     = 600;
static const uint32_t DURATION_PAUSE_BEEP_MS = 70;

static inline uint32_t get_system_millis(void) {
    return (uint32_t)(esp_timer_get_time() / 1000ULL);
}

static void animate_curtain_fill(struct display *const disp, struct audio *const audio, uint8_t const color_id) {
    for (size_t y = 0; y < FIELD_HEIGHT; ++y) {
        display_fill_row(disp, y, color_id);
        const uint32_t freq = TONE_CURTAIN_FILL_BASE_HZ + (uint32_t)(y * TONE_CURTAIN_FILL_STEP_HZ);
        audio_set_frequency(audio, freq);
        (void)usleep(SLEEP_CURTAIN_ROW_US);
    }
    audio_set_frequency(audio, 0);
    (void)usleep(SLEEP_CURTAIN_HOLD_US);
}

static void animate_curtain_clear(struct display *const disp, struct audio *const audio) {
    for (size_t y = 0; y < FIELD_HEIGHT; ++y) {
        display_clear_row(disp, y);
        const uint32_t freq = TONE_CURTAIN_CLEAR_BASE_HZ - (uint32_t)(y * TONE_CURTAIN_CLEAR_STEP_HZ);
        audio_set_frequency(audio, freq);
        (void)usleep(SLEEP_CURTAIN_ROW_US);
    }
    audio_set_frequency(audio, 0);
    (void)usleep(SLEEP_CURTAIN_HOLD_US);
}

static void play_curtain_animation(struct display *const disp, struct audio *const audio, bool const is_game_over) {
    const uint8_t color_id = is_game_over ? COLOR_RED : COLOR_CYAN;
    animate_curtain_fill(disp, audio, color_id);
    animate_curtain_clear(disp, audio);
}

static void handle_pause_action(struct app *const app, uint32_t const now_ms) {
    game_action_toggle_pause(&app->game);
    (void)printf(app->game.is_paused ? ">> PAUSE ON\n" : ">> PAUSE OFF\n");
    const uint32_t pause_tone = app->game.is_paused ? TONE_PAUSE_LOW_HZ : TONE_PAUSE_HIGH_HZ;
    audio_trigger(&app->audio, pause_tone, DURATION_PAUSE_BEEP_MS, now_ms);
    app->last_gravity_ms = now_ms;
}

static void handle_reset_action(struct app *const app) {
    (void)printf(">> ACTION: Reset requested\n");
    play_curtain_animation(&app->disp, &app->audio, false);
    game_reset(&app->game);
    app->last_gravity_ms = get_system_millis();
}

static void process_user_controls(struct app *const app, uint32_t const now_ms) {
    const enum control_action action = controls_poll(&app->ctrl, now_ms);
    enum game_event event = GAME_EVENT_NONE;

    switch (action) {
        case ACTION_RESET:
            handle_reset_action(app);
            break;
        case ACTION_PAUSE:
            handle_pause_action(app, now_ms);
            break;
        case ACTION_LEFT:
            event = game_action_left(&app->game);
            break;
        case ACTION_RIGHT:
            event = game_action_right(&app->game);
            break;
        case ACTION_ROTATE:
            event = game_action_rotate(&app->game);
            break;
        case ACTION_HARD_DROP:
            event = game_action_hard_drop(&app->game);
            app->last_gravity_ms = now_ms;
            break;
        case ACTION_NONE:
        default:
            break;
    }

    if (event != GAME_EVENT_NONE) {
        audio_play_event(&app->audio, event, now_ms);
    }
}

static void process_game_gravity(struct app *const app, uint32_t const now_ms) {
    if (!app->game.is_paused && !app->game.is_over) {
        if (now_ms - app->last_gravity_ms >= INTERVAL_GRAVITY_MS) {
            app->last_gravity_ms = now_ms;
            const enum game_event gravity_event = game_step_gravity(&app->game);
            if (gravity_event != GAME_EVENT_NONE) {
                audio_play_event(&app->audio, gravity_event, now_ms);
            }
        }
    }
}

static void process_game_over(struct app *const app) {
    if (app->game.is_over) {
        (void)printf(">> GAME OVER! Starting restart sequence\n");
        audio_play_event(&app->audio, GAME_EVENT_GAME_OVER, get_system_millis());
        (void)usleep(SLEEP_GAME_OVER_SEQUENCE_US);
        play_curtain_animation(&app->disp, &app->audio, true);
        game_reset(&app->game);
        app->last_gravity_ms = get_system_millis();
    }
}

static void process_frame_render(struct app *const app, uint32_t const now_ms) {
    if (now_ms - app->last_render_ms >= INTERVAL_RENDER_MS) {
        app->last_render_ms = now_ms;
        display_render_game(&app->disp, &app->game);
    }
}

esp_err_t app_init(struct app *const app) {
    (void)printf("\n========================================\n");
    (void)printf("          TETRIS ON LED MATRIX \n");
    (void)printf("========================================\n");

    game_init(&app->game);

    esp_err_t err = audio_init(&app->audio, HARDWARE_PIN_BUZZER);
    if (err != ESP_OK) {
        (void)fprintf(stderr, "Error: Audio initialization failed (%d)\n", err);
        return err;
    }

    err = controls_init(&app->ctrl);
    if (err != ESP_OK) {
        (void)fprintf(stderr, "Error: Controls initialization failed (%d)\n", err);
        return err;
    }

    err = display_init(&app->disp, HARDWARE_PIN_LED_STRIP);
    if (err != ESP_OK) {
        (void)fprintf(stderr, "Error: Display initialization failed (%d)\n", err);
        return err;
    }

    play_curtain_animation(&app->disp, &app->audio, false);

    app->last_gravity_ms = get_system_millis();
    app->last_render_ms = get_system_millis();

    return ESP_OK;
}

void app_step(struct app *const app) {
    const uint32_t now_ms = get_system_millis();

    process_user_controls(app, now_ms);
    process_game_gravity(app, now_ms);
    process_game_over(app);
    audio_update(&app->audio, now_ms);
    process_frame_render(app, now_ms);

    (void)usleep(SLEEP_SUPER_LOOP_US);
}