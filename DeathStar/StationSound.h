// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <M5Unified.h>
#include "Station.h"
namespace orbit {
class StationSound {
    bool enabled_ = false;
public:
    void begin() {
        enabled_ = config::SoundEnabled && M5.Speaker.isEnabled();
        if (enabled_) M5.Speaker.setVolume(config::SoundVolume);
    }
    void update(const Station& scene) {
        if (!enabled_) return;
        float t = scene.progress();
        if (scene.phase() == Phase::Charge) M5.Speaker.tone(180 + 980*t*t, 45, 0, true);
        if (scene.phase() == Phase::Beam) M5.Speaker.tone(100 + 900*(1-t)*(1-t), 45, 0, true);
    }
};
}
