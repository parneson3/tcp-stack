#ifndef IP_H
#define IP_H

#include <stdint.h>

#include "pkt_buf.h"
#include "nic.h"

#define BUF_LEN 2048

typedef enum { ICMP = 1, TCP = 6, UDP = 17 } protocol_t;

// Packing the struct so compiler doesnt add padding and so I can iterate
// through the members
typedef struct __attribute__((__packed__)) {
	uint32_t src_addr;
	uint32_t dest_addr;
	uint8_t zero;
	uint8_t proto;
	uint16_t length;
} phdr_t;

/* Populate the fields of the pkt_buf_t struct. */
int ip_validate(pkt_buf_t *pkt_buf, uint32_t stack_ip);
int ip_input(pkt_buf_t *pkt_buf, phdr_t *phdr_out, uint32_t stack_ip);
void ip_output(nic_t *nic, pkt_buf_t *pkt_buf, protocol_t protocol,
	       uint32_t src_ip, uint32_t dest_ip);

uint16_t compute_checksum(pkt_buf_t *pkt_buf, int length);
uint16_t checksum(uint8_t *buf, uint8_t *phdr, int buf_len, int phdr_len);
uint32_t ip_str_to_int(const char *ip_str);

#endif
