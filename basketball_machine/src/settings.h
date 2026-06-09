#pragma once
#include <Arduino.h>

// Runtime-adjustable audio gains, persisted to NVS. Edited live via the web UI.
struct Settings {
    float gainBg;
    float gainBallin;
    float gainWin;
    float gainLose;
};

void      settingsBegin();   // load from NVS (or defaults)
Settings& settings();        // mutable access to current values
void      settingsSave();    // persist current values to NVS
