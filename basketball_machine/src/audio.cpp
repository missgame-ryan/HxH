#include "audio.h"
#include <LittleFS.h>
#include <AudioOutputI2S.h>
#include <AudioOutputMixer.h>
#include <AudioGeneratorMP3.h>
#include <AudioFileSourceLittleFS.h>

// One physical I2S output to the PCM5102A.
static AudioOutputI2S       out;
// Mixer combines the channels into the single I2S stream.
static AudioOutputMixer*     mixer = nullptr;

// Stubs are created fresh on each playback and deleted when the stream ends.
// This keeps every input's write pointer aligned with the mixer's current read
// pointer. Reusing a long-lived stub desyncs the ring buffer and makes one
// channel cut out when another starts (see AudioOutputMixer::NewInput).
static AudioOutputMixerStub* stubBg = nullptr;
static AudioOutputMixerStub* stubFx = nullptr;

// Background channel
static AudioGeneratorMP3        bgMp3;
static AudioFileSourceLittleFS* bgFile = nullptr;

// Effect channel
static AudioGeneratorMP3        fxMp3;
static AudioFileSourceLittleFS* fxFile = nullptr;

// All gains are passed in per-call (each mp3 has a different inherent loudness,
// and they are tuned live from the web UI).

static void freeBg() {
    if (bgMp3.isRunning()) bgMp3.stop();
    if (bgFile) { delete bgFile; bgFile = nullptr; }
    if (stubBg) { delete stubBg; stubBg = nullptr; }  // ~Stub calls RemoveInput
}

static void freeFx() {
    if (fxMp3.isRunning()) fxMp3.stop();
    if (fxFile) { delete fxFile; fxFile = nullptr; }
    if (stubFx) { delete stubFx; stubFx = nullptr; }
}

void audioBegin() {
    if (!LittleFS.begin()) {
        Serial.println("[audio] LittleFS mount FAILED");
        return;
    }
    out.SetPinout(I2S_BCK, I2S_LCK, I2S_DIN);   // BCK, LRC(LCK), DIN
    out.SetGain(1.0f);
    mixer = new AudioOutputMixer(64, &out);
    Serial.println("[audio] ready");
}

void audioPlayBackground(const char* path, float gain) {
    freeBg();
    stubBg = mixer->NewInput();
    stubBg->SetGain(gain);
    bgFile = new AudioFileSourceLittleFS(path);
    if (!bgMp3.begin(bgFile, stubBg)) {
        Serial.printf("[audio] background begin failed: %s\n", path);
        freeBg();
    } else {
        Serial.printf("[audio] background: %s\n", path);
    }
}

void audioStopBackground() {
    freeBg();
}

void audioUpdateBgGain(float gain) {
    if (stubBg) stubBg->SetGain(gain);   // takes effect immediately if playing
}

void audioPlayEffect(const char* path, float gain) {
    freeFx();
    stubFx = mixer->NewInput();
    stubFx->SetGain(gain);
    fxFile = new AudioFileSourceLittleFS(path);
    if (!fxMp3.begin(fxFile, stubFx)) {
        Serial.printf("[audio] effect begin failed: %s\n", path);
        freeFx();
    } else {
        Serial.printf("[audio] effect: %s\n", path);
    }
}

void audioStopAll() {
    freeBg();
    freeFx();
}

void audioLoop() {
    // Drive both decoders each iteration; the mixer sums their output.
    if (bgMp3.isRunning()) {
        if (!bgMp3.loop()) freeBg();
    }
    if (fxMp3.isRunning()) {
        if (!fxMp3.loop()) freeFx();
    }
}
