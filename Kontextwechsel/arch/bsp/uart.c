#include <stdint.h>
#include <stddef.h>
#include <lib/ringbuffer.h>
#include <config.h>

create_ringbuffer(uart_buffer, UART_INPUT_BUFFER_SIZE);

struct UART_ADDRESS_MAP {
	volatile uint32_t DR;
	volatile uint32_t RSRECR;
	volatile uint32_t empty1[4];
	volatile uint32_t FR;
	volatile uint32_t _reserved1;
	volatile uint32_t ILPR;
	volatile uint32_t IBRD;
	volatile uint32_t FBRD;
	volatile uint32_t LCRH;
	volatile uint32_t CR;
	volatile uint32_t IFLS;
	volatile uint32_t IMSC;
	volatile uint32_t RIS;
	volatile uint32_t MIS;
};

static_assert(offsetof(struct UART_ADDRESS_MAP, DR) == 0x00);
static_assert(offsetof(struct UART_ADDRESS_MAP, FR) == 0x18);
static_assert(offsetof(struct UART_ADDRESS_MAP, LCRH) == 0x2C);
static_assert(offsetof(struct UART_ADDRESS_MAP, CR) == 0x30);

static volatile struct UART_ADDRESS_MAP *const UART_MAP_BASE_ADDRESS =
	(struct UART_ADDRESS_MAP *)(0x7E201000 - 0x3F000000);

void uart_init(void)
{
	uint32_t RXIM		    = (1 << 4);
	UART_MAP_BASE_ADDRESS->IMSC = UART_MAP_BASE_ADDRESS->IMSC | RXIM;

	UART_MAP_BASE_ADDRESS->CR = 0;

	while (UART_MAP_BASE_ADDRESS->FR & (1 << 3)) {
	}

	UART_MAP_BASE_ADDRESS->CR = (1 << 0) | (1 << 8) | (1 << 9);
}

char uart_getc(void)
{
	while (buff_is_empty(uart_buffer)) {
	}
	return buff_getc(uart_buffer);
}

void uart_putc(char c)
{
	while (UART_MAP_BASE_ADDRESS->FR & (1 << 5)) {
	}
	UART_MAP_BASE_ADDRESS->DR = (unsigned char)c;
}

void putc_to_buffer()
{
	buff_putc(uart_buffer, (unsigned char)UART_MAP_BASE_ADDRESS->DR);
}

void uart_puts(const char *s)
{
	while (*s) {
		uart_putc(*s);
		s++;
	}
}