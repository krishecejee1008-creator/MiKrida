#pragma once

// ── Display ───────────────────────────────────────────────────
#define PIN_SDA             21
#define PIN_SCL             22
#define OLED_ADDR           0x3C
#define SCREEN_W            128
#define SCREEN_H            64

// ── Grid (4px cells → 32×16 grid) ────────────────────────────
#define CELL                4
#define GRID_W              (SCREEN_W / CELL)
#define GRID_H              (SCREEN_H / CELL)

// ── Buttons (5 buttons, active LOW, internal pull-up) ─────────
// Dev board and custom PCB share same GPIOs
#define BTN_UP              32
#define BTN_DOWN            33
#define BTN_LEFT            14
#define BTN_RIGHT           27
#define BTN_ACTION          26      // confirm / pause (held)
#define BTN_COUNT           5

// Bit positions in button mask
#define BIT_UP              0
#define BIT_DOWN            1
#define BIT_LEFT            2
#define BIT_RIGHT           3
#define BIT_ACTION          4

// ── Audio ─────────────────────────────────────────────────────
#define PIN_BUZZER          18
#define PWM_CHANNEL         0
#define PWM_RESOLUTION      8

// ── Console identity ──────────────────────────────────────────
#define CONSOLE_NAME        "MiKrida"
#define CONSOLE_VERSION     "v1.0.0"
#define CONSOLE_AUTHOR      "Krishna"

// ── Game registry ─────────────────────────────────────────────
#define MAX_GAMES           8

// ── Timing ────────────────────────────────────────────────────
#define SPLASH_MS           1500
#define PAUSE_HOLD_MS       2000    // hold ACTION to open pause menu
#define GAME_OVER_SHOW_MS   2500

// ── Snake defaults ────────────────────────────────────────────
#define SNAKE_SPEED_INIT    150
#define SNAKE_SPEED_MIN     60
#define SNAKE_SPEED_STEP    5

// ── Multiplayer (flip to 1 when PCB is ready) ─────────────────
#define MULTIPLAYER_READY   0
