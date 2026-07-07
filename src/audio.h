#pragma once
#include <stdint.h>

void audio_init();
void audio_update();

void audio_sfx_eat();
void audio_sfx_die();
void audio_sfx_menu();
void audio_sfx_start();
void audio_sfx_pause();
void audio_sfx_resume();
void audio_sfx_coming_soon();

void audio_tone(uint16_t freq, uint16_t durationMs);
void audio_stop();
