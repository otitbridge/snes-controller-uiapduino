// SPDX-License-Identifier: MIT
// Copyright (c) 2026 otitbridge
#pragma once
#include <stdint.h>

// Test double for the two upstream APIs used by usb_backend.cpp. Real headers
// and implementations are checked separately by the MCU firmware build.
extern "C" {
void uiapusb_begin(void);
void uiapgamepad_set(int8_t x, int8_t y, uint8_t buttons);
void uiapkbd_keyboard_set(uint8_t modifier,
                          uint8_t k0, uint8_t k1, uint8_t k2,
                          uint8_t k3, uint8_t k4, uint8_t k5);
void uiapwebhid_send(const uint8_t* buf, uint8_t len);
uint8_t uiapwebhid_tx_busy(void);
}
