// SPDX-License-Identifier: MIT
#include <ch32fun.h>
#include "joybus.h"

namespace {
constexpr uint32_t kPin = 1u << 5;  // PC5, V1.4 header 7
constexpr unsigned kTicksPerUs = 48;
static_assert(FUNCONF_SYSTEM_CORE_CLOCK == 48000000, "Joybus probe requires 48 MHz");

inline uint32_t ticks() { return SysTick->CNT; }

inline void waitUntil(uint32_t deadline) {
  while (static_cast<int32_t>(ticks() - deadline) < 0) {}
}

// Each edge has a bounded wait, including when no controller is attached.
template<bool High>
inline bool waitLevel(uint32_t since, unsigned limit, uint32_t& edge) {
  do {
    bool high = (GPIOC->INDR & kPin) != 0;
    edge = ticks();
    if (edge - since > limit) return false;
    if (high == High) return true;
  } while (true);
}
}

void joybusBegin() {
  RCC->APB2PCENR |= RCC_APB2Periph_GPIOC;
  GPIOC->BSHR = kPin;  // Preload released before enabling open drain.
  constexpr unsigned shift = 5 * 4;
  GPIOC->CFGLR = (GPIOC->CFGLR & ~(0xfu << shift)) |
                  ((GPIO_CNF_OUT_OD | GPIO_Speed_10MHz) << shift);
}

uint8_t joybusPoll(uint8_t data[4]) {
  if (!(GPIOC->INDR & kPin)) return JoybusIdleLow;
  // Send 0x01 MSB first, followed by the one-microsecond stop pulse.
  // Leave the software USB interrupt enabled. Discard interrupted transactions.
  uint32_t start = ticks();
  for (unsigned i = 0; i < 9; ++i) {
    GPIOC->BCR = kPin;
    unsigned low = (i < 7 ? 3 : 1) * kTicksPerUs;
    waitUntil(start + low);
    GPIOC->BSHR = kPin;
    if (ticks() - start > low + kTicksPerUs / 2) return JoybusTxReleaseLate;
    if (i < 8) {
      start += 4 * kTicksPerUs;
      waitUntil(start);
      if (ticks() - start > kTicksPerUs / 2) return JoybusTxNextBitLate;
    }
  }
  uint32_t high, falling;
  if (!waitLevel<true>(ticks(), 2 * kTicksPerUs, high)) return JoybusTurnaroundLow;
  if (!waitLevel<false>(high, 16 * kTicksPerUs, falling)) return JoybusNoReply;

  // Capture edge timestamps first; decode after the controller's stop bit.
  uint16_t widths[33];
  for (unsigned i = 0; i < 33; ++i) {
    if (!waitLevel<true>(falling, 5 * kTicksPerUs, high)) return JoybusRxRiseTimeout;
    widths[i] = high - falling;
    if (i < 32) {
      uint32_t next;
      if (!waitLevel<false>(high, 5 * kTicksPerUs, next)) return JoybusRxFallTimeout;
      unsigned period = next - falling;
      if (period < 3 * kTicksPerUs || period > 5 * kTicksPerUs) return JoybusRxBitPeriod;
      falling = next;
    }
  }
  for (unsigned i = 0; i < 33; ++i) {
    if (widths[i] < kTicksPerUs / 3 || widths[i] > 4 * kTicksPerUs) return JoybusRxLowWidth;
  }
  for (unsigned i = 0; i < 32; ++i)
    data[i / 8] = (data[i / 8] << 1) | (widths[i] < 2 * kTicksPerUs);
  return JoybusOk;
}
