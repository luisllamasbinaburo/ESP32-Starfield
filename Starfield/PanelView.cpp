// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: MIT
#include "PanelView.h"
#include <stdio.h>

namespace starfield {
namespace {
constexpr uint16_t Ink = 0x0000;
constexpr uint16_t Paper = 0xffff;
constexpr uint16_t Rule = 0xbdf7;
constexpr uint16_t Pale = 0xe71c;
constexpr const char* ProfileNotes[] = {"GENERAL FLIGHT", "WEAPONS / SHIELDS", "ENGINE PRIORITY", "GRAV DRIVE READY"};
}

void PanelView::rect(int x, int y, int w, int h, uint16_t color, bool filled) {
    const int left = x * canvas_.width() / 960;
    const int top = y * canvas_.height() / 540;
    const int width = (x + w) * canvas_.width() / 960 - left;
    const int height = (y + h) * canvas_.height() / 540 - top;
    if (filled) canvas_.fillRect(left, top, width, height, color);
    else canvas_.drawRect(left, top, width, height, color);
}

void PanelView::line(int x0, int y0, int x1, int y1, uint16_t color) {
    canvas_.drawLine(x0 * canvas_.width() / 960, y0 * canvas_.height() / 540,
                     x1 * canvas_.width() / 960, y1 * canvas_.height() / 540, color);
}

void PanelView::circle(int x, int y, int radius, uint16_t color) {
    canvas_.drawCircle(x * canvas_.width() / 960, y * canvas_.height() / 540,
                       radius * canvas_.width() / 960, color);
}

void PanelView::text(const char* value, int x, int y, Type type, bool inverse, Align align) {
    const bool large = type == Type::Heading || type == Type::Display;
    const float size = type == Type::Display ? 1.5f : (type == Type::Micro ? 0.75f : 1.0f);
    canvas_.setFont(large ? &fonts::Font4 : &fonts::Font2);
    canvas_.setTextSize(size * canvas_.width() / 960.0f);
    canvas_.setTextColor(inverse ? Paper : Ink, inverse ? Ink : Paper);
    int left = x * canvas_.width() / 960;
    if (align != Align::Left) {
        const int width = canvas_.textWidth(value);
        left -= align == Align::Center ? width / 2 : width;
    }
    canvas_.drawString(value, left, y * canvas_.height() / 540);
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

void PanelView::systemIcon(unsigned system, int x, int y) {
    switch (system) {
    case 0: // Laser aperture.
        circle(x + 10, y + 10, 6, Ink);
        line(x + 10, y, x + 10, y + 20, Ink);
        line(x, y + 10, x + 20, y + 10, Ink);
        break;
    case 1: // Ballistic rounds.
        for (int n = 0; n < 3; ++n) {
            rect(x + n * 7, y + 6, 4, 12, Ink, false);
            line(x + n * 7, y + 5, x + n * 7 + 2, y + 2, Ink);
            line(x + n * 7 + 2, y + 2, x + n * 7 + 3, y + 5, Ink);
        }
        break;
    case 2: // Missile body and fins.
        line(x + 10, y, x + 15, y + 8, Ink);
        line(x + 10, y, x + 5, y + 8, Ink);
        rect(x + 5, y + 8, 11, 9, Ink, false);
        line(x + 5, y + 12, x, y + 20, Ink);
        line(x + 15, y + 12, x + 20, y + 20, Ink);
        line(x + 10, y + 18, x + 10, y + 22, Ink);
        break;
    case 3: // Engine nozzle and exhaust.
        line(x + 6, y + 1, x + 14, y + 1, Ink);
        line(x + 6, y + 1, x + 2, y + 12, Ink);
        line(x + 14, y + 1, x + 18, y + 12, Ink);
        line(x + 2, y + 12, x + 18, y + 12, Ink);
        line(x + 6, y + 15, x + 6, y + 20, Ink);
        line(x + 10, y + 15, x + 10, y + 23, Ink);
        line(x + 14, y + 15, x + 14, y + 20, Ink);
        break;
    case 4: // Shield crest.
        line(x, y + 3, x + 10, y, Ink);
        line(x + 10, y, x + 20, y + 3, Ink);
        line(x, y + 3, x + 2, y + 14, Ink);
        line(x + 20, y + 3, x + 18, y + 14, Ink);
        line(x + 2, y + 14, x + 10, y + 22, Ink);
        line(x + 18, y + 14, x + 10, y + 22, Ink);
        line(x + 10, y + 4, x + 10, y + 17, Ink);
        break;
    default: // Grav drive rings.
        circle(x + 10, y + 10, 10, Ink);
        circle(x + 10, y + 10, 5, Ink);
        line(x + 10, y - 3, x + 10, y + 23, Ink);
        line(x - 3, y + 10, x + 23, y + 10, Ink);
        break;
    }
}

void PanelView::draw(const PowerModel& model, const PanelState& state) {
    canvas_.fillScreen(Paper);
    // Orbital emblem and instrument geometry are original vector primitives.
    circle(49, 45, 22, Ink);
    circle(49, 45, 15, Ink);
    line(21, 45, 77, 45, Ink);
    line(49, 17, 49, 73, Ink);
    rect(46, 42, 7, 7, Ink);
    text("STARFIELD", 94, 15, Type::Display);
    text("FLIGHT DECK  /  AUXILIARY POWER CONSOLE", 96, 59, Type::Micro);

    text("SF-01", 936, 18, Type::Micro, false, Align::Right);
    rect(680, 20, 156, 25, Ink);
    text(state.demo ? "DEMO MODE" : (state.online ? "LINK CONNECTED" : "LOCAL PREVIEW"),
         758, 25, Type::Micro, true, Align::Center);
    text(state.status, 936, 57, Type::Body, false, Align::Right);
    rect(24, 84, 912, 2, Ink);

    char buffer[48];
    snprintf(buffer, sizeof buffer, "%02u", model.profile() + 1);
    text(buffer, 28, 94, Type::Display);
    rect(83, 101, 1, 33, Rule);
    text(config::Names[model.profile()], 101, 95, Type::Heading);
    text(model.custom() ? "CUSTOM ALLOCATION / PRESS B TO SEND" : ProfileNotes[model.profile()],
         102, 126, Type::Micro);
    if (model.custom()) text("*", 345, 94, Type::Heading);
    text("REACTOR OUTPUT", 706, 99, Type::Micro);
    snprintf(buffer, sizeof buffer, "%02u", model.used());
    text(buffer, 835, 92, Type::Display);
    snprintf(buffer, sizeof buffer, "/ %02u", config::ReactorPower);
    text(buffer, 936, 111, Type::Body, false, Align::Right);
    text("ALLOCATED", 707, 121, Type::Micro);

    text("01-03 / WEAPONS", 32, 151, Type::Micro);
    line(169, 158, 442, 158, Rule);
    text("04-06 / FLIGHT SYSTEMS", 493, 151, Type::Micro);
    line(665, 158, 928, 158, Rule);

    for (unsigned i = 0; i < config::SystemCount; ++i) {
        const int x = 32 + i * 145 + (i >= 3 ? 26 : 0);
        text(config::Labels[i], x + 6, 174, Type::Body);
        systemIcon(i, x + 92, 170);
        line(x + 6, 200, x + 113, 200, Ink);
        // Quiet empty rails keep the active power allocation visually dominant.
        for (unsigned slot = 0; slot < 12; ++slot) {
            const int y = 328 - slot * 11;
            if (slot < config::Capacity[i]) {
                if (slot < model.power(i)) rect(x + 18, y, 95, 8, Ink);
                else rect(x + 18, y + 3, 95, 2, Rule);
                if (slot % 3 == 0) line(x + 5, y + 3, x + 10, y + 3, Ink);
            } else rect(x + 18, y + 3, 95, 1, Pale);
        }
        snprintf(buffer, sizeof buffer, "%02u", model.power(i));
        text(buffer, x + 18, 344, Type::Heading);
        snprintf(buffer, sizeof buffer, "/ %02u", config::Capacity[i]);
        text(buffer, x + 113, 354, Type::Micro, false, Align::Right);
    }
    for (int y = 178; y < 372; y += 6) rect(470, y, 1, 2, Rule);

    rect(24, 390, 912, 42, Rule, false);
    rect(24, 390, 188, 42, Ink);
    text("POWER RESERVE", 38, 397, Type::Body, true);
    text("UNASSIGNED OUTPUT", 39, 416, Type::Micro, true);
    const int cellStep = 542 / config::ReactorPower;
    for (unsigned i = 0; i < config::ReactorPower; ++i) {
        const int x = 231 + i * cellStep;
        rect(x, 403, cellStep - 4, 16, i < model.reserve() ? Ink : Rule, i < model.reserve());
    }
    snprintf(buffer, sizeof buffer, "%02u", model.reserve());
    text(buffer, 819, 396, Type::Heading);
    snprintf(buffer, sizeof buffer, "/ %02u", config::ReactorPower);
    text(buffer, 921, 407, Type::Body, false, Align::Right);

    for (unsigned i = 0; i < config::ProfileCount; ++i) {
        const int x = 24 + i * 232;
        const bool active = model.profile() == i && !model.custom();
        rect(x, 448, 216, 58, active ? Ink : Rule, active);
        snprintf(buffer, sizeof buffer, "%02u", i + 1);
        text(buffer, x + 12, 461, Type::Heading, active);
        rect(x + 50, 460, 1, 34, active ? Paper : Rule);
        text(config::Names[i], x + 64, 459, Type::Body, active);
        text(ProfileNotes[i], x + 64, 483, Type::Micro, active);
    }
    text("A / PREV     B / SEND     C / NEXT", 24, 520, Type::Micro);
    text("TOUCH +/-    HOLD B / DEMO", 936, 520, Type::Micro, false, Align::Right);
}
}
