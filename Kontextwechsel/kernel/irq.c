
#include <stdbool.h>
#include "arch/cpu/registers.h"
#include <lib/exception_print.h>
#include <stdint.h>
#include <stddef.h>
#include <config.h>
#include <lib/kprintf.h>
#include <arch/bsp/uart.h>
#include <kernel/irq.h>
#include <arch/bsp/sys_timer.h>
#include <user/main.h>
#include <lib/do_interrupts.h>
#include <kernel/scheduler.h>

bool irq_debug = false;

void irq_handler(struct cpu_registers *regs)
{
	if (timer_interrupt()) {
		kprintf("!");

		schedule_next_thread(regs, false);

		timer_restart();
	}
	if (uart_interrupt()) {
		putc_to_buffer();

		char c = uart_getc();

		switch (c) {
		case 'A':
			do_data_abort();
			break;
		case 'P':
			do_prefetch_abort();
			break;
		case 'S':
			do_svc();
			break;
		case 'U':
			do_undef();
			break;
		default:
			scheduler_thread_create(main, &c, 1);
			break;
		}
	}
	if (irq_debug) {
		print_exception_infos(regs, "IRQ", false, false);
		kprintf("\4");
	}
}

uint32_t sys_timer_interrupt_bit = 1 << 3; //csm3
uint32_t uart_interrupt_bit	 = 1 << 25; //57

constexpr unsigned int base_address = 0x7e00b000 + 0x200 - 0x3F000000;

struct interrupt_registers {
	volatile uint32_t IRQ_basic_pending;
	volatile uint32_t IRQ_pending_1;
	volatile uint32_t IRQ_pending_2;
	volatile uint32_t FIQ_conrol;
	volatile uint32_t enable_IRQs_1;
	volatile uint32_t enable_IRQs_2;
	volatile uint32_t enable_Basic_IRQs;
	volatile uint32_t disable_IRQs_1;
	volatile uint32_t disable_IRQs_2;
	volatile uint32_t disable_basic_IRQs;
};

static volatile struct interrupt_registers *const interrupt_registers_address =
	(struct interrupt_registers *)(base_address);

void enable_irqs()
{
	asm volatile("cpsie i");

	interrupt_registers_address->enable_IRQs_1 = sys_timer_interrupt_bit;
	interrupt_registers_address->enable_IRQs_2 = uart_interrupt_bit;
}

bool timer_interrupt()
{
	return (interrupt_registers_address->IRQ_pending_1 & sys_timer_interrupt_bit) != 0;
}

bool uart_interrupt()
{
	return (interrupt_registers_address->IRQ_pending_2 & uart_interrupt_bit) != 0;
}