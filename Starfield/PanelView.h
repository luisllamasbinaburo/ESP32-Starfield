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
    static constexpr int RailMidY = 271;
private:
    enum class Type { Micro, Body, Heading, Display };
    enum class Align { Left, Center, Right };
    M5Canvas& canvas_;
    void rect(int x, int y, int w, int h, uint16_t color, bool filled = true);
    void line(int x0, int y0, int x1, int y1, uint16_t color);
    void circle(int x, int y, int radius, uint16_t color);
    void text(const char* value, int x, int y, Type type = Type::Body,
              bool inverse = false, Align align = Align::Left);
    void systemIcon(unsigned system, int x, int y);
};
}
