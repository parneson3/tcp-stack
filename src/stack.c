/* Notes:
 * Stack.c will follow the reactor pattern and use callbacks for event-driven
 * architecture
 *
 * As of now, starting with ICMP, I want to handle sending a ping request to the
 * kernel. Responding to a ping will be baked into the stack.
 *
 */
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/if.h>
#include <linux/if_tun.h>
#include <arpa/inet.h>

#include "stack.h"
#include "pkt_buf.h"
#include "icmp.h"
#include "ip.h"
#include "udp.h"
#include "tcp.h"
#include "netdev.h"


static void dispatch_packet(pkt_buf_t *pkt_buf)
{
	/*
	 * Demux based off the protocol used.
	 *
	 * @param stack: a pointer to the stack struct
	 * @param packet: a pointer to the IP packet
	 */
	phdr_t phdr;
	if (ip_input(pkt_buf, &phdr, netdev_ip()) < 0)
		return;

	switch (phdr.proto) {
	case ICMP:
		icmp_input(pkt_buf, ntohl(phdr.src_addr), netdev_ip());
		break;
	case UDP:
		udp_input(pkt_buf);
		break;
	case TCP:
		tcp_input(pkt_buf, &phdr);
		break;
	default:
		break;
	}
}

int stack_init(char *devname, uint32_t ip_addr)
{
	/*
	 * Init the stack struct
	 *
	 * @param stack: a pointer to the stack struct
	 * @param devname: a pointer to the name of the tun device to be used
	 */
	return netdev_init(devname, ip_addr);
}

int stack_poll()
{
	/*
	 * Read from the tun device and demux to dispatch_packet
	 *
	 * @param: a pointer to the stack struct
	 */
	pkt_buf_t pkt_buf;
	uint8_t backing[PKT_BUF_MAX];
	pkt_buf.payload = backing;

	if (netdev_recv(&pkt_buf) < 0)
		return -1;

	dispatch_packet(&pkt_buf);

	return 0;
}
