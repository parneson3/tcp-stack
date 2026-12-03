#ifndef PKT_BUF_H
#define PKT_BUF_H

#include <stdint.h>

/**
 * Creating a new struct to hold packet data.
 * Before, I was passing around a ipv4_packet_t struct.
 * I didnt really think about that deeply, but it didnt leave much room for
 * passing it down a stack. I could pass the struct over and over but after
 * looking at lwip, I like the idea of having a buffer than is moved between
 * each layer.
 *
 * tcp needs a retransmit queue. pkt_buf is allocated on the stack, needs to be
 * allocated on the heap to retransmit
 * TODO: Create a pool allocator
 */

#define PKT_BUF_MAX 2048

typedef struct pkt_buf {
	uint8_t *buf_start; // Starting addr of the buffer
	uint8_t *payload;
	uint16_t total_len_bytes;
} pkt_buf_t;

int pkt_buf_shrink(pkt_buf_t *pkt, uint16_t size_bytes);
int pkt_buf_grow(pkt_buf_t *pkt, uint16_t size_bytes);

#endif
