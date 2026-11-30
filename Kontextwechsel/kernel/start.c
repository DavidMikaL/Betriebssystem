#include <arch/bsp/uart.h>
#include <lib/kprintf.h>
#include <config.h>
#include <stdbool.h>
#include <lib/do_interrupts.h>
#include <test/regcheck.h>
#include <kernel/irq.h>
#include <kernel/init.h>

void start_kernel [[noreturn]] (void)
{
	init();

	kprintf("=== Betriebssystem gestartet ===\n");
	test_kernel();

	while (true)
		;
}