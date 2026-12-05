// SPDX-License-Identifier: MIT
#if defined(UIAP_UPDATE_CRC32) && defined(UIAP_N64_GAMEPAD)
#include <Arduino.h>
#include "joybus.h"

namespace {
constexpr uintptr_t updaterAddress = 0x08003800;
static_assert(UIAP_UPDATE_BYTES > 0 && UIAP_UPDATE_BYTES <= 2048,
              "updater must fit in the last 2 KiB of user flash");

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

bool updaterMatches() {
    const auto *image = reinterpret_cast<const volatile uint8_t *>(updaterAddress);
    uint32_t crc = 0xffffffff;
    for (unsigned i = 0; i < UIAP_UPDATE_BYTES; ++i) {
        crc ^= image[i];
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1u) ? 0xedb88320u : 0u);
    }
    return ~crc == UIAP_UPDATE_CRC32;
}
}

void n64CheckUsbUpdate() {
    if (!startupChordHeld() || !updaterMatches()) return;
    // uiap_core_begin() already drove D- low. Use the V1.4 core's CC setup
    // before handing the USB pins to the updater. The gamepad never attached.
    GPIOC->BCR = 1u << 4;
    GPIOD->BCR = 1u << 2;
    GPIOC->CFGLR = (GPIOC->CFGLR & ~(0xfu << 16)) | (2u << 16);
    GPIOD->CFGLR = (GPIOD->CFGLR & ~(0xfu << 8)) | (2u << 8);
    delay(10);
    noInterrupts();
    NVIC_DisableIRQ(EXTI7_0_IRQn);
    EXTI->INTFR = 1u << 4;
    NVIC_ClearPendingIRQ(EXTI7_0_IRQn);
    reinterpret_cast<void (*)()>(updaterAddress)();
    __builtin_unreachable();
}
#endif
