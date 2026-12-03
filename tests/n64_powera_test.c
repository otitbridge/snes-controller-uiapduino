// SPDX-License-Identifier: MIT
#include "../firmware/n64_probe/n64_powera.h"
#include <assert.h>
#include <string.h>

int main(void) {
    // One physical input at a time, in Joybus bit order, plus the neutral state.
    const uint8_t expected[][5] = {
        {0,0,2,128,128}, {0,0,6,128,128}, {0,0,4,128,128}, {0,0,0,128,128},
        {0,2,8,128,128}, {64,0,8,128,128}, {4,0,8,128,128}, {2,0,8,128,128},
        {0,0,8,255,128}, {0,0,8,0,128}, {0,0,8,128,255}, {0,0,8,128,0},
        {32,0,8,128,128}, {16,0,8,128,128}, {0,0,8,128,128}
    };
    for (unsigned i = 0; i < 15; ++i) {
        unsigned mask = i < 14 ? 1u << i : 0;
        uint8_t raw[] = {(uint8_t)mask,(uint8_t)(mask >> 8),0,0};
        uint8_t report[8];
        n64PowerAReport(raw,report);
        uint8_t buttons[] = {report[0],report[1],report[2],report[5],report[6]};
        assert(memcmp(buttons,expected[i],sizeof(buttons)) == 0);
        assert(report[3] == 128 && report[4] == 128 && report[7] == 0);
    }
    const int values[] = {-128,-80,-40,0,40,80,127};
    const uint8_t axes[] = {0,0,64,128,191,255,255};
    for (unsigned i = 0; i < 7; ++i) {
        uint8_t raw[] = {0,0,(uint8_t)values[i],(uint8_t)values[i]}, report[8];
        n64PowerAReport(raw,report);
        assert(report[3] == axes[i] && report[4] == axes[6-i]);
    }
}
