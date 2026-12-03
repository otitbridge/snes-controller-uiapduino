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

static void captureOne(uint8_t *p, uint32_t origin, int after_ack, uint32_t observed_ack) {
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
#ifdef N64_PHASE_COMPARE
    // Byte 9 in a phase record is the observed ACK-to-poll delay (255 = untimed).
    uint32_t lag = (start - observed_ack) / ticks_per_us;
    p[9] = after_ack ? (lag < 254 ? lag : 254) : 255;
#else
    (void)after_ack;
    (void)observed_ack;
#endif
    if (status) memset(p + 10, 0, 4);
}

#ifdef N64_PHASE_COMPARE
enum { slot_ticks = 30173 * ticks_per_us };

static int before(uint32_t deadline) {
    return (int32_t)(SysTick->CNT - deadline) < 0;
}

static void capture(uint8_t epoch) {
    uint32_t origin = SysTick->CNT;
    uint32_t slot = origin;
    for (unsigned i = 0; i < sample_count; ++i, slot += slot_ticks) {
        // Two contiguous 48-trial arms. Reverse their order on the next epoch.
        int after_ack = (i >= sample_count / 2) ^ (epoch & 1);
        uint8_t marker[8] = {0xdc, epoch, i, after_ack};
        uint8_t *p = records[i];
        uint32_t end = slot + slot_ticks - 400 * ticks_per_us;
        while (before(slot)) {}
        memset(p, 0, sample_size);
        p[8] = 11; // Missing/ambiguous marker handshake; exclude the comparison.
        if (uiapwebhid_tx_busy() || !before(end)) continue;
        uiapwebhid_send(marker, sizeof(marker));
        uint32_t base = usb->eps[3].count;
        if (!uiapwebhid_tx_busy()) continue;
        if (after_ack) {
            while (before(end) && (uiapwebhid_tx_busy() || usb->eps[3].count == base)) {}
            uint32_t seen = SysTick->CNT;
            if (!before(end) || usb->eps[3].count - base != 1) continue;
            captureOne(p, origin, 1, seen);
        } else {
            // Free-running deadlines sweep USB frame phase in 173 us steps.
            while (before(slot + 6000 * ticks_per_us)) {}
            captureOne(p, origin, 0, 0);
            while (before(end) && (uiapwebhid_tx_busy() || usb->eps[3].count == base)) {}
            if (uiapwebhid_tx_busy() || usb->eps[3].count == base) p[8] = 11;
        }
    }
}
#else
static void capture(uint8_t epoch) {
    (void)epoch;
    uint32_t origin = SysTick->CNT;
    for (unsigned i = 0; i < sample_count; ++i) {
        captureOne(records[i], origin, 0, 0);
        Delay_Ms(2);
    }
}
#endif

// Collect a fresh batch, then send it. A complete new epoch proves freshness.
void timingLoop(void) {
    static uint8_t epoch, seq, part;
    if (uiapwebhid_tx_busy()) return;
    if (!seq && !part) {
        ++epoch;
        capture(epoch);
    }
#ifdef N64_PHASE_COMPARE
    const uint8_t tag = 0xd8;
#else
    const uint8_t tag = 0xd4;
#endif
    uint8_t report[8] = {tag + part, epoch, seq};
    memcpy(report + 3, records[seq] + 5 * part, part == 2 ? 4 : 5);
    uiapwebhid_send(report, sizeof(report));
    if (++part == 3) {
        part = 0;
        if (++seq == sample_count) seq = 0;
    }
}
#endif
