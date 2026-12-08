// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: MIT
#include <M5Unified.h>
#include <esp_system.h>
#include <string.h>
#include "Config.h"
#include "StarfieldNetwork.h"
#include "PanelView.h"

M5Canvas canvas(&M5.Display);
starfield::PowerModel powerModel;
starfield::PanelView panel(canvas);
starfield::PanelState panelState;
uint32_t commandId = 0, sentAt = 0, lastDemo = 0, lastRender = 0;
bool pending = false, dirty = true, networkReady = true;
uint8_t refreshCount = 0;

void sendProfile() {
    if (pending) return;
    ++commandId;
    if (!panelState.demo && network::submit(commandId, powerModel.values())) {
        pending = true;
        sentAt = millis();
        panelState.status = "AWAITING BRIDGE";
    } else panelState.status = panelState.demo ? "AUTO PREVIEW" : "LOCAL PREVIEW";
    dirty = true;
}

void chooseProfile(int profile) {
    if (pending || profile < 0 || profile >= config::ProfileCount) return;
    if (powerModel.select(static_cast<uint8_t>(profile))) sendProfile();
}

void setup() {
    auto cfg = M5.config();
    cfg.internal_imu = false;
    cfg.internal_spk = false;
    M5.begin(cfg);
    M5.Display.setRotation(1);
    M5.Display.setTextWrap(false);
    M5.Display.setAutoDisplay(false);
    M5.Display.setBrightness(160);
    canvas.setColorDepth(4);
    if (!canvas.createSprite(M5.Display.width(), M5.Display.height())) {
        M5.Display.fillScreen(TFT_WHITE);
        M5.Display.setTextColor(TFT_BLACK, TFT_WHITE);
        M5.Display.drawString("Canvas allocation failed. Enable PSRAM.", 4, 4);
        M5.Display.display();
        while (true) delay(1000);
    }
    canvas.setTextWrap(false);
    commandId = esp_random();
    networkReady = network::begin();
    panelState.demo = !STARFIELD_NETWORK;
    panelState.status = panelState.demo ? "AUTO PREVIEW" : "LOCAL PREVIEW";
    lastDemo = millis();
}

void loop() {
    M5.update();
    const uint32_t now = millis();
    const bool online = network::online();
    if (online != panelState.online) {
        panelState.online = online;
        dirty = true;
    }
    network::Reply reply;
    if (network::poll(reply) && pending && reply.id == commandId) {
        if (!strcmp(reply.state, "working")) panelState.status = "SENDING KEYS";
        else {
            pending = false;
            if (!strcmp(reply.state, "sent")) panelState.status = "KEYS SENT";
            else if (!strcmp(reply.state, "preview")) panelState.status = "BRIDGE PREVIEW";
            else panelState.status = "BRIDGE ERROR";
        }
        dirty = true;
    }
    if (pending && now - sentAt >= config::CommandTimeoutMs) {
        pending = false;
        panelState.status = "BRIDGE TIMEOUT";
        dirty = true;
    }
    if (M5.BtnB.wasHold() && !pending) {
        panelState.demo = !panelState.demo;
        panelState.status = panelState.demo ? "AUTO PREVIEW" : "LOCAL PREVIEW";
        lastDemo = now;
        dirty = true;
    } else if (M5.BtnB.wasClicked() && !pending) {
        panelState.demo = false;
        sendProfile();
    }
    if (M5.BtnA.wasPressed() && !pending) {
        panelState.demo = false;
        chooseProfile((powerModel.profile() + config::ProfileCount - 1) % config::ProfileCount);
    }
    if (M5.BtnC.wasPressed() && !pending) {
        panelState.demo = false;
        chooseProfile((powerModel.profile() + 1) % config::ProfileCount);
    }
    if (M5.Touch.getCount() && !pending) {
        const auto touch = M5.Touch.getDetail();
        if (touch.wasPressed()) {
            const int x = touch.x * 960 / M5.Display.width();
            const int y = touch.y * 540 / M5.Display.height();
            const int profile = starfield::PanelView::profileAt(x, y);
            const int system = starfield::PanelView::systemAt(x, y);
            panelState.demo = false;
            if (profile >= 0) chooseProfile(profile);
            else if (system >= 0 && powerModel.adjust(system, y < starfield::PanelView::RailMidY ? 1 : -1)) {
                panelState.status = "CUSTOM / PRESS B";
                dirty = true;
            } else dirty = true;
        }
    }
    if (panelState.demo && now - lastDemo >= config::DemoIntervalMs) {
        lastDemo = now;
        chooseProfile((powerModel.profile() + 1) % config::ProfileCount);
    }
    if (!networkReady) panelState.status = "NETWORK INIT ERROR";
    if (dirty && now - lastRender >= 300 && !M5.Display.displayBusy()) {
        const bool fullRefresh = refreshCount++ % config::FullRefreshEvery == 0;
        M5.Display.setEpdMode(fullRefresh ? m5gfx::epd_quality : m5gfx::epd_fast);
        panel.draw(powerModel, panelState);
        canvas.pushSprite(0, 0);
        M5.Display.display();
        dirty = false;
        lastRender = now;
    }
    delay(10);
}
