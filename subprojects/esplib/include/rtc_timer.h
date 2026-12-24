#pragma once

#include <stdbool.h>
#include <stdint.h>

// ESP32-C6 TRM 12.4.3, 12.9. RTC_SLOW_CLK runs independently of HP SYSTIMER.
// Both firmware builds should use the same measured RTC_SLOW_CLK rate.
#if defined(LP_SYSTIMER_HZ) && !defined(RTC_TIMER_HZ)
#define RTC_TIMER_HZ LP_SYSTIMER_HZ
#endif
#ifndef RTC_TIMER_HZ
#define RTC_TIMER_HZ 136000u
#endif
_Static_assert(RTC_TIMER_HZ > 0, "LP timer requires a nonzero clock");

#ifndef RTC_TIMER_BASE
#define RTC_TIMER_BASE 0x600B0C00u
#endif
#define RTC_TIMER_MASK UINT64_C(0xffffffffffff)
#define RTC_TIMER_ENABLE (1u << 31)
#define RTC_TIMER_UPDATE (1u << 28)

// Assign a single writer per target. PMU wake routing is configured separately.
typedef enum { RTC_TIMER_HP = 0, RTC_TIMER_LP = 1 } RtcTimerTarget;

typedef struct {
  uint32_t low, high;
} RtcTimerCompare;

typedef struct {
  uint32_t raw, status, enable, clear;
} RtcTimerInterrupt;

typedef struct RtcTimer {
  RtcTimerCompare target[2];
  uint32_t update;
  uint32_t buf0_low, buf0_high, buf1_low, buf1_high;
  uint32_t overflow;
  RtcTimerInterrupt irq[2];
} RtcTimer;

#define RTC_TIMER ((volatile RtcTimer *)RTC_TIMER_BASE)
_Static_assert(__builtin_offsetof(RtcTimer, irq[0].clear) == 0x34,
               "HP RTC IRQ");
_Static_assert(__builtin_offsetof(RtcTimer, irq[1].clear) == 0x44,
               "LP RTC IRQ");

// Round positive delays up to a whole tick, saturating at the counter limit.
static inline uint64_t rtc_timer_ticks(uint64_t duration,
                                       uint32_t units_per_sec) {
  if (!units_per_sec)
    return 0;
  uint64_t seconds = duration / units_per_sec;
  if (seconds > RTC_TIMER_MASK / RTC_TIMER_HZ) {
    return RTC_TIMER_MASK;
  }
  uint64_t fraction = (duration % units_per_sec) * RTC_TIMER_HZ;
  uint64_t ticks =
      seconds * RTC_TIMER_HZ + (fraction + units_per_sec - 1) / units_per_sec;
  return ticks > RTC_TIMER_MASK ? RTC_TIMER_MASK : ticks;
}

// Initialize only the selected comparator, leaving the shared clock running.
static inline void rtc_timer_init(RtcTimerTarget id) {
  RTC_TIMER->target[id].high = 0;
  RTC_TIMER->irq[id].clear = RTC_TIMER_ENABLE;
  RTC_TIMER->irq[id].enable |= RTC_TIMER_ENABLE;
}

static inline void rtc_timer_disable(RtcTimerTarget id) {
  RTC_TIMER->target[id].high = 0;
  RTC_TIMER->irq[id].enable &= ~RTC_TIMER_ENABLE;
  RTC_TIMER->irq[id].clear = RTC_TIMER_ENABLE;
}

static inline uint64_t rtc_timer_now(void) {
  // Either CPU can refresh the snapshot. Retry if the low word rolled over.
  // BUF0 holds the latest snapshot. BUF1 contains the previous one.
  uint32_t hi, lo;
  do {
    RTC_TIMER->update |= RTC_TIMER_UPDATE;
    hi = RTC_TIMER->buf0_high & 0xffffu;
    lo = RTC_TIMER->buf0_low;
  } while (hi != (RTC_TIMER->buf0_high & 0xffffu));
  return ((uint64_t)hi << 32) | lo;
}

// Absolute ticks. Initialize this target before arming it.
static inline void rtc_timer_set_alarm(RtcTimerTarget id, uint64_t deadline) {
  // Disable the comparator while replacing both halves. Retry if the
  // deadline passed during programming and the comparator missed it.
  for (;;) {
    RTC_TIMER->target[id].high = 0;
    RTC_TIMER->irq[id].clear = RTC_TIMER_ENABLE;
    uint64_t now = rtc_timer_now();
    if (deadline <= now) {
      deadline = now + 1;
    }
    uint64_t target = deadline & RTC_TIMER_MASK;
    RTC_TIMER->target[id].low = (uint32_t)target;
    RTC_TIMER->target[id].high = (uint32_t)(target >> 32) | RTC_TIMER_ENABLE;
    uint64_t elapsed = (rtc_timer_now() - now) & RTC_TIMER_MASK;
    if (elapsed < deadline - now ||
        (RTC_TIMER->irq[id].status & RTC_TIMER_ENABLE)) {
      return;
    }
    deadline = ((now + elapsed) & RTC_TIMER_MASK) + elapsed + 1;
  }
}

static inline bool rtc_timer_ack(RtcTimerTarget id) {
  if (!(RTC_TIMER->irq[id].status & RTC_TIMER_ENABLE)) {
    return false;
  }
  RTC_TIMER->target[id].high = 0;
  RTC_TIMER->irq[id].clear = RTC_TIMER_ENABLE;
  return true;
}
