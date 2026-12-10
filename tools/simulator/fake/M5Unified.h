// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: MIT
// Only the drawing / input API used by this sketch is emulated.
#pragma once
#include "Arduino.h"
#include "glcdfont.h"
#include "Font16.h"
#include "Font32rle.h"
#include <algorithm>
#include <cmath>
#include <vector>

constexpr uint16_t TFT_BLACK = 0;
constexpr uint16_t TFT_WHITE = 0xffff;
namespace m5gfx { enum epd_mode_t { epd_quality, epd_fast }; }
namespace fonts {
struct Font { int height; const uint8_t* widths; const uint8_t* const* glyphs; bool rle; };
// Match the internal linkage of the glyph tables in each translation unit.
static const Font Font2{16, widtbl_f16, chrtbl_f16, false};
static const Font Font4{26, widtbl_f32, chrtbl_f32, true};
}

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
    void drawLine(int x0, int y0, int x1, int y1, uint16_t color) {
        const int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0);
        const int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
        int error = dx + dy;
        for (;;) {
            drawPixel(x0, y0, color);
            if (x0 == x1 && y0 == y1) break;
            const int twice = 2 * error;
            if (twice >= dy) { error += dy; x0 += sx; }
            if (twice <= dx) { error += dx; y0 += sy; }
        }
    }
    void drawCircle(int cx, int cy, int radius, uint16_t color) {
        int x = radius, y = 0, error = 1 - radius;
        while (x >= y) {
            drawPixel(cx + x, cy + y, color); drawPixel(cx + y, cy + x, color);
            drawPixel(cx - y, cy + x, color); drawPixel(cx - x, cy + y, color);
            drawPixel(cx - x, cy - y, color); drawPixel(cx - y, cy - x, color);
            drawPixel(cx + y, cy - x, color); drawPixel(cx + x, cy - y, color);
            ++y;
            if (error < 0) error += 2 * y + 1;
            else { --x; error += 2 * (y - x) + 1; }
        }
    }
    void setFont(const fonts::Font* selectedFont) { face_ = selectedFont; }
    void setTextSize(float size) { size_ = size; }
    void setTextColor(uint16_t foreground, uint16_t background) { fg_ = foreground; bg_ = background; }
    void setTextWrap(bool) {}
    int textWidth(const char* text) const {
        int width = 0;
        for (const unsigned char* ch = reinterpret_cast<const unsigned char*>(text); *ch; ++ch)
            width += int((face_ ? face_->widths[*ch >= 32 && *ch <= 127 ? *ch - 32 : 0] : 6) * size_);
        return width;
    }
    void drawString(const char* text, int x, int y) {
        for (const unsigned char* ch = reinterpret_cast<const unsigned char*>(text); *ch; ++ch) {
            if (face_) {
                const unsigned code = *ch >= 32 && *ch <= 127 ? *ch - 32 : 0;
                const int width = face_->widths[code];
                const uint8_t* glyph = face_->glyphs[code];
                fillRect(x, y, int(width * size_), int(face_->height * size_), bg_);
                auto pixel = [&](int column, int row) {
                    const int left = int(column * size_), top = int(row * size_);
                    fillRect(x + left, y + top, std::max(1, int((column + 1) * size_) - left),
                             std::max(1, int((row + 1) * size_) - top), fg_);
                };
                if (face_->rle) {
                    int position = 0;
                    while (position < width * face_->height) {
                        const uint8_t run = *glyph++;
                        const int count = (run & 127) + 1;
                        for (int i = 0; i < count && position < width * face_->height; ++i, ++position)
                            if (run & 128) pixel(position % width, position / width);
                    }
                } else {
                    const int stride = (width + 6) / 8;
                    for (int row = 0; row < face_->height; ++row)
                        for (int column = 0; column < width - 1; ++column)
                            if (glyph[row * stride + column / 8] & (128 >> (column % 8))) pixel(column, row);
                }
                x += int(width * size_);
                continue;
            }
            for (int column = 0; column < 6; ++column) {
                const unsigned bits = column < 5 ? font[*ch * 5 + column] : 0;
                for (int row = 0; row < 8; ++row)
                    fillRect(x + int(column * size_), y + int(row * size_), int(size_), int(size_), (bits & (1u << row)) ? fg_ : bg_);
            }
            x += int(6 * size_);
        }
    }
private:
    float size_ = 1;
    const fonts::Font* face_ = nullptr;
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
