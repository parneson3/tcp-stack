#ifndef UDP_H
#define UDP_H

#include <stdint.h>

#include "pkt_buf.h"
#include "nic.h"
#include <stddef.h>
#include "ip.h"

typedef void (*udp_callback_t)(uint8_t *data, int data_len, void *context);

typedef struct {
	uint8_t in_use;
	uint16_t port;
	udp_callback_t callback;
	void *context;

} udp_socket_t;


void udp_bind(uint16_t dest_port, udp_callback_t callback, void *context);
void udp_input(pkt_buf_t *pkt_buf, nic_t *nic);
void udp_send(nic_t *nic, uint16_t dest_port, uint32_t dest_ip, const uint8_t *data, size_t data_len);

uint16_t udp_checksum(udp_socket_t *socket);

#endif
