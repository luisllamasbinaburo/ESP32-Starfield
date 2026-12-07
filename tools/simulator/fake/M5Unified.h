// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: MIT
// Only the drawing / input API used by this sketch is emulated.
#pragma once
#include "Arduino.h"
#include "glcdfont.h"
#include <algorithm>
#include <vector>

constexpr uint16_t TFT_BLACK = 0;
constexpr uint16_t TFT_WHITE = 0xffff;
namespace m5gfx { enum epd_mode_t { epd_quality, epd_fast }; }

class SimSurface {
public:
    std::vector<uint16_t> pixels;
    int w = 960, h = 540;
    int width() const { return w; }
    int height() const { return h; }
    void resize(int width, int height) { w = width; h = height; pixels.assign(size_t(w) * h, TFT_WHITE); }
    void fillScreen(uint16_t color) { std::fill(pixels.begin(), pixels.end(), color); }
    void drawPixel(int x, int y, uint16_t color) { if (x >= 0 && x < w && y >= 0 && y < h) pixels[size_t(y) * w + x] = color; }
    void fillRect(int x, int y, int width, int height, uint16_t color) {
        for (int j = std::max(y, 0); j < std::min(y + height, h); ++j)
            for (int i = std::max(x, 0); i < std::min(x + width, w); ++i) drawPixel(i, j, color);
    }
    void drawRect(int x, int y, int width, int height, uint16_t color) {
        fillRect(x, y, width, 1, color); fillRect(x, y + height - 1, width, 1, color);
        fillRect(x, y, 1, height, color); fillRect(x + width - 1, y, 1, height, color);
    }
    void setTextSize(int size) { size_ = size; }
    void setTextColor(uint16_t foreground, uint16_t background) { fg_ = foreground; bg_ = background; }
    void setTextWrap(bool) {}
    void drawString(const char* text, int x, int y) {
        for (const unsigned char* ch = reinterpret_cast<const unsigned char*>(text); *ch; ++ch, x += 6 * size_) {
            for (int column = 0; column < 6; ++column) {
                const unsigned bits = column < 5 ? font[*ch * 5 + column] : 0;
                for (int row = 0; row < 8; ++row)
                    fillRect(x + column * size_, y + row * size_, size_, size_, (bits & (1u << row)) ? fg_ : bg_);
            }
        }
    }
private:
    int size_ = 1;
    uint16_t fg_ = TFT_BLACK, bg_ = TFT_WHITE;
};

class SimDisplay : public SimSurface {
public:
    void setRotation(int rotation) { resize(rotation & 1 ? 960 : 540, rotation & 1 ? 540 : 960); }
    void setAutoDisplay(bool) {}
    void setBrightness(int) {}
    void setEpdMode(m5gfx::epd_mode_t) {}
    bool displayBusy() const { return false; }
    void display() { ++refreshes; }
    int refreshes = 0;
};

class M5Canvas : public SimSurface {
public:
    explicit M5Canvas(SimDisplay* display) : display_(display) {}
    void setColorDepth(int) {}
    void* createSprite(int width, int height) { resize(width, height); return pixels.data(); }
    void pushSprite(int, int) { display_->pixels = pixels; }
private:
    SimDisplay* display_;
};

struct SimButton {
    bool press = false, click = false, hold = false;
    bool wasPressed() const { return press; }
    bool wasClicked() const { return click; }
    bool wasHold() const { return hold; }
    void clear() { press = click = hold = false; }
};
struct SimTouch {
    struct Detail { int x = 0, y = 0; bool pressed = false; bool wasPressed() const { return pressed; } } detail;
    int getCount() const { return detail.pressed ? 1 : 0; }
    Detail getDetail() const { return detail; }
};
struct SimM5 {
    struct Config { bool internal_imu = false, internal_spk = false; };
    Config config() { return {}; }
    SimDisplay Display;
    SimButton BtnA, BtnB, BtnC;
    SimTouch Touch;
    void begin(Config) { Display.resize(960, 540); }
    void update() {}
};
inline SimM5 M5;
