#pragma once
#include <Arduino.h>

enum GameState {
    STATE_IDLE,       // waiting for START
    STATE_COUNTDOWN,  // 3s countdown after START (no scoring)
    STATE_PLAYING,    // 30s game running
    STATE_OVER        // win/lose result, waiting for reset
};

void basketballBegin();
void basketballLoop();
void basketballStart();
void basketballReset();
void basketballHighSignal();
