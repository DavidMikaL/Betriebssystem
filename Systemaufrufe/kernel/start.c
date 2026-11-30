/// Das vorherige Aufgabenblatt wurde als Demonstration wie die
/// binäre Lösung verwendet werden kann implementiert.
/// Die Implementierung darf/soll/muss abgeändert werden um das
/// nächste Aufgabenblatt zu implementieren.
/// Um die Demonstration nicht über zu viele Dateien zu verstreuen
/// ist alles in:
/// - kernel/start.c
/// - arch/cpu/entry.S
/// - user/main.c
/// zu finden.
/// Es bietet sich jedoch an manche Funktionalitäten in andere
/// Dateien auszulagern - sonst gibt es keine nicht-funktionalen Punkte!

#include <arch/bsp/yellow_led.h>
#include <config.h>
#include <arch/bsp/uart.h>
#include <lib/kprintf.h>
#include <arch/cpu/exceptions.h>
#include <arch/bsp/systimer.h>
#include <arch/bsp/irq.h>
#include <kernel/debug.h>
#include <kernel/scheduler.h>
#include <user/syscalls.h>
#include <kernel.h>
#include <kernel/syscalls_dispatcher.h>
#include <user/main.h>

static enum SYS_TIMER_ID DEFAULT_TIMER = SYS_TIMER_C1;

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

			if (uart_peekc() == 'S') {
				syscall_exit();
			}

			for (int i = 0; i < MAX_THREADS; i++) {
				if (getc_wait_queue[i] > 0) {
					unsigned char c	   = (unsigned char)uart_getc();
					getc_wait_queue[i] = 0;
					getc_results[i]	   = c;
					scheduler_add_to_ready_last(i);
				}
			}
		}

		if (irq_systimer_pending()) {
			if (systimer_is_matched(DEFAULT_TIMER)) {
				systimer_clear_match(DEFAULT_TIMER);
				systimer_tick(DEFAULT_TIMER);
				scheduler_on_timer_tick();
				scheduler_round_robin(r);
			}
		}
		break;
	case E_SVC:
		enum PSR_MODE prev_mode = cpu_get_psr_mode(cpu_get_spsr());
		if (prev_mode == PSR_SYS) {
			debug_full_dump(e, r);
			while (1) {
			}
		}

		syscall_dispatch(r);
		break;
	case E_PABT:
		kprintf("\nPrefetch Abort. Killing thread with id: %i\n", curr_id);
		debug_full_dump(e, r);
		scheduler_end_current();
		scheduler_round_robin(r);
		break;
	case E_DABT:
		kprintf("\nData Abort. Killing thread with id: %i\n", curr_id);
		debug_full_dump(e, r);
		scheduler_end_current();
		scheduler_round_robin(r);
		break;
	case E_UND:
		kprintf("\nUndefined Operation. Killing thread with id: %i\n", curr_id);
		debug_full_dump(e, r);
		scheduler_end_current();
		scheduler_round_robin(r);
		break;
	default:
		panic("Invalid exception");
	}
}

// Diese Funktionen werden vom Scheduler aufgerufen und erlauben es in das
// Erstellen von Threads bzw in den Kontextwechsel einzugreifen.
// Kann auch nur zum debuggen benutzt werden.
// Die Funktionen sind intern ohne Funktionalität implementiert und mit
// [[gnu::weak]] markiert und werden somit von eurer eigenen
// Implementierung "überschrieben"
// Für mehr Infos in die Dokumentation schauen ;)
void scheduler_on_schedule(int prev, int next)
{
	if (prev != next) {
	}
}

int scheduler_on_new(int id, struct registers *ctx, const void *arg, unsigned int arg_size,
		     [[maybe_unused]] unsigned int flags)
{
	ctx->sp = (unsigned int)(THREADS_STACK_BASE - THREADS_STACK_SIZE * id);
	scheduler_copy_args(ctx, arg, arg_size);

	return 0;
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

	kprintf("=== Betriebssystem gestartet ===\n");
	test_kernel();

	scheduler_thread_create((void (*)(void *))main, NULL, 0, 0);

	scheduler_start(SVC_STACK_BASE);

	panic("reached end of kernel_start");
}

[[gnu::weak]]
void main(void)
{
	while (1) {
		scheduler_round_robin(NULL);
	}
}