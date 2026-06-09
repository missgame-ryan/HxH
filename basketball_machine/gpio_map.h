// gpio_map — Tasmota-style GPIO abstraction (simplified).
//
// Idea: commands & business logic refer to *abstract roles* (Relay1, Button2,
// LED1, I2C_SCL...) instead of physical GPIO numbers. A small map persisted
// in NVS resolves role -> physical pin at runtime. Swapping boards or moving
// a wire only edits the map; the rest of the firmware never changes.
//
// Compared to upstream Tasmota:
//   - Function + Index are stored as two fields (clarity > one-int packing).
//   - No BASE/FLAG/CMND template inheritance.
//   - Pin metadata (strapping/flash/psram/input-only) is hardcoded for
//     ESP32-WROVER in gpio_map.cpp.

#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

namespace gpiomap {

enum Function : uint8_t {
  FN_NONE    = 0,
  FN_USER    = 1,   // user-controlled, no driver bound
  FN_RELAY   = 2,
  FN_BUTTON  = 3,
  FN_SWITCH  = 4,
  FN_LED     = 5,
  FN_I2C_SCL = 6,
  FN_I2C_SDA = 7,
  FN_DHT22   = 8,
  FN_COUNTER = 9,
  FN_COUNT
};

struct FunctionMeta {
  const char* name;
  const char* color;     // CSS hex for the web UI
  uint8_t     max_index; // 1-based; 1 means singleton (e.g. I2C bus)
};
extern const FunctionMeta kFunctions[FN_COUNT];

enum PinFlag : uint16_t {
  PIN_OK         = 0,
  PIN_STRAPPING  = 1 << 0,
  PIN_SERIAL     = 1 << 1,
  PIN_FLASH      = 1 << 2,
  PIN_PSRAM      = 1 << 3,
  PIN_INPUT_ONLY = 1 << 4,
  PIN_NO_PULLUP  = 1 << 5,
  PIN_RESERVED   = PIN_FLASH | PIN_PSRAM,
};

struct PinMeta {
  uint8_t     pin;
  uint16_t    flags;
  const char* note;
};

struct Binding {
  uint8_t function;
  uint8_t index;
};

// Cover ESP32-S3 GPIO 0..48; classic ESP32 uses up to ~39. Trailing slots
// stay zero on smaller chips (~9 bytes wasted, negligible).
static constexpr uint8_t MAX_PINS = 49;

void           begin();
bool           set(uint8_t pin, uint8_t fn, uint8_t idx);
void           reset();
int8_t         pin(uint8_t fn, uint8_t idx);   // role -> physical pin (-1 if unassigned)
Binding        get(uint8_t pin);
const PinMeta* meta(uint8_t pin);
void           toJson(JsonDocument& doc);
void           applyAll();

} // namespace gpiomap
