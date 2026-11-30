#include <arch/bsp/uart.h>
#include <lib/kprintf.h>
#include <config.h>
#include <stdbool.h>
#include <lib/do_interrupts.h>
#include <test/regcheck.h>
#include <kernel/irq.h>
#include <kernel/init.h>

extern bool irq_debug;

static void subprogram [[noreturn]] (void);
void	    start_kernel [[noreturn]] (void)
{
	init();

	kprintf("=== Betriebssystem gestartet ===\n");
	test_kernel();

	while (true) {
		char c = uart_getc();
		switch (c) {
		case 'd':
			irq_debug = !irq_debug;
			break;
		case 'a':
			do_data_abort();
			break;
		case 'p':
			do_prefetch_abort();
			break;
		case 's':
			do_supervisor_call();
			break;
		case 'u':
			do_undefined_inst();
			break;
		case 'c':
			register_checker();
			break;
		case 'e':
			subprogram();
		default:
			kprintf("Unknown input: %c\n", c);
			break;
		}
	}
}

static void subprogram [[noreturn]] (void)
{
	while (true) {
		char c = uart_getc();
		for (unsigned int n = 0; n < PRINT_COUNT; n++) {
			uart_putc(c);
			volatile unsigned int i = 0;
			for (; i < BUSY_WAIT_COUNTER; i++) {
			}
		}
	}
}