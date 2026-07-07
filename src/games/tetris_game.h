#pragma once
#include "mygames_sdk.h"

void tetris_init(void);
bool tetris_update(void);
void tetris_draw(void);
void tetris_deinit(void);

extern GameDescriptor tetris_game_descriptor;