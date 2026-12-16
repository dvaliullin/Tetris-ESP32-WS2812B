#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define FIELD_WIDTH  ((size_t)8)
#define FIELD_HEIGHT ((size_t)32)
#define PIECE_SIZE   ((size_t)4)

enum piece_type {
    PIECE_I = 0,
    PIECE_J = 1,
    PIECE_L = 2,
    PIECE_O = 3,
    PIECE_S = 4,
    PIECE_T = 5,
    PIECE_Z = 6,
    PIECE_TYPE_COUNT = 7
};

enum cell_color {
    COLOR_NONE = 0,
    COLOR_CYAN = 1,
    COLOR_BLUE = 2,
    COLOR_ORANGE = 3,
    COLOR_YELLOW = 4,
    COLOR_GREEN = 5,
    COLOR_PURPLE = 6,
    COLOR_RED = 7,
    COLOR_PALETTE_SIZE = 8
};

enum game_event {
    GAME_EVENT_NONE = 0,
    GAME_EVENT_MOVE,
    GAME_EVENT_ROTATE,
    GAME_EVENT_HARD_DROP,
    GAME_EVENT_LOCK,
    GAME_EVENT_LINE_CLEAR,
    GAME_EVENT_GAME_OVER
};

struct piece {
    uint8_t shape[PIECE_SIZE][PIECE_SIZE];
    enum piece_type type;
};

struct game {
    uint8_t field[FIELD_HEIGHT][FIELD_WIDTH];
    struct piece active_piece;
    int_fast32_t active_x;
    int_fast32_t active_y;
    bool is_paused;
    bool is_over;
};

void game_init(struct game *const game);
void game_reset(struct game *const game);
enum game_event game_step_gravity(struct game *const game);
enum game_event game_action_left(struct game *const game);
enum game_event game_action_right(struct game *const game);
enum game_event game_action_rotate(struct game *const game);
enum game_event game_action_hard_drop(struct game *const game);
void game_action_toggle_pause(struct game *const game);
uint8_t game_get_cell(const struct game *const game, size_t const x, size_t const y);

#endif 