// SPDX-License-Identifier: MIT
// Copyright (c) 2026 otitbridge
#pragma once

#include <stdint.h>

namespace UsbBackend {

// Stage neutral before enabling USB. Call once from setup().
void begin();

// Publish the latest input state from the main loop. selectBackspace applies
// only to the keyboard report. Host receipt is asynchronous.
#ifdef UIAP_GAMEPAD_HID
void stageButtons(uint16_t buttons);
#else
void stageButtons(uint16_t buttons, bool selectBackspace = false);
#endif

}  // namespace UsbBackend
