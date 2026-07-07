#include "engine.h"
#include "config.h"
#include "input.h"
#include "audio.h"
#include "save.h"
#include "menu.h"
#include "display.h"
#include "games_registry.h"
#include "network.h"
#include <Arduino.h>

// ── Active game state ─────────────────────────────────────────
static const GameDescriptor* _activeGame  = nullptr;
static bool                  _gameRunning = false;

// ── Pause state ───────────────────────────────────────────────
static bool    _paused      = false;
static uint8_t _pauseSel    = 0;
static bool    _pauseDrawn  = false;

// ── Action button hold tracking for pause ─────────────────────
static uint32_t _actionPressTime = 0;
static bool     _actionWasHeld   = false;

// ── Internal: enter/resume/exit ───────────────────────────────
static void _enterPause() {
    _paused     = true;
    _pauseSel   = 0;
    _pauseDrawn = false;
    audio_sfx_pause();
}

static void _resumeGame() {
    _paused = false;
    audio_sfx_resume();
    // Redraw game frame immediately so we don't show stale pause overlay
    if (_activeGame && _activeGame->draw) _activeGame->draw();
}

static void _exitGame() {
    if (_activeGame && _activeGame->deinit) _activeGame->deinit();
    _activeGame  = nullptr;
    _gameRunning = false;
    _paused      = false;
    _actionWasHeld = false;
    menu_onGameExit();
}

static void _startGame(const GameDescriptor* g) {
    _activeGame      = g;
    _gameRunning     = true;
    _paused          = false;
    _pauseSel        = 0;
    _actionWasHeld   = false;
    _actionPressTime = 0;
    if (g->init) g->init();
}

// ── Pause menu update ─────────────────────────────────────────
static void _updatePause(uint8_t fresh) {
    if (!_pauseDrawn) {
        display_drawPauseMenu(_pauseSel);
        _pauseDrawn = true;
    }
    if (fresh & (1 << BIT_UP)) {
        if (_pauseSel > 0) {
            _pauseSel--;
            _pauseDrawn = false;
            audio_sfx_menu();
        }
    }
    if (fresh & (1 << BIT_DOWN)) {
        if (_pauseSel < 1) {
            _pauseSel++;
            _pauseDrawn = false;
            audio_sfx_menu();
        }
    }
    if (fresh & (1 << BIT_ACTION)) {
        if (_pauseSel == 0) _resumeGame();
        else                _exitGame();
    }
}

// ── Game tick ─────────────────────────────────────────────────
static void _tickGame() {
    uint8_t held  = input_getMask();
    uint8_t fresh = input_getFreshMask();

    if (_paused) {
        _updatePause(fresh);
        return;
    }

    // Track ACTION press time for pause hold detection
    bool actionHeld = (held & (1 << BIT_ACTION)) != 0;
    if (fresh & (1 << BIT_ACTION)) {
        _actionPressTime = millis();
        _actionWasHeld   = true;
    }
    if (!actionHeld) {
        _actionWasHeld   = false;
        _actionPressTime = 0;
    }

    // Check if ACTION held long enough to pause
    if (_actionWasHeld && _actionPressTime > 0) {
        uint32_t elapsed = millis() - _actionPressTime;

        if (elapsed >= PAUSE_HOLD_MS) {
            _enterPause();
            _actionWasHeld   = false;
            _actionPressTime = 0;
            return;
        }

        // Show growing progress bar hint
        display_drawPauseHint(elapsed);
    }

    // Run game logic
    bool keepRunning = true;
    if (_activeGame->update) keepRunning = _activeGame->update();
    if (!_paused && _activeGame->draw) _activeGame->draw();

    if (!keepRunning) _exitGame();
}

// ── Engine init ───────────────────────────────────────────────
void engine_init() {
    save_init();
    display_init();
    audio_init();
    input_init();
    net_init();
    menu_init();
    display_drawSplash();
    delay(SPLASH_MS);
}

// ── Engine loop ───────────────────────────────────────────────
void engine_run() {
    while (true) {
        input_update();
        audio_update();
        net_update();

        uint8_t fresh = input_getFreshMask();
        Scene   scene = menu_currentScene();

        switch (scene) {

            case SCENE_MENU:
            case SCENE_HIGH_SCORE:
            case SCENE_MULTIPLAYER_SOON:
                menu_update(fresh);
                menu_draw();
                break;

            case SCENE_GAME:
                if (!_gameRunning) {
                    uint8_t idx = menu_getSelectedIndex();
                    if (idx < REGISTERED_GAME_COUNT)
                        _startGame(ALL_GAMES[idx]);
                }
                if (_gameRunning) _tickGame();
                break;

            case SCENE_PAUSED:
                // pause is handled inside _tickGame via _paused flag
                break;
        }

        delay(1);
    }
}
