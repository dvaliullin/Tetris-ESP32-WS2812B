#ifndef AUDIO_H
#define AUDIO_H

#include <stdint.h>

#include "esp_err.h"
#include "hal/gpio_types.h"
#include "game.h"

struct audio {
    gpio_num_t pin;
    uint32_t tone_end_ms;
};

esp_err_t audio_init(struct audio *const audio, gpio_num_t const pin);
void audio_set_frequency(struct audio *const audio, uint32_t const freq_hz);
void audio_trigger(struct audio *const audio, uint32_t const freq_hz, uint32_t const duration_ms, uint32_t const now_ms);
void audio_update(struct audio *const audio, uint32_t const now_ms);
void audio_play_event(struct audio *const audio, enum game_event const event, uint32_t const now_ms);

#endif 