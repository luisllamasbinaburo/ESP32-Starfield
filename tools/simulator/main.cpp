// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: MIT
#include "../../Starfield/Starfield.ino"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void advance(uint32_t ms) {
    const uint32_t end = millis() + ms;
    while (millis() < end) {
        loop();
        M5.BtnA.clear(); M5.BtnB.clear(); M5.BtnC.clear();
        M5.Touch.detail.pressed = false;
    }
}

void test() {
    starfield::PowerModel model;
    for (unsigned system = 0; system < config::SystemCount; ++system)
        require(model.power(system) == config::Profiles[0][system], "Startup ignored the configured profile");
    for (unsigned profile = 0; profile < config::ProfileCount; ++profile) {
        require(model.select(profile), "Invalid default profile");
        require(model.used() + model.reserve() == config::ReactorPower, "Invalid reactor total");
    }
    require(!model.select(4) && !model.adjust(6, 1) && !model.adjust(0, 40), "Out-of-range input accepted");
    for (unsigned i = 0; i < config::SystemCount; ++i)
        for (unsigned step = 0; step < 20; ++step) model.adjust(i, -1);
    require(model.used() == 0 && model.reserve() == 29, "Underflow while draining");
    for (unsigned i = 0; i < config::SystemCount; ++i) {
        for (unsigned step = 0; step < 20; ++step) model.adjust(i, 1);
        require(model.power(i) <= config::Capacity[i] && model.used() <= 29, "Capacity / reactor overflow");
    }
    uint32_t random = 42;
    for (unsigned i = 0; i < 20000; ++i) {
        random = random * 1664525u + 1013904223u;
        const unsigned system = (random >> 8) % 6;
        model.adjust(system, random & 1 ? 1 : -1);
        require(model.used() <= 29 && model.used() + model.reserve() == 29, "Random invariant failure");
        for (unsigned j = 0; j < 6; ++j) require(model.power(j) <= config::Capacity[j], "Random capacity overflow");
    }
    require(starfield::PanelView::profileAt(240, 450) == -1, "Profile gap is clickable");
    require(starfield::PanelView::profileAt(720, 470) == 3, "Profile hit test");
    require(starfield::PanelView::systemAt(475, 220) == -1, "Rail group gap is clickable");

    setup(); advance(350);
    require(panelState.demo && powerModel.profile() == 0, "Demo startup");
    advance(config::DemoIntervalMs);
    require(powerModel.profile() == 1, "Demo did not advance");
    M5.Touch.detail = {500, 470, true}; advance(350);
    require(!panelState.demo && powerModel.profile() == 2, "Profile tap failed");
    M5.Touch.detail = {500, 300, true}; advance(350);
    require(powerModel.custom() && powerModel.power(3) == 11, "Rail adjustment failed");
    M5.Touch.detail = {500, 260, true}; advance(350);
    require(powerModel.power(3) == 12, "Upper rail touch did not match the new visual midpoint");
    M5.Touch.detail = {500, 300, true}; advance(350);
    // Holding a finger does not generate another touch_begin event.
    advance(500);
    require(powerModel.power(3) == 11, "Repeated touch adjustment");
    M5.BtnB.click = true; advance(350);
    require(!pending && std::string(panelState.status) == "LOCAL PREVIEW", "Offline send blocked UI");
    M5.BtnB.hold = true; advance(350);
    require(panelState.demo, "Demo toggle failed");
    M5.BtnC.press = true; advance(350);
    require(!panelState.demo && powerModel.profile() == 3, "Next button failed");
    M5.BtnC.press = true; advance(350);
    require(powerModel.profile() == 0, "Profile wrap failed");
    const int refreshes = M5.Display.refreshes;
    advance(1500);
    require(M5.Display.refreshes == refreshes, "Idle display refreshed");
    std::cout << "PASS: 20,000 model mutations, bounds, touch, buttons, demo, offline and idle refresh.\n";
}

constexpr uint16_t rgb(unsigned r, unsigned g, unsigned b) {
    return static_cast<uint16_t>(((r & 248) << 8) | ((g & 252) << 3) | (b >> 3));
}

bool insideRound(int x, int y, int left, int top, int width, int height, int radius) {
    if (x < left || x >= left + width || y < top || y >= top + height) return false;
    const int dx = std::max({left + radius - x, 0, x - (left + width - radius - 1)});
    const int dy = std::max({top + radius - y, 0, y - (top + height - radius - 1)});
    return dx * dx + dy * dy <= radius * radius;
}

SimSurface deviceFrame() {
    SimSurface frame;
    frame.resize(1060, 650);
    for (int y = 0; y < frame.h; ++y) {
        for (int x = 0; x < frame.w; ++x) {
            uint16_t color = rgb(14, 22, 33);
            if (insideRound(x, y, 28, 27, 1018, 614, 24)) color = rgb(5, 10, 16);
            if (insideRound(x, y, 22, 16, 1016, 614, 22)) color = rgb(138, 147, 151);
            if (insideRound(x, y, 23, 17, 1014, 612, 21)) {
                color = rgb(229, 232, 228);
            }
            if (insideRound(x, y, 47, 41, 966, 546, 5)) color = rgb(30, 36, 39);
            if (x >= 50 && x < 1010 && y >= 44 && y < 584)
                color = M5.Display.pixels[size_t(y - 44) * 960 + x - 50];
            frame.drawPixel(x, y, color);
        }
    }
    for (int x : {36, 1024}) for (int y : {30, 615}) {
        frame.drawCircle(x, y, 3, rgb(114, 123, 128));
        frame.drawLine(x - 1, y + 1, x + 1, y - 1, rgb(80, 90, 94));
    }
    frame.setFont(&fonts::Font2);
    frame.setTextSize(0.75f);
    frame.setTextColor(rgb(77, 89, 93), rgb(229, 232, 228));
    frame.drawString("FLIGHT DECK / SF-01", 52, 603);
    const char* label = "REMOTE POWER CONTROL";
    frame.drawString(label, 1008 - frame.textWidth(label), 603);
    return frame;
}

void writeSurface(const fs::path& path, const SimSurface& surface) {
    std::ofstream out(path, std::ios::binary);
    if (!out) throw std::runtime_error("Cannot create " + path.string());
    out << "P6\n" << surface.w << ' ' << surface.h << "\n255\n";
    for (const uint16_t color : surface.pixels) {
        const unsigned char channels[] = {
            static_cast<unsigned char>((color >> 11) * 255 / 31),
            static_cast<unsigned char>(((color >> 5) & 63) * 255 / 63),
            static_cast<unsigned char>((color & 31) * 255 / 31)};
        out.write(reinterpret_cast<const char*>(channels), 3);
    }
    if (!out) throw std::runtime_error("Incomplete frame");
}

void writeFrame(const fs::path& path) { writeSurface(path, deviceFrame()); }

void writeHero(const fs::path& path) {
    SimSurface hero;
    hero.resize(1440, 1050);
    const uint16_t background = rgb(14, 22, 33);
    const uint16_t grid = rgb(21, 33, 47);
    const uint16_t accent = rgb(220, 119, 87);
    const uint16_t white = rgb(237, 235, 225);
    hero.fillScreen(background);
    for (int x = 48; x < hero.w; x += 48) hero.drawLine(x, 0, x, hero.h - 1, grid);
    for (int y = 42; y < hero.h; y += 48) hero.drawLine(0, y, hero.w - 1, y, grid);
    auto label = [&](const char* value, int x, int y, const fonts::Font* face, float size, uint16_t color) {
        hero.setFont(face); hero.setTextSize(size); hero.setTextColor(color, background);
        hero.drawString(value, x, y);
    };
    hero.fillRect(90, 58, 34, 3, accent);
    label("ESP32 / M5PAPER", 140, 50, &fonts::Font2, 1, accent);
    label("STARFIELD", 86, 100, &fonts::Font4, 2.5f, white);
    label("SHIP POWER. ONE TOUCH.", 91, 190, &fonts::Font4, 1, white);
    label("E-INK FLIGHT DECK", 1120, 104, &fonts::Font2, 1, white);
    label("SF / 01", 1120, 132, &fonts::Font4, 1.5f, accent);
    label("HARDWARE + SOFTWARE", 1120, 191, &fonts::Font2, 0.75f, white);
    hero.drawLine(90, 248, 1350, 248, rgb(56, 70, 83));
    label("SIX SYSTEMS", 90, 266, &fonts::Font2, 0.9f, white);
    label("FOUR PROFILES", 265, 266, &fonts::Font2, 0.9f, white);
    label("ONE REACTOR", 465, 266, &fonts::Font2, 0.9f, white);
    hero.fillRect(238, 270, 2, 9, accent);
    hero.fillRect(435, 270, 2, 9, accent);
    const SimSurface device = deviceFrame();
    for (int y = 0; y < device.h; ++y) for (int x = 0; x < device.w; ++x)
        hero.drawPixel(190 + x, 316 + y, device.pixels[size_t(y) * device.w + x]);
    hero.drawLine(90, 988, 1350, 988, rgb(56, 70, 83));
    label("BALANCED  /  COMBAT  /  CRUISE  /  ESCAPE", 90, 1009, &fonts::Font2, 0.9f, white);
    label("LUIS LLAMAS  /  2026", 1150, 1010, &fonts::Font2, 0.8f, accent);
    writeSurface(path, hero);
}

int main(int argc, char** argv) {
    try {
        if (argc > 1 && std::string(argv[1]) == "--test") { test(); return 0; }
        fs::path output = argc > 1 ? argv[1] : "tools/simulator/frames";
        fs::create_directories(output);
        setup(); advance(350);
        for (unsigned profile = 0; profile < config::ProfileCount; ++profile) {
            if (profile) advance(config::DemoIntervalMs);
            require(powerModel.profile() == profile, "Recording timeline mismatch");
            writeFrame(output / (std::string(config::Names[profile]) + ".ppm"));
            if (profile == 0) writeHero(output / "HERO.ppm");
        }
        M5.Touch.detail = {500, 300, true}; advance(350);
        writeFrame(output / "CUSTOM.ppm");
        std::cout << "Generated four profiles and a custom allocation from the real sketch.\n";
    } catch (const std::exception& ex) { std::cerr << ex.what() << '\n'; return 1; }
    return 0;
}
