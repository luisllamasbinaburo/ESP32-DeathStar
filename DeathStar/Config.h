// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
// All tunable values live here. The renderer (Station.cpp) has no Arduino
// dependency, so the same numbers drive the desktop simulator.
#pragma once
#include <stdint.h>

namespace config {

// ---- Display --------------------------------------------------------------
constexpr uint8_t  Brightness      = 200;   // backlight, 0-255
constexpr uint8_t  Rotation        = 1;     // landscape (USB port on the right on the StickC Plus)
constexpr uint16_t MaxRenderWidth  = 240;   // wider screens render at 1/2 and are upscaled x2
constexpr uint8_t  StripRows       = 8;     // rows per DMA strip (two strips are double-buffered)
constexpr uint32_t MinFrameMs      = 25;    // cap at ~40 FPS; slower boards just run slower
constexpr bool     PrintFps        = true;  // report frame time on the serial monitor

// Adapted for ESP32-DeathStar
constexpr float SpinDeg = 220.f;
constexpr float SpinMinDps = 140.f;
constexpr uint32_t ChargeMs = 1800;
constexpr uint32_t BeamMs = 900;
constexpr uint32_t FadeMs = 1100;
constexpr float Radius = 0.425f;

// ---- Sound (buzzer on the StickC Plus, speaker on the Core2) --------------
constexpr bool    SoundEnabled = true;
constexpr uint8_t SoundVolume  = 96;    // 0-255

}  // namespace config
