#include <kernel.h>
#include <kernel/process.h>

static l2_table exception_stacks;

#define DUCACHE (1 << 2)
#define ICACHE	(1 << 12)
void turn_cache_off()
{
	unsigned int sctlr;
	asm volatile("mrc p15, 0, %0, c1, c0, 0" : "=r"(sctlr));
	sctlr &= ~DUCACHE;
	sctlr &= ~ICACHE;
	asm volatile("mcr p15, 0, %0, c1, c0, 0" : : "r"(sctlr));
}

void invalidate_tlb()
{
	asm volatile("mcr p15, 0, %0, c8, c7, 0" : : "r"(0));
}

void config_mmu()
{
	l1_entry kernel_text   = mmu_l1_section(ld_section_kernel_text, PERM_R_NA, false, false);
	l1_entry kernel_rodata = mmu_l1_section(ld_section_kernel_rodata, PERM_R_NA, true, true);
	l1_entry kernel_data_bss =
		mmu_l1_section(ld_section_kernel_data_bss, PERM_RW_NA, true, true);

	l1_entry user_text   = mmu_l1_section(ld_section_user_text, PERM_R_R, false, true);
	l1_entry user_rodata = mmu_l1_section(ld_section_user_rodata, PERM_R_R, true, true);
	l1_entry user_data   = mmu_l1_section(ld_section_user_data, PERM_FULL_ACCESS, true, true);
	l1_entry user_bss    = mmu_l1_section(ld_section_user_bss, PERM_FULL_ACCESS, true, true);

	mmu_set_l1_entry(ld_section_kernel_text, kernel_text);
	mmu_set_l1_entry(ld_section_kernel_rodata, kernel_rodata);
	mmu_set_l1_entry(ld_section_kernel_data_bss, kernel_data_bss);

	mmu_set_l1_entry(ld_section_user_text, user_text);
	mmu_set_l1_entry(ld_section_user_rodata, user_rodata);
	mmu_set_l1_entry(ld_section_user_data, user_data);
	mmu_set_l1_entry(ld_section_user_bss, user_bss);

	mmu_set_l1_entry(INITIAL_USER_DATA_BASE,
			 mmu_l1_section(INITIAL_USER_DATA_BASE, PERM_RW_NA, true, true));

	l1_entry     exc_stacks	       = mmu_l1_l2_ptr(exception_stacks, true);
	unsigned int exc_stacks_bottom = (KERNEL_MAX_ADDR - L1_SECTION_SIZE);
	mmu_set_l1_entry((void *)exc_stacks_bottom, exc_stacks);

	unsigned int svc_stack_bottom = (SVC_STACK_BASE - STACK_SIZE_ONLY);
	unsigned int abt_stack_bottom = (ABT_STACK_BASE - STACK_SIZE_ONLY);
	unsigned int udf_stack_bottom = (UDF_STACK_BASE - STACK_SIZE_ONLY);
	unsigned int irq_stack_bottom = (IRQ_STACK_BASE - STACK_SIZE_ONLY);

	l2_entry svc_stack = mmu_l2_entry((void *)svc_stack_bottom, PERM_RW_NA, true);
	l2_entry abt_stack = mmu_l2_entry((void *)abt_stack_bottom, PERM_RW_NA, true);
	l2_entry udf_stack = mmu_l2_entry((void *)udf_stack_bottom, PERM_RW_NA, true);
	l2_entry irq_stack = mmu_l2_entry((void *)irq_stack_bottom, PERM_RW_NA, true);

	exception_stacks[L2_INDEX(svc_stack_bottom)] = svc_stack;
	exception_stacks[L2_INDEX(abt_stack_bottom)] = abt_stack;
	exception_stacks[L2_INDEX(udf_stack_bottom)] = udf_stack;
	exception_stacks[L2_INDEX(irq_stack_bottom)] = irq_stack;

	static_assert(THREADS_STACK_SIZE == L1_SECTION_SIZE,
		      "Threads stack size not the same as section size");

	l1_entry uart_entry =
		mmu_l1_section((unsigned int *)GET_MB(UART_BASE), PERM_RW_NA, true, true);
	mmu_set_l1_entry((void *)GET_MB(UART_BASE), uart_entry);

	l1_entry sys_timer_entry =
		mmu_l1_section((unsigned int *)GET_MB(SYS_TIMER_BASE), PERM_RW_NA, true, true);
	mmu_set_l1_entry((void *)GET_MB(SYS_TIMER_BASE), sys_timer_entry);

	l1_entry irq_entry =
		mmu_l1_section((unsigned int *)GET_MB(IRQ_BASE), PERM_RW_NA, true, true);
	mmu_set_l1_entry((void *)GET_MB(IRQ_BASE), irq_entry);
}