#include <kernel/kernel_fault_triggers.h>
#include <arch/bsp/uart.h>
#include <arch/bsp/irq.h>
#include <arch/bsp/systimer.h>
#include <kernel/scheduler.h>
#include <arch/cpu/mmu.h>
#include <lib/kprintf.h>
#include <kernel/syscall.h>
#include <kernel/debug.h>
#include <kernel/panic.h>
#include <config.h>

void exception(enum EXCEPTION_MODE e, struct regs *r)
{
	enum PSR_MODE prev_mode = cpu_get_psr_mode(cpu_get_spsr());
	if (prev_mode != PSR_USR && prev_mode != PSR_SYS) {
		debug_full_dump(e, r);
		panic("Exception taken from unexpected mode");
	}
	int curr_id = scheduler_current();
	switch (e) {
	case E_IRQ:
		if (irq_uart_pending()) {
			uart_handle_irq();

			char c = uart_peekc_last();

			switch (c) {
			case 'N':
				read_at_nullptr();
				break;
			case 'P':
				jump_to_nullptr();
				break;
			case 'C':
				write_own_code();
				break;
			case 'U':
				read_at_invalid_addr();
				break;
			case 'X':
				jump_to_user_code();
				break;
			default:
				break;
			}

			scheduler_update_recv();
			if (curr_id == IDLE_THREAD_ID) {
				scheduler_round_robin(r);
				systimer_set_interval(DEFAULT_TIMER, TIMER_INTERVAL);
			}
		}

		if (irq_systimer_pending()) {
			if (systimer_is_matched(DEFAULT_TIMER)) {
				scheduler_update_sleep();
				scheduler_round_robin(r);
				systimer_tick(DEFAULT_TIMER);
			}
		}
		break;
	case E_SVC:
		if (syscall_handle(r, TIMER_INTERVAL)) {
			break;
		}
		kprintf("\nUnknown syscall id");
		[[fallthrough]];
	case E_PABT:
		unsigned int ifsr = mmu_get_ifsr();
		unsigned int ifar = mmu_get_ifar();

		kprintf("\nPREFETCH ABORT\n");
		kprintf("Fault address (IFAR): 0x%08x\n", ifar);
		kprintf("IFSR: 0x%08x\n", ifsr);
		kprintf("Reason: %s\n", mmu_get_fsr_info(ifsr));

		kprintf("\nInvalid operation. Killing thread with id: %i\n", curr_id);
		debug_full_dump(e, r);
		scheduler_end_current();
		scheduler_round_robin(r);
		break;
	case E_DABT:
		unsigned int dfsr = mmu_get_dfsr();
		unsigned int dfar = mmu_get_dfar();

		kprintf("\nDATA ABORT\n");
		kprintf("Fault address (DFAR): 0x%08x\n", dfar);
		kprintf("DFSR: 0x%08x\n", dfsr);
		kprintf("Reason: %s\n", mmu_get_fsr_info(dfsr));

		kprintf("\nInvalid operation. Killing thread with id: %i\n", curr_id);
		debug_full_dump(e, r);
		scheduler_end_current();
		scheduler_round_robin(r);
		break;
	case E_UND:
		kprintf("\nInvalid operation. Killing thread with id: %i\n", curr_id);
		debug_full_dump(e, r);
		scheduler_end_current();
		scheduler_round_robin(r);
		break;
	default:
		panic("Invalid exception mode");
	}
}