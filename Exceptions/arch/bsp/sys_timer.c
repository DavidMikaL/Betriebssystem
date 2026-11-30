#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <config.h>

constexpr uint32_t CSM3 = (1<<3);
constexpr uint32_t base_address = 0x7E003000 - 0x3F000000;

struct sys_timer_registers {
	volatile uint32_t CS;
	volatile uint32_t CLO;
	volatile uint32_t CHI;
	volatile uint32_t C0;
	volatile uint32_t C1;
	volatile uint32_t C2;
    volatile uint32_t C3;
};

static volatile struct sys_timer_registers *const sys_timer_registers_address =
	(struct sys_timer_registers *)(base_address);

void sys_timer_init()
{
    sys_timer_registers_address->C3 = TIMER_INTERVAL;
}

void timer_restart()
{
    sys_timer_registers_address->CS = CSM3;
    sys_timer_registers_address->C3 += TIMER_INTERVAL;
}