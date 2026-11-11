// SPDX-License-Identifier: MIT
#include <Arduino.h>
#include <uiapusb.h>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
void setup();
void loop();
static unsigned inputs, pins, starts, writes;
static uint8_t report[3];
static void check(bool ok) { if (!ok) { std::fputs("FAIL: DPad probe\n", stderr); std::exit(1); } }
void pinMode(uint32_t pin, uint32_t mode) {
  check(UIAP_GAMEPAD_MANUAL && mode == INPUT_PULLUP && pin == 7 + pins++);
}
int digitalRead(uint32_t pin) {
  check(UIAP_GAMEPAD_MANUAL && pin >= 7 && pin <= 9);
  return inputs & (1u << (pin - 7)) ? LOW : HIGH;
}
void delay(unsigned long ms) { check(ms == 10); }
extern "C" void uiapgamepad_set(int8_t x, int8_t y, uint8_t b) {
  report[0] = x; report[1] = y; report[2] = b; ++writes;
}
static void expect(unsigned state) {
  if (!UIAP_GAMEPAD_MANUAL) state = 0;
  check(report[0] == ((state & 2) ? 8 : 0) &&
        report[1] == ((state & 4) ? 1 : 0) && report[2] == (state & 1));
}
extern "C" void uiapusb_begin() { check(writes == 1); expect(inputs); ++starts; }
int main() {
  inputs = 7; setup();
  check(starts == 1 && pins == (UIAP_GAMEPAD_MANUAL ? 3u : 0u));
  // Every directed transition, including partial releases, then sustained hold.
  for (unsigned a=0; a<8; ++a) for (unsigned b=0; b<8; ++b) {
    inputs=a; loop(); expect(a); inputs=b;
    for (unsigned n=0; n<100; ++n) { loop(); expect(b); }
  }
  inputs=0; loop(); expect(0);
  // Full exposed API, including reserved padding sanitization and all 8 buttons.
  for (unsigned d=0; d<256; ++d) for (unsigned b=0; b<256; ++b)
    for (unsigned h : {0u, 1u, 255u}) {
      uiapgamepad_dpad_set(d,b,h);
      check(report[0]==(d&15) && report[1]==(h!=0) && report[2]==b);
    }
  std::puts("PASS: DPad/Home API, 8 buttons, padding, startup hold, all jumper transitions, hold and release");
}
