// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: MIT
#include "PowerModel.h"
#include <string.h>

namespace starfield {
uint8_t PowerModel::used() const {
    uint8_t total = 0;
    for (auto value : values_) total += value;
    return total;
}

bool PowerModel::select(uint8_t profile) {
    if (profile >= config::ProfileCount) return false;
    unsigned sum = 0;
    for (unsigned i = 0; i < config::SystemCount; ++i) {
        if (config::Profiles[profile][i] > config::Capacity[i]) return false;
        sum += config::Profiles[profile][i];
    }
    if (sum > config::ReactorPower) return false;
    memcpy(values_, config::Profiles[profile], sizeof values_);
    profile_ = profile;
    custom_ = false;
    return true;
}

bool PowerModel::adjust(uint8_t system, int delta) {
    if (system >= config::SystemCount || (delta != -1 && delta != 1)) return false;
    const int next = values_[system] + delta;
    if (next < 0 || next > config::Capacity[system] || (delta > 0 && reserve() == 0)) return false;
    values_[system] = static_cast<uint8_t>(next);
    custom_ = true;
    return true;
}
}
