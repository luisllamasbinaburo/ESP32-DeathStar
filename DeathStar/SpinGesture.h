// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#pragma once
#include <math.h>
#include "Config.h"

namespace orbit {

// Detects a wrist twist (rotation around the axis through the screen), adapted for
// ESP32-DeathStar. The gyro rate is integrated while it is fast enough;
// pausing drains the accumulator, so slow handling never triggers it.
class SpinGesture {
public:
    // gyroZ in degrees per second. Returns true once when the twist completes.
    bool update(float gyroZ, float dtSeconds) {
        const float rate = fabsf(gyroZ);
        if (rate > config::SpinMinDps) accumulated_ += rate * dtSeconds;
        else accumulated_ -= DrainDps * dtSeconds;
        if (accumulated_ < 0) accumulated_ = 0;
        if (accumulated_ >= config::SpinDeg) {
            accumulated_ = 0;
            return true;
        }
        return false;
    }

    float progress() const { return accumulated_ / config::SpinDeg; }
    void reset() { accumulated_ = 0; }

private:
    static constexpr float DrainDps = 360.0f;
    float accumulated_ = 0;
};

}  // namespace orbit
