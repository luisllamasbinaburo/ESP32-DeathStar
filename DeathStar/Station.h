// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdint.h>
#include <memory>
#include "Config.h"

namespace orbit {
enum class Phase { Idle, Charge, Beam, Fade };

class Station {
public:
    bool begin(int w, int h, uint32_t seed = 42);
    void trigger();
    void update(uint32_t dt);
    void nextTheme() { theme_ = (theme_ + 1) % 3; }
    Phase phase() const;
    float progress() const;
    int width() const { return w_; }
    int height() const { return h_; }
    size_t memoryBytes() const { return w_*h_ + side_*side_*2 + sizeof(*this); }
    void composeRows(int y, int count, uint16_t* out, int scale = 1, bool swap = false) const;

private:
    struct Star { int x,y,brightness; } stars_[144];
    int w_=0,h_=0,r_=0,side_=0,cx_=0,cy_=0,theme_=0;
    uint32_t clock_=0,elapsed_=0;
    std::unique_ptr<uint16_t[]> hull_;
    std::unique_ptr<uint8_t[]> light_;
    void bake();
    void glow(int x,int y,int radius,int power);
    void line(int x,int y,int u,int v,int power);
};
}
