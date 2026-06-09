#include "gpio_map.h"
#include <Preferences.h>

namespace gpiomap {

const FunctionMeta kFunctions[FN_COUNT] = {
  {"None",    "#6b7280", 0},
  {"User",    "#9ca3af", 1},
  {"Relay",   "#10b981", 8},
  {"Button",  "#3b82f6", 8},
  {"Switch",  "#06b6d4", 8},
  {"LED",     "#facc15", 4},
  {"I2C-SCL", "#a855f7", 1},
  {"I2C-SDA", "#a855f7", 1},
  {"DHT22",   "#f97316", 4},
  {"Counter", "#ec4899", 4},
};

// Physical pin inventory per chip. Selected at compile time via the IDF target
// macro the Arduino-ESP32 core sets automatically from the PlatformIO board.
static const PinMeta kPinMeta[] = {
#if CONFIG_IDF_TARGET_ESP32
  // ESP32 / WROVER. Pins 20, 24, 28..31, 37, 38 are absent from the package.
  { 0, PIN_STRAPPING,                  "BOOT button; pulled high"},
  { 1, PIN_SERIAL,                     "U0TXD (Serial)"},
  { 2, PIN_STRAPPING,                  "Strapping; often onboard LED"},
  { 3, PIN_SERIAL,                     "U0RXD (Serial)"},
  { 4, PIN_OK,                         "Free"},
  { 5, PIN_STRAPPING,                  "Strapping; pulled high"},
  { 6, PIN_FLASH,                      "SPI flash CLK — DO NOT USE"},
  { 7, PIN_FLASH,                      "SPI flash Q — DO NOT USE"},
  { 8, PIN_FLASH,                      "SPI flash D — DO NOT USE"},
  { 9, PIN_FLASH,                      "SPI flash HD — DO NOT USE"},
  {10, PIN_FLASH,                      "SPI flash WP — DO NOT USE"},
  {11, PIN_FLASH,                      "SPI flash CS — DO NOT USE"},
  {12, PIN_STRAPPING,                  "Strapping (MTDI, flash voltage)"},
  {13, PIN_OK,                         "Free"},
  {14, PIN_OK,                         "Free (RTC capable)"},
  {15, PIN_STRAPPING,                  "Strapping (MTDO)"},
  {16, PIN_PSRAM,                      "PSRAM CS on WROVER — DO NOT USE"},
  {17, PIN_PSRAM,                      "PSRAM CLK on WROVER — DO NOT USE"},
  {18, PIN_OK,                         "Free (default SPI SCK)"},
  {19, PIN_OK,                         "Free (default SPI MISO)"},
  {21, PIN_OK,                         "Free (default I2C SDA)"},
  {22, PIN_OK,                         "Free (default I2C SCL)"},
  {23, PIN_OK,                         "Free (default SPI MOSI)"},
  {25, PIN_OK,                         "Free (DAC1)"},
  {26, PIN_OK,                         "Free (DAC2)"},
  {27, PIN_OK,                         "Free"},
  {32, PIN_OK,                         "Free"},
  {33, PIN_OK,                         "Free"},
  {34, PIN_INPUT_ONLY | PIN_NO_PULLUP, "Input only"},
  {35, PIN_INPUT_ONLY | PIN_NO_PULLUP, "Input only"},
  {36, PIN_INPUT_ONLY | PIN_NO_PULLUP, "Input only (SENSOR_VP)"},
  {39, PIN_INPUT_ONLY | PIN_NO_PULLUP, "Input only (SENSOR_VN)"},
#elif CONFIG_IDF_TARGET_ESP32S3
  // ESP32-S3. Pins 22..25 don't exist. All GPIOs can be input AND output
  // (no input-only restriction like classic ESP32). Flash pins 26..32 are
  // reserved on every variant; 33..37 are reserved on R8/N8R8 octal-PSRAM
  // variants — marked PSRAM here for safety. Override if you have quad-SPI.
  { 0, PIN_STRAPPING,                  "BOOT button; pulled high"},
  { 1, PIN_OK,                         "Free"},
  { 2, PIN_OK,                         "Free"},
  { 3, PIN_OK,                         "Free (strapping on some boards)"},
  { 4, PIN_OK,                         "Free"},
  { 5, PIN_OK,                         "Free"},
  { 6, PIN_OK,                         "Free"},
  { 7, PIN_OK,                         "Free"},
  { 8, PIN_OK,                         "Free"},
  { 9, PIN_OK,                         "Free"},
  {10, PIN_OK,                         "Free"},
  {11, PIN_OK,                         "Free"},
  {12, PIN_OK,                         "Free"},
  {13, PIN_OK,                         "Free"},
  {14, PIN_OK,                         "Free"},
  {15, PIN_OK,                         "Free"},
  {16, PIN_OK,                         "Free"},
  {17, PIN_OK,                         "Free"},
  {18, PIN_OK,                         "Free"},
  {19, PIN_OK,                         "USB D- (free if USB unused)"},
  {20, PIN_OK,                         "USB D+ (free if USB unused)"},
  {21, PIN_OK,                         "Free"},
  {26, PIN_FLASH,                      "SPI flash CS — DO NOT USE"},
  {27, PIN_FLASH,                      "SPI flash CLK — DO NOT USE"},
  {28, PIN_FLASH,                      "SPI flash D — DO NOT USE"},
  {29, PIN_FLASH,                      "SPI flash Q — DO NOT USE"},
  {30, PIN_FLASH,                      "SPI flash WP — DO NOT USE"},
  {31, PIN_FLASH,                      "SPI flash HD — DO NOT USE"},
  {32, PIN_FLASH,                      "SPI flash CS — DO NOT USE"},
  {33, PIN_PSRAM,                      "Octal PSRAM on R8 variants"},
  {34, PIN_PSRAM,                      "Octal PSRAM on R8 variants"},
  {35, PIN_PSRAM,                      "Octal PSRAM on R8 variants"},
  {36, PIN_PSRAM,                      "Octal PSRAM on R8 variants"},
  {37, PIN_PSRAM,                      "Octal PSRAM on R8 variants"},
  {38, PIN_OK,                         "Free (RGB LED on some devkits)"},
  {39, PIN_OK,                         "Free"},
  {40, PIN_OK,                         "Free"},
  {41, PIN_OK,                         "Free"},
  {42, PIN_OK,                         "Free"},
  {43, PIN_SERIAL,                     "U0TXD (Serial)"},
  {44, PIN_SERIAL,                     "U0RXD (Serial)"},
  {45, PIN_STRAPPING,                  "Strapping (VDD_SPI voltage)"},
  {46, PIN_STRAPPING,                  "Strapping (boot mode)"},
  {47, PIN_OK,                         "Free"},
  {48, PIN_OK,                         "Free (RGB LED on N8R8 devkit)"},
#else
  #error "gpio_demo: add a pin table for this chip in gpio_map.cpp"
#endif
};
static constexpr size_t kPinMetaCount = sizeof(kPinMeta) / sizeof(kPinMeta[0]);

static Binding     g_map[MAX_PINS];
static Preferences g_prefs;
static const char* kNvsNamespace = "gpiomap";
// Bump on schema/size change so old blobs are discarded cleanly.
static const char* kNvsKey       = "v2";

const PinMeta* meta(uint8_t pin) {
  for (size_t i = 0; i < kPinMetaCount; i++) {
    if (kPinMeta[i].pin == pin) return &kPinMeta[i];
  }
  return nullptr;
}

static void setDefaults() {
  memset(g_map, 0, sizeof(g_map));
  // Defaults follow the per-board values used by main firmware/.
#if CONFIG_IDF_TARGET_ESP32
  g_map[26] = {FN_RELAY,  1};
  g_map[0]  = {FN_BUTTON, 1};
  g_map[2]  = {FN_LED,    1};
#elif CONFIG_IDF_TARGET_ESP32S3
  g_map[7]  = {FN_RELAY,  1};   // matches firmware/ DEFAULT_RELAY_PIN for S3
  g_map[0]  = {FN_BUTTON, 1};
  g_map[48] = {FN_LED,    1};   // onboard RGB LED on N8R8 devkit
#endif
}

static bool indexInUseElsewhere(uint8_t fn, uint8_t idx, uint8_t exceptPin) {
  if (fn == FN_NONE || fn == FN_USER) return false;
  for (uint8_t p = 0; p < MAX_PINS; p++) {
    if (p == exceptPin) continue;
    if (g_map[p].function == fn && g_map[p].index == idx) return true;
  }
  return false;
}

void applyAll() {
  for (uint8_t p = 0; p < MAX_PINS; p++) {
    const Binding& b = g_map[p];
    if (b.function == FN_NONE || b.function == FN_USER) continue;
    const PinMeta* m = meta(p);
    if (!m || (m->flags & PIN_RESERVED)) continue;
    switch (b.function) {
      case FN_RELAY:
      case FN_LED:
      case FN_I2C_SCL:
      case FN_I2C_SDA:
        if (!(m->flags & PIN_INPUT_ONLY)) pinMode(p, OUTPUT);
        break;
      case FN_BUTTON:
      case FN_SWITCH:
      case FN_DHT22:
      case FN_COUNTER:
        pinMode(p, (m->flags & PIN_NO_PULLUP) ? INPUT : INPUT_PULLUP);
        break;
      default: break;
    }
  }
}

void begin() {
  g_prefs.begin(kNvsNamespace, false);
  size_t got = g_prefs.getBytesLength(kNvsKey);
  if (got == sizeof(g_map)) {
    g_prefs.getBytes(kNvsKey, g_map, sizeof(g_map));
  } else {
    setDefaults();
    g_prefs.putBytes(kNvsKey, g_map, sizeof(g_map));
  }
  applyAll();
}

bool set(uint8_t pin, uint8_t fn, uint8_t idx) {
  if (pin >= MAX_PINS || fn >= FN_COUNT) return false;
  const PinMeta* m = meta(pin);
  if (!m) return false;
  if (m->flags & PIN_RESERVED) return false;
  if (fn != FN_NONE && fn != FN_USER) {
    if (idx < 1 || idx > kFunctions[fn].max_index) return false;
    if (indexInUseElsewhere(fn, idx, pin)) return false;
    bool needsOutput = (fn == FN_RELAY || fn == FN_LED ||
                       fn == FN_I2C_SCL || fn == FN_I2C_SDA);
    if (needsOutput && (m->flags & PIN_INPUT_ONLY)) return false;
  } else {
    idx = 0;
  }
  g_map[pin] = {(uint8_t)fn, (uint8_t)idx};
  applyAll();
  g_prefs.putBytes(kNvsKey, g_map, sizeof(g_map));
  return true;
}

void reset() {
  setDefaults();
  g_prefs.putBytes(kNvsKey, g_map, sizeof(g_map));
  applyAll();
}

int8_t pin(uint8_t fn, uint8_t idx) {
  for (uint8_t p = 0; p < MAX_PINS; p++) {
    if (g_map[p].function == fn && g_map[p].index == idx) return (int8_t)p;
  }
  return -1;
}

Binding get(uint8_t pin) {
  if (pin >= MAX_PINS) return {FN_NONE, 0};
  return g_map[pin];
}

void toJson(JsonDocument& doc) {
  JsonArray fns = doc["functions"].to<JsonArray>();
  for (uint8_t i = 0; i < FN_COUNT; i++) {
    JsonObject o = fns.add<JsonObject>();
    o["id"]        = i;
    o["name"]      = kFunctions[i].name;
    o["color"]     = kFunctions[i].color;
    o["max_index"] = kFunctions[i].max_index;
    uint8_t inUse  = 0;
    for (uint8_t p = 0; p < MAX_PINS; p++) {
      if (g_map[p].function == i && i != FN_NONE) inUse++;
    }
    o["in_use"] = inUse;
  }
  JsonArray pins = doc["pins"].to<JsonArray>();
  for (size_t i = 0; i < kPinMetaCount; i++) {
    JsonObject o = pins.add<JsonObject>();
    uint8_t p = kPinMeta[i].pin;
    o["pin"]      = p;
    o["note"]     = kPinMeta[i].note;
    o["flags"]    = kPinMeta[i].flags;
    o["function"] = g_map[p].function;
    o["index"]    = g_map[p].index;
  }
}

} // namespace gpiomap
