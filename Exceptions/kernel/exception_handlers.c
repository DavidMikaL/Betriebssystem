#include <lib/kprintf.h>
#include <arch/cpu/registers.h>
#include <lib/exception_print.h>

//irq handler liegen in irq.c

void handle_svc(struct cpu_registers *regs)
{
	print_exception_infos(regs, "Supervisor Call", false, false);
	kprintf("\4");
	while (true) {
	}
}

void handle_pfa(struct cpu_registers *regs)
{
	print_exception_infos(regs, "Prefetch Abort", false, true);
	kprintf("\4");
	while (true) {
	}
}

void handle_dfa(struct cpu_registers *regs)
{
	print_exception_infos(regs, "Data Abort", true, false);
	kprintf("\4");
	while (true) {
	}
}

void handle_und(struct cpu_registers *regs)
{
	print_exception_infos(regs, "Undefined Instruction", false, false);
	kprintf("\4");
	while (true) {
	}
}