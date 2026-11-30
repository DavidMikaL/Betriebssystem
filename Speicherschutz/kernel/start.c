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
#include <kernel/panic.h>
#include <arch/cpu/exceptions.h>
#include <arch/bsp/systimer.h>
#include <arch/bsp/irq.h>
#include <kernel/debug.h>
#include <kernel/scheduler.h>
#include <user/syscalls.h>
#include <kernel.h>
#include <stddef.h>
#include <kernel/syscall.h>
#include <arch/cpu/mmu.h>
#include <user/main.h>
#include <kernel/kernel_fault_triggers.h>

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

	mmu_init();

	kprintf("=== Betriebssystem gestartet ===\n");

	test_kernel();

	scheduler_thread_create((void (*)(void *))main, NULL, 0);

	scheduler_start((unsigned int)SVC_STACK_BASE);

	panic("reached end of kernel_start");
}