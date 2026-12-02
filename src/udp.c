/* 
 * While implementing this, I have been reading Computer Networks: A Systems Approach
 * https://book.systemsapproach.org/e2e/udp.html
 *
 * The structure has been based off of BSD sockets and their man page documentation, the logic has been my own
 */

#include <stdint.h>
#include <string.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stddef.h>

#include "ip.h"
#include "udp.h"

#define MAX_UDP_REGISTRY_LENGTH 65535
#define DATA_OFFSET 8
#define SRC_PORT_OFFSET 0
#define DEST_PORT_OFFSET 2
#define CHECKSUM_OFFSET 6

static udp_socket_t udp_port_registry[MAX_UDP_REGISTRY_LENGTH];

uint16_t udp_checksum(udp_socket_t *socket) {
	uint32_t checksum = 0;
	// uint8_t *ptr = (uint8_t * ) socket->phdr;
	
	// Psuedo header
	//for (size_t i = &socket->phdr; i < &socket->phdr+12; i += 2) {
	//	checksum += *((uint16_t *)socket->phdr);
	//}


	return (uint16_t) ~checksum;
}

void udp_bind(uint16_t dest_port, udp_callback_t callback, void *context) {
	/*
	* Another bug was in here. Was creating a local instance of the udp struct and assigning into the array.
	* This is popped off the stack so the pointer now points to garbage and was causing a segfault.
	*/
	if (dest_port >= MAX_UDP_REGISTRY_LENGTH)
		return;

	udp_socket_t *socket = &udp_port_registry[dest_port];
	socket->in_use = 1;
	socket->port = dest_port;
	socket->callback = callback;
	socket->context = context;
}

void udp_input(pkt_buf_t *pkt_buf, nic_t *nic) {
	uint16_t dest_port;
	memcpy(&dest_port, &pkt_buf->payload[DEST_PORT_OFFSET], sizeof(dest_port));
	dest_port = ntohs(dest_port);

	// Look the socket up in the port registry, if it is not in use, then return
	udp_socket_t *socket = &udp_port_registry[dest_port];
	if (!socket->in_use) {
		fprintf(stderr, "ERROR: Port not in use\n");
		return;
	}

	// Call the callback that is associated to the port
	pkt_buf_shrink(pkt_buf, 8);
	socket->callback(pkt_buf->payload, pkt_buf->total_len_bytes, socket->context);
}

void udp_send(nic_t *nic, uint16_t dest_port, uint32_t dest_ip, const uint8_t *data, size_t data_len) {
	if (dest_port >= MAX_UDP_REGISTRY_LENGTH)
		return;

	uint8_t backing[data_len + 8 + 20];
	memset(&backing, 0, sizeof(backing));
	pkt_buf_t pkt_buf;
	pkt_buf.total_len_bytes = data_len + 8 + 20;
	pkt_buf.payload = backing;
	pkt_buf.buf_start = backing;

	pkt_buf_shrink(&pkt_buf, 20);

	dest_port = htons(dest_port);
	uint16_t data_len_a = htons(data_len + 8);

	uint16_t src_port = htons(50000);
	memcpy(&pkt_buf.payload[0], &src_port, sizeof(src_port));
	memcpy(&pkt_buf.payload[2], &dest_port, sizeof(dest_port));
	memcpy(&pkt_buf.payload[4], &data_len_a, sizeof(data_len));
	memcpy(&pkt_buf.payload[8], data, data_len);

	memset(&pkt_buf.payload[CHECKSUM_OFFSET], 0, sizeof(uint16_t));
	//uint16_t checksum = compute_checksum(&pkt_buf, data_len + 8);
	//checksum = htons(checksum);
	//memcpy(&pkt_buf.payload[CHECKSUM_OFFSET], &checksum, sizeof(checksum));

	ip_output(nic, &pkt_buf, UDP, nic->ip_addr, dest_ip);
}
