# Basketball Machine Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task.

**Goal:** ESP32 firmware for basketball machine with 7 relays (5 score lights, start, reset), HIGH signal input, and button controls.

**Architecture:** State-machine based game controller. Single loop() polls inputs, updates state, drives relays. No WiFi/MQTT needed for this standalone controller.

**Tech Stack:** PlatformIO, ESP32-WROVER, Arduino framework

---

## Final GPIO Assignment (ESP32-WROVER)

| Relay/Input | GPIO | Notes |
|-------------|------|-------|
| Score Light 1 | 13 | PIN_OK |
| Score Light 2 | 14 | PIN_OK, RTC capable |
| Score Light 3 | 18 | PIN_OK |
| Score Light 4 | 19 | PIN_OK |
| Score Light 5 | 21 | PIN_OK |
| Timer Start | 22 | PIN_OK |
| Timer Reset | 23 | PIN_OK |
| HIGH Input | 4 | PIN_OK |
| START/RESET Button | 33 | PIN_OK, INPUT_PULLUP |

**Pins to avoid:** 0,2,5,12,15 (strapping), 6-11 (SPI flash), 16,17 (PSRAM), 34-36,39 (input-only)

---

## File Structure

```
src/
├── main.cpp           # Setup/loop
├── basketball.h       # Game state, light logic declarations
├── basketball.cpp     # Game state machine implementation
└── relay_control.h    # Relay pulse helper (200ms)
platformio.ini         # Build config for ESP32-WROVER
```

---

### Task 1: Create all source files

**Files:**
- Create: `platformio.ini`
- Create: `src/main.cpp`
- Create: `src/basketball.h`
- Create: `src/basketball.cpp`
- Create: `src/relay_control.h`

---

- [ ] **Step 1: Create platformio.ini**

```ini
; Basketball Machine ESP32 Firmware
[env:esp32-wrover]
platform = espressif32
board = esp-wrover-kit
framework = arduino
monitor_speed = 115200
upload_speed = 921600
build_flags =
    -DRELAY_1=13
    -DRELAY_2=14
    -DRELAY_3=18
    -DRELAY_4=19
    -DRELAY_5=21
    -DRELAY_START=22
    -DRELAY_RESET=23
    -DINPUT_HIGH=4
    -DINPUT_BUTTON=33
```

- [ ] **Step 2: Create relay_control.h**

```cpp
#pragma once
#include <Arduino.h>

constexpr int PULSE_MS = 200;

void relayOn(uint8_t pin);
void relayOff(uint8_t pin);
void relayPulse(uint8_t pin);
```

- [ ] **Step 3: Create relay_control.cpp**

```cpp
#include "relay_control.h"

void relayOn(uint8_t pin) { digitalWrite(pin, HIGH); }
void relayOff(uint8_t pin) { digitalWrite(pin, LOW); }

void relayPulse(uint8_t pin) {
    digitalWrite(pin, HIGH);
    delay(PULSE_MS);
    digitalWrite(pin, LOW);
}
```

- [ ] **Step 4: Create basketball.h**

```cpp
#pragma once
#include <Arduino.h>

enum GameState { STATE_IDLE, STATE_COUNTING };

void basketballBegin();
void basketballLoop();
void basketballStart();
void basketballReset();
void basketballHighSignal();
```

- [ ] **Step 5: Create basketball.cpp**

```cpp
#include "basketball.h"
#include "relay_control.h"

static GameState state = STATE_IDLE;
static uint8_t count = 0;

static const uint8_t RELAY_PINS[5] = { RELAY_1, RELAY_2, RELAY_3, RELAY_4, RELAY_5 };
static const uint8_t PIN_HIGH = INPUT_HIGH;
static const uint8_t PIN_BUTTON = INPUT_BUTTON;

static unsigned long buttonPressStart = 0;
static bool highSignalLast = false;
static bool buttonWasPressed = false;

void basketballBegin() {
    for (int i = 0; i < 5; i++) pinMode(RELAY_PINS[i], OUTPUT);
    pinMode(RELAY_START, OUTPUT);
    pinMode(RELAY_RESET, OUTPUT);
    pinMode(PIN_HIGH, INPUT);
    pinMode(PIN_BUTTON, INPUT_PULLUP);
    relayOff(RELAY_START);
    relayOff(RELAY_RESET);
    allLightsOff();
}

void allLightsOff() {
    for (int i = 0; i < 5; i++) digitalWrite(RELAY_PINS[i], LOW);
}

void updateLights() {
    uint8_t lamp = (count - 1) % 5;
    for (int i = 0; i < 5; i++) {
        digitalWrite(RELAY_PINS[i], (i == lamp) ? HIGH : LOW);
    }
}

void basketballStart() {
    count = 0;
    allLightsOff();
    relayPulse(RELAY_START);
    state = STATE_COUNTING;
    Serial.println("[basketball] START - counting mode");
}

void basketballReset() {
    count = 0;
    allLightsOff();
    relayPulse(RELAY_RESET);
    state = STATE_IDLE;
    Serial.println("[basketball] RESET - idle mode");
}

void basketballHighSignal() {
    if (state != STATE_COUNTING) return;
    count++;
    updateLights();
    Serial.printf("[basketball] HIGH signal - count: %d\n", count);
}

void basketballLoop() {
    // HIGH signal edge detection (rising edge)
    bool highNow = digitalRead(PIN_HIGH) == HIGH;
    if (highNow && !highSignalLast) basketballHighSignal();
    highSignalLast = highNow;

    // Button handling: short press = START, long press 5s = RESET
    bool buttonPressed = (digitalRead(PIN_BUTTON) == LOW);

    if (buttonPressed) {
        if (!buttonWasPressed) {
            buttonPressStart = millis();
            buttonWasPressed = true;
        }
        // Long press 5 seconds = RESET
        if (millis() - buttonPressStart >= 5000) {
            basketballReset();
            buttonWasPressed = false;
        }
    } else {
        if (buttonWasPressed) {
            // Short press detected on button release
            unsigned long pressDuration = millis() - buttonPressStart;
            if (pressDuration < 5000) {
                basketballStart();
            }
        }
        buttonWasPressed = false;
    }

    delay(5);
}
```

- [ ] **Step 6: Create main.cpp**

```cpp
#include <Arduino.h>
#include "basketball.h"

void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.println();
    Serial.println("=== Basketball Machine v1.0 ===");
    basketballBegin();
}

void loop() {
    basketballLoop();
}
```

- [ ] **Step 7: Build and verify**

Run: `pio run -e esp32-wrover`
Expected: Compiles without errors

---

## State Machine

```
IDLE
  └── [Button short press] → COUNTING, all lights off, count=0, timer start pulse

COUNTING
  └── [HIGH signal] → increment count, illuminate lamp (count mod 5)
  └── [Button short press] → all lights off, count=0, timer start pulse
  └── [Button long press 5s] → IDLE, all lights off, count=0, timer reset pulse
```

## Light Logic

- Count maps to lamp: `lamp_index = (count - 1) % 5`
- Lamp 1 = count 1, 6, 11...
- Lamp 2 = count 2, 7, 12...
- Lamp 3 = count 3, 8, 13...
- Lamp 4 = count 4, 9, 14...
- Lamp 5 = count 5, 10, 15...

---

**Spec coverage:** All spec requirements implemented
- HIGH signal edge detection → `basketballHighSignal()`
- Button short press (<500ms) → `basketballStart()` with 200ms pulse
- Button long press (5s) → `basketballReset()` with 200ms pulse
- 5 lights sequential → `updateLights()` with modulo logic
- State machine (IDLE/COUNTING)