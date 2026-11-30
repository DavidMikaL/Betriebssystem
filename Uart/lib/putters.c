#include <stdarg.h>
#include <arch/bsp/uart.h>

//put_iux
void put_iux(unsigned int num, unsigned int base) //Base only up to 16
{
	if (num == 0) {
		uart_putc('0');
		return;
	}

	char *digit_string = "0123456789abcdef";

	char reversed[32];
	int  iterator = 0;
	while (num != 0) {
		reversed[iterator] = digit_string[num % base];
		num /= base;
		iterator += 1;
	}

	for (int i = iterator - 1; i >= 0; i--) {
		uart_putc(reversed[i]);
	}
}

unsigned int calc_iux_digits(unsigned int num, unsigned int base)
{
	if (num == 0) {
		return 1;
	}

	int iterator = 0;
	while (num > 0) {
		num -= num % base;
		num /= base;
		iterator += 1;
	}
	return iterator;
}

//put pointer
void put_p(void *p)
{
	uart_puts("0x");
	unsigned int xnum    = (unsigned int)p;
	int	     xdigits = 8 - calc_iux_digits(xnum, 16);
	for (int i = 0; i < xdigits; i++) {
		uart_putc('0');
	}
	put_iux(xnum, 16);
}

void put_repeat_c(const char c, int amount)
{
	for (int i = 0; i < amount; i++) {
		uart_putc(c);
	}
}