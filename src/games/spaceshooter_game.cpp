#include "spaceshooter_game.h"
#include <string.h>
#include <math.h>

#define MAX_LASERS          8
#define MAX_ENEMY_LASERS    4
#define COLS                8
#define ROWS                3
#define MAX_ENEMIES         (COLS * ROWS)

#define PLAYER_Y            54
#define SHIP_W              7
#define SHIP_H              5
#define ENEMY_W             6
#define ENEMY_H             4
#define POWERUP_W           4
#define POWERUP_H           4

#define PATTERN_MARCH       0
#define PATTERN_WAVE        1
#define PATTERN_DIVE        2

#define WEAPON_STANDARD     0
#define WEAPON_MULTICANNON  1

typedef struct {
    int x, y;
    bool active;
} Entity;

static int player_x;
static Entity lasers[MAX_LASERS];
static Entity enemy_lasers[MAX_ENEMY_LASERS];
static Entity enemies[MAX_ENEMIES];

// Power-up Tracking
static Entity active_powerup;
static int player_weapon_type;

static int enemy_direction; 
static uint32_t last_enemy_move;
static uint32_t enemy_move_interval;
static uint32_t last_fire_time;
static uint32_t last_enemy_fire_time;

static bool game_over;
static bool victory;
static int score;

static int current_level;
static bool level_cleared;
static uint32_t level_clear_time;

static int player_lives;
static uint32_t respawn_flash_time;
static bool is_invincible;

// Destruction Animation Variables
static bool is_destroying;
static uint32_t destruction_start_time;
static int destruction_radius;

static int active_pattern;
static uint32_t wave_tick_count;

static const uint8_t player_bmp[] = {
    0x08, 0x1C, 0x1C, 0x7F, 0x55  
};

static const uint8_t enemy_bmp[] = {
    0x33, 0x3F, 0x1E, 0x2D  
};

// 4x4 Power-up "M" (Multi-cannon) Bitmap
static const uint8_t powerup_bmp[] = {
    0x90, 0xF0, 0x90, 0x90 
};

static void spawn_enemies() {
    wave_tick_count = 0;
    active_powerup.active = false;
    
    if (current_level % 3 == 1)      active_pattern = PATTERN_MARCH;
    else if (current_level % 3 == 2) active_pattern = PATTERN_WAVE;
    else                             active_pattern = PATTERN_DIVE;

    enemy_move_interval = 400 - (current_level * 8);
    if (enemy_move_interval < 60) enemy_move_interval = 60;

    int base_start_y = 6 + ((current_level / 5) * 2);
    if (base_start_y > 16) base_start_y = 16; 

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int index = (r * COLS) + c;
            enemies[index].active = true;
            
            if (active_pattern == PATTERN_WAVE) {
                enemies[index].x = 4 + (c * 15);
                enemies[index].y = 8 + (r * 6);
            } 
            else if (active_pattern == PATTERN_DIVE) {
                enemies[index].x = 16 + (c * 12);
                enemies[index].y = 2 + (r * 5) + (c * 2); 
            } 
            else {
                enemies[index].x = 10 + (c * 14);
                enemies[index].y = base_start_y + (r * 6);
            }
        }
    }
}

static void trigger_destruction() {
    is_destroying = true;
    destruction_start_time = sdk_millis();
    destruction_radius = 1;
    sdk_tone(60, 500); 
}

static void handle_player_hit() {
    if (is_invincible || is_destroying) return; 

    player_lives--;
    player_weapon_type = WEAPON_STANDARD; // Strip all power-ups on injury

    if (player_lives <= 0) {
        trigger_destruction();
    } else {
        is_invincible = true;
        respawn_flash_time = sdk_millis();
        
        // Push any low-hanging threats backward
        for (int i = 0; i < MAX_ENEMIES; i++) {
            if (enemies[i].active && enemies[i].y > 6) enemies[i].y -= 6;
        }
        for (int i = 0; i < MAX_LASERS; i++) lasers[i].active = false;
        for (int i = 0; i < MAX_ENEMY_LASERS; i++) enemy_lasers[i].active = false;
    }
}

void space_init(void) {
    player_x = (SDK_SCREEN_W / 2) - (SHIP_W / 2);
    score = 0;
    current_level = 1;
    player_lives = 3; 
    player_weapon_type = WEAPON_STANDARD;
    game_over = false;
    victory = false;
    level_cleared = false;
    is_invincible = false;
    is_destroying = false;
    enemy_direction = 1;
    last_enemy_move = sdk_millis();
    last_fire_time = 0;
    last_enemy_fire_time = sdk_millis();

    for (int i = 0; i < MAX_LASERS; i++) lasers[i].active = false;
    for (int i = 0; i < MAX_ENEMY_LASERS; i++) enemy_lasers[i].active = false;
    spawn_enemies();
}

bool space_update(void) {
    if (game_over || victory) {
        if (sdk_getFreshButtons() & SDK_BTN_ACTION) space_init();
        return true;
    }

    // Process Destruction Animation Delay before breaking into Game Over
    if (is_destroying) {
        uint32_t elapsed = sdk_millis() - destruction_start_time;
        destruction_radius = 1 + (elapsed / 25);
        if (elapsed >= 600) {
            is_destroying = false;
            game_over = true;
        }
        return true;
    }

    if (level_cleared) {
        if (sdk_millis() - level_clear_time >= 2000) {
            level_cleared = false;
            spawn_enemies(); 
            for (int i = 0; i < MAX_LASERS; i++) lasers[i].active = false; 
            for (int i = 0; i < MAX_ENEMY_LASERS; i++) enemy_lasers[i].active = false;
        }
        return true;
    }

    if (is_invincible && (sdk_millis() - respawn_flash_time >= 1500)) {
        is_invincible = false;
    }

    uint8_t held = sdk_getButtons();
    uint8_t fresh = sdk_getFreshButtons();

    if (held & SDK_BTN_LEFT) {
        player_x -= 2;
        if (player_x < 0) player_x = 0;
    }
    if (held & SDK_BTN_RIGHT) {
        player_x += 2;
        if (player_x > SDK_SCREEN_W - SHIP_W) player_x = SDK_SCREEN_W - SHIP_W;
    }

    // Player Firing Matrix (Handles standard vs multicannon paths)
    if ((held & SDK_BTN_ACTION) && (sdk_millis() - last_fire_time >= 300)) {
        int launched = 0;
        for (int i = 0; i < MAX_LASERS; i++) {
            if (!lasers[i].active) {
                if (player_weapon_type == WEAPON_MULTICANNON) {
                    if (launched == 0) { lasers[i].x = player_x + (SHIP_W / 2); lasers[i].y = PLAYER_Y - 2; lasers[i].active = true; launched++; }
                    else if (launched == 1) { lasers[i].x = player_x - 1; lasers[i].y = PLAYER_Y; lasers[i].active = true; launched++; }
                    else if (launched == 2) { lasers[i].x = player_x + SHIP_W + 1; lasers[i].y = PLAYER_Y; lasers[i].active = true; launched++; break; }
                } else {
                    lasers[i].x = player_x + (SHIP_W / 2);
                    lasers[i].y = PLAYER_Y - 2;
                    lasers[i].active = true;
                    break;
                }
            }
        }
        sdk_tone(880, 12);
        last_fire_time = sdk_millis();
    }

    // Animate Player Lasers
    for (int i = 0; i < MAX_LASERS; i++) {
        if (lasers[i].active) {
            lasers[i].y -= 3;
            if (lasers[i].y < 0) lasers[i].active = false;
        }
    }

    // Animate Falling Power-ups
    if (active_powerup.active) {
        active_powerup.y += 1;
        if (active_powerup.y > SDK_SCREEN_H) {
            active_powerup.active = false;
        }
        // Collision Detection: Player absorbs Power-up
        else if (active_powerup.x + POWERUP_W >= player_x && active_powerup.x <= player_x + SHIP_W &&
                 active_powerup.y + POWERUP_H >= PLAYER_Y && active_powerup.y <= PLAYER_Y + SHIP_H) {
            active_powerup.active = false;
            player_weapon_type = WEAPON_MULTICANNON;
            sdk_tone(1200, 100);
        }
    }

    // Enemy Weapon Engine (Randomly picks an active enemy to attack)
    uint32_t attack_delay = 1200 - (current_level * 50);
    if (attack_delay < 400) attack_delay = 400;

    if (sdk_millis() - last_enemy_fire_time >= attack_delay) {
        int lucky_index = sdk_random(0, MAX_ENEMIES);
        if (enemies[lucky_index].active && enemies[lucky_index].y < PLAYER_Y - 15) {
            for (int i = 0; i < MAX_ENEMY_LASERS; i++) {
                if (!enemy_lasers[i].active) {
                    enemy_lasers[i].x = enemies[lucky_index].x + (ENEMY_W / 2);
                    enemy_lasers[i].y = enemies[lucky_index].y + ENEMY_H;
                    enemy_lasers[i].active = true;
                    break;
                }
            }
        }
        last_enemy_fire_time = sdk_millis();
    }

    // Animate Enemy Projectiles
    for (int i = 0; i < MAX_ENEMY_LASERS; i++) {
        if (enemy_lasers[i].active) {
            enemy_lasers[i].y += 2;
            if (enemy_lasers[i].y > SDK_SCREEN_H) {
                enemy_lasers[i].active = false;
            }
            // Collision Detection: Enemy hits Player
            else if (enemy_lasers[i].x >= player_x && enemy_lasers[i].x <= player_x + SHIP_W &&
                     enemy_lasers[i].y >= PLAYER_Y && enemy_lasers[i].y <= PLAYER_Y + SHIP_H) {
                enemy_lasers[i].active = false;
                handle_player_hit();
            }
        }
    }

    // Procedural Swarm Logic Move Blocks
    if (sdk_millis() - last_enemy_move >= enemy_move_interval) {
        wave_tick_count++;

        if (active_pattern == PATTERN_WAVE) {
            for (int i = 0; i < MAX_ENEMIES; i++) {
                if (!enemies[i].active) continue;
                enemies[i].x += (int)(sin((wave_tick_count + i) * 0.4f) * 2.5f);
                enemies[i].y += 1; 

                if (enemies[i].x < 2) enemies[i].x = 2;
                if (enemies[i].x > SDK_SCREEN_W - ENEMY_W - 2) enemies[i].x = SDK_SCREEN_W - ENEMY_W - 2;
                if (enemies[i].y >= PLAYER_Y - ENEMY_H) handle_player_hit();
            }
        } 
        else if (active_pattern == PATTERN_DIVE) {
            for (int i = 0; i < MAX_ENEMIES; i++) {
                if (!enemies[i].active) continue;
                enemies[i].y += 2; 
                if (wave_tick_count % 2 == 0) enemies[i].x += 1;
                else                          enemies[i].x -= 1;

                if (enemies[i].y >= PLAYER_Y - ENEMY_H) {
                    handle_player_hit();
                    enemies[i].y = 2; 
                }
            }
        } 
        else {
            bool shift_down = false;
            for (int i = 0; i < MAX_ENEMIES; i++) {
                if (!enemies[i].active) continue;
                int next_x = enemies[i].x + (enemy_direction * 3);
                if (next_x < 2 || next_x > SDK_SCREEN_W - ENEMY_W - 2) { shift_down = true; break; }
            }

            if (shift_down) {
                enemy_direction *= -1;
                for (int i = 0; i < MAX_ENEMIES; i++) {
                    if (!enemies[i].active) continue;
                    enemies[i].y += 3;
                    if (enemies[i].y >= PLAYER_Y - ENEMY_H) handle_player_hit();
                }
            } else {
                for (int i = 0; i < MAX_ENEMIES; i++) {
                    if (!enemies[i].active) continue;
                    enemies[i].x += enemy_direction * 3;
                }
            }
        }
        last_enemy_move = sdk_millis();
    }

    // Structural Laser Collision Logics
    bool enemies_remain = false;
    for (int e = 0; e < MAX_ENEMIES; e++) {
        if (!enemies[e].active) continue;
        enemies_remain = true;

        for (int l = 0; l < MAX_LASERS; l++) {
            if (!lasers[l].active) continue;

            if (lasers[l].x >= enemies[e].x && lasers[l].x <= enemies[e].x + ENEMY_W &&
                lasers[l].y >= enemies[e].y && lasers[l].y <= enemies[e].y + ENEMY_H) {
                
                lasers[l].active = false;
                enemies[e].active = false;
                score += 30 * current_level;
                sdk_tone(150, 25);
                
                // 15% Chance to drop a weapon upgrade power-up
                if (!active_powerup.active && sdk_random(0, 100) < 15) {
                    active_powerup.x = enemies[e].x;
                    active_powerup.y = enemies[e].y;
                    active_powerup.active = true;
                }
                break;
            }
        }
    }

    if (!enemies_remain) {
        if (current_level >= 100) {
            victory = true; 
        } else {
            current_level++; 
            level_cleared = true;
            level_clear_time = sdk_millis();
            sdk_tone(1200, 200); 
        }
    }

    return true;
}

void space_draw(void) {
    sdk_clearScreen();

    // Draw Score and Status HUD
    sdk_drawText(2, 2, "LVL:", 1, SDK_WHITE);
    sdk_drawInt(22, 2, current_level, 1, SDK_WHITE);
    sdk_drawText(46, 2, "SCORE:", 1, SDK_WHITE);
    sdk_drawInt(82, 2, score, 1, SDK_WHITE);
    sdk_drawText(104, 2, "H:", 1, SDK_WHITE);
    sdk_drawInt(116, 2, player_lives, 1, SDK_WHITE);

    // Render Spaceship or Destruction Shockwave
    if (is_destroying) {
        sdk_drawCircle(player_x + (SHIP_W / 2), PLAYER_Y + (SHIP_H / 2), destruction_radius, SDK_WHITE);
        if (destruction_radius > 4) {
            sdk_drawCircle(player_x + (SHIP_W / 2), PLAYER_Y + (SHIP_H / 2), destruction_radius - 3, SDK_WHITE);
        }
    } 
    else {
        if (!is_invincible || ((sdk_millis() / 100) % 2 == 0)) {
            sdk_drawBitmap(player_x, PLAYER_Y, player_bmp, SHIP_W, SHIP_H, SDK_WHITE);
        }
    }

    // Render Laser Lines
    for (int i = 0; i < MAX_LASERS; i++) {
        if (lasers[i].active) sdk_drawVLine(lasers[i].x, lasers[i].y, 3, SDK_WHITE);
    }

    // Render Enemy Laser Lines
    for (int i = 0; i < MAX_ENEMY_LASERS; i++) {
        if (enemy_lasers[i].active) sdk_drawVLine(enemy_lasers[i].x, enemy_lasers[i].y, 3, SDK_WHITE);
    }

    // Render Floating Powerup Items
    if (active_powerup.active) {
        sdk_drawBitmap(active_powerup.x, active_powerup.y, powerup_bmp, POWERUP_W, POWERUP_H, SDK_WHITE);
    }

    // Render Multilayer Enemy Formation Swarm
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].active) {
            sdk_drawBitmap(enemies[i].x, enemies[i].y, enemy_bmp, ENEMY_W, ENEMY_H, SDK_WHITE);
        }
    }

    if (level_cleared) {
        sdk_fillRect(10, 20, 108, 24, SDK_BLACK);
        sdk_drawRect(10, 20, 108, 24, SDK_WHITE);
        sdk_drawText(22, 28, "STAGE CLEARED!", 1, SDK_WHITE);
    }

    if (game_over) {
        sdk_fillRect(20, 16, 88, 26, SDK_BLACK);
        sdk_drawRect(20, 16, 88, 26, SDK_WHITE);
        sdk_drawText(36, 20, "GAME OVER", 1, SDK_WHITE);
        sdk_drawText(24, 30, "Action to Retry", 1, SDK_WHITE);
    } else if (victory) {
        sdk_fillRect(10, 16, 108, 30, SDK_BLACK);
        sdk_drawRect(10, 16, 108, 30, SDK_WHITE);
        sdk_drawText(16, 20, "100 STAGES CLEARED", 1, SDK_WHITE);
        sdk_drawText(22, 32, "GALACTIC CHAMPION!", 1, SDK_WHITE);
    }

    sdk_pushDisplay();
}

void space_deinit(void) {
    sdk_noTone();
}

GameDescriptor space_game_descriptor = {
    "Space Shooter",
    "Defend the galaxy from invaders",
    nullptr,
    space_init,
    space_update,
    space_draw,
    space_deinit
};