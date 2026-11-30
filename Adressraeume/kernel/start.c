#include <arch/bsp/yellow_led.h>
#include <config.h>
#include <arch/bsp/uart.h>
#include <lib/kprintf.h>
#include <arch/bsp/irq.h>
#include <kernel.h>
#include <kernel/process.h>
#include <arch/cpu/mmu.h>

void main [[noreturn, gnu::weak]] (void);
void main [[noreturn, gnu::weak]] (void)
{
	panic("User main thread not properly linked");
}

void start_kernel [[noreturn]] (void);
void start_kernel [[noreturn]] (void)
{
	init_yellow();
	yellow_on();
	uart_init();
	set_vector_base();
	irq_uart_enable();
	uart_irq_enable();
	systimer_set_interval(DEFAULT_TIMER, TIMER_INTERVAL);
	irq_systimer_enable(DEFAULT_TIMER);
	scheduler_init();
	processes_init();
	mmu_init();
	config_mmu();
	mmu_enable();
	turn_cache_off();
	kprintf("=== Betriebssystem gestartet ===\n");
	test_kernel();
	set_create_flag(CREATE_INITIAL);
	scheduler_thread_create((void (*)(void *))main, NULL, 0);
	scheduler_start(SVC_STACK_BASE);
	panic("reached end of kernel_start");
}