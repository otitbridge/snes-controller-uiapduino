// SPDX-License-Identifier: MIT
#ifdef N64_CAPTURE_TIMING
#include <ch32fun.h>
#include <string.h>
#include "rv003usb.h"
#include "uiapusb.h"
#include "joybus.h"

enum { sample_count = 96, sample_size = 14, ticks_per_us = 48 };
static uint8_t records[sample_count][sample_size];
static const volatile struct rv003usb_internal *const usb = &rv003usb_internal_data;

static void capture(void) {
    uint32_t origin = SysTick->CNT;
    for (unsigned i = 0; i < sample_count; ++i) {
        uint8_t *p = records[i];
        uint32_t ack[3];
        for (unsigned ep = 1; ep <= 3; ++ep) ack[ep-1] = usb->eps[ep].count;
        uint32_t prior = usb->last_se0_cyccount;
        uint32_t start = SysTick->CNT;
        uint8_t status = joybusPoll(p + 10);
        uint32_t end = SysTick->CNT;
        uint32_t latest = usb->last_se0_cyccount;
        unsigned flags = 0;
        for (unsigned ep = 1; ep <= 3; ++ep) {
            if (ack[ep-1] != usb->eps[ep].count) flags |= 1u << (ep-1);
        }
        if (latest != prior) flags |= 8;
        uint32_t offset = start - origin;
        uint32_t duration = end - start;
        uint32_t age = (start - prior) / ticks_per_us;
        uint16_t dt = duration < UINT16_MAX ? duration : UINT16_MAX;
        uint16_t age_us = prior && age < UINT16_MAX ? age : UINT16_MAX;
        memcpy(p, &offset, 4);
        memcpy(p + 4, &dt, 2);
        memcpy(p + 6, &age_us, 2);
        p[8] = status | (flags << 4);
        p[9] = UINT8_MAX;
        if (latest != prior && latest - start <= duration) {
            uint32_t us = (latest - start) / ticks_per_us;
            p[9] = us < 254 ? us : 254;
        }
        if (status) memset(p + 10, 0, 4);
        Delay_Ms(2);
    }
}

// Collect a fresh batch, then send it. A complete new epoch proves freshness.
void timingLoop(void) {
    static uint8_t epoch, seq, part;
    if (uiapwebhid_tx_busy()) return;
    if (!seq && !part) {
        ++epoch;
        capture();
    }
    uint8_t report[8] = {0xd4 + part, epoch, seq};
    memcpy(report + 3, records[seq] + 5 * part, part == 2 ? 4 : 5);
    uiapwebhid_send(report, sizeof(report));
    if (++part == 3) {
        part = 0;
        if (++seq == sample_count) seq = 0;
    }
}
#endif
