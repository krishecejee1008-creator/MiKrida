#pragma once
#include "input.h"
#include "config.h"

#define MAX_LEN     (GRID_W * GRID_H)

typedef enum { STATE_ALIVE, STATE_DEAD } GameState;
typedef struct {
    int x = 0;
    int y = 0;
} Point;

typedef struct {
    Point     body[MAX_LEN];
    int       length;
    Direction dir;
    Direction nextDir;
    Point     food;
    Point     prevTail;
    int       score;
} SnakeGame;

void      snake_init(SnakeGame* g);
GameState snake_tick(SnakeGame* g);
void      snake_setDirection(SnakeGame* g, Direction dir);
