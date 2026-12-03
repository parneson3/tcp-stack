#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <assert.h>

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
ssize_t nic_recv(const nic_t *nic, pkt_buf_t *pkt_buf)
{
	ssize_t n_bytes = read(nic->fd, pkt_buf->payload, MAX_BUF_SIZE);
	if (n_bytes < 0) {
		perror("read");
		return -1;
	}

	// TODO: Error checking and get rid of assert
	assert(n_bytes <= UINT16_MAX && n_bytes >= 0);
	uint16_t pkt_len = (uint16_t) n_bytes;

	pkt_buf->total_len_bytes = pkt_len;
	pkt_buf->buf_start = pkt_buf->payload;

	// printf("Read %d bytes\n", nbytes);

	return pkt_len;
}

/**
 * Write to the netdev device (currently only tun)
 * 
 * @param *nic: pointer to the net dev device
 * @param @*pkt_buf: pointer to the pkt_buf
 * 
 * @return nbytes on success: -1 on error
 */
ssize_t nic_send(const nic_t *nic, const pkt_buf_t *pkt_buf)
{
	ssize_t n_bytes = write(nic->fd, pkt_buf->payload, pkt_buf->total_len_bytes);
	if (n_bytes < 0) {
		perror("write");
		return -1;
	}

	uint16_t bytes_written = (uint16_t) n_bytes;

	return bytes_written;
}
