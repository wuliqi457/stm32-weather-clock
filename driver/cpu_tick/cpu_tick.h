#ifndef __CPU_TICK_H__
#define __CPU_TICK_H__
#include "stm32f4xx.h"
typedef void (*cpu_periodic_callback_t)(void);
void cpu_tick_init(void);
uint64_t cpu_now(void);
uint64_t cpu_get_ms(void);
uint64_t cpu_get_us(void);
void cpu_delay_ms(uint32_t ms);
void cpu_delay_us(uint32_t us);
void cpu_rgister_periodic_callback(cpu_periodic_callback_t callback);

#endif 
