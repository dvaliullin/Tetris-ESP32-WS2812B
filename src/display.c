#include "display.h"

static const uint32_t RMT_TICKS_RESOLUTION_HZ = 10 * 1000 * 1000; // 10 МГц (1 тик = 100 нс)
static const size_t   RMT_MEM_BLOCK_SYMBOLS   = 64;
static const size_t   RMT_QUEUE_DEPTH         = 4;
static const int      RMT_WAIT_TIMEOUT_MS     = 100;

// Тайминги WS2812B: T0H=400нс, T0L=900нс, T1H=900нс, T1L=400нс
static const uint32_t WS2812_T0H_TICKS = 4;
static const uint32_t WS2812_T0L_TICKS = 9;
static const uint32_t WS2812_T1H_TICKS = 9;
static const uint32_t WS2812_T1L_TICKS = 4;

static const struct rgb_color PALETTE[COLOR_PALETTE_SIZE] = {
    [COLOR_NONE]   = {0,   0,   0},   // Фон
    [COLOR_CYAN]   = {0,   35,  35},  // I
    [COLOR_BLUE]   = {0,   0,   45},  // J
    [COLOR_ORANGE] = {45,  18,  0},   // L
    [COLOR_YELLOW] = {35,  35,  0},   // O
    [COLOR_GREEN]  = {0,   35,  0},   // S
    [COLOR_PURPLE] = {30,  0,   40},  // T
    [COLOR_RED]    = {45,  0,   0}    // Z
};

static size_t calculate_led_index(size_t const x, size_t const y) {
    const size_t inv_y = (FIELD_HEIGHT - 1) - y;
    if (inv_y % 2 == 0) {
        return (inv_y * FIELD_WIDTH) + x;
    }
    return (inv_y * FIELD_WIDTH) + (FIELD_WIDTH - 1 - x);
}

esp_err_t display_init(struct display *const disp, gpio_num_t const gpio_pin) {
    const rmt_tx_channel_config_t tx_chan_config = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .gpio_num = gpio_pin,
        .mem_block_symbols = RMT_MEM_BLOCK_SYMBOLS,
        .resolution_hz = RMT_TICKS_RESOLUTION_HZ,
        .trans_queue_depth = RMT_QUEUE_DEPTH,
    };
    esp_err_t err = rmt_new_tx_channel(&tx_chan_config, &disp->rmt_chan);
    if (err != ESP_OK) {
        return err;
    }

    const rmt_bytes_encoder_config_t bytes_encoder_config = {
        .bit0 = { .level0 = 1, .duration0 = WS2812_T0H_TICKS, .level1 = 0, .duration1 = WS2812_T0L_TICKS },
        .bit1 = { .level0 = 1, .duration0 = WS2812_T1H_TICKS, .level1 = 0, .duration1 = WS2812_T1L_TICKS },
        .flags.msb_first = 1,
    };
    err = rmt_new_bytes_encoder(&bytes_encoder_config, &disp->rmt_encoder);
    if (err != ESP_OK) {
        return err;
    }

    return rmt_enable(disp->rmt_chan);
}

void display_show(struct display *const disp) {
    const rmt_transmit_config_t tx_config = { .loop_count = 0 };
    (void)rmt_transmit(disp->rmt_chan, disp->rmt_encoder, disp->grb_buffer, sizeof(disp->grb_buffer), &tx_config);
    (void)rmt_tx_wait_all_done(disp->rmt_chan, RMT_WAIT_TIMEOUT_MS);
}

void display_render_game(struct display *const disp, const struct game *const game) {
    for (size_t y = 0; y < FIELD_HEIGHT; ++y) {
        for (size_t x = 0; x < FIELD_WIDTH; ++x) {
            const uint8_t cell_color = game_get_cell(game, x, y);
            const struct rgb_color color = PALETTE[cell_color];
            const size_t led_idx = calculate_led_index(x, y);

            disp->grb_buffer[led_idx * 3 + 0] = color.g;
            disp->grb_buffer[led_idx * 3 + 1] = color.r;
            disp->grb_buffer[led_idx * 3 + 2] = color.b;
        }
    }
    display_show(disp);
}

void display_fill_row(struct display *const disp, size_t const row, uint8_t const color_id) {
    if (row >= FIELD_HEIGHT || color_id >= COLOR_PALETTE_SIZE) {
        return;
    }
    const struct rgb_color color = PALETTE[color_id];
    for (size_t x = 0; x < FIELD_WIDTH; ++x) {
        const size_t led_idx = calculate_led_index(x, row);
        disp->grb_buffer[led_idx * 3 + 0] = color.g;
        disp->grb_buffer[led_idx * 3 + 1] = color.r;
        disp->grb_buffer[led_idx * 3 + 2] = color.b;
    }
    display_show(disp);
}

void display_clear_row(struct display *const disp, size_t const row) {
    display_fill_row(disp, row, COLOR_NONE);
}