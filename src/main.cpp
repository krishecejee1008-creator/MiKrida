#include <Arduino.h>
#include "engine.h"
#include "config.h"

void setup() {             
    Serial.begin(115200);            
    Serial.println("BOOT");  
    Serial.printf("[boot] %s %s\n", CONSOLE_NAME, CONSOLE_VERSION);
    Serial.printf("[boot] Free heap: %d bytes\n", ESP.getFreeHeap());
    engine_init();
}

void loop() {
    engine_run();  // never returns
}
