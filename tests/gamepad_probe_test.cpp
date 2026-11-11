// SPDX-License-Identifier: MIT
// Copyright (c) 2026 otitbridge
#include <Arduino.h>
#include <stdio.h>
#include <stdlib.h>
void setup();
void loop();
static unsigned pins, starts, sets, reads;
static bool button, right;
static int staged_x, staged_y;
static unsigned staged_buttons;
static void check(bool ok) { if (!ok) { fputs("FAIL: gamepad sketch\n", stderr); exit(1); } }
void pinMode(uint32_t pin, uint32_t mode) {
    check(UIAP_GAMEPAD_MANUAL && mode == INPUT_PULLUP && pin == 7 + pins); ++pins;
}
int digitalRead(uint32_t pin) {
    check(UIAP_GAMEPAD_MANUAL && (pin == 7 || pin == 8)); ++reads;
    return (pin == 7 ? button : right) ? LOW : HIGH;
}
void delay(unsigned long ms) { check(ms == 10); }
extern "C" void uiapgamepad_set(int8_t x, int8_t y, uint8_t buttons) {
    staged_x = x; staged_y = y; staged_buttons = buttons; ++sets;
}
extern "C" void uiapusb_begin() {
    check(sets == 1 && staged_x == 0 && staged_y == 0 && staged_buttons == 0); ++starts;
}
static void sample(bool b, bool r) {
    button = b; right = r;
    const unsigned before = sets;
    loop();
    check(sets == before + 1 && staged_y == 0 &&
          staged_x == (UIAP_GAMEPAD_MANUAL && r ? 127 : 0) &&
          staged_buttons == (UIAP_GAMEPAD_MANUAL && b ? 1u : 0u));
}
int main() {
    // A held switch at startup must not need an extra press after USB begins.
    button = right = true;
    setup();
    check(starts == 1 && pins == (UIAP_GAMEPAD_MANUAL ? 2u : 0u));
    for (unsigned i = 0; i < 100; ++i) sample(true, true);
    sample(false, true); sample(true, false); sample(false, false);
    check(reads == (UIAP_GAMEPAD_MANUAL ? 206u : 0u));
    printf("PASS: gamepad %s sketch: startup, hold, partial release, neutral\n",
           UIAP_GAMEPAD_MANUAL ? "manual" : "neutral");
}
