#include "led_strip.h"
#include <Adafruit_NeoPixel.h>

static Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// Default lit color (green). Change here if you want a different look.
static uint32_t litColor() { return strip.Color(0, 255, 0); }

void ledBegin() {
    strip.begin();
    strip.clear();
    strip.show();
}

void ledAllOff() {
    strip.clear();
    strip.show();
}

void ledAllOn() {
    for (int i = 0; i < NUM_LEDS; i++) strip.setPixelColor(i, litColor());
    strip.show();
}

// Light the first `segmentsOn` segments, rest off.
// Each segment = NUM_LEDS / NUM_SEGMENTS LEDs.
void ledSetSegmentsOn(uint8_t segmentsOn) {
    strip.clear();
    int ledsPerSegment = NUM_LEDS / NUM_SEGMENTS;
    int litLeds = segmentsOn * ledsPerSegment;
    for (int i = 0; i < litLeds && i < NUM_LEDS; i++) {
        strip.setPixelColor(i, litColor());
    }
    strip.show();
}
