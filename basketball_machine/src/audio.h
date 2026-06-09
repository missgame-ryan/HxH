#pragma once
#include <Arduino.h>

// I2S audio output to PCM5102A DAC with two mixed channels:
//   - background channel (looping game music)
//   - effect channel (ball-in / win / lose, overlaid on background)

void audioBegin();
void audioLoop();

void audioPlayBackground(const char* path, float gain);  // start background music
void audioStopBackground();
void audioUpdateBgGain(float gain);          // live-update gain of playing bg

void audioPlayEffect(const char* path, float gain);  // overlay a one-shot effect

void audioStopAll();
