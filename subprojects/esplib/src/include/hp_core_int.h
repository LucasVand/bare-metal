#pragma once

// Called automatically during HP startup.
void hp_core_init(void);

// Called on the HP scheduler stack with interrupts masked.
void hp_core_handle_sleep_request(void);
