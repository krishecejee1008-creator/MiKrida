#pragma once
#include <stdint.h>

void save_init();
int  save_getHighScore();
void save_setHighScore(int score);
bool save_isNewRecord(int score);
void save_reset();
