#include <Arduino.h>
#include "settings.h"
#include "basketball.h"
#include "webconfig.h"

void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.println();
    Serial.println("=== Basketball Machine v2.1 (WS2812 + Audio + WebCfg) ===");
    settingsBegin();
    basketballBegin();
    webconfigBegin();
}

void loop() {
    basketballLoop();
    webconfigLoop();
}
