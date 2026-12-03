#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <assert.h>

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <linux/if.h>
#include <linux/if_tun.h>
#include <arpa/inet.h>

#include "netdev.h"
#include "pkt_buf.h"

static int tun_open(char *devname)
{
	/*
	 * Open a tun device
	 * Forgot the source but it was from linux kernel docs
	 *
	 * @param devname: tun device name
	 *
	 * Will not copy the name the kernel allocates back into the devname
	 *
	 * @return fd: file desciptor of the tun device
	 */
	struct ifreq ifr;
	int fd, err;

	if ((fd = open("/dev/net/tun", O_RDWR)) == -1) {
		perror("open /dev/net/tun");
		exit(1);
	}
	memset(&ifr, 0, sizeof(ifr));
	ifr.ifr_flags = IFF_TUN | IFF_NO_PI;

	if (*devname)
		strncpy(ifr.ifr_name, devname, IFNAMSIZ);

	if ((err = ioctl(fd, TUNSETIFF, (void *)&ifr)) == -1) {
		perror("ioctl TUNSETIFF");
		close(fd);
		exit(1);
	}

	// strcpy(devname, ifr.ifr_name); don't care about the name that was
	// used
	return fd;
}

int netdev_init(char *devname, uint32_t ip_addr)
{
	int fd = tun_open(devname);
	if (fd < 0)
		return fd;

	netdev_glob.fd = fd;
	netdev_glob.ip_addr = ip_addr;
	return 0;
}

uint32_t netdev_ip(void) {
	return netdev_glob.ip_addr;
}

/**
 * Read from the netdev device (currently only tun)
 *
 * @param *pkt_buf: pointer to the packet buffer
 *
 * @return nbytes on success: -1 on error
 */
ssize_t nic_recv(pkt_buf_t *pkt_buf)
{
	ssize_t n_bytes = read(netdev_glob.fd, pkt_buf->payload, PKT_BUF_MAX);
	if (n_bytes < 0) {
		perror("read");
		return -1;
	}

	// TODO: Error checking and get rid of assert
	assert(n_bytes <= UINT16_MAX && n_bytes >= 0);
	uint16_t pkt_len = (uint16_t)n_bytes;

	pkt_buf->total_len_bytes = pkt_len;
	pkt_buf->buf_start = pkt_buf->payload;

	// printf("Read %d bytes\n", nbytes);

	return pkt_len;
}

/**
 * Write to the netdev device (currently only tun)
 *
 * @param @*pkt_buf: pointer to the pkt_buf
 *
 * @return nbytes on success: -1 on error
 */
ssize_t nic_send(const pkt_buf_t *pkt_buf)
{
	ssize_t n_bytes =
		write(netdev_glob.fd, pkt_buf->payload, pkt_buf->total_len_bytes);
	if (n_bytes < 0) {
		perror("write");
		return -1;
	}

	uint16_t bytes_written = (uint16_t)n_bytes;

	return bytes_written;
}
