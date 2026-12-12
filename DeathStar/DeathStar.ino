// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
//
// Adapted from ESP32-DrStrangePortal for the Death Star scene.
#include <M5Unified.h>
#include <esp_heap_caps.h>
#include "Config.h"
#include "Station.h"
#include "StationSound.h"
#include "SpinGesture.h"

orbit::Station station;
orbit::SpinGesture gesture;
orbit::StationSound sound;

uint16_t* strips[2] = {nullptr, nullptr};
uint8_t renderScale = 1;
int16_t offsetX = 0, offsetY = 0;
bool ready = false;

uint32_t lastFrameMs = 0;

uint32_t fpsFrames = 0, fpsStartMs = 0, fpsWorkUs = 0;

void showError(const char* message) {
    M5.Display.fillScreen(TFT_BLACK);
    M5.Display.setTextColor(TFT_ORANGE);
    M5.Display.setCursor(4, 4);
    M5.Display.println(message);
    Serial.println(message);
}

void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);
    Serial.begin(115200);
    M5.Display.setRotation(config::Rotation);
    M5.Display.setBrightness(config::Brightness);
    M5.Display.fillScreen(TFT_BLACK);

    // Wide screens (Core2: 320x240) render at half size and are upscaled x2.
    const int w = M5.Display.width(), h = M5.Display.height();
    renderScale = w > config::MaxRenderWidth ? 2 : 1;
    const int renderW = w / renderScale, renderH = h / renderScale;
    offsetX = (w - renderW * renderScale) / 2;
    offsetY = (h - renderH * renderScale) / 2;

    if (!station.begin(renderW, renderH, esp_random())) { showError("Station: not enough RAM"); return; }

    // Strip buffers must be in internal, DMA-capable RAM.
    const size_t stripBytes = size_t(renderW) * renderScale * config::StripRows * renderScale * sizeof(uint16_t);
    for (auto& s : strips) {
        s = static_cast<uint16_t*>(heap_caps_malloc(stripBytes, MALLOC_CAP_DMA | MALLOC_CAP_8BIT));
        if (!s) { showError("Strips: not enough RAM"); return; }
    }

    sound.begin();
    Serial.printf("Station %dx%d (x%d), renderer %u bytes, free heap %u\n", renderW, renderH, renderScale,
                  unsigned(station.memoryBytes()), unsigned(ESP.getFreeHeap()));
    ready = true;
    lastFrameMs = fpsStartMs = millis();
}

void pushFrame() {
    const int rows = station.height();
    const int outW = station.width() * renderScale;
    M5.Display.startWrite();
    int buffer = 0;
    for (int y = 0; y < rows; y += config::StripRows) {
        const int n = rows - y < config::StripRows ? rows - y : config::StripRows;
        uint16_t* strip = strips[buffer];
        buffer ^= 1;
        // Byte-swapped pixels go to the panel as they are: no conversion on the way.
        station.composeRows(y, n, strip, renderScale, true);
        M5.Display.pushImageDMA(offsetX, offsetY + y * renderScale, outW, n * renderScale,
                                reinterpret_cast<const lgfx::swap565_t*>(strip));
    }
    M5.Display.waitDMA();
    M5.Display.endWrite();
}

void loop() {
    M5.update();
    if (!ready) { delay(100); return; }

    const uint32_t now = millis();
    const uint32_t dt = now - lastFrameMs;
    lastFrameMs = now;

    // Wrist twist: rotation around the axis through the screen.
    float gx = 0, gy = 0, gz = 0;
    if (M5.Imu.isEnabled()) M5.Imu.getGyro(&gx, &gy, &gz);
    if (gesture.update(gz, dt * 0.001f) || M5.BtnA.wasPressed()) {
        station.trigger();
        gesture.reset();
    }
    if (M5.BtnB.wasPressed()) station.nextTheme();

    const uint32_t workStart = micros();
    station.update(dt);
    pushFrame();
    fpsWorkUs += micros() - workStart;
    sound.update(station);

    if (config::PrintFps && ++fpsFrames == 60) {
        const uint32_t elapsed = millis() - fpsStartMs;
        Serial.printf("%.1f FPS, %.1f ms render+push per frame\n", 60000.0f / elapsed, fpsWorkUs / 60000.0f);
        fpsFrames = 0; fpsWorkUs = 0; fpsStartMs = millis();
    }

    const uint32_t spent = millis() - now;
    if (spent < config::MinFrameMs) delay(config::MinFrameMs - spent);
}
