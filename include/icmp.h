#ifndef ICMP_H
#define ICMP_H

#include <stdint.h>

#include "pkt_buf.h"

typedef enum { ECHO_REPLY = 0, ECHO_REQUEST = 8 } icmp_type_t;

void icmp_input(pkt_buf_t *pkt_buf, uint32_t src_ip, uint32_t dest_ip);
void icmp_output(pkt_buf_t *pkt_buf, uint32_t src_ip, uint32_t dest_ip);
void icmp_echo_reply(pkt_buf_t *pkt_buf, uint32_t src_ip, uint32_t dest_ip);

#endif
