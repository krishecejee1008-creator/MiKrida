#include "mygames_sdk.h"
#include "input.h"
#include "audio.h"
#include <Arduino.h>
#include <Preferences.h>
#include <Adafruit_SSD1306.h>

extern Adafruit_SSD1306 oled;

uint8_t sdk_getButtons()      { return input_getMask(); }
uint8_t sdk_getFreshButtons() { return input_getFreshMask(); }

void sdk_clearScreen()                        { oled.clearDisplay(); }
void sdk_pushDisplay()                        { oled.display(); }
void sdk_drawPixel(int x,int y,uint8_t c)     { oled.drawPixel(x,y,c); }
void sdk_drawLine(int x0,int y0,int x1,int y1,uint8_t c){ oled.drawLine(x0,y0,x1,y1,c); }
void sdk_drawRect(int x,int y,int w,int h,uint8_t c)    { oled.drawRect(x,y,w,h,c); }
void sdk_fillRect(int x,int y,int w,int h,uint8_t c)    { oled.fillRect(x,y,w,h,c); }
void sdk_drawCircle(int x,int y,int r,uint8_t c)        { oled.drawCircle(x,y,r,c); }
void sdk_fillCircle(int x,int y,int r,uint8_t c)        { oled.fillCircle(x,y,r,c); }
void sdk_drawHLine(int x,int y,int w,uint8_t c)         { oled.drawFastHLine(x,y,w,c); }
void sdk_drawVLine(int x,int y,int h,uint8_t c)         { oled.drawFastVLine(x,y,h,c); }
void sdk_drawBitmap(int x,int y,const uint8_t* b,int w,int h,uint8_t c){ oled.drawBitmap(x,y,b,w,h,c); }

void sdk_drawText(int x,int y,const char* text,uint8_t size,uint8_t color){
    oled.setTextSize(size); oled.setTextColor(color);
    oled.setCursor(x,y); oled.print(text);
}
void sdk_drawInt(int x,int y,int value,uint8_t size,uint8_t color){
    oled.setTextSize(size); oled.setTextColor(color);
    oled.setCursor(x,y); oled.print(value);
}

void sdk_tone(uint16_t freq,uint16_t ms){ audio_tone(freq,ms); }
void sdk_noTone()                       { audio_stop(); }

static Preferences _p;
void sdk_saveInt(const char* ns,const char* key,int v){
    _p.begin(ns,false); _p.putInt(key,v); _p.end();
}
int sdk_loadInt(const char* ns,const char* key,int def){
    _p.begin(ns,true); int v=_p.getInt(key,def); _p.end(); return v;
}
void sdk_saveStr(const char* ns,const char* key,const char* v){
    _p.begin(ns,false); _p.putString(key,v); _p.end();
}
void sdk_loadStr(const char* ns,const char* key,char* out,int maxLen,const char* def){
    _p.begin(ns,true);
    String s=_p.getString(key,def); _p.end();
    strncpy(out,s.c_str(),maxLen-1); out[maxLen-1]='\0';
}

uint32_t sdk_millis()              { return (uint32_t)millis(); }
int sdk_random(int minV,int maxV)  { return minV+(int)(random(maxV-minV)); }
