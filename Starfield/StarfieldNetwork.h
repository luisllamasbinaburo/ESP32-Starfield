// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: MIT
#pragma once
#include "Config.h"

namespace network {
struct Reply { uint32_t id; char state[20]; };
bool begin();
bool online();
bool submit(uint32_t id, const uint8_t* values);
bool poll(Reply& reply);
}
