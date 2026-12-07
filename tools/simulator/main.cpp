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

void writeFrame(const fs::path& path) {
    constexpr int width = 1060, height = 650;
    std::ofstream out(path, std::ios::binary);
    if (!out) throw std::runtime_error("Cannot create " + path.string());
    out << "P6\n" << width << ' ' << height << "\n255\n";
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            unsigned char rgb[3] = {18, 24, 32};
            if (x >= 22 && x < 1038 && y >= 16 && y < 630) rgb[0] = rgb[1] = rgb[2] = 224;
            if (x >= 48 && x < 1012 && y >= 42 && y < 586) rgb[0] = rgb[1] = rgb[2] = 24;
            if (x >= 50 && x < 1010 && y >= 44 && y < 584) {
                const uint16_t color = M5.Display.pixels[size_t(y - 44) * 960 + x - 50];
                rgb[0] = (color >> 11) * 255 / 31;
                rgb[1] = ((color >> 5) & 63) * 255 / 63;
                rgb[2] = (color & 31) * 255 / 31;
            }
            for (int button = 0; button < 3; ++button)
                if ((x - 502 - button * 28) * (x - 502 - button * 28) + (y - 607) * (y - 607) <= 25)
                    rgb[0] = rgb[1] = rgb[2] = 40;
            out.write(reinterpret_cast<char*>(rgb), 3);
        }
    }
    if (!out) throw std::runtime_error("Incomplete frame");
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
        }
        M5.Touch.detail = {500, 300, true}; advance(350);
        writeFrame(output / "CUSTOM.ppm");
        std::cout << "Generated four profiles and a custom allocation from the real sketch.\n";
    } catch (const std::exception& ex) { std::cerr << ex.what() << '\n'; return 1; }
    return 0;
}
