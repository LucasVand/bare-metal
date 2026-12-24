#pragma once

/**
 * @brief Select GPIOs by mask. Bit n selects GPIO n.
 *
 * Combine pins with bitwise OR for group operations. Pass exactly one
 * GPIO_MASK_n to gpio_read() or gpio_get_level().
 */
typedef enum {
  GPIO_MASK_0 = 1u << 0,
  GPIO_MASK_1 = 1u << 1,
  GPIO_MASK_2 = 1u << 2,
  GPIO_MASK_3 = 1u << 3,
  GPIO_MASK_4 = 1u << 4,
  GPIO_MASK_5 = 1u << 5,
  GPIO_MASK_6 = 1u << 6,
  GPIO_MASK_7 = 1u << 7,
  GPIO_MASK_8 = 1u << 8,
  GPIO_MASK_9 = 1u << 9,
  GPIO_MASK_10 = 1u << 10,
  GPIO_MASK_11 = 1u << 11,
  GPIO_MASK_12 = 1u << 12,
  GPIO_MASK_13 = 1u << 13,
  GPIO_MASK_14 = 1u << 14,
  GPIO_MASK_15 = 1u << 15,
  GPIO_MASK_16 = 1u << 16,
  GPIO_MASK_17 = 1u << 17,
  GPIO_MASK_18 = 1u << 18,
  GPIO_MASK_19 = 1u << 19,
  GPIO_MASK_20 = 1u << 20,
  GPIO_MASK_21 = 1u << 21,
  GPIO_MASK_22 = 1u << 22,
  GPIO_MASK_23 = 1u << 23,
  GPIO_MASK_24 = 1u << 24,
  GPIO_MASK_25 = 1u << 25,
  GPIO_MASK_26 = 1u << 26,
  GPIO_MASK_27 = 1u << 27,
  GPIO_MASK_28 = 1u << 28,
  GPIO_MASK_29 = 1u << 29,
  GPIO_MASK_30 = 1u << 30,
} GpioPinMask;
