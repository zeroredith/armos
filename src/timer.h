#ifndef TIMER_H
#define TIMER_H

#include "types.h"

u32 timer_freq_hz = 0;

// Devuelve la frecuencia del contador del sistema
static inline u32 read_cntfrq_el0(void) {
	u64 v;
	__asm__ volatile("mrs %0, cntfrq_el0" : "=r"(v));
	return (u32)v;
}

// Devuelve el contador de bits desde el boot
static inline u64 read_cntvct_el0(void) {
	u64 v;
	__asm__ volatile("mrs %0, cntvct_el0" : "=r"(v));
	return v;
}

u64 timer_get_ticks(void) {
	// Abstracion para API publica. Util si se implementa para rasberry pi.
	return read_cntvct_el0();
}

// us es microsegundos
u64 timer_get_us(void) {
	u64 ticks = timer_get_ticks();
	return (ticks * 1000000ULL) / (u64)timer_freq_hz;
}

u64 timer_get_ms(void) {
	u64 ticks = timer_get_ticks();
	return (ticks * 1000ULL) / (u64)timer_freq_hz;
}

void delay_us(u64 us){
	if (us == 0) return;
	u64 start = timer_get_ticks();
	u64 ticks_needed = (us * (u64)timer_freq_hz) / 1000000ULL;
	u64 target = start+ ticks_needed;
	while(timer_get_ticks() < target) {
		__asm__ volatile("yield");
	}
}

void delay_ms(u64 ms){
	while(ms--)delay_us(1000);
}

void timer_init(void) {
	timer_freq_hz = read_cntfrq_el0();
	if (timer_freq_hz == 0) timer_freq_hz = 1000000; // previene crash
}

#endif