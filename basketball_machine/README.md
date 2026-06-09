# Basketball Machine ESP32 Firmware

ESP32-WROVER 籃球機控制器，使用 WS2812 燈條 + PCM5102A I2S 音效。

## 遊戲流程

1. **短按按鈕** → 播放背景音樂（前 3 秒倒數），燈條全亮
2. **倒數 3 秒後** → 30 秒遊戲開始計時
3. **球進**（GPIO4 負緣）→ 熄滅一段燈 + 播放進球音效（疊在背景音樂上）
4. **30 秒內燈條全滅** → 勝利 → 播放過關音效
5. **30 秒到還沒滅完** → 失敗 → 播放失敗音效
6. 結束後可短按再玩一局；長按 5 秒 RESET 回待機

## 硬體配置

### GPIO 分配

| 功能 | GPIO | 備註 |
|------|------|------|
| WS2812 燈條 | 13 | DIN |
| 球進訊號 | 4 | 負緣觸發 (3.3V) |
| 按鈕 | 33 | 短按=START, 長按5秒=RESET（內部上拉）|
| I2S BCK | 27 | → PCM5102A BCK |
| I2S LCK | 25 | → PCM5102A LCK (LRC) |
| I2S DIN | 26 | → PCM5102A DIN |

### PCM5102A 接線

| PCM5102A | 接到 |
|----------|------|
| BCK | GPIO27 |
| DIN | GPIO26 |
| LCK | GPIO25 |
| SCK | **GND**（用內部 PLL）|
| VCC | 3.3V / 5V |
| GND | GND |

## 參數設定（platformio.ini build_flags）

```ini
-DLED_PIN=13         ; WS2812 資料腳位
-DNUM_LEDS=60        ; 燈條總 LED 數（改成實際數量，建議為 NUM_SEGMENTS 倍數）
-DNUM_SEGMENTS=5     ; 分幾段（進幾球熄完）
-DINPUT_HIGH=4       ; 球進訊號腳位
-DINPUT_BUTTON=33    ; 按鈕腳位
-DI2S_BCK=27         ; I2S 腳位
-DI2S_LCK=25
-DI2S_DIN=26
-DCOUNTDOWN_MS=3000  ; 開場倒數時間
-DGAME_MS=30000      ; 遊戲時間
```

其他可調：
- 音量 → [src/audio.cpp](src/audio.cpp) 的 `BG_GAIN` / `FX_GAIN`
- 燈條顏色 → [src/led_strip.cpp](src/led_strip.cpp) 的 `litColor()`

## 音效檔

放在 `data/` 資料夾，用 LittleFS 燒進 flash：

| 檔案 | 用途 | 長度 |
|------|------|------|
| bg.mp3 | 背景音樂（含倒數3秒）| 35.8s |
| ballin.mp3 | 進球 | 3.6s |
| win.mp3 | 過關 | 8.4s |
| lose.mp3 | 失敗 | 2.5s |
| foul.mp3 | 踩線（暫未使用）| 1.4s |

原始中文檔名版本保留在 `hunter_audio/`。

## Build & Upload

```bash
# 1. 編譯 + 上傳韌體
pio run -e esp32-wrover -t upload

# 2. 燒錄音效檔到 LittleFS（換音效時重跑這步即可）
pio run -e esp32-wrover -t uploadfs

# 監控序列埠
pio run -e esp32-wrover -t monitor
```

## 音效混音原理

ESP8266Audio 的 `AudioOutputMixer` 把兩路 MP3 合成單一 I2S 輸出：

```
背景音樂 MP3 ──→ MixerStub(BG) ─┐
                                ├─→ Mixer ──→ I2S ──→ PCM5102A ──→ 喇叭
進球音效 MP3 ──→ MixerStub(FX) ─┘
```

兩路 MP3 解碼同時在主迴圈跑，因此進球音效能疊在背景音樂上。

## 檔案結構

```
├── platformio.ini       # 編譯設定 + 參數
├── data/                # 音效檔（LittleFS）
└── src/
    ├── main.cpp         # 入口點
    ├── basketball.h     # 遊戲狀態機 API
    ├── basketball.cpp   # 遊戲邏輯（狀態機 + 計時 + 勝負判定）
    ├── led_strip.h      # WS2812 控制 API
    ├── led_strip.cpp    # 燈條段落控制
    ├── audio.h          # 音效 API
    └── audio.cpp        # I2S 雙通道混音
```
