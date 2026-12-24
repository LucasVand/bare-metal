#pragma once

#include <stdbool.h>

bool wakeup_set_rom_sleep_mode(bool deep);

void wakeup_hp_boot(void);
void wakeup_lp_stopped(void);
void wakeup_capture_hp(void);
void wakeup_capture_lp(void);
