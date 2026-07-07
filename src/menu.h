#pragma once
#include <stdint.h>

typedef enum {
    SCENE_MENU = 0,
    SCENE_GAME,
    SCENE_PAUSED,
    SCENE_MULTIPLAYER_SOON,
    SCENE_HIGH_SCORE,
} Scene;

void  menu_init();
void  menu_update(uint8_t freshMask);
void  menu_draw();
Scene menu_currentScene();
void  menu_goTo(Scene s);

// Called by engine when a game finishes
void  menu_onGameExit();
uint8_t menu_getSelectedIndex();
