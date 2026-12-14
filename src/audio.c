#include "audio.h"

#include "driver/ledc.h"

static const uint32_t FREQ_MUTE_HZ        = 0;
static const uint32_t FREQ_ROTATE_HZ      = 450;
static const uint32_t FREQ_LOCK_HZ        = 600;
static const uint32_t FREQ_LINE_CLEAR_HZ  = 900;
static const uint32_t FREQ_GAME_OVER_HZ   = 150;

static const uint32_t DURATION_ROTATE_MS     = 25;
static const uint32_t DURATION_LOCK_MS       = 40;
static const uint32_t DURATION_LINE_CLEAR_MS = 80;
static const uint32_t DURATION_GAME_OVER_MS  = 400;

static const uint32_t LEDC_BASE_FREQ_HZ    = 1000;
static const uint32_t LEDC_DUTY_50_PERCENT = 512;

esp_err_t audio_init(struct audio *const audio, gpio_num_t const pin) {
    audio->pin = pin;
    audio->tone_end_ms = 0;

    const ledc_timer_config_t timer_cfg = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = LEDC_BASE_FREQ_HZ,
        .clk_cfg = LEDC_AUTO_CLK
    };
    esp_err_t err = ledc_timer_config(&timer_cfg);
    if (err != ESP_OK) {
        return err;
    }

    const ledc_channel_config_t ch_cfg = {
        .gpio_num = pin,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0
    };
    return ledc_channel_config(&ch_cfg);
}

void audio_set_frequency(struct audio *const audio, uint32_t const freq_hz) {
    (void)audio;
    if (freq_hz == FREQ_MUTE_HZ) {
        (void)ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
    } else {
        (void)ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, freq_hz);
        (void)ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, LEDC_DUTY_50_PERCENT);
    }
    (void)ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

void audio_trigger(struct audio *const audio, uint32_t const freq_hz, uint32_t const duration_ms, uint32_t const now_ms) {
    audio_set_frequency(audio, freq_hz);
    audio->tone_end_ms = now_ms + duration_ms;
}

void audio_update(struct audio *const audio, uint32_t const now_ms) {
    if (audio->tone_end_ms != 0 && now_ms >= audio->tone_end_ms) {
        audio_set_frequency(audio, FREQ_MUTE_HZ);
        audio->tone_end_ms = 0;
    }
}

void audio_play_event(struct audio *const audio, enum game_event const event, uint32_t const now_ms) {
    switch (event) {
        case GAME_EVENT_ROTATE:
            audio_trigger(audio, FREQ_ROTATE_HZ, DURATION_ROTATE_MS, now_ms);
            break;
        case GAME_EVENT_HARD_DROP:
        case GAME_EVENT_LOCK:
            audio_trigger(audio, FREQ_LOCK_HZ, DURATION_LOCK_MS, now_ms);
            break;
        case GAME_EVENT_LINE_CLEAR:
            audio_trigger(audio, FREQ_LINE_CLEAR_HZ, DURATION_LINE_CLEAR_MS, now_ms);
            break;
        case GAME_EVENT_GAME_OVER:
            audio_trigger(audio, FREQ_GAME_OVER_HZ, DURATION_GAME_OVER_MS, now_ms);
            break;
        case GAME_EVENT_NONE:
        case GAME_EVENT_MOVE:
        default:
            break;
    }
}