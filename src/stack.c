/* Notes:
 * Stack.c will follow the reactor pattern and use callbacks for event-driven
 * architecture
 *
 * As of now, starting with ICMP, I want to handle sending a ping request to the
 * kernel. Responding to a ping will be baked into the stack.
 *
 */
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <linux/if.h>
#include <linux/if_tun.h>
#include <arpa/inet.h>

#include "stack.h"
#include "pkt_buf.h"
#include "nic.h"
#include "icmp.h"
#include "ip.h"
#include "udp.h"
#include "tcp.h"

#define BUF_LEN 2048
#define PROTOCOL_OFFSET 9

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

static void dispatch_packet(nic_t *nic, pkt_buf_t *pkt_buf)
{
	/*
	 * Demux based off the protocol used.
	 *
	 * @param stack: a pointer to the stack struct
	 * @param packet: a pointer to the IP packet
	 */
	phdr_t phdr;
	if (ip_input(pkt_buf, &phdr, nic->ip_addr) < 0)
		return;

	switch (phdr.proto) {
	case ICMP:
		icmp_input(pkt_buf, ntohl(phdr.src_addr), nic->ip_addr, nic);
		break;
	case UDP:
		udp_input(pkt_buf);
		break;
	case TCP:
		tcp_input(pkt_buf, nic, &phdr);
		break;
	default:
		break;
	}
}

void stack_init(nic_t *nic, char *devname, uint32_t ip_addr)
{
	/*
	 * Init the stack struct
	 *
	 * @param stack: a pointer to the stack struct
	 * @param devname: a pointer to the name of the tun device to be used
	 */
	nic->fd = tun_open(devname);
	nic->ip_addr = ip_addr;
}

int stack_poll(nic_t *nic)
{
	/*
	 * Read from the tun device and demux to dispatch_packet
	 *
	 * @param: a pointer to the stack struct
	 */
	pkt_buf_t pkt_buf;
	uint8_t backing[2048];
	pkt_buf.payload = backing;

	if (nic_recv(nic, &pkt_buf) < 0) {
		return -1;
	}

	dispatch_packet(nic, &pkt_buf);

	return 0;
}
