#ifndef NIC_H
#define NIC_H

#include <stdint.h>

#include "pkt_buf.h"

// TODO: Rename from nic_t to netdev
typedef struct {
	int fd;
	uint32_t ip_addr;
} nic_t;

int nic_recv(nic_t *nic, pkt_buf_t *pkt_buf);
int nic_send(nic_t *nic, pkt_buf_t *pkt_buf);

#endif
