#include <arch/cpu/stack_pointers.h>
#include <stdint.h>
#include <arch/bsp/uart.h>
#include <arch/bsp/sys_timer.h>
#include <kernel/irq.h>
#include <kernel/scheduler.h>

extern unsigned int vectors[];

void install_vector_table(void)
{
	asm volatile("mcr p15, 0, %0, c12, c0, 0" : : "r"(vectors));
}

void init()
{
	setup_stack_pointers();

	install_vector_table();

	uart_init();

	sys_timer_init();

	enable_irqs();

	init_scheduler();
}