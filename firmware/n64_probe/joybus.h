// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>

void joybusBegin();
// 3 was the undifferentiated timing/framing error in earlier probe builds.
enum JoybusStatus {
  JoybusOk = 0,
  JoybusIdleLow = 1,
  JoybusNoReply = 2,
  JoybusTxReleaseLate = 4,
  JoybusTxNextBitLate = 5,
  JoybusTurnaroundLow = 6,
  JoybusRxRiseTimeout = 7,
  JoybusRxFallTimeout = 8,
  JoybusRxBitPeriod = 9,
  JoybusRxLowWidth = 10
};
#ifdef __cplusplus
extern "C"
#endif
uint8_t joybusPoll(uint8_t data[4]);
