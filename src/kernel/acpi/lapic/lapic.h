#pragma once
#include <stdint.h>

void lapic_init(void);
void lapic_timer_init(uint32_t frequency_hz);

void lapic_write(uint32_t reg, uint32_t val);
uint32_t lapic_read(uint32_t reg);

void lapic_eoi(void);
uint32_t lapic_id(void);
