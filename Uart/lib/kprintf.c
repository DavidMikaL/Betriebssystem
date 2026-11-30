#include <stdarg.h>
#include <arch/bsp/uart.h>
#include <lib/putters.h>

char *state08(char *fmt, va_list *args)
{
	fmt++;
	switch (*fmt) {
	case 'i':
		int inum = va_arg(*args, int);
		if (inum == -2147483648) {
			uart_puts("-2147483648");
			break;
		}
		int idigits = 0;
		if (inum < 0) {
			idigits = -1;
			inum	= -inum;
			uart_putc('-');
		}
		idigits = 8 - calc_iux_digits(inum, 10) + idigits;
		put_repeat_c('0', idigits);
		put_iux(inum, 10);
		break;
	case 'u':
		unsigned int unum    = va_arg(*args, unsigned int);
		int	     udigits = 8 - calc_iux_digits(unum, 10);
		put_repeat_c('0', udigits);
		put_iux(unum, 10);
		break;
	case 'x':
		unsigned int xnum    = va_arg(*args, unsigned int);
		int	     xdigits = 8 - calc_iux_digits(xnum, 16);
		put_repeat_c('0', xdigits);
		put_iux(xnum, 16);
		break;
	default:
		uart_puts("Unknown conversion specifier");
		return nullptr;
		break;
	}

	return fmt;
}

char *state0(char *fmt, va_list *args)
{
	fmt++;
	if (*fmt == '8') {
		return state08(fmt, args);
	} else {
		uart_puts("Unknown conversion specifier");
		return nullptr;
	}
}

char *state8(char *fmt, va_list *args)
{
	fmt++;
	switch (*fmt) {
	case 'i':
		int inum = va_arg(*args, int);
		if (inum == -2147483648) {
			uart_puts("-2147483648");
			break;
		}
		bool negative = false;
		int  idigits  = 0;
		if (inum < 0) {
			idigits	 = -1;
			inum	 = -inum;
			negative = true;
		}
		idigits = 8 - calc_iux_digits(inum, 10) + idigits;
		put_repeat_c(' ', idigits);
		if (negative)
			uart_putc('-');
		put_iux(inum, 10);
		break;
	case 'u':
		unsigned int unum    = va_arg(*args, unsigned int);
		int	     udigits = 8 - calc_iux_digits(unum, 10);
		put_repeat_c(' ', udigits);
		put_iux(unum, 10);
		break;
	case 'x':
		unsigned int xnum    = va_arg(*args, unsigned int);
		int	     xdigits = 8 - calc_iux_digits(xnum, 16);
		put_repeat_c(' ', xdigits);
		put_iux(xnum, 16);
		break;
	default:
		uart_puts("Unknown conversion specifier");
		return nullptr;
		break;
	}

	return fmt;
}

void printf(char *fmt, va_list args)
{
	//check if args match?

	for (; *fmt; fmt++) {
		if (*fmt != '%') {
			uart_putc(*fmt);
			continue;
		}

		fmt++;

		switch (*fmt) {
		case '0':
			fmt = state0(fmt, &args);
			if (fmt == nullptr) {
				return;
			}
			break;
		case '8':
			fmt = state8(fmt, &args);
			if (fmt == nullptr) {
				return;
			}
			break;
		case 'i':
			int inum = va_arg(args, int);
			if (inum == -2147483648) {
				uart_puts("-2147483648");
				break;
			}
			if (inum < 0) {
				uart_putc('-');
				inum = -inum;
			}
			put_iux(inum, 10);
			break;
		case 'u':
			unsigned int unum = va_arg(args, unsigned int);
			put_iux(unum, 10);
			break;
		case 'x':
			unsigned int xnum = va_arg(args, unsigned int);
			put_iux(xnum, 16);
			break;
		case 'p':
			void *p = va_arg(args, void *);
			put_p(p);
			break;
		case 'c':
			char c = (char)va_arg(args, int);
			uart_putc(c);
			break;
		case 's':
			char *s = va_arg(args, char *);
			uart_puts(s);
			break;
		case '%':
			uart_putc('%');
			break;
		default:
			uart_puts("Unknown conversion specifier");
			return;
			break;
		}
	}
}

void kprintf(const char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	printf((char *)fmt, args);
	va_end(args);
}