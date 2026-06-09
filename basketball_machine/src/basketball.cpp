#include "basketball.h"
#include "led_strip.h"
#include "audio.h"
#include "settings.h"

// Audio file paths on LittleFS
static const char* SND_BG     = "/bg.mp3";      // background (with 3s countdown)
static const char* SND_BALLIN = "/ballin.mp3";  // ball in
static const char* SND_WIN    = "/win.mp3";     // strip cleared in time
static const char* SND_LOSE   = "/lose.mp3";    // time up, not cleared
// Per-sound volume now lives in settings() and is tuned live from the web UI.

static GameState state = STATE_IDLE;
static uint8_t count = 0;

static const uint8_t PIN_HIGH = INPUT_HIGH;
static const uint8_t PIN_BUTTON = INPUT_BUTTON;

static unsigned long buttonPressStart = 0;
static bool highSignalLast = false;
static bool buttonWasPressed = false;

static unsigned long stateStart = 0;   // when current timed state began
static unsigned long resetTime = 0;
static constexpr unsigned long RESET_COOLDOWN_MS = 2000;

static void enterIdle() {
    state = STATE_IDLE;
    count = 0;
    ledAllOff();
    Serial.println("[basketball] IDLE");
}

void basketballBegin() {
    pinMode(PIN_HIGH, INPUT);
    pinMode(PIN_BUTTON, INPUT_PULLUP);   // GPIO33 has internal pull-up
    ledBegin();
    audioBegin();
    enterIdle();
}

void basketballStart() {
    count = 0;
    ledAllOn();                 // strip full, ready
    audioPlayBackground(SND_BG, settings().gainBg);
    state = STATE_COUNTDOWN;
    stateStart = millis();
    Serial.println("[basketball] START - countdown 3s, music playing");
}

void basketballReset() {
    count = 0;
    ledAllOff();
    audioStopAll();
    state = STATE_IDLE;
    resetTime = millis();
    Serial.println("[basketball] RESET - idle mode, 2s cooldown");
}

static void winGame() {
    state = STATE_OVER;
    audioStopBackground();
    audioPlayEffect(SND_WIN, settings().gainWin);
    Serial.println("[basketball] WIN! strip cleared");
}

static void loseGame() {
    state = STATE_OVER;
    audioStopBackground();
    audioPlayEffect(SND_LOSE, settings().gainLose);
    Serial.println("[basketball] LOSE! time up");
}

void basketballHighSignal() {
    if (state != STATE_PLAYING) {
        Serial.println("[basketball] HIGH signal ignored - not in play");
        return;
    }
    if (resetTime > 0 && (millis() - resetTime) < RESET_COOLDOWN_MS) {
        Serial.println("[basketball] HIGH signal ignored - cooldown");
        return;
    }
    if (count >= NUM_SEGMENTS) return;

    count++;
    uint8_t segmentsOn = NUM_SEGMENTS - count;
    ledSetSegmentsOn(segmentsOn);
    audioPlayEffect(SND_BALLIN, settings().gainBallin);
    Serial.printf("[basketball] BALL IN! count: %d, segments left: %d\n", count, segmentsOn);

    if (count >= NUM_SEGMENTS) {
        winGame();
    }
}

// Advance timed states (countdown -> playing -> lose on timeout).
static void updateTimers() {
    unsigned long now = millis();
    if (state == STATE_COUNTDOWN) {
        if (now - stateStart >= COUNTDOWN_MS) {
            state = STATE_PLAYING;
            stateStart = now;
            Serial.println("[basketball] GO! 30s game start");
        }
    } else if (state == STATE_PLAYING) {
        if (now - stateStart >= GAME_MS) {
            loseGame();
        }
    }
}

void basketballLoop() {
    updateTimers();

    // HIGH signal edge detection (falling edge - signal goes HIGH to LOW)
    bool highNow = digitalRead(PIN_HIGH) == HIGH;
    if (!highNow && highSignalLast) {
        Serial.println("[basketball] >>> HIGH FALLING EDGE <<<");
        basketballHighSignal();
    }
    highSignalLast = highNow;

    // Button handling: short press = START (from IDLE), long press 5s = RESET (anytime)
    bool buttonPressed = (digitalRead(PIN_BUTTON) == LOW);

    // --- DIAGNOSTIC: while button is held, print raw level every 500ms ---
    static unsigned long lastBtnDbg = 0;
    if (buttonPressed && millis() - lastBtnDbg >= 500) {
        lastBtnDbg = millis();
        Serial.printf("[diag] BUTTON held raw=%d\n", digitalRead(PIN_BUTTON));
    }
    // --- end diagnostic ---

    if (buttonPressed) {
        if (!buttonWasPressed) {
            buttonPressStart = millis();
            buttonWasPressed = true;
            Serial.println("[basketball] Button pressed...");
        }
        // Long press 5 seconds = RESET
        if (millis() - buttonPressStart >= 5000) {
            basketballReset();
            buttonWasPressed = false;
            Serial.println("[basketball] Long press - RESET");
        }
    } else {
        if (buttonWasPressed) {
            unsigned long pressDuration = millis() - buttonPressStart;
            if (resetTime > 0 && (millis() - resetTime) < RESET_COOLDOWN_MS) {
                Serial.println("[basketball] START ignored - reset cooldown");
            } else if (pressDuration < 5000) {
                if (state == STATE_IDLE || state == STATE_OVER) {
                    Serial.printf("[basketball] Short press (%lu ms) - START\n", pressDuration);
                    basketballStart();
                } else {
                    Serial.println("[basketball] Short press ignored - game in progress");
                }
            }
        }
        buttonWasPressed = false;
    }

    audioLoop();
}
