// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: MIT
#pragma once
#include "Config.h"

namespace starfield {
class PowerModel {
public:
    PowerModel() { select(0); }
    bool select(uint8_t profile);
    bool adjust(uint8_t system, int delta);
    uint8_t used() const;
    uint8_t reserve() const { return config::ReactorPower - used(); }
    uint8_t power(uint8_t system) const { return system < config::SystemCount ? values_[system] : 0; }
    uint8_t profile() const { return profile_; }
    bool custom() const { return custom_; }
    const uint8_t* values() const { return values_; }
private:
    uint8_t values_[config::SystemCount] = {};
    uint8_t profile_ = 0;
    bool custom_ = false;
};
}
