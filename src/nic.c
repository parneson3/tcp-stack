#include <stdio.h>
#include <unistd.h>

#include "nic.h"
#include "pkt_buf.h"

#define MAX_BUF_SIZE 2048

/**
 * Read from the netdev device (currently only tun)
 * 
 * @param *nic: pointer to the netdev device
 * @param *pkt_buf: pointer to the packet buffer
 * 
 * @return nbytes on success: -1 on error
 */
int nic_recv(nic_t *nic, pkt_buf_t *pkt_buf) {
	int nbytes = read(nic->fd, pkt_buf->payload, MAX_BUF_SIZE);
	if (nbytes < 0) {
		perror("read");
		return -1;
	}

	pkt_buf->total_len_bytes = nbytes;
	pkt_buf->buf_start = pkt_buf->payload;

	// printf("Read %d bytes\n", nbytes);

	return nbytes;
}

/**
 * Write to the netdev device (currently only tun)
 * 
 * @param *nic: pointer to the net dev device
 * @param @*pkt_buf: pointer to the pkt_buf
 * 
 * @return nbytes on success: -1 on error
 */
int nic_send(nic_t *nic, pkt_buf_t *pkt_buf) {
	int nbytes = write(nic->fd, pkt_buf->payload, pkt_buf->total_len_bytes);
	if (nbytes < 0) {
		perror("write");
		return -1;
	}

	return nbytes;
}
