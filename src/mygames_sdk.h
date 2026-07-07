#pragma once
// ═══════════════════════════════════════════════════════
//  MyGames Console SDK v1.0
//  HOW TO BUILD YOUR OWN GAME:
//  1. Copy src/games/snake_game.cpp as template
//  2. Rename to your_game.cpp in src/games/
//  3. Create your_game.h declaring your GameDescriptor
//  4. Implement init, update, draw, deinit
//  5. Add to games_registry.cpp
//  6. Flash — your game appears in MyGames menu!
//  PAUSE: Hold ACTION 2s — handled automatically
// ═══════════════════════════════════════════════════════

#include <stdint.h>
#include <stdbool.h>

#define SDK_SCREEN_W    128
#define SDK_SCREEN_H     64
#define SDK_WHITE          1
#define SDK_BLACK          0

#define SDK_BTN_UP      (1 << 0)
#define SDK_BTN_DOWN    (1 << 1)
#define SDK_BTN_LEFT    (1 << 2)
#define SDK_BTN_RIGHT   (1 << 3)
#define SDK_BTN_ACTION  (1 << 4)

uint8_t  sdk_getButtons();
uint8_t  sdk_getFreshButtons();

void     sdk_clearScreen();
void     sdk_drawPixel  (int x,int y,uint8_t color);
void     sdk_drawLine   (int x0,int y0,int x1,int y1,uint8_t color);
void     sdk_drawRect   (int x,int y,int w,int h,uint8_t color);
void     sdk_fillRect   (int x,int y,int w,int h,uint8_t color);
void     sdk_drawCircle (int x,int y,int r,uint8_t color);
void     sdk_fillCircle (int x,int y,int r,uint8_t color);
void     sdk_drawHLine  (int x,int y,int w,uint8_t color);
void     sdk_drawVLine  (int x,int y,int h,uint8_t color);
void     sdk_drawText   (int x,int y,const char* text,uint8_t size,uint8_t color);
void     sdk_drawInt    (int x,int y,int value,uint8_t size,uint8_t color);
void     sdk_drawBitmap (int x,int y,const uint8_t* bmp,int w,int h,uint8_t color);
void     sdk_pushDisplay();

void     sdk_tone  (uint16_t freq,uint16_t durationMs);
void     sdk_noTone();

void     sdk_saveInt(const char* ns,const char* key,int value);
int      sdk_loadInt(const char* ns,const char* key,int defaultVal);
void     sdk_saveStr(const char* ns,const char* key,const char* value);
void     sdk_loadStr(const char* ns,const char* key,char* out,int maxLen,const char* defaultVal);

uint32_t sdk_millis();
int      sdk_random(int minVal,int maxVal);

typedef struct {
    const char*    name;
    const char*    description;
    const uint8_t* icon;
    void (*init)  (void);
    bool (*update)(void);
    void (*draw)  (void);
    void (*deinit)(void);
} GameDescriptor;
