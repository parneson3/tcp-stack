#ifndef STACK_H
#define STACK_H

#include <stdint.h>
#include "pkt_buf.h"

static int tun_open(char *devname);
static void dispatch_packet(pkt_buf_t *pkt_buf);
int stack_init(char *devname, uint32_t ip_addr);
int stack_poll();

#endif
