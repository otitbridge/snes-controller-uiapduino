// SPDX-License-Identifier: MIT
// Copyright (c) 2026 otitbridge
#include <Arduino.h>
#include <uiapusb.h>
#ifndef UIAP_GAMEPAD_DPAD
#error "Use bash scripts/build_gamepad.sh manual dpad"
#endif
#ifndef UIAP_GAMEPAD_MANUAL
#define UIAP_GAMEPAD_MANUAL 0
#endif
#if UIAP_GAMEPAD_MANUAL != 0 && UIAP_GAMEPAD_MANUAL != 1
#error "UIAP_GAMEPAD_MANUAL must be 0 or 1"
#endif

static void publish_inputs() {
#if UIAP_GAMEPAD_MANUAL
  const uint8_t buttons = digitalRead(GPIO_PIN_7) == LOW ? 1 : 0;
  const uint8_t directions = digitalRead(GPIO_PIN_8) == LOW ? 8 : 0;
  const uint8_t home = digitalRead(GPIO_PIN_9) == LOW ? 1 : 0;
  uiapgamepad_dpad_set(directions, buttons, home);
#else
  uiapgamepad_dpad_set(0, 0, 0);
#endif
}

void setup() {
#if UIAP_GAMEPAD_MANUAL
  // Spare board only, with SFC disconnected. All three pins are inputs.
  pinMode(GPIO_PIN_7, INPUT_PULLUP); // PC5: Button 1
  pinMode(GPIO_PIN_8, INPUT_PULLUP); // PC6: DPad Right
  pinMode(GPIO_PIN_9, INPUT_PULLUP); // PC7: Home
#endif
  publish_inputs();
  uiapusb_begin();
}

void loop() {
  publish_inputs();
  delay(10);
}
