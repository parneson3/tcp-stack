#include <stdint.h>
#include <string.h>
#include <arpa/inet.h>

#include "icmp.h"
#include "ip.h"

#define TYPE_OFFSET 0
#define CODE_OFFSET 1
#define CHECKSUM_OFFSET 2
#define PAYLOAD_OFFSET 4

// TODO: Maybe shrink packet? Not much to do for now so I am ommiting it.

void icmp_input(pkt_buf_t *pkt_buf, uint32_t src_ip, uint32_t dest_ip,
		nic_t *nic)
{
	uint8_t type = pkt_buf->payload[TYPE_OFFSET];
	// uint8_t code = pkt_buf->payload[CODE_OFFSET];

	switch (type) {
	case ECHO_REQUEST:
		icmp_echo_reply(pkt_buf, src_ip, dest_ip, nic);
		break;
	default:
		break;
	}
}

void icmp_echo_reply(pkt_buf_t *pkt_buf, uint32_t src_ip, uint32_t dest_ip,
		     nic_t *nic)
{
	pkt_buf->payload[TYPE_OFFSET] = 0;
	pkt_buf->payload[CODE_OFFSET] = 0;

	return icmp_output(pkt_buf, dest_ip, src_ip, nic);
}

void icmp_output(pkt_buf_t *pkt_buf, uint32_t src_ip, uint32_t dest_ip,
		 nic_t *nic)
{
	// Compute checksum
	memset(&pkt_buf->payload[CHECKSUM_OFFSET], 0, sizeof(uint16_t));
	uint16_t checksum = compute_checksum(pkt_buf, pkt_buf->total_len_bytes);
	checksum = htons(checksum);
	memcpy(&pkt_buf->payload[CHECKSUM_OFFSET], &checksum, sizeof(checksum));

	return ip_output(nic, pkt_buf, ICMP, src_ip, dest_ip);
}
