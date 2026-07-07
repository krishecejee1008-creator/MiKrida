#include "save.h"
#include <Preferences.h>

static Preferences _prefs;
static int         _hiScore = 0;

void save_init() {
    _prefs.begin("mygames", true);
    _hiScore = _prefs.getInt("hi_snake", 0);
    _prefs.end();
    Serial.printf("[save] High score: %d\n", _hiScore);
}
int  save_getHighScore()     { return _hiScore; }
bool save_isNewRecord(int s) { return s > _hiScore; }

void save_setHighScore(int score) {
    if (score <= _hiScore) return;
    _hiScore = score;
    _prefs.begin("mygames", false);
    _prefs.putInt("hi_snake", _hiScore);
    _prefs.end();
    Serial.printf("[save] New record: %d\n", _hiScore);
}
void save_reset() {
    _prefs.begin("mygames", false);
    _prefs.clear();
    _prefs.end();
    _hiScore = 0;
}
