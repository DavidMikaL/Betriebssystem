#include <user/syscalls.h>
#include <kernel/scheduler.h>
#include <kernel/debug.h>
#include <arch/bsp/uart.h>

void syscall_dispatch(struct regs *r)
{
	int syscall_id = r->r7;
	switch (syscall_id) {
	case SYSCALL_ID_EXIT:
		clear_blocking_data(scheduler_current());

		scheduler_end_current();
		scheduler_next(r);
		break;

	case SYSCALL_ID_PUTC:
		uart_putc((unsigned char)r->r0);
		break;

	case SYSCALL_ID_GETC:
		int	      current_id = scheduler_current();
		unsigned char c		 = (unsigned char)getc_results[current_id];
		if (c != 0) {
			r->r0 = c;

			getc_results[current_id] = 0;
			break;
		} else if (uart_read_available()) {
			r->r0 = uart_getc();
		} else {
			getc_wait_queue[current_id] = 1;
			r->pc -= 4; //syscall erneut ausführen
			scheduler_next(r);
		}
		break;

	case SYSCALL_ID_SLEEP:
		int cycles = r->r0;
		if (cycles > 0) {
			sleep_timers[scheduler_current()] =
				cycles + 1; //+1 da timer tick vorher dekrementiert
			scheduler_next(r);
		}
		break;

	case SYSCALL_ID_CREATE:
		int new_id =
			scheduler_thread_create((void (*)(void *))r->r0, (void *)r->r1, r->r2, 0);
		clear_blocking_data(new_id);
		break;

	case SYSCALL_ID_UNDEF:
		clear_blocking_data(scheduler_current());

		debug_full_dump(E_SVC, r);
		scheduler_end_current();
		scheduler_next(r);
		break;

	default:
		clear_blocking_data(scheduler_current());

		debug_full_dump(E_SVC, r);
		scheduler_end_current();
		scheduler_next(r);
	}
}