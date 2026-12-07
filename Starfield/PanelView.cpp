// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: MIT
#include "PanelView.h"
#include <stdio.h>

namespace starfield {
namespace {
constexpr uint16_t Ink = 0x0000;
constexpr uint16_t Paper = 0xffff;
constexpr uint16_t Pale = 0xce59;
}

void PanelView::rect(int x, int y, int w, int h, uint16_t color, bool filled) {
    const int left = x * canvas_.width() / 960;
    const int top = y * canvas_.height() / 540;
    const int width = (x + w) * canvas_.width() / 960 - left;
    const int height = (y + h) * canvas_.height() / 540 - top;
    if (filled) canvas_.fillRect(left, top, width, height, color);
    else canvas_.drawRect(left, top, width, height, color);
}

void PanelView::text(const char* value, int x, int y, int size, bool inverse) {
    int scale = size * canvas_.width() / 960;
    if (scale < 1) scale = 1;
    canvas_.setTextSize(scale);
    canvas_.setTextColor(inverse ? Paper : Ink, inverse ? Ink : Paper);
    canvas_.drawString(value, x * canvas_.width() / 960, y * canvas_.height() / 540);
}

int PanelView::profileAt(int x, int y) {
    if (y < 448 || y >= 506 || x < 24) return -1;
    const int profile = (x - 24) / 232;
    return profile < config::ProfileCount && (x - 24) % 232 < 216 ? profile : -1;
}

int PanelView::systemAt(int x, int y) {
    if (y < 144 || y >= 371 || x < 32) return -1;
    for (int i = 0; i < config::SystemCount; ++i) {
        const int left = 32 + i * 145 + (i >= 3 ? 26 : 0);
        if (x >= left && x < left + 120) return i;
    }
    return -1;
}

void PanelView::draw(const PowerModel& model, const PanelState& state) {
    canvas_.fillScreen(Paper);
    // Orbital mark built from primitives; no game artwork or external fonts.
    rect(24, 20, 42, 42, Ink, false);
    rect(30, 26, 30, 30, Ink, false);
    rect(43, 16, 4, 50, Ink);
    rect(20, 39, 50, 4, Ink);
    text("STARFIELD", 86, 20, 4);
    text("SHIP SYSTEMS / POWER DISTRIBUTION", 88, 57, 1);
    text(state.demo ? "DEMO / AUTO CYCLE" : (state.online ? "MQTT / CONNECTED" : "LOCAL / OFFLINE"), 650, 24, 2);
    text(state.status, 650, 54, 2);
    rect(24, 82, 912, 3, Ink);

    char buffer[48];
    snprintf(buffer, sizeof buffer, "%02u / %s%s", model.profile() + 1,
             config::Names[model.profile()], model.custom() ? " *" : "");
    text(buffer, 24, 101, 2);
    snprintf(buffer, sizeof buffer, "REACTOR %02u / %02u", model.used(), config::ReactorPower);
    text(buffer, 650, 101, 2);
    text("WEAPONS", 32, 133, 1);
    text("FLIGHT SYSTEMS", 493, 133, 1);

    for (unsigned i = 0; i < config::SystemCount; ++i) {
        const int x = 32 + i * 145 + (i >= 3 ? 26 : 0);
        rect(x, 151, 120, 194, Ink, false);
        // Twelve aligned slots make capacities and spare headroom readable.
        for (unsigned slot = 0; slot < 12; ++slot) {
            const int y = 329 - slot * 15;
            if (slot < config::Capacity[i]) {
                rect(x + 10, y, 100, 10, Ink, slot < model.power(i));
            } else {
                rect(x + 10, y + 4, 100, 2, Pale);
            }
        }
        text(config::Labels[i], x + 7, 352, 2);
        snprintf(buffer, sizeof buffer, "%02u", model.power(i));
        text(buffer, x + 84, 352, 2);
    }

    rect(24, 389, 912, 43, Ink);
    text("RESERVE", 38, 402, 2, true);
    for (unsigned i = 0; i < config::ReactorPower; ++i) {
        rect(172 + i * 20, 402, 14, 17, Paper, i < model.reserve());
    }
    snprintf(buffer, sizeof buffer, "%02u / %02u", model.reserve(), config::ReactorPower);
    text(buffer, 792, 402, 2, true);

    for (unsigned i = 0; i < config::ProfileCount; ++i) {
        const int x = 24 + i * 232;
        const bool active = model.profile() == i && !model.custom();
        rect(x, 448, 216, 58, Ink, active);
        snprintf(buffer, sizeof buffer, "%02u", i + 1);
        text(buffer, x + 12, 458, 1, active);
        text(config::Names[i], x + 12, 478, 2, active);
    }
    text("TAP A PROFILE / TAP RAIL: TOP +, BOTTOM - / HOLD CENTER: DEMO", 24, 522, 1);
    text("LL / 2026", 858, 522, 1);
}
}
