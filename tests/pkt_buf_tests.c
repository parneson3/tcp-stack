#include <stdint.h>
#include <stdio.h>

#include "pkt_buf.h"

int main() {
	uint8_t data[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
	int len = 10;
	pkt_buf_t pkt = {data, data, len};

	pkt_buf_shrink(&pkt, 5);
	for (int i = 0; i < pkt.total_len_bytes; i++) {
		printf("%d ", pkt.payload[i]);
	}
	pkt_buf_shrink(&pkt, 100);
	printf("\n");

	pkt_buf_grow(&pkt, 5);
	for (int i = 0; i < pkt.total_len_bytes; i++) {
		printf("%d ", pkt.payload[i]);
	}
	pkt_buf_grow(&pkt, 100);
	printf("\n");

	return 0;
}
