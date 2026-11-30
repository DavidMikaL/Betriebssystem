#include <kernel/scheduler.h>
#include <lib/kprintf.h>
#include <kernel/syscall.h>
#include <arch/bsp/irq.h>
#include <arch/bsp/uart.h>
#include <kernel/debug.h>
#include <config.h>
#include <arch/cpu/mmu.h>

void main [[noreturn, gnu::weak]] (void);
void main [[noreturn, gnu::weak]] (void)
{
	panic("User main thread not properly linked");
}

void exception(enum EXCEPTION_MODE e, struct regs *r)
{
	enum PSR_MODE prev_mode = cpu_get_psr_mode(cpu_get_spsr());
	if (prev_mode != PSR_USR && !(prev_mode == PSR_SYS && e == E_IRQ)) {
		debug_full_dump(e, r);
		panic("Exception taken from unexpected mode");
	}
	int curr_id = scheduler_current();
	switch (e) {
	case E_IRQ:
		if (irq_uart_pending()) {
			uart_handle_irq();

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
		switch (r->r7) {
		case SYSCALL_ID_CREATE_THREAD:
			set_create_flag(CREATE_THREAD);
			break;
		case SYSCALL_ID_CREATE_PROCESS:
			r->r7 = SYSCALL_ID_CREATE_THREAD;

			set_create_flag(CREATE_PROCESS);
			break;
		}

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