// SPDX-License-Identifier: MIT
// Copyright (c) 2026 otitbridge
#include <Arduino.h>
#include <uiapusb.h>

#ifndef UIAP_GAMEPAD_HID
#error "Use scripts/build_gamepad.sh with the project-local gamepad core."
#endif
#ifndef UIAP_GAMEPAD_MANUAL
#define UIAP_GAMEPAD_MANUAL 0
#endif
#if UIAP_GAMEPAD_MANUAL != 0 && UIAP_GAMEPAD_MANUAL != 1
#error "UIAP_GAMEPAD_MANUAL must be 0 or 1."
#endif

void setup() {
#if UIAP_GAMEPAD_MANUAL
  // Spare UIAPduino only, SFC disconnected. Never drive these pins.
  pinMode(GPIO_PIN_7, INPUT_PULLUP);  // PC5: button 1 to GND
  pinMode(GPIO_PIN_8, INPUT_PULLUP);  // PC6: X positive to GND
#endif
  uiapgamepad_set(0, 0, 0);
  uiapusb_begin();
}

void loop() {
#if UIAP_GAMEPAD_MANUAL
  const uint8_t buttons = digitalRead(GPIO_PIN_7) == LOW ? 1 : 0;
  const int8_t x = digitalRead(GPIO_PIN_8) == LOW ? 127 : 0;
  uiapgamepad_set(x, 0, buttons);
#else
  uiapgamepad_set(0, 0, 0);
#endif
  // USB interrupts stay enabled, including while no host is connected.
  delay(10);
}
