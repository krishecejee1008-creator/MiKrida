#include "snake_logic.h"
#include <Arduino.h>

static void _spawnFood(SnakeGame* g) {
    Point candidate; bool occupied;
    do {
        candidate.x = random(0, GRID_W);
        candidate.y = random(0, GRID_H);
        occupied = false;
        for (int i = 0; i < g->length; i++)
            if (g->body[i].x == candidate.x && g->body[i].y == candidate.y)
                { occupied = true; break; }
    } while (occupied);
    g->food = candidate;
}

void snake_init(SnakeGame* g) {
    g->length  = 3;
    
    g->dir     = DIR_RIGHT;
    g->nextDir = DIR_RIGHT;
    g->score   = 0;
    g->prevTail.x = -1;    // ← fix
    g->prevTail.y = -1;    // ← fix

    for (int i = 0; i < MAX_LEN; i++) {
        g->body[i].x = -1;
        g->body[i].y = -1;
    }

    g->body[0].x = GRID_W/2;
    g->body[0].y = GRID_H/2;
    g->body[1].x = GRID_W/2 - 1;
    g->body[1].y = GRID_H/2;
    g->body[2].x = GRID_W/2 - 2;
    g->body[2].y = GRID_H/2;
    
    randomSeed(esp_random());
    _spawnFood(g);
}

void snake_setDirection(SnakeGame* g, Direction dir) {
    if (dir == DIR_UP    && g->dir == DIR_DOWN)  return;
    if (dir == DIR_DOWN  && g->dir == DIR_UP)    return;
    if (dir == DIR_LEFT  && g->dir == DIR_RIGHT) return;
    if (dir == DIR_RIGHT && g->dir == DIR_LEFT)  return;
    g->nextDir = dir;
}

GameState snake_tick(SnakeGame* g) {
    // Apply direction
    g->dir = g->nextDir;

    // Calculate new head
    Point newHead = g->body[0];
    switch (g->dir) {
        case DIR_UP:    newHead.y--; break;
        case DIR_DOWN:  newHead.y++; break;
        case DIR_LEFT:  newHead.x--; break;
        case DIR_RIGHT: newHead.x++; break;
        default: break;
    }

    // Wall collision
    if (newHead.x < 0 || newHead.x >= GRID_W ||
        newHead.y < 0 || newHead.y >= GRID_H)
        return STATE_DEAD;

    // Self collision — check against all but last segment
    // (last segment will move away this tick)
    for (int i = 0; i < g->length - 1; i++)
        if (g->body[i].x == newHead.x &&
            g->body[i].y == newHead.y)
            return STATE_DEAD;

    // Check food
    bool ate = (newHead.x == g->food.x &&
                newHead.y == g->food.y);

    // Save the tail tip BEFORE shifting — this is what gets erased
    g->prevTail = g->body[g->length - 1];

    // Shift body — move every segment forward one position
    // Start from the back going forward
    if (ate) {
        // Grow: extend array by 1, shift all segments
        if (g->length < MAX_LEN) {
            g->length++;
        }
        for (int i = g->length - 1; i > 0; i--)
            g->body[i] = g->body[i - 1];
        // When growing, prevTail should NOT be erased
        // Set it to an off-screen position so erase does nothing
        g->prevTail.x = -1;
g->prevTail.y = -1;
    } else {
        // No growth: shift body, last segment disappears
        for (int i = g->length - 1; i > 0; i--)
            g->body[i] = g->body[i - 1];
        // prevTail already saved above — it will be erased
    }

    // Place new head
    g->body[0] = newHead;

    // Handle food
    if (ate) {
        g->score++;
        _spawnFood(g);
    }

    return STATE_ALIVE;
}