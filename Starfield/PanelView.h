// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: MIT
#pragma once
#include <M5Unified.h>
#include "PowerModel.h"

namespace starfield {
struct PanelState {
    const char* status = "LOCAL PREVIEW";
    bool demo = false;
    bool online = false;
};

// All geometry uses a 960 x 540 design space, scaled to the current display.
class PanelView {
public:
    explicit PanelView(M5Canvas& canvas) : canvas_(canvas) {}
    void draw(const PowerModel& model, const PanelState& state);
    static int profileAt(int x, int y);
    static int systemAt(int x, int y);
private:
    M5Canvas& canvas_;
    void rect(int x, int y, int w, int h, uint16_t color, bool filled = true);
    void text(const char* value, int x, int y, int size, bool inverse = false);
};
}
