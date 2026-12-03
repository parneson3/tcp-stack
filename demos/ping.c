/* Short ICMP echo reply demo */

#include <stack.h>

int main()
{
	nic_t stack;
	stack_init(&stack, "tun0", 0x0a000002);

	for (;;)
		stack_poll(&stack);

	return 0;
}
