// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>

// Same analog range and Delta default mapping as the M5StickS3 N64 PowerA build.
static inline uint8_t n64PowerAAxis(int value) {
    if (value < -80) value = -80;
    if (value > 80) value = 80;
    return ((value + 80) * 255 + 80) / 160;
}

static inline void n64PowerAReport(const uint8_t raw[4], uint8_t report[8]) {
    const uint8_t buttons = raw[0], extra = raw[1];
    uint8_t out = 0;
    if (buttons & 0x80) out |= 1u << 1;  // A
    if (buttons & 0x40) out |= 1u << 2;  // B
    if (buttons & 0x20) out |= 1u << 6;  // Z
    if (extra & 0x20) out |= 1u << 4;    // L
    if (extra & 0x10) out |= 1u << 5;    // R
    const int dx = !!(buttons & 1) - !!(buttons & 2);
    const int dy = !!(buttons & 4) - !!(buttons & 8);
    static const uint8_t hat[3][3] = {{7,0,1},{6,8,2},{5,4,3}};
    static const uint8_t c_axis[4] = {128,255,0,128};
    report[0] = out;
    report[1] = (buttons & 0x10) ? 2 : 0;  // START is bit 9
    report[2] = hat[dy+1][dx+1];
    report[3] = n64PowerAAxis((int8_t)raw[2]);
    report[4] = n64PowerAAxis(-(int)(int8_t)raw[3]);
    report[5] = c_axis[extra & 3];
    report[6] = c_axis[(extra >> 2) & 3];
    report[7] = 0;
}
