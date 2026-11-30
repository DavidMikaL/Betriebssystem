#include <stdint.h>
#include <kernel.h>
#include <kernel/diagnose_mmu.h>
#include <kernel/scheduler.h>
#include <lib/kprintf.h>

#define L1_ENTRIES 4096
#define L2_ENTRIES 256

[[gnu::aligned(1 << 14)]]
static uint32_t l1_table[L1_ENTRIES];

[[gnu::aligned(1 << 10)]]
static uint32_t l2_tables[MAX_THREADS][L2_ENTRIES];

#define KERNEL_STACKS 5

[[gnu::aligned(1 << 10)]]
static uint32_t l2_kernel_tables[KERNEL_STACKS][L2_ENTRIES];

#define BASE (0b10)

#define AP_NO_ACCESS	     (0b00 << 10)
#define AP_KERNEL_RW	     (0b01 << 10)
#define AP_KERNEL_RO	     (0b01 << 10) | (1 << 15)
#define AP_RO_RO	     (0b11 << 10) | (1 << 15)
#define AP_KERNEL_RW_USER_RO (0b10 << 10)
#define AP_RW_RW	     (0b11 << 10)

#define PXN (1 << 0)
#define XN  (1 << 4)

#define KERNEL_INIT_FLAGS (BASE | AP_KERNEL_RO)

#define KERNEL_TEXT_FLAGS (BASE | AP_KERNEL_RO)

#define KERNEL_RODATA_FLAGS (BASE | AP_KERNEL_RO | XN | PXN)

#define KERNEL_DATA_FLAGS (BASE | AP_KERNEL_RW | XN | PXN)

#define KERNEL_BSS_FLAGS (BASE | AP_KERNEL_RW | XN | PXN)

#define USER_TEXT_FLAGS (BASE | AP_RO_RO | PXN)

#define USER_RODATA_FLAGS (BASE | AP_RO_RO | XN | PXN)

#define USER_DATA_FLAGS (BASE | AP_RW_RW | XN | PXN)

#define USER_BSS_FLAGS (BASE | AP_RW_RW | XN | PXN)

#define MMIO_FLAGS (BASE | AP_KERNEL_RW | XN | PXN)

#define PERIPH_OFFSET	0x3F000000
#define UART_BASE	(0x7E201000 - PERIPH_OFFSET)
#define TIMER_BASE	(0x7E003000 - PERIPH_OFFSET)
#define INTERRUPTS_BASE (0x7E00B000 - PERIPH_OFFSET)
#define GPIO_BASE	(0x7E200000 - PERIPH_OFFSET)

#define PERIPH_SIZE 1

#define KERNEL_STACKS_END (KERNEL_MAX_ADDR)

static inline uintptr_t thread_stack_top(int tid)
{
	return (uintptr_t)user_stack_ptr - 8 - ((tid) << 20);
}

void set_l1_bits(uint32_t from, uint32_t to, uint32_t bits)
{
	if (from == to) {
		to += 1;
	}
	for (uint32_t i = from; i < to; i++) {
		l1_table[i] = (i << 20) | bits;
	}
}

void set_l2_for_user(unsigned int addr, unsigned int thread_id)
{
	unsigned int flag_bits	= 0b000000110011;
	unsigned int base_addr	= addr & 0xfffff000;
	unsigned int page_index = (addr >> 12) & 0xff;

	l2_tables[thread_id][page_index] = base_addr | flag_bits;
}

void set_l2_for_kernel(unsigned int addr, unsigned int stack_idx)
{
	l1_table[addr >> 20] = (unsigned int)&l2_kernel_tables[stack_idx] | 0b000000000101;

	unsigned int flag_bits	= 0b000000010011;
	unsigned int base_addr	= addr & 0xfffff000;
	unsigned int page_index = 255;

	l2_kernel_tables[stack_idx][page_index] = base_addr | flag_bits;
}

void initialize_l1_l2_bits(void)
{
	for (int i = 0; i < L1_ENTRIES; i++) {
		l1_table[i] = 0;
	}

	for (int i = 0; i < MAX_THREADS; i++) {
		for (int j = 0; j < L2_ENTRIES; j++) {
			l2_tables[i][j] = 0;
		}
	}

	for (int i = 0; i < L2_ENTRIES; i++) {
		for (int j = 0; j < KERNEL_STACKS; j++) {
			l2_kernel_tables[j][i] = 0;
		}
	}

	set_l1_bits(((unsigned int)SYS_STACK_BASE >> 20), ((unsigned int)KERNEL_STACKS_END >> 20),
		    KERNEL_DATA_FLAGS);

	set_l1_bits((uint32_t)kernel_init_start >> 20, (uint32_t)kernel_init_end >> 20,
		    KERNEL_INIT_FLAGS);
	set_l1_bits((uint32_t)kernel_text_start >> 20, (uint32_t)kernel_text_end >> 20,
		    KERNEL_TEXT_FLAGS);
	set_l1_bits((uint32_t)kernel_rodata_start >> 20, (uint32_t)kernel_rodata_end >> 20,
		    KERNEL_RODATA_FLAGS);
	set_l1_bits((uint32_t)kernel_data_start >> 20, (uint32_t)kernel_data_end >> 20,
		    KERNEL_DATA_FLAGS);
	set_l1_bits((uint32_t)kernel_bss_start >> 20, (uint32_t)kernel_bss_end >> 20,
		    KERNEL_BSS_FLAGS);

	set_l1_bits((uint32_t)user_text_start >> 20, (uint32_t)user_text_end >> 20,
		    USER_TEXT_FLAGS);
	set_l1_bits((uint32_t)user_rodata_start >> 20, (uint32_t)user_rodata_end >> 20,
		    USER_RODATA_FLAGS);
	set_l1_bits((uint32_t)user_data_start >> 20, (uint32_t)user_data_end >> 20,
		    USER_DATA_FLAGS);
	set_l1_bits((uint32_t)user_bss_start >> 20, (uint32_t)user_bss_end >> 20, USER_BSS_FLAGS);

	set_l1_bits(UART_BASE >> 20, (UART_BASE >> 20) + PERIPH_SIZE, MMIO_FLAGS);
	set_l1_bits(TIMER_BASE >> 20, (TIMER_BASE >> 20) + PERIPH_SIZE, MMIO_FLAGS);
	set_l1_bits(INTERRUPTS_BASE >> 20, (INTERRUPTS_BASE >> 20) + PERIPH_SIZE, MMIO_FLAGS);
	set_l1_bits(GPIO_BASE >> 20, (GPIO_BASE >> 20) + PERIPH_SIZE, MMIO_FLAGS);

	for (unsigned int thread_id = 0; thread_id < MAX_THREADS; thread_id++) {
		l1_table[(uint32_t)(user_stack_ptr - (thread_id << 20)) >> 20] =
			(unsigned int)&l2_tables[thread_id] | 0b0000000101;
		set_l2_for_user(thread_stack_top(thread_id), thread_id);
	}

	set_l2_for_kernel((uint32_t)svc_stack_ptr, 0);
	set_l2_for_kernel((uint32_t)fiq_stack_ptr, 1);
	set_l2_for_kernel((uint32_t)irq_stack_ptr, 2);
	set_l2_for_kernel((uint32_t)abt_stack_ptr, 3);
	set_l2_for_kernel((uint32_t)und_stack_ptr, 4);
}

void set_ttbr0(uint32_t ttbr0)
{
	asm volatile("mcr p15, 0, %0, c2, c0, 0" ::"r"(ttbr0));
}

void set_dacr(uint32_t dacr)
{
	asm volatile("mcr p15, 0, %0, c3, c0, 0" ::"r"(dacr));
}

void set_ttbcr(uint32_t ttbcr)
{
	asm volatile("MCR p15, 0, %0, c2, c0, 2" : : "r"(ttbcr));
}

static inline void mmu_enable(void)
{
	asm("mcr p15, 0, %0, c1, c0, 0" : : "r"(1));
}

void mmu_init(void)
{
	initialize_l1_l2_bits();
	set_ttbr0((uint32_t)l1_table);
	set_dacr(1);
	set_ttbcr(0);
	mmu_enable();
}