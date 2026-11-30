#include <kernel/panic.h>
#include <user/main.h>

void main [[noreturn, gnu::weak]] (void);
void main [[noreturn, gnu::weak]] (void)
{
	panic("User main thread not properly linked");
}

void read_at_nullptr(void)
{
	volatile int x = *(volatile int *)nullptr;
	(void)x;
}

void jump_to_nullptr(void)
{
	void (*foo)(void) = (void (*)(void))nullptr;
	foo();
}

void write_own_code(void)
{
	*((int *)write_own_code) = 161;
}

void read_at_invalid_addr(void)
{
	volatile int x = *(volatile int *)0xABCDEF00;
	(void)x;
}

void jump_to_user_code(void)
{
	main();
}