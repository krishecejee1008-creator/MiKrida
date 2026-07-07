#include "menu.h"
#include "config.h"
#include "display.h"
#include "audio.h"
#include "save.h"
#include "sprites.h"
#include "games_registry.h"
#include <Arduino.h>

extern Adafruit_SSD1306 oled;

static Scene   _scene      = SCENE_MENU;
static uint8_t _sel        = 0;
static bool    _needRedraw = true;

// Extra items appended after game list
#define EXTRA_MULTIPLAYER  0
#define EXTRA_HIGH_SCORE   1
#define EXTRA_COUNT        2

static uint8_t _totalItems() {
    return REGISTERED_GAME_COUNT + EXTRA_COUNT;
}

static void _drawMenu() {
    oled.clearDisplay();
    oled.setTextColor(WHITE);

    // Header bar
    oled.fillRect(0, 0, SCREEN_W, 12, WHITE);
    oled.setTextColor(BLACK);
    oled.setTextSize(1);
    oled.setCursor(34, 2);
    oled.print(CONSOLE_NAME);
    oled.setTextColor(WHITE);

    uint8_t total = _totalItems();

    // Preview icon (right side)
    const uint8_t* icon = icon_default;
    if (_sel < REGISTERED_GAME_COUNT) {
        icon = ALL_GAMES[_sel]->icon ? ALL_GAMES[_sel]->icon : icon_default;
    } else {
        uint8_t extra = _sel - REGISTERED_GAME_COUNT;
        if (extra == EXTRA_MULTIPLAYER) icon = icon_multi;
        if (extra == EXTRA_HIGH_SCORE)  icon = icon_trophy;
    }
    oled.drawBitmap(108, 14, icon, 16, 16, WHITE);
    oled.drawRect(106, 12, 20, 20, WHITE);

    // List — show up to 3 items, scroll window around selection
    uint8_t startIdx = 0;
    if (_sel >= 3) startIdx = _sel - 2;
    if (startIdx + 3 > total) startIdx = total > 3 ? total - 3 : 0;

    for (uint8_t i = 0; i < 3 && (startIdx + i) < total; i++) {
        uint8_t idx = startIdx + i;
        uint8_t y   = 14 + i * 14;
        const char* name;
        if (idx < REGISTERED_GAME_COUNT)
            name = ALL_GAMES[idx]->name;
        else {
            uint8_t e = idx - REGISTERED_GAME_COUNT;
            name = (e == EXTRA_MULTIPLAYER) ? "Multiplayer" : "High Score";
        }

        if (idx == _sel) {
            oled.fillRect(0, y-1, 100, 12, WHITE);
            oled.setTextColor(BLACK);
            oled.setCursor(3, y); oled.print(">");
            oled.setCursor(12, y); oled.print(name);
            oled.setTextColor(WHITE);
        } else {
            oled.setCursor(12, y); oled.print(name);
        }
    }

    // Description bar at bottom
    oled.drawFastHLine(0, 56, 128, WHITE);
    oled.setTextSize(1);
    oled.setCursor(2, 57);
    if (_sel < REGISTERED_GAME_COUNT)
        oled.print(ALL_GAMES[_sel]->description);
    else {
        uint8_t e = _sel - REGISTERED_GAME_COUNT;
        if (e == EXTRA_MULTIPLAYER) oled.print("2-Player ESP-NOW");
        else                        oled.printf("Best: %d", save_getHighScore());
    }

    oled.display();
}

static void _drawHighScore() {
    oled.clearDisplay(); oled.setTextColor(WHITE);
    oled.fillRect(0, 0, SCREEN_W, 12, WHITE);
    oled.setTextColor(BLACK);
    oled.setTextSize(1); oled.setCursor(28, 2);
    oled.print("High Score");
    oled.setTextColor(WHITE);
    oled.drawBitmap(56, 14, icon_trophy, 16, 16, WHITE);
    oled.setTextSize(2);
    int hs = save_getHighScore();
    int digits = (hs == 0) ? 1 : (int)log10f((float)hs) + 1;
    oled.setCursor((SCREEN_W - digits * 12) / 2, 34);
    oled.print(hs);
    oled.setTextSize(1);
    oled.setCursor(4, 56); oled.print("LEFT = Back");
    oled.display();
}

void menu_init() {
    _scene      = SCENE_MENU;
    _sel        = 0;
    _needRedraw = true;
}

void menu_goTo(Scene s) {
    _scene      = s;
    _needRedraw = true;
}

Scene menu_currentScene() { return _scene; }

void menu_onGameExit() {
    menu_goTo(SCENE_MENU);
}

void menu_update(uint8_t freshMask) {
    uint8_t total = _totalItems();

    if (_scene == SCENE_MENU) {
        if (freshMask & (1 << BIT_UP)) {
            if (_sel > 0) { _sel--; _needRedraw = true; audio_sfx_menu(); }
        }
        if (freshMask & (1 << BIT_DOWN)) {
            if (_sel < total - 1) { _sel++; _needRedraw = true; audio_sfx_menu(); }
        }
        if (freshMask & (1 << BIT_ACTION)) {
            audio_sfx_start();
            if (_sel < REGISTERED_GAME_COUNT) {
                menu_goTo(SCENE_GAME);
            } else {
                uint8_t e = _sel - REGISTERED_GAME_COUNT;
                if (e == EXTRA_MULTIPLAYER) menu_goTo(SCENE_MULTIPLAYER_SOON);
                if (e == EXTRA_HIGH_SCORE)  menu_goTo(SCENE_HIGH_SCORE);
            }
        }
    }
    else if (_scene == SCENE_HIGH_SCORE || _scene == SCENE_MULTIPLAYER_SOON) {
        if (freshMask & (1 << BIT_LEFT)) {
            audio_sfx_menu();
            menu_goTo(SCENE_MENU);
        }
    }
}

void menu_draw() {
    if (!_needRedraw) return;
    _needRedraw = false;
    if (_scene == SCENE_MENU)             _drawMenu();
    if (_scene == SCENE_HIGH_SCORE)       _drawHighScore();
    if (_scene == SCENE_MULTIPLAYER_SOON) display_drawComingSoon("Multiplayer");
}
uint8_t menu_getSelectedIndex() { return _sel; }
