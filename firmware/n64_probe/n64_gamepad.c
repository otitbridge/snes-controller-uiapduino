// SPDX-License-Identifier: MIT
#ifdef UIAP_N64_GAMEPAD
#include <ch32fun.h>
#include "rv003usb.h"
#include "uiapusb.h"
#include "joybus.h"
#include "n64_powera.h"

#if !defined(UIAP_POWERA_INPUT) || FUNCONF_SYSTEM_CORE_CLOCK != 48000000
#error The N64 gamepad requires the 48 MHz PowerA-compatible core.
#endif

void n64PublishNeutral(void) {
    const uint8_t neutral[8] = {0, 0, 8, 128, 128, 128, 128, 0};
    uiapgamepad_set_report(neutral);
}

void n64GamepadPoll(void) {
    enum { us = 48, period = 4000 * us, fallback = 6000 * us };
    static uint32_t last_poll, last_good;
    static int have_input;
    const volatile struct rv003usb_internal *usb = &rv003usb_internal_data;
    uint32_t frame = usb->last_se0_cyccount;
    uint32_t now = SysTick->CNT;
    uint32_t elapsed = now - last_poll;
    if (elapsed < period) return;
    // Wait for a quiet part of a recent keepalive frame even if EP1 sends NAK.
    // A bounded fallback keeps reading if keepalives stop.
    uint32_t phase = now - frame;
    if (elapsed < fallback && (!frame || phase < 250 * us || phase > 350 * us)) return;
    last_poll = now;

    uint8_t raw[4] = {0};
    if (joybusPoll(raw) == JoybusOk) {
        uint8_t report[8];
        n64PowerAReport(raw, report);
        uiapgamepad_set_report(report);
        last_good = now;
        have_input = 1;
    } else if (have_input && now - last_good >= 32 * 1000 * us) {
        n64PublishNeutral();
        have_input = 0;
    }
}
#endif
