#include "tetris_game.h"
#include <string.h>

#define BOARD_OFFSET_X  10
#define BOARD_OFFSET_Y  2
#define CELL_SIZE       3
#define FIELD_W         10
#define FIELD_H         20

static uint8_t field[FIELD_H][FIELD_W];
static int current_x, current_y;
static int current_piece, current_rotation;
static int next_piece;
static uint32_t last_drop_time;
static uint32_t drop_interval;
static bool game_over;
static uint32_t score;

static const uint8_t SHAPES[7][4][4] = {
    { {0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0} }, // I
    { {1,0,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0} }, // J
    { {0,0,1,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0} }, // L
    { {0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0} }, // O
    { {0,1,1,0}, {1,1,0,0}, {0,0,0,0}, {0,0,0,0} }, // S
    { {0,1,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0} }, // T
    { {1,1,0,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0} }  // Z
};

static void rotate_matrix(int shape, int rot, uint8_t out[4][4]) {
    uint8_t temp[4][4];
    memcpy(temp, SHAPES[shape], 16);
    
    for (int r = 0; r < rot; r++) {
        uint8_t r_temp[4][4] = {0};
        for (int y = 0; y < 4; y++) {
            for (int x = 0; x < 4; x++) {
                r_temp[x][3 - y] = temp[y][x];
            }
        }
        memcpy(temp, r_temp, 16);
    }
    memcpy(out, temp, 16);
}

static bool check_collision(int next_x, int next_y, int next_rot) {
    uint8_t block[4][4];
    rotate_matrix(current_piece, next_rot, block);

    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 4; x++) {
            if (block[y][x]) {
                int fx = next_x + x;
                int fy = next_y + y;
                if (fx < 0 || fx >= FIELD_W || fy >= FIELD_H) return true;
                if (fy >= 0 && field[fy][fx]) return true;
            }
        }
    }
    return false;
}

static void spawn_piece() {
    current_piece = next_piece;
    next_piece = sdk_random(0, 7);
    current_rotation = 0;
    current_x = FIELD_W / 2 - 2;
    current_y = -1;

    if (check_collision(current_x, current_y, current_rotation)) {
        game_over = true;
    }
}

static void clear_lines() {
    for (int y = FIELD_H - 1; y >= 0; y--) {
        bool full = true;
        for (int x = 0; x < FIELD_W; x++) {
            if (field[y][x] == 0) { full = false; break; }
        }
        if (full) {
            sdk_tone(800, 50);
            score += 100;
            for (int ly = y; ly > 0; ly--) {
                memcpy(field[ly], field[ly - 1], FIELD_W);
            }
            memset(field[0], 0, FIELD_W);
            y++; 
        }
    }
}

static void lock_piece() {
    uint8_t block[4][4];
    rotate_matrix(current_piece, current_rotation, block);

    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 4; x++) {
            if (block[y][x]) {
                int fy = current_y + y;
                int fx = current_x + x;
                if (fy >= 0 && fy < FIELD_H && fx >= 0 && fx < FIELD_W) {
                    field[fy][fx] = 1;
                }
            }
        }
    }
    sdk_tone(200, 30);
    clear_lines();
    spawn_piece();
}

void tetris_init(void) {
    memset(field, 0, sizeof(field));
    score = 0;
    game_over = false;
    drop_interval = 700;
    next_piece = sdk_random(0, 7);
    spawn_piece();
    last_drop_time = sdk_millis();
}

bool tetris_update(void) {
    if (game_over) {
        if (sdk_getFreshButtons() & SDK_BTN_ACTION) {
            tetris_init();
        }
        return true;
    }

    uint8_t fresh = sdk_getFreshButtons();
    uint8_t held = sdk_getButtons();

    if (fresh & SDK_BTN_LEFT) {
        if (!check_collision(current_x - 1, current_y, current_rotation)) current_x--;
    }
    if (fresh & SDK_BTN_RIGHT) {
        if (!check_collision(current_x + 1, current_y, current_rotation)) current_x++;
    }
    if (fresh & SDK_BTN_ACTION) {
        int next_rot = (current_rotation + 1) % 4;
        if (!check_collision(current_x, current_y, next_rot)) {
            current_rotation = next_rot;
            sdk_tone(400, 10);
        }
    }

    uint32_t current_interval = (held & SDK_BTN_DOWN) ? 50 : drop_interval;

    if (sdk_millis() - last_drop_time >= current_interval) {
        if (!check_collision(current_x, current_y + 1, current_rotation)) {
            current_y++;
        } else {
            lock_piece();
        }
        last_drop_time = sdk_millis();
    }

    return true;
}

void tetris_draw(void) {
    sdk_clearScreen();

    sdk_drawRect(BOARD_OFFSET_X - 1, BOARD_OFFSET_Y - 1, (FIELD_W * CELL_SIZE) + 2, (FIELD_H * CELL_SIZE) + 2, SDK_WHITE);

    for (int y = 0; y < FIELD_H; y++) {
        for (int x = 0; x < FIELD_W; x++) {
            if (field[y][x]) {
                sdk_fillRect(BOARD_OFFSET_X + (x * CELL_SIZE), BOARD_OFFSET_Y + (y * CELL_SIZE), CELL_SIZE - 1, CELL_SIZE - 1, SDK_WHITE);
            }
        }
    }

    if (!game_over) {
        uint8_t block[4][4];
        rotate_matrix(current_piece, current_rotation, block);
        for (int y = 0; y < 4; y++) {
            for (int x = 0; x < 4; x++) {
                if (block[y][x]) {
                    int draw_x = BOARD_OFFSET_X + ((current_x + x) * CELL_SIZE);
                    int draw_y = BOARD_OFFSET_Y + ((current_y + y) * CELL_SIZE);
                    if (draw_y >= BOARD_OFFSET_Y) {
                        sdk_fillRect(draw_x, draw_y, CELL_SIZE - 1, CELL_SIZE - 1, SDK_WHITE);
                    }
                }
            }
        }
    }

    int sidebar_x = BOARD_OFFSET_X + (FIELD_W * CELL_SIZE) + 12;
    sdk_drawText(sidebar_x, 4, "NEXT:", 1, SDK_WHITE);
    
    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 4; x++) {
            if (SHAPES[next_piece][y][x]) {
                sdk_fillRect(sidebar_x + (x * 4), 16 + (y * 4), 3, 3, SDK_WHITE);
            }
        }
    }

    sdk_drawText(sidebar_x, 38, "SCORE:", 1, SDK_WHITE);
    sdk_drawInt(sidebar_x, 48, score, 1, SDK_WHITE);

    if (game_over) {
        sdk_fillRect(15, 20, 98, 24, SDK_BLACK);
        sdk_drawRect(15, 20, 98, 24, SDK_WHITE);
        sdk_drawText(32, 24, "GAME OVER", 1, SDK_WHITE);
        sdk_drawText(22, 34, "Action to Reset", 1, SDK_WHITE);
    }

    sdk_pushDisplay();
}

void tetris_deinit(void) {
    sdk_noTone();
}

GameDescriptor tetris_game_descriptor = {
    "Tetris",
    "Classic block falling game",
    nullptr, 
    tetris_init,
    tetris_update,
    tetris_draw,
    tetris_deinit
};