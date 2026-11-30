#include <lib/kprintf.h>
#include <arch/cpu/registers.h>
#include <lib/exception_print.h>
#include <kernel/scheduler.h>
#include <stdint.h>

//irq handler liegen in irq.c

static constexpr uint32_t MODE_BITS = 0b11111;
static constexpr uint32_t USER_MODE = 0b10000;

void handle_svc(struct cpu_registers *regs)
{
	struct mode_regs mode_regs = {};
	read_mode_specific_registers(&mode_regs);

	if ((mode_regs.supervisor_spsr & MODE_BITS) == USER_MODE) {
		schedule_next_thread(regs, true);
	} else {
		print_exception_infos(regs, "Supervisor Call", false, false);
		kprintf("\4");
		while (true) {
		}
	}
}

void handle_pfa(struct cpu_registers *regs)
{
	print_exception_infos(regs, "Prefetch Abort", false, true);

	struct mode_regs mode_regs = {};
	read_mode_specific_registers(&mode_regs);

	if ((mode_regs.abort_spsr & MODE_BITS) == USER_MODE) {
		schedule_next_thread(regs, true);
	} else {
		kprintf("\4");
		while (true) {
		}
	}
}

void handle_dfa(struct cpu_registers *regs)
{
	print_exception_infos(regs, "Data Abort", true, false);

	struct mode_regs mode_regs = {};
	read_mode_specific_registers(&mode_regs);

	if ((mode_regs.abort_spsr & MODE_BITS) == USER_MODE) {
		schedule_next_thread(regs, true);
	} else {
		kprintf("\4");
		while (true) {
		}
	}
}

void handle_und(struct cpu_registers *regs)
{
	print_exception_infos(regs, "Undefined Instruction", false, false);

	struct mode_regs mode_regs = {};
	read_mode_specific_registers(&mode_regs);

	if ((mode_regs.undefined_spsr & MODE_BITS) == USER_MODE) {
		schedule_next_thread(regs, true);
	} else {
		kprintf("\4");
		while (true) {
		}
	}
}