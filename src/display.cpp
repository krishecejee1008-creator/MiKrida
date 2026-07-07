#include "display.h"
#include "config.h"
#include "sprites.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 oled(SCREEN_W, SCREEN_H, &Wire, -1);

static inline void _spr(int gx,int gy,const uint8_t* s,uint16_t c){
    oled.drawBitmap(gx*CELL,gy*CELL,s,8,8,c);
}
// Change CELL-1 to CELL so it clears the full sprite area cleanly
static inline void _cell(int gx, int gy, uint16_t c){
    oled.fillRect(gx * CELL, gy * CELL, CELL, CELL, c);
}

void display_init(){
    Wire.begin(PIN_SDA,PIN_SCL);
    Wire.setClock(400000);
    if(!oled.begin(SSD1306_SWITCHCAPVCC,OLED_ADDR)){
        Serial.println("[display] SSD1306 not found");
        while(true);
    }
    oled.clearDisplay();oled.display();
    Serial.println("[display] OK");
}

void display_clearFull(){oled.clearDisplay();oled.display();}

void display_drawSnakeFull(const SnakeGame* g){
    oled.clearDisplay();
    for(int i=1;i<g->length;i++)
        _spr(g->body[i].x,g->body[i].y,spr_body,WHITE);
    _spr(g->body[0].x,g->body[0].y,sprite_head(g->dir),WHITE);
    _spr(g->food.x,g->food.y,spr_food,WHITE);
    oled.setTextSize(1);oled.setTextColor(WHITE);
    oled.setCursor(100,0);oled.print(g->score);
    oled.display();
}

void display_drawSnakeDelta(const SnakeGame* g) {
    // Only erase tail if it's a valid position
    if (g->prevTail.x >= 0 && g->prevTail.y >= 0) {
        _cell(g->prevTail.x, g->prevTail.y, BLACK);
    }

    // Redraw segment behind head as body
    if (g->length > 1) {
        _spr(g->body[1].x, g->body[1].y, spr_body, WHITE);
    }

    // Draw new head
    _spr(g->body[0].x, g->body[0].y,
         sprite_head(g->dir), WHITE);

    // Always redraw food
    _spr(g->food.x, g->food.y, spr_food, WHITE);

    // Refresh score area
    oled.fillRect(88, 0, 40, 8, BLACK);
    oled.setTextSize(1);
    oled.setTextColor(WHITE);
    oled.setCursor(100, 0);
    oled.print(g->score);

    oled.display();
}

void display_drawGameOver(int score,bool newRecord,int hiScore){
    oled.clearDisplay();oled.setTextColor(WHITE);
    oled.setTextSize(2);oled.setCursor(4,2);oled.print("GAME OVER");
    oled.drawFastHLine(0,20,128,WHITE);
    oled.setTextSize(1);
    oled.setCursor(4,26);oled.printf("Score:  %d",score);
    oled.setCursor(4,38);oled.printf("Best:   %d",hiScore);
    oled.setCursor(4,52);
    if(newRecord)oled.print("** NEW RECORD! **");
    else oled.print("Try again...");
    oled.display();
}

void display_drawSplash(){
    oled.clearDisplay();oled.setTextColor(WHITE);
    oled.setTextSize(2);oled.setCursor(16,6);oled.print(CONSOLE_NAME);
    oled.setTextSize(1);oled.setCursor(22,28);oled.print(CONSOLE_AUTHOR);
    oled.drawFastHLine(0,42,128,WHITE);
    oled.setCursor(24,48);oled.printf("%s",CONSOLE_VERSION);
    oled.setCursor(2,56);oled.print("Hold ACTION to pause");
    oled.drawBitmap(108,0,spr_head_r,8,8,WHITE);
    oled.drawBitmap(100,0,spr_body,8,8,WHITE);
    oled.display();
}

void display_drawComingSoon(const char* featureName){
    oled.clearDisplay();oled.setTextColor(WHITE);
    for(int x=0;x<SCREEN_W;x+=4){oled.drawPixel(x,0,WHITE);oled.drawPixel(x,SCREEN_H-1,WHITE);}
    for(int y=0;y<SCREEN_H;y+=4){oled.drawPixel(0,y,WHITE);oled.drawPixel(SCREEN_W-1,y,WHITE);}
    oled.setTextSize(1);oled.setCursor(22,8);oled.print("COMING SOON");
    oled.drawFastHLine(20,18,88,WHITE);
    int len=strlen(featureName);
    oled.setCursor((SCREEN_W-len*6)/2,24);oled.print(featureName);
    oled.setCursor(4,38);oled.print("Building PCB first.");
    oled.setCursor(4,50);oled.print("LEFT = Back");
    oled.display();
}

void display_drawPauseMenu(uint8_t sel){
    oled.fillRect(14,12,100,40,BLACK);
    oled.drawRect(14,12,100,40,WHITE);
    oled.setTextColor(WHITE);
    oled.setTextSize(1);oled.setCursor(44,16);oled.print("PAUSED");
    oled.drawFastHLine(16,25,96,WHITE);
    const char* items[]={"Resume","Exit to Menu"};
    for(uint8_t i=0;i<2;i++){
        uint8_t y=29+i*14;
        if(i==sel){
            oled.fillRect(16,y-1,96,12,WHITE);
            oled.setTextColor(BLACK);
            oled.setCursor(20,y);oled.print(">");
            oled.setCursor(30,y);oled.print(items[i]);
            oled.setTextColor(WHITE);
        } else {
            oled.setCursor(30,y);oled.print(items[i]);
        }
    }
    oled.display();
}

void display_drawPauseHint(uint32_t heldMs){
    if(heldMs<300)return;
    int barW=(int)((float)heldMs/PAUSE_HOLD_MS*80);
    if(barW>80)barW=80;
    oled.fillRect(24,58,80,5,BLACK);
    oled.drawRect(24,58,80,5,WHITE);
    oled.fillRect(24,58,barW,5,WHITE);
    oled.display();
}
