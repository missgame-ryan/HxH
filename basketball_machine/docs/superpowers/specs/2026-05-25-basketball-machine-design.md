# Basketball Machine Controller Design

## Overview

ESP32-based basketball machine controller using 7 relays:
- 5 relays for score lights (sequential lighting)
- 1 relay for timer start
- 1 relay for timer reset

## Hardware Mapping

| Relay | GPIO | Function |
|-------|------|----------|
| 1 | 5 | Score Light 1 |
| 2 | 18 | Score Light 2 |
| 3 | 19 | Score Light 3 |
| 4 | 21 | Score Light 4 |
| 5 | 23 | Score Light 5 |
| 6 | 25 | Timer Start |
| 7 | 27 | Timer Reset |

## Input Specification

| Input | Pin | Trigger | Action |
|-------|-----|---------|--------|
| HIGH Signal | 4 | Rising edge | count++, light next lamp |
| START Button | 0 | Short press (<500ms) | All lights off, count=0, timer start pulse |
| RESET Button | 2 | Long press (5 sec) | All lights off, count=0, timer reset pulse |

## State Machine

```
IDLE
  └── [START short press] → COUNTING, all lights off, count=0, timer start pulse

COUNTING
  └── [HIGH signal] → increment count, illuminate lamp (count mod 5)
  └── [START short press] → all lights off, count=0, timer start pulse
  └── [RESET long press 5s] → IDLE, all lights off, count=0, timer reset pulse
```

## Relay Behavior

- **Score Lights (Relay 1-5):** Latching ON until state reset
- **Timer Start (Relay 6):** 200ms pulse, then OFF
- **Timer Reset (Relay 7):** 200ms pulse, then OFF

## Light Logic

- Count maps to lamp: `lamp_index = (count - 1) % 5`
- Lamp 1 = count 1, 6, 11...
- Lamp 2 = count 2, 7, 12...
- Lamp 3 = count 3, 8, 13...
- Lamp 4 = count 4, 9, 14...
- Lamp 5 = count 5, 10, 15...

## Implementation Notes

- Existing Kimchi Light modules (config, wifi_mgr, portal, mqtt) can be disabled or repurposed
- New modules needed: `basketball.h/cpp` for game logic
- Button debouncing required for START/RESET detection
- HIGH signal debouncing via hardware or software (to be determined)