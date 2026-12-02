#ifndef STACK_H
#define STACK_H

#include <stdint.h>
#include "pkt_buf.h"
#include "nic.h"
#include "udp.h"
#include "tcp.h"


static int tun_open(char* devname);
void stack_init(nic_t *nic, char* devname, uint32_t ip_addr);
static void dispatch_packet(nic_t *nic, pkt_buf_t *pkt_buf);
int stack_poll(nic_t *nic);


#endif
