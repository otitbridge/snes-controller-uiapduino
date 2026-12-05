// SPDX-License-Identifier: MIT
#if defined(UIAP_UPDATE_CRC32) && defined(UIAP_N64_GAMEPAD)
#include <Arduino.h>
#include "joybus.h"
#include "gamepad_update.h"

namespace {
bool startupChordHeld() {
    delay(80); // Let the N64 controller initialize at power-on.
    const uint32_t start = millis();
    uint32_t first = 0, last = 0;
    while (millis() - start < 1500) {
        uint8_t raw[4] = {};
        const uint32_t now = millis();
        if (joybusPoll(raw) == JoybusOk) {
            // A, B, START only. Ignore the stick and the two reserved bits.
            if (raw[0] != 0xd0 || (raw[1] & 0x3f)) return false;
            if (!first || now - last > 32) first = now;
            last = now;
            if (now - first >= 1000) return true;
        } else if (!first && now - start >= 250) {
            return false;
        }
        delay(4);
    }
    return false;
}

}

void n64CheckUsbUpdate() {
    if (startupChordHeld()) GamepadUpdater::enterIfInstalled();
}
#endif
