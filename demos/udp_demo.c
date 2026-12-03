#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "stack.h"

void callback(uint8_t *data, int data_len)
{
	for (int i = 0; i < data_len; i++) {
		printf("%c", data[i]);
	}
}

int main()
{
	nic_t nic;

	char x[] = "Hello from udp_send!";

	stack_init(&nic, "tun0", 0x0a000002);
	udp_bind(3000, callback, NULL);

	for (;;) {
		stack_poll(&nic);
		udp_send(&nic, 3000, 0x0a000001, x, sizeof(x));
	}
	return 0;
}
