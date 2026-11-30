#include "kernel/scheduler.h"
#include <kernel.h>
#include <lib/kprintf.h>

// Diese Funktionen werden vom Scheduler aufgerufen und erlauben es in das
// Erstellen von Threads bzw in den Kontextwechsel einzugreifen.
// Kann auch nur zum debuggen benutzt werden.
// Die Funktionen sind intern ohne Funktionalität implementiert und mit
// [[gnu::weak]] markiert und werden somit von eurer eigenen
// Implementierung "überschrieben"
// Für mehr Infos in die Dokumentation schauen ;)
//void scheduler_on_schedule(int prev, int next) {
//	if (prev != next) {
//		uart_putc('\n');
//	}
//}

int scheduler_on_new(int id, struct registers *ctx, const void *arg, unsigned int arg_size,
		     [[maybe_unused]] unsigned int flags)
{
	if (id > 30) {
		kprintf("Could not create thread.\n");
		return 1;
	}

	ctx->sp = (unsigned int)(THREADS_STACK_BASE - THREADS_STACK_SIZE * id * 256);
	scheduler_copy_args(ctx, arg, arg_size);
	return 0;
}