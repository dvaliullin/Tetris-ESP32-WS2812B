#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

#include "esp_timer.h"

#include "audio.h"
#include "controls.h"
#include "display.h"
#include "game.h"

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

static const uint32_t TONE_PAUSE_LOW_HZ   = 300;
static const uint32_t TONE_PAUSE_HIGH_HZ  = 600;
static const uint32_t DURATION_PAUSE_BEEP_MS = 70;

static inline uint32_t get_system_millis(void) {
    return (uint32_t)(esp_timer_get_time() / 1000ULL);
}

static void play_curtain_animation(struct display *const disp, struct audio *const audio, bool const is_game_over) {
    const uint8_t color_id = is_game_over ? COLOR_RED : COLOR_CYAN;

    // Построчное заполнение сверху вниз
    for (size_t y = 0; y < FIELD_HEIGHT; ++y) {
        display_fill_row(disp, y, color_id);
        const uint32_t freq = TONE_CURTAIN_FILL_BASE_HZ + (uint32_t)(y * TONE_CURTAIN_FILL_STEP_HZ);
        audio_set_frequency(audio, freq);
        (void)usleep(SLEEP_CURTAIN_ROW_US);
    }
    audio_set_frequency(audio, 0);
    (void)usleep(SLEEP_CURTAIN_HOLD_US);

    // Построчная очистка сверху вниз
    for (size_t y = 0; y < FIELD_HEIGHT; ++y) {
        display_clear_row(disp, y);
        const uint32_t freq = TONE_CURTAIN_CLEAR_BASE_HZ - (uint32_t)(y * TONE_CURTAIN_CLEAR_STEP_HZ);
        audio_set_frequency(audio, freq);
        (void)usleep(SLEEP_CURTAIN_ROW_US);
    }
    audio_set_frequency(audio, 0);
    (void)usleep(SLEEP_CURTAIN_HOLD_US);
}

void app_main(void) {
    (void)printf("\n========================================\n");
    (void)printf("          TETRIS ON LED MATRIX\n");
    (void)printf("========================================\n");

    struct game game;
    struct display disp;
    struct audio audio;
    struct controls ctrl;

    game_init(&game);

    if (audio_init(&audio, HARDWARE_PIN_BUZZER) != ESP_OK) {
        (void)fprintf(stderr, "Error: Failed to initialize audio subsystem\n");
    }

    if (controls_init(&ctrl) != ESP_OK) {
        (void)fprintf(stderr, "Error: Failed to initialize controls subsystem\n");
    }

    if (display_init(&disp, HARDWARE_PIN_LED_STRIP) != ESP_OK) {
        (void)fprintf(stderr, "Error: Failed to initialize display subsystem\n");
    }

    play_curtain_animation(&disp, &audio, false);

    uint32_t last_gravity_ms = get_system_millis();
    uint32_t last_render_ms = get_system_millis();

    while (1) {
        const uint32_t now_ms = get_system_millis();
        const enum control_action action = controls_poll(&ctrl, now_ms);

        enum game_event event = GAME_EVENT_NONE;

        switch (action) {
            case ACTION_RESET:
                (void)printf(">> ACTION: Reset requested\n");
                play_curtain_animation(&disp, &audio, false);
                game_reset(&game);
                last_gravity_ms = get_system_millis();
                break;
            case ACTION_PAUSE:
                game_action_toggle_pause(&game);
                (void)printf(game.is_paused ? ">> PAUSE ON\n" : ">> PAUSE OFF\n");
                const uint32_t pause_tone = game.is_paused ? TONE_PAUSE_LOW_HZ : TONE_PAUSE_HIGH_HZ;
                audio_trigger(&audio, pause_tone, DURATION_PAUSE_BEEP_MS, now_ms);
                last_gravity_ms = now_ms;
                break;
            case ACTION_LEFT:
                event = game_action_left(&game);
                break;
            case ACTION_RIGHT:
                event = game_action_right(&game);
                break;
            case ACTION_ROTATE:
                event = game_action_rotate(&game);
                break;
            case ACTION_HARD_DROP:
                event = game_action_hard_drop(&game);
                last_gravity_ms = now_ms;
                break;
            case ACTION_NONE:
            default:
                break;
        }

        if (event != GAME_EVENT_NONE) {
            audio_play_event(&audio, event, now_ms);
        }

        if (!game.is_paused && !game.is_over) {
            if (now_ms - last_gravity_ms >= INTERVAL_GRAVITY_MS) {
                last_gravity_ms = now_ms;
                const enum game_event gravity_event = game_step_gravity(&game);
                if (gravity_event != GAME_EVENT_NONE) {
                    audio_play_event(&audio, gravity_event, now_ms);
                }
            }
        }

        if (game.is_over) {
            (void)printf(">> GAME OVER! Starting restart sequence\n");
            audio_play_event(&audio, GAME_EVENT_GAME_OVER, now_ms);
            (void)usleep(SLEEP_GAME_OVER_SEQUENCE_US);
            play_curtain_animation(&disp, &audio, true);
            game_reset(&game);
            last_gravity_ms = get_system_millis();
        }

        audio_update(&audio, now_ms);

        if (now_ms - last_render_ms >= INTERVAL_RENDER_MS) {
            last_render_ms = now_ms;
            display_render_game(&disp, &game);
        }

        (void)usleep(SLEEP_SUPER_LOOP_US);
    }
}