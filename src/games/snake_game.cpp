// ─────────────────────────────────────────────────────────────
//  Snake — built-in game for MyGames Console
//  This file is also the TEMPLATE for building your own game.
//  Copy it, rename it, and implement your own logic.
// ─────────────────────────────────────────────────────────────
#include "snake_game.h"
#include "../mygames_sdk.h"
#include "../snake_logic.h"
#include "../save.h"
#include "../audio.h"
#include "../display.h"
#include "../config.h"
#include <pgmspace.h>

// ── Game state ────────────────────────────────────────────────
static SnakeGame  _game;
static uint16_t   _frameMs;
static uint32_t   _lastTick;
static bool       _gameOver;
static uint32_t   _gameOverAt;

// ── Snake icon for menu (16x16 PROGMEM) ──────────────────────
static const uint8_t PROGMEM _icon[] = {
    0b00000000,0b00000000,0b00000000,0b00000000,
    0b00001111,0b11000000,0b00001000,0b01000000,
    0b00001111,0b01000000,0b00000000,0b01000000,
    0b00000011,0b11000000,0b00000010,0b00000000,
    0b00000011,0b10000000,0b00000000,0b10000000,
    0b00000000,0b11000000,0b00000000,0b00000000,
    0b00000000,0b00110000,0b00000000,0b00110000,
    0b00000000,0b00000000,0b00000000,0b00000000,
};

// ── Lifecycle ─────────────────────────────────────────────────
static void _init() {
    snake_init(&_game);
    _frameMs   = SNAKE_SPEED_INIT;
    _lastTick  = sdk_millis();
    _gameOver  = false;

    // Show control hint for 2 seconds
    sdk_clearScreen();
    sdk_drawText(10,  8, "SNAKE", 2, 1);
    sdk_drawText(4,  32, "LEFT = Turn Left",  1, 1);
    sdk_drawText(4,  42, "RIGHT = Turn Right", 1, 1);
    sdk_drawText(4,  54, "ACTION = Pause", 1, 1);
    sdk_pushDisplay();
    delay(2000);

    display_clearFull();
    display_drawSnakeFull(&_game);
}

static bool _update() {
    // Game over hold — wait then auto-return
    if (_gameOver) {
        if (sdk_millis() - _gameOverAt >= GAME_OVER_SHOW_MS)
            return false;   // exit to menu
        return true;
    }

    // Direction input (held)
   // Relative direction control
// LEFT button = turn left relative to current heading
// RIGHT button = turn right relative to current heading
uint8_t fresh = sdk_getFreshButtons();

if (fresh & SDK_BTN_LEFT) {
    switch (_game.dir) {
        case DIR_RIGHT: snake_setDirection(&_game, DIR_UP);    break;
        case DIR_UP:    snake_setDirection(&_game, DIR_LEFT);  break;
        case DIR_LEFT:  snake_setDirection(&_game, DIR_DOWN);  break;
        case DIR_DOWN:  snake_setDirection(&_game, DIR_RIGHT); break;
        default: break;
    }
}

if (fresh & SDK_BTN_RIGHT) {
    switch (_game.dir) {
        case DIR_RIGHT: snake_setDirection(&_game, DIR_DOWN);  break;
        case DIR_UP:    snake_setDirection(&_game, DIR_RIGHT); break;
        case DIR_LEFT:  snake_setDirection(&_game, DIR_UP);    break;
        case DIR_DOWN:  snake_setDirection(&_game, DIR_LEFT);  break;
        default: break;
    }
}

    // Fixed tick rate
    if (sdk_millis() - _lastTick < _frameMs) return true;
    _lastTick = sdk_millis();

    int prev = _game.score;
    GameState state = snake_tick(&_game);

    if (state == STATE_DEAD) {
        save_setHighScore(_game.score);
        bool newRec = save_isNewRecord(_game.score) ||
                      (_game.score > 0 &&
                       _game.score == save_getHighScore());
        display_drawGameOver(_game.score, newRec, save_getHighScore());
        audio_sfx_die();
        _gameOver   = true;
        _gameOverAt = sdk_millis();
        return true;
    }

    if (_game.score > prev) {
        audio_sfx_eat();
        if (_frameMs > SNAKE_SPEED_MIN)
            _frameMs -= SNAKE_SPEED_STEP;
    }

    return true;
}

static void _draw() {
    if (!_gameOver)
        display_drawSnakeFull(&_game);
}

static void _deinit() {
    save_setHighScore(_game.score);
}

// ── Descriptor — this is what the menu reads ──────────────────
const GameDescriptor snake_descriptor = {
    .name        = "Snake",
    .description = "Eat food, grow long!",
    .icon        = _icon,
    .init        = _init,
    .update      = _update,
    .draw        = _draw,
    .deinit      = _deinit,
};
