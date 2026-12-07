// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>

// Set to 1 after copying secrets.example.h to secrets.h.
#ifndef STARFIELD_NETWORK
#define STARFIELD_NETWORK 0
#endif

namespace config {
constexpr uint8_t ReactorPower = 29;
constexpr uint8_t SystemCount = 6;
constexpr uint8_t ProfileCount = 4;
constexpr uint8_t Capacity[SystemCount] = {12, 12, 8, 12, 7, 10};
constexpr const char* Labels[SystemCount] = {"LAS", "BAL", "MIS", "ENG", "SHD", "GRV"};
constexpr const char* Names[ProfileCount] = {"BALANCED", "COMBAT", "CRUISE", "ESCAPE"};
constexpr uint8_t Profiles[ProfileCount][SystemCount] = {
    {6, 6, 6, 5, 6, 0},
    {10, 6, 0, 6, 7, 0},
    {0, 0, 0, 12, 7, 0},
    {0, 0, 0, 12, 7, 10}
};
constexpr uint32_t DemoIntervalMs = 3500;
constexpr uint32_t CommandTimeoutMs = 30000;
constexpr uint8_t FullRefreshEvery = 12;
constexpr uint32_t RetryMs = 5000;
constexpr const char* CommandTopic = "starfield/paper01/command";
constexpr const char* StatusTopic = "starfield/paper01/status";

constexpr bool profilesValid() {
    for (unsigned system = 0; system < SystemCount; ++system)
        if (Capacity[system] > 12) return false;
    for (unsigned profile = 0; profile < ProfileCount; ++profile) {
        unsigned sum = 0;
        for (unsigned system = 0; system < SystemCount; ++system) {
            if (Profiles[profile][system] > Capacity[system]) return false;
            sum += Profiles[profile][system];
        }
        if (sum > ReactorPower) return false;
    }
    return true;
}
static_assert(ReactorPower > 0 && ReactorPower <= 72, "ReactorPower must be between 1 and 72.");
static_assert(FullRefreshEvery > 0, "FullRefreshEvery must be greater than zero.");
static_assert(profilesValid(), "Every profile must fit the reactor budget and system capacities (0-12).");
}
