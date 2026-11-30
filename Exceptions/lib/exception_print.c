#include <lib/kprintf.h>
#include <stddef.h>
#include <stdint.h>
#include <arch/cpu/registers.h>

struct mode_regs {
	uint32_t user_lr;
	uint32_t user_sp;
	uint32_t cpsr;
	uint32_t irq_lr;
	uint32_t irq_sp;
	uint32_t irq_spsr;
	uint32_t abort_lr;
	uint32_t abort_sp;
	uint32_t abort_spsr;
	uint32_t undefined_lr;
	uint32_t undefined_sp;
	uint32_t undefined_spsr;
	uint32_t supervisor_lr;
	uint32_t supervisor_sp;
	uint32_t supervisor_spsr;
};

const char *get_fsr_description(unsigned int fsr)
{
	static const char *fsr_sources[] = {
		[0b00000] = "No function, reset value",
		[0b00001] = "Alignment fault",
		[0b00010] = "Debug event fault",
		[0b00011] = "Access Flag fault on Section",
		[0b00100] = "Cache maintenance operation fault",
		[0b00101] = "Translation fault on Section",
		[0b00110] = "Access Flag fault on Page",
		[0b00111] = "Translation fault on Page",
		[0b01000] = "Precise External Abort",
		[0b01001] = "Domain fault on Section",
		[0b01011] = "Domain fault on Page",
		[0b01100] = "External abort on Section",
		[0b01101] = "Permission fault on Section",
		[0b01110] = "External abort on Page",
		[0b01111] = "Permission fault on Page",
		[0b10000] = "TLB conflict abort",
		[0b10100] = "Implementation definedf fault",
		[0b10110] = "External Abort",
		[0b11000] = "Asynchronous parity error on memory access",
		[0b11001] = "Synchronous parity error on memory access",
		[0b11010] = "Implementation defined fault",
		[0b11100] = "Synchronous parity error on translation table walk on section",
		[0b11110] = "Synchronous parity error on translation table walk on page",
	};

	constexpr int fsr_status_4_index = 10;
	unsigned int  fsr_status = (fsr & 0b1111) | ((fsr & (1 << (fsr_status_4_index - 1))) >>
						     (fsr_status_4_index - 4 - 1));

	if (fsr_status > sizeof(fsr_sources) / sizeof(const char *) ||
	    fsr_sources[fsr_status] == NULL) {
		return "Invalid fault status register value";
	}

	return fsr_sources[fsr_status];
}

static inline uint32_t read_dfsr(void)
{
	uint32_t ret;
	asm volatile("mrc p15, 0, %0, c5, c0, 0" : "=r"(ret));
	return ret;
}

static inline uint32_t read_dfar(void)
{
	uint32_t ret;
	asm volatile("mrc p15, 0, %0, c6, c0, 0" : "=r"(ret));
	return ret;
}

static inline uint32_t read_ifsr(void)
{
	uint32_t ret;
	asm volatile("mrc p15, 0, %0, c5, c0, 1" : "=r"(ret));
	return ret;
}

static inline uint32_t read_ifar(void)
{
	uint32_t ret;
	asm volatile("mrc p15, 0, %0, c6, c0, 2" : "=r"(ret));
	return ret;
}

#define CPSR_MODE_MASK 0x1F
#define CPSR_USER      0x10
#define CPSR_FIQ       0x11
#define CPSR_IRQ       0x12
#define CPSR_SVC       0x13
#define CPSR_ABT       0x17
#define CPSR_UND       0x1B
#define CPSR_SYS       0x1F

void read_mode_specific_registers(struct mode_regs *regs)
{
	uint32_t current_mode;

	asm volatile("mrs %0, cpsr" : "=r"(regs->cpsr));
	current_mode = regs->cpsr & CPSR_MODE_MASK;

	if (current_mode == CPSR_USER || current_mode == CPSR_SYS) {
		asm volatile("mov %0, sp" : "=r"(regs->user_sp));
		asm volatile("mov %0, lr" : "=r"(regs->user_lr));
	} else {
		asm volatile("mrs %0, sp_usr" : "=r"(regs->user_sp));
		asm volatile("mrs %0, lr_usr" : "=r"(regs->user_lr));
	}

	if (current_mode == CPSR_IRQ) {
		asm volatile("mov %0, sp" : "=r"(regs->irq_sp));
		asm volatile("mov %0, lr" : "=r"(regs->irq_lr));
		asm volatile("mrs %0, spsr" : "=r"(regs->irq_spsr));
	} else {
		asm volatile("mrs %0, sp_irq" : "=r"(regs->irq_sp));
		asm volatile("mrs %0, lr_irq" : "=r"(regs->irq_lr));
		asm volatile("mrs %0, spsr_irq" : "=r"(regs->irq_spsr));
	}

	if (current_mode == CPSR_ABT) {
		asm volatile("mov %0, sp" : "=r"(regs->abort_sp));
		asm volatile("mov %0, lr" : "=r"(regs->abort_lr));
		asm volatile("mrs %0, spsr" : "=r"(regs->abort_spsr));
	} else {
		asm volatile("mrs %0, sp_abt" : "=r"(regs->abort_sp));
		asm volatile("mrs %0, lr_abt" : "=r"(regs->abort_lr));
		asm volatile("mrs %0, spsr_abt" : "=r"(regs->abort_spsr));
	}

	if (current_mode == CPSR_UND) {
		asm volatile("mov %0, sp" : "=r"(regs->undefined_sp));
		asm volatile("mov %0, lr" : "=r"(regs->undefined_lr));
		asm volatile("mrs %0, spsr" : "=r"(regs->undefined_spsr));
	} else {
		asm volatile("mrs %0, sp_und" : "=r"(regs->undefined_sp));
		asm volatile("mrs %0, lr_und" : "=r"(regs->undefined_lr));
		asm volatile("mrs %0, spsr_und" : "=r"(regs->undefined_spsr));
	}

	if (current_mode == CPSR_SVC) {
		asm volatile("mov %0, sp" : "=r"(regs->supervisor_sp));
		asm volatile("mov %0, lr" : "=r"(regs->supervisor_lr));
		asm volatile("mrs %0, spsr" : "=r"(regs->supervisor_spsr));
	} else {
		asm volatile("mrs %0, sp_svc" : "=r"(regs->supervisor_sp));
		asm volatile("mrs %0, lr_svc" : "=r"(regs->supervisor_lr));
		asm volatile("mrs %0, spsr_svc" : "=r"(regs->supervisor_spsr));
	}
}

const char *get_psr_mode_name(unsigned int psr)
{
	static const char *mode_names[] = {
		[0b10000] = "      User", [0b10001] = "       FIQ", [0b10010] = "       IRQ",
		[0b10011] = "Supervisor", [0b10111] = "     Abort", [0b11011] = " Undefined",
		[0b11111] = "    System"
	};

	if (mode_names[psr & CPSR_MODE_MASK] == NULL) {
		return "   Invalid";
	}

	return mode_names[psr & CPSR_MODE_MASK];
}

#define NEG (1 << 31)
#define ZER (1 << 30)
#define CAR (1 << 29)
#define OVR (1 << 28)
#define END (1 << 9)
#define IRQ (1 << 7)
#define FIQ (1 << 6)
#define THB (1 << 5)

void print_psr(unsigned int psr)
{
	bool psr_n = psr & NEG;
	bool psr_z = psr & ZER;
	bool psr_c = psr & CAR;
	bool psr_v = psr & OVR;
	bool psr_e = psr & END;
	bool psr_i = psr & IRQ;
	bool psr_f = psr & FIQ;
	bool psr_t = psr & THB;

	kprintf("%c%c%c%c %c %c%c%c", psr_n ? 'N' : '_', psr_z ? 'Z' : '_', psr_c ? 'C' : '_',
		psr_v ? 'V' : '_', psr_e ? 'E' : '_', psr_i ? 'I' : '_', psr_f ? 'F' : '_',
		psr_t ? 'T' : '_');

	const char *right_aligned_mode_name = get_psr_mode_name(psr);
	kprintf(" %s", right_aligned_mode_name);
	kprintf(" 0x%08x", psr);
}

void print_exception_infos(struct cpu_registers *regs, char *exception_name, bool is_data_abort,
			   bool is_prefetch_abort)
{
	uint32_t exception_source_addr = regs->lr;

	uint32_t dfsr = read_dfsr();
	uint32_t dfar = read_dfar();
	uint32_t ifsr = read_ifsr();
	uint32_t ifar = read_ifar();

	kprintf("############ EXCEPTION ############\n");
	kprintf("%s an Adresse: 0x%08x\n", exception_name, exception_source_addr);
	if (is_data_abort) {
		const char *dfsr_description = get_fsr_description(dfsr);
		kprintf("Data Fault Status Register: 0x%08x -> %s\n", dfsr, dfsr_description);
		kprintf("Data Fault Adress Register: 0x%08x\n", dfar);
	}

	if (is_prefetch_abort) {
		const char *ifsr_description = get_fsr_description(ifsr);
		kprintf("Instruction Fault Status Register: 0x%08x -> %s\n", ifsr,
			ifsr_description);
		kprintf("Instruction Fault Adress Register: 0x%08x\n", ifar);
	}

	kprintf("\n>> Registerschnappschuss <<\n");
	kprintf("R0: 0x%08x  R5: 0x%08x  R10: 0x%08x\n", regs->r0, regs->r5, regs->r10);
	kprintf("R1: 0x%08x  R6: 0x%08x  R11: 0x%08x\n", regs->r1, regs->r6, regs->r11);
	kprintf("R2: 0x%08x  R7: 0x%08x  R12: 0x%08x\n", regs->r2, regs->r7, regs->r12);
	kprintf("R3: 0x%08x  R8: 0x%08x\n", regs->r3, regs->r8);
	kprintf("R4: 0x%08x  R9: 0x%08x\n", regs->r4, regs->r9);

	struct mode_regs mode_regs = { 0 };
	read_mode_specific_registers(&mode_regs);

	kprintf("\n>> Modusspezifische Register <<\n");
	kprintf("User/System | LR: 0x%08x | SP: 0x%08x | CPSR: ", mode_regs.user_lr,
		mode_regs.user_sp);
	print_psr(mode_regs.cpsr);
	kprintf("\nIRQ         | LR: 0x%08x | SP: 0x%08x | SPSR: ", mode_regs.irq_lr,
		mode_regs.irq_sp);
	print_psr(mode_regs.irq_spsr);
	kprintf("\nAbort       | LR: 0x%08x | SP: 0x%08x | SPSR: ", mode_regs.abort_lr,
		mode_regs.abort_sp);
	print_psr(mode_regs.abort_spsr);
	kprintf("\nUndefined   | LR: 0x%08x | SP: 0x%08x | SPSR: ", mode_regs.undefined_lr,
		mode_regs.undefined_sp);
	print_psr(mode_regs.undefined_spsr);
	kprintf("\nSupervisor  | LR: 0x%08x | SP: 0x%08x | SPSR: ", mode_regs.supervisor_lr,
		mode_regs.supervisor_sp);
	print_psr(mode_regs.supervisor_spsr);
	kprintf("\n");
}