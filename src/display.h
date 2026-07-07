#pragma once
#include "snake_logic.h"
#include <Adafruit_SSD1306.h>

extern Adafruit_SSD1306 oled;

void display_init();
void display_clearFull();
void display_drawSnakeFull(const SnakeGame* g);
void display_drawSnakeDelta(const SnakeGame* g);
void display_drawGameOver(int score, bool newRecord, int hiScore);
void display_drawSplash();
void display_drawComingSoon(const char* featureName);
void display_drawPauseMenu(uint8_t sel);
void display_drawPauseHint(uint32_t heldMs);
