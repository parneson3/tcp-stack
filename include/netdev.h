#ifndef NETDEV_H
#define NETDEV_H

#include <stdint.h>
#include <sys/types.h>

#include "pkt_buf.h"

struct netdev {
	int fd;
	uint32_t ip_addr;
};

static struct netdev netdev_glob = { .fd = -1 };


static int tun_open(char *devname);
int netdev_init(char *devname, uint32_t ip_addr);
uint32_t netdev_ip(void);
ssize_t netdev_recv(pkt_buf_t *pkt_buf);
ssize_t netdev_send(const pkt_buf_t *pkt_buf);

#endif
