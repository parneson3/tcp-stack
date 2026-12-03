#include <stdio.h>
#include <stdint.h>

#include "pkt_buf.h"

/**
 *
 *
 *
 */
int pkt_buf_shrink(pkt_buf_t *pkt, uint16_t size_bytes)
{
	if (size_bytes > pkt->total_len_bytes) {
		fprintf(stderr,
			"Packet cannot shrink to a length of below 0\n");
		return -1;
	}

	pkt->payload += size_bytes;
	pkt->total_len_bytes -= size_bytes;

	return 0;
}

int pkt_buf_grow(pkt_buf_t *pkt, uint16_t size_bytes)
{
	if (pkt->payload - size_bytes < pkt->buf_start) {
		// Not sure if I like this error message
		fprintf(stderr, "Packet cannot allocate unclaimed space\n");
		return -1;
	}

	pkt->payload -= size_bytes;
	pkt->total_len_bytes += size_bytes;

	return 0;
}
