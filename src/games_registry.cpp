#include "games_registry.h"

// ─────────────────────────────────────────────────────────────
//  DEVELOPER — ADD YOUR GAME HERE
//
//  STEP 1: #include "games/your_game.h"
//  STEP 2: Add &your_game_descriptor to ALL_GAMES[]
//  STEP 3: Increment REGISTERED_GAME_COUNT
// ─────────────────────────────────────────────────────────────

#include "games/snake_game.h"
#include "games/tetris_game.h"
#include "games/spaceshooter_game.h"
// #include "games/your_game.h"   <- ADD YOUR INCLUDE HERE

const GameDescriptor* ALL_GAMES[] = {
    &snake_descriptor,
    &tetris_game_descriptor,
    &space_game_descriptor,
    // &your_game_descriptor,     <- ADD YOUR DESCRIPTOR HERE
};

const uint8_t REGISTERED_GAME_COUNT = 3;
// Update the number above when you add/remove games   ^
