// SPDX-License-Identifier: MIT
#include <Arduino.h>
#include "joybus.h"

#ifdef UIAP_N64_GAMEPAD
extern "C" void n64PublishNeutral(void);
extern "C" void n64GamepadPoll(void);

#ifdef UIAP_UPDATE_CRC32
void n64CheckUsbUpdate();
#endif

void setup() {
  joybusBegin();
#ifdef UIAP_UPDATE_CRC32
  n64CheckUsbUpdate();
#endif
  n64PublishNeutral();
  uiapusb_begin();
}

void loop() {
  n64GamepadPoll();
}
#else
#if !defined(UIAP_WEBHID) || !defined(UIAP_COMPOSITE_HID)
#error "Build the N64 probe for the diagnostic vendor HID interface (usb=kbdweb)."
#endif

#ifdef N64_CAPTURE_COMPARISON
// Both batches use the same poll loop and cadence. Replay allows the reader
// to attach after enumeration without losing the pre-USB observations.
constexpr uint8_t kBatchSize = 96;
struct Sample {
  uint8_t status;
  uint8_t raw[4];
};
static Sample batches[2][kBatchSize];

static void captureBatch(Sample* batch) {
  for (unsigned i = 0; i < kBatchSize; ++i) {
    batch[i].status = joybusPoll(batch[i].raw);
    delay(2);
  }
}
#endif

void setup() {
  joybusBegin();
#ifdef N64_CAPTURE_COMPARISON
  delay(80);
  captureBatch(batches[0]);
#endif
  uiapusb_begin();
}

#ifdef N64_CAPTURE_TIMING
extern "C" void timingLoop(void);
#endif

void loop() {
#if defined(N64_CAPTURE_TIMING)
  timingLoop();
#elif defined(N64_CAPTURE_COMPARISON)
  static bool started;
  static bool captured;
  static uint8_t index, phase;
  if (!uiapwebhid_tx_busy()) {
    if (!started) {
      const uint8_t ready[8] = {'N', 'W'};
      uiapwebhid_send(ready, sizeof(ready));
      started = true;
    } else {
      // The pending ready report has been read by the USB host.
      if (!captured) {
        captureBatch(batches[1]);
        captured = true;
      }
      const Sample& sample = batches[phase][index];
      uint8_t report[8] = {'N', static_cast<uint8_t>(phase ? 'U' : 'P'),
                           index, sample.status};
      memcpy(report + 4, sample.raw, 4);
      uiapwebhid_send(report, sizeof(report));
      phase ^= 1;
      if (!phase) index = (index + 1) % kBatchSize;
    }
  }
#else
  static uint8_t sequence;
  if (!uiapwebhid_tx_busy()) {
    uint8_t report[8] = {'N', '6', sequence++};
    report[3] = joybusPoll(report + 4);
    uiapwebhid_send(report, sizeof(report));
  }
#endif
  delay(11);
}
#endif
