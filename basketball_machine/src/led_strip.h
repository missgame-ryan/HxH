#pragma once
#include <Arduino.h>

void ledBegin();
void ledAllOn();
void ledAllOff();
void ledSetSegmentsOn(uint8_t segmentsOn);  // light first N of NUM_SEGMENTS segments
