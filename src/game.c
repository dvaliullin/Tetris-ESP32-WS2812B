#include "game.h"

#include <string.h>

#include "esp_random.h"

static const int_fast32_t WALL_KICK_LEFT_1  = -1;
static const int_fast32_t WALL_KICK_LEFT_2  = -2;
static const int_fast32_t WALL_KICK_RIGHT_1 = 1;
static const size_t ROTATION_GRID_3X3_SIZE   = 3;

static const uint8_t PIECE_TEMPLATES[PIECE_TYPE_COUNT][PIECE_SIZE][PIECE_SIZE] = {
    [PIECE_I] = {{COLOR_CYAN, COLOR_CYAN, COLOR_CYAN, COLOR_CYAN}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
    [PIECE_J] = {{COLOR_BLUE, 0, 0, 0}, {COLOR_BLUE, COLOR_BLUE, COLOR_BLUE, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
    [PIECE_L] = {{0, 0, COLOR_ORANGE, 0}, {COLOR_ORANGE, COLOR_ORANGE, COLOR_ORANGE, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
    [PIECE_O] = {{0, COLOR_YELLOW, COLOR_YELLOW, 0}, {0, COLOR_YELLOW, COLOR_YELLOW, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
    [PIECE_S] = {{0, COLOR_GREEN, COLOR_GREEN, 0}, {COLOR_GREEN, COLOR_GREEN, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
    [PIECE_T] = {{0, COLOR_PURPLE, 0, 0}, {COLOR_PURPLE, COLOR_PURPLE, COLOR_PURPLE, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}},
    [PIECE_Z] = {{COLOR_RED, COLOR_RED, 0, 0}, {0, COLOR_RED, COLOR_RED, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}
};

static void spawn_new_piece(struct game *const game) {
    const size_t type_index = (size_t)(esp_random() % PIECE_TYPE_COUNT);
    game->active_piece.type = (enum piece_type)type_index;
    (void)memcpy(game->active_piece.shape, PIECE_TEMPLATES[type_index], sizeof(game->active_piece.shape));
    game->active_x = (int_fast32_t)(FIELD_WIDTH / 2 - PIECE_SIZE / 2);
    game->active_y = 0;
}

static bool is_cell_out_of_bounds(int_fast32_t const x, int_fast32_t const y) {
    return (x < 0 || (size_t)x >= FIELD_WIDTH || (size_t)y >= FIELD_HEIGHT);
}

static bool is_cell_occupied(const struct game *const game, int_fast32_t const x, int_fast32_t const y) {
    return (y >= 0 && game->field[(size_t)y][(size_t)x] != COLOR_NONE);
}

static bool check_collision(const struct game *const game,
                           int_fast32_t const next_x,
                           int_fast32_t const next_y,
                           const uint8_t shape[PIECE_SIZE][PIECE_SIZE]) {
    for (size_t r = 0; r < PIECE_SIZE; ++r) {
        for (size_t c = 0; c < PIECE_SIZE; ++c) {
            if (shape[r][c] != COLOR_NONE) {
                const int_fast32_t x = next_x + (int_fast32_t)c;
                const int_fast32_t y = next_y + (int_fast32_t)r;

                if (is_cell_out_of_bounds(x, y) || is_cell_occupied(game, x, y)) {
                    return true;
                }
            }
        }
    }
    return false;
}

static void copy_piece_to_field(struct game *const game) {
    for (size_t r = 0; r < PIECE_SIZE; ++r) {
        for (size_t c = 0; c < PIECE_SIZE; ++c) {
            if (game->active_piece.shape[r][c] != COLOR_NONE) {
                const size_t y = (size_t)(game->active_y + (int_fast32_t)r);
                const size_t x = (size_t)(game->active_x + (int_fast32_t)c);
                if (y < FIELD_HEIGHT && x < FIELD_WIDTH) {
                    game->field[y][x] = game->active_piece.shape[r][c];
                }
            }
        }
    }
}

static bool is_row_complete(const struct game *const game, size_t const y) {
    for (size_t x = 0; x < FIELD_WIDTH; ++x) {
        if (game->field[y][x] == COLOR_NONE) {
            return false;
        }
    }
    return true;
}

static void drop_rows_above(struct game *const game, size_t const target_y) {
    for (size_t ty = target_y; ty > 0; --ty) {
        for (size_t tx = 0; tx < FIELD_WIDTH; ++tx) {
            game->field[ty][tx] = game->field[ty - 1][tx];
        }
    }
    for (size_t tx = 0; tx < FIELD_WIDTH; ++tx) {
        game->field[0][tx] = COLOR_NONE;
    }
}

static bool clear_completed_lines(struct game *const game) {
    bool cleared_any = false;
    for (size_t y = FIELD_HEIGHT; y > 0; --y) {
        const size_t current_y = y - 1;
        if (is_row_complete(game, current_y)) {
            cleared_any = true;
            drop_rows_above(game, current_y);
            ++y; // Проверить эту же позицию снова после сдвига
        }
    }
    return cleared_any;
}

static enum game_event lock_active_piece(struct game *const game) {
    copy_piece_to_field(game);
    const bool lines_cleared = clear_completed_lines(game);

    spawn_new_piece(game);

    if (check_collision(game, game->active_x, game->active_y, game->active_piece.shape)) {
        game->is_over = true;
        return GAME_EVENT_GAME_OVER;
    }

    return lines_cleared ? GAME_EVENT_LINE_CLEAR : GAME_EVENT_LOCK;
}

static void rotate_matrix_i(const uint8_t in[PIECE_SIZE][PIECE_SIZE], uint8_t out[PIECE_SIZE][PIECE_SIZE]) {
    if (in[0][0] != COLOR_NONE) {
        out[0][1] = COLOR_CYAN; out[1][1] = COLOR_CYAN; out[2][1] = COLOR_CYAN; out[3][1] = COLOR_CYAN;
    } else {
        out[0][0] = COLOR_CYAN; out[0][1] = COLOR_CYAN; out[0][2] = COLOR_CYAN; out[0][3] = COLOR_CYAN;
    }
}

static void rotate_matrix_3x3(const uint8_t in[PIECE_SIZE][PIECE_SIZE], uint8_t out[PIECE_SIZE][PIECE_SIZE]) {
    for (size_t r = 0; r < ROTATION_GRID_3X3_SIZE; ++r) {
        for (size_t c = 0; c < ROTATION_GRID_3X3_SIZE; ++c) {
            out[c][(ROTATION_GRID_3X3_SIZE - 1) - r] = in[r][c];
        }
    }
}

static bool try_rotate_with_offset(struct game *const game,
                                  int_fast32_t const offset_x,
                                  const uint8_t shape[PIECE_SIZE][PIECE_SIZE]) {
    if (!check_collision(game, game->active_x + offset_x, game->active_y, shape)) {
        game->active_x += offset_x;
        (void)memcpy(game->active_piece.shape, shape, sizeof(game->active_piece.shape));
        return true;
    }
    return false;
}

void game_init(struct game *const game) {
    game_reset(game);
}

void game_reset(struct game *const game) {
    (void)memset(game->field, 0, sizeof(game->field));
    game->is_paused = false;
    game->is_over = false;
    spawn_new_piece(game);
}

enum game_event game_step_gravity(struct game *const game) {
    if (game->is_paused || game->is_over) {
        return GAME_EVENT_NONE;
    }
    if (!check_collision(game, game->active_x, game->active_y + 1, game->active_piece.shape)) {
        game->active_y++;
        return GAME_EVENT_NONE;
    }
    return lock_active_piece(game);
}

enum game_event game_action_left(struct game *const game) {
    if (game->is_paused || game->is_over) {
        return GAME_EVENT_NONE;
    }
    if (!check_collision(game, game->active_x - 1, game->active_y, game->active_piece.shape)) {
        game->active_x--;
        return GAME_EVENT_MOVE;
    }
    return GAME_EVENT_NONE;
}

enum game_event game_action_right(struct game *const game) {
    if (game->is_paused || game->is_over) {
        return GAME_EVENT_NONE;
    }
    if (!check_collision(game, game->active_x + 1, game->active_y, game->active_piece.shape)) {
        game->active_x++;
        return GAME_EVENT_MOVE;
    }
    return GAME_EVENT_NONE;
}

enum game_event game_action_rotate(struct game *const game) {
    if (game->is_paused || game->is_over || game->active_piece.type == PIECE_O) {
        return GAME_EVENT_NONE;
    }

    uint8_t temp[PIECE_SIZE][PIECE_SIZE] = {{0}};

    if (game->active_piece.type == PIECE_I) {
        rotate_matrix_i(game->active_piece.shape, temp);
    } else {
        rotate_matrix_3x3(game->active_piece.shape, temp);
    }

    // Проверка поворота на месте и отскоков от стен (Wall-kicks)
    if (try_rotate_with_offset(game, 0, temp) ||
        try_rotate_with_offset(game, WALL_KICK_LEFT_1, temp) ||
        try_rotate_with_offset(game, WALL_KICK_LEFT_2, temp) ||
        try_rotate_with_offset(game, WALL_KICK_RIGHT_1, temp)) {
        return GAME_EVENT_ROTATE;
    }

    return GAME_EVENT_NONE;
}

enum game_event game_action_hard_drop(struct game *const game) {
    if (game->is_paused || game->is_over) {
        return GAME_EVENT_NONE;
    }
    while (!check_collision(game, game->active_x, game->active_y + 1, game->active_piece.shape)) {
        game->active_y++;
    }
    return lock_active_piece(game);
}

void game_action_toggle_pause(struct game *const game) {
    if (!game->is_over) {
        game->is_paused = !game->is_paused;
    }
}

uint8_t game_get_cell(const struct game *const game, size_t const x, size_t const y) {
    if (x >= FIELD_WIDTH || y >= FIELD_HEIGHT) {
        return COLOR_NONE;
    }
    for (size_t r = 0; r < PIECE_SIZE; ++r) {
        for (size_t c = 0; c < PIECE_SIZE; ++c) {
            if (game->active_piece.shape[r][c] != COLOR_NONE) {
                const size_t px = (size_t)(game->active_x + (int_fast32_t)c);
                const size_t py = (size_t)(game->active_y + (int_fast32_t)r);
                if (px == x && py == y) {
                    return game->active_piece.shape[r][c];
                }
            }
        }
    }
    return game->field[y][x];
}