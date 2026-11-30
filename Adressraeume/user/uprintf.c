#include <stdarg.h>
#include <user/syscalls.h>

#define INTEGER_MIN	-2147483648
#define INTEGER_MIN_STR "-2147483648"

void sys_puts(const char *s)
{
	while (*s) {
		syscall_putc(*s);
		s++;
	}
}

void put_iux(unsigned int num, unsigned int base)
{
	if (num == 0) {
		syscall_putc('0');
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
		syscall_putc(reversed[i]);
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

void put_p(void *p)
{
	sys_puts("0x");
	unsigned int xnum    = (unsigned int)p;
	int	     xdigits = 8 - calc_iux_digits(xnum, 16);
	for (int i = 0; i < xdigits; i++) {
		syscall_putc('0');
	}
	put_iux(xnum, 16);
}

void put_repeat_c(const char c, int amount)
{
	for (int i = 0; i < amount; i++) {
		syscall_putc(c);
	}
}

char *state08(char *fmt, va_list *args)
{
	fmt++;
	switch (*fmt) {
	case 'i':
		int inum = va_arg(*args, int);
		if (inum == INTEGER_MIN) {
			sys_puts(INTEGER_MIN_STR);
			break;
		}
		int idigits = 0;
		if (inum < 0) {
			idigits = -1;
			inum	= -inum;
			syscall_putc('-');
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
		sys_puts("Unknown conversion specifier");
		return nullptr;
	}

	return fmt;
}

char *state0(char *fmt, va_list *args)
{
	fmt++;
	if (*fmt == '8') {
		return state08(fmt, args);
	} else {
		sys_puts("Unknown conversion specifier");
		return nullptr;
	}
}

char *state8(char *fmt, va_list *args)
{
	fmt++;
	switch (*fmt) {
	case 'i':
		int inum = va_arg(*args, int);
		if (inum == INTEGER_MIN) {
			sys_puts(INTEGER_MIN_STR);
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
			syscall_putc('-');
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
		sys_puts("Unknown conversion specifier");
		return nullptr;
		break;
	}

	return fmt;
}

void printf(char *fmt, va_list args)
{
	for (; *fmt; fmt++) {
		if (*fmt != '%') {
			syscall_putc(*fmt);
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
			if (inum == INTEGER_MIN) {
				sys_puts(INTEGER_MIN_STR);
				break;
			}
			if (inum < 0) {
				syscall_putc('-');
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
			syscall_putc(c);
			break;
		case 's':
			char *s = va_arg(args, char *);
			sys_puts(s);
			break;
		case '%':
			syscall_putc('%');
			break;
		default:
			sys_puts("Unknown conversion specifier");
			return;
		}
	}
}

void uprintf(const char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	printf((char *)fmt, args);
	va_end(args);
}