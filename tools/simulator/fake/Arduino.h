// Copyright (c) 2026 Luis Llamas. SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include <stddef.h>
inline uint32_t simTime = 0;
inline uint32_t millis() { return simTime; }
inline void delay(uint32_t ms) { simTime += ms; }
