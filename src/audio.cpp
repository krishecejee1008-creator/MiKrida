#include "audio.h"
#include "config.h"
#include <Arduino.h>

struct Note { uint16_t freq; uint16_t ms; };

static uint16_t      _freq      = 0;
static uint16_t      _duration  = 0;
static unsigned long _startTime = 0;
static bool          _playing   = false;
static Note          _seqBuf[8];
static uint8_t       _seqLen    = 0;
static uint8_t       _seqIdx    = 0;
static bool          _inSeq     = false;

static void _playNote(uint16_t freq, uint16_t ms) {
    if (freq == 0) { ledcWrite(PWM_CHANNEL, 0); }
    else {
        ledcSetup(PWM_CHANNEL, freq, PWM_RESOLUTION);
        ledcAttachPin(PIN_BUZZER, PWM_CHANNEL);
        ledcWrite(PWM_CHANNEL, 128);
    }
    _freq = freq; _duration = ms;
    _startTime = millis(); _playing = true;
}

static void _startSeq(const Note* notes, uint8_t len) {
    memcpy(_seqBuf, notes, len * sizeof(Note));
    _seqLen = len; _seqIdx = 0; _inSeq = true;
    _playNote(_seqBuf[0].freq, _seqBuf[0].ms);
}

void audio_init() {
    ledcSetup(PWM_CHANNEL, 440, PWM_RESOLUTION);
    ledcAttachPin(PIN_BUZZER, PWM_CHANNEL);
    ledcWrite(PWM_CHANNEL, 0);
}

void audio_update() {
    if (!_playing) return;
    if (millis() - _startTime >= _duration) {
        ledcWrite(PWM_CHANNEL, 0);
        _playing = false;
        if (_inSeq) {
            _seqIdx++;
            if (_seqIdx < _seqLen)
                _playNote(_seqBuf[_seqIdx].freq, _seqBuf[_seqIdx].ms);
            else _inSeq = false;
        }
    }
}

void audio_tone(uint16_t freq, uint16_t durationMs) {
    _inSeq = false; _playNote(freq, durationMs);
}
void audio_stop() {
    ledcWrite(PWM_CHANNEL, 0); _playing = false; _inSeq = false;
}

void audio_sfx_eat() {
    static const Note n[] = { {880,40},{1320,50} };
    _startSeq(n, 2);
}
void audio_sfx_die() {
    static const Note n[] = { {440,80},{330,80},{220,200} };
    _startSeq(n, 3);
}
void audio_sfx_menu()        { audio_tone(750, 30); }
void audio_sfx_start() {
    static const Note n[] = { {523,80},{659,80},{784,120} };
    _startSeq(n, 3);
}
void audio_sfx_pause() {
    static const Note n[] = { {784,60},{523,80} };
    _startSeq(n, 2);
}
void audio_sfx_resume() {
    static const Note n[] = { {523,60},{784,80} };
    _startSeq(n, 2);
}
void audio_sfx_coming_soon() {
    static const Note n[] = { {300,60},{200,120} };
    _startSeq(n, 2);
}
