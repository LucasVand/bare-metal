#include "cores/hp_hal.h"
#include "systimer.h"

void hp_hal_set_clock_source_bbpll(void) {
  pmu_hal_hp_bbpll_start();

  HP_PCR->cpu_freq_conf.bits.cpu_hs_div_num = 0; /* 160 / (0+1) = 160 MHz */
  HP_PCR->ahb_freq_conf.bits.ahb_hs_div_num = 3; /* 160 / (3+1) = 40 MHz */
  HP_PCR->apb_freq_conf.bits.apb_div_num = 0;    /* 40 / (0+1) = 40 MHz */

  /* Wait a little longer than the configured PMU delay. */
  uint64_t start = systimer_now();
  while (systimer_now() - start < systimer_us_to_ticks(20)) {
  }

  // set the source of clock to be pll
  HP_PCR->sysclk_conf.bits.soc_clk_sel = 1;
}
