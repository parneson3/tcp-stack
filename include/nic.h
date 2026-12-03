#ifndef NIC_H
#define NIC_H

#include <stdint.h>
#include <sys/types.h>

#include "pkt_buf.h"

// TODO: Rename from nic_t to netdev
typedef struct {
	int fd;
	uint32_t ip_addr;
} nic_t;

ssize_t nic_recv(const nic_t *nic, pkt_buf_t *pkt_buf);
ssize_t nic_send(const nic_t *nic, const pkt_buf_t *pkt_buf);

#endif
