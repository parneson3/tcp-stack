#include <stdio.h>
#include <string.h>
#include <arpa/inet.h>
#include <stdio.h>

#include "ip.h"
#include "pkt_buf.h"
#include "nic.h"

#define VERSION_IHL_OFFSET 0
#define TOTAL_LENGTH_OFFSET 2
#define TIME_TO_LIVE_OFFSET 8
#define PROTOCOL_OFFSET 9
#define CHECKSUM_OFFSET 10
#define SRC_IP_OFFSET 12
#define DEST_IP_OFFSET 16

#define IHL_MASK 0x0F

#define IPv4 4

/*
 * new_ip
 *
 * Ref: RFC 791
 *
 * Bug fix #2
 * Pointer casting to wider types is UB due to alignment.
 * I had a ton of lines that would cast a pointer to a wider type,
 * swapping those out now for memcpy.
 *
 * buf: buffer that the tun device wrote into. Owned by the stack
 * out_packet: The packet to be filled out
 * buf_len: number of bytes that the tun device wrote to
 *
 * returns 0 on success and -1 on error (version != 4)
 */

void print_ip_addr(uint32_t ip_addr)
{
	printf("Source: %d.%d.%d.%d\n", ip_addr >> 24, (ip_addr >> 16) & 0xFF,
	       (ip_addr >> 8) & 0xFF, ip_addr & 0xFF);
}

uint16_t compute_checksum(pkt_buf_t *pkt_buf, int length)
{
	/*
	 * Zero out and compute the new checksum.
	 * This method will replace the existing checksum in the packet.
	 *
	 * Things I learned:
	 * First had the realization I could just use memory operations instead
	 * of bit manipulation: ex memset, memcpy instead of arr[i] << 8, etc.
	 *
	 * Then after replacing some code to use those, that I ened to use ntohs
	 * to account for endianness
	 *
	 * After that, I found out that casting pointers to wider types is UB
	 * due to alignment. Swapped those out for memcpy.
	 */
	uint32_t checksum = 0;
	uint16_t buf_word;

	// Add 16-bit words to sum
	for (int i = 0; i < length; i += 2) {
		// Check if there is 8 bits left
		if (length - i == 1) {
			// Only one byte left, can't memcpy bc it will copy data
			// outside of range.
			checksum += pkt_buf->payload[i] << 8;
			break;
		}
		memcpy(&buf_word, pkt_buf->payload + i, sizeof(buf_word));
		checksum += ntohs(buf_word);
	}

	// Fold carry over
	while (checksum > 0xFFFF) {
		checksum = (checksum >> 16) + (checksum & 0xFFFF);
	}

	return (uint16_t)~checksum;
}

uint16_t checksum(uint8_t *buf, uint8_t *phdr, int buf_len, int phdr_len)
{
	// New checksum method. This works with the pkt_buf payload and the phdr
	// struct
	uint32_t checksum;
	uint32_t buf_checksum = 0;
	uint32_t phdr_checksum = 0;
	int i;

	for (i = 0; i < buf_len / 2; i++)
		buf_checksum += (*(buf + i) << 8) | *(buf + i + 1);
	if (buf_len % 2 != 0)
		buf_checksum += *((uint8_t *)(buf + i));
	for (i = 0; i < phdr_len / 2; i++) {
		uint16_t word = (*(phdr + i) << 8) | *(phdr + i + 1);
		printf("%04x\n", word);
		phdr_checksum += word;
	}
	printf("buf: %x\n", buf_checksum);
	printf("phdr: %x\n", phdr_checksum);
	checksum = buf_checksum + phdr_checksum;

	while (checksum > 0xFFFF)
		checksum = (checksum >> 16) + (checksum & 0xFFFF);
	return (uint16_t)~checksum;
}

int ip_validate(pkt_buf_t *pkt_buf, uint32_t stack_ip)
{
	if (pkt_buf->total_len_bytes < 20) {
		fprintf(stderr, "Read < 20 bytes\n");
		return -1;
	}

	uint8_t version_ihl = pkt_buf->payload[VERSION_IHL_OFFSET];
	uint8_t ihl_bytes = (version_ihl & IHL_MASK) * 4;
	if (ihl_bytes < 20) {
		fprintf(stderr, "IHL out of range [20, 60]: %d bytes\n",
			ihl_bytes);
		return -1;
	}

	uint16_t total_length_bytes;
	memcpy(&total_length_bytes, &pkt_buf->payload[TOTAL_LENGTH_OFFSET],
	       sizeof(total_length_bytes));
	total_length_bytes = ntohs(total_length_bytes);
	if (total_length_bytes < ihl_bytes) {
		fprintf(stderr, "Total length < ihl\n");
		return -1;
	}
	if (total_length_bytes < 20) {
		printf("Total Length: %d\n", total_length_bytes);
		fprintf(stderr,
			"Total length out of range [20, 65,535]: %d bytes\n",
			total_length_bytes);
		return -1;
	}

	if (total_length_bytes > pkt_buf->total_len_bytes) {
		// TODO: Look at if tun will ever add padding.
		// Also the max lengh is 65,635 but the pkt_buf->payload max is
		// like 2048 or something
		fprintf(stderr, "Header claims to have more bytes than what "
				"were read\n");
		return -1;
	}

	uint8_t ttl = pkt_buf->payload[TIME_TO_LIVE_OFFSET];
	if (ttl == 0) {
		fprintf(stderr, "TTL = 0\n");
		return -1;
	}

	uint8_t version = version_ihl >> 4;
	if (version != IPv4) {
		fprintf(stderr, "Packet is not IPv4\n");
		return -1;
	}

	uint32_t dest_ip;
	memcpy(&dest_ip, &pkt_buf->payload[DEST_IP_OFFSET], sizeof(dest_ip));
	dest_ip = ntohl(dest_ip);
	if (dest_ip != stack_ip) {
		fprintf(stderr, "Dest IP does not match stack ip\n");
		return -1;
	}

	uint16_t pre_checksum;
	memcpy(&pre_checksum, &pkt_buf->payload[CHECKSUM_OFFSET],
	       sizeof(pre_checksum));
	pre_checksum = ntohs(pre_checksum);
	memset(&pkt_buf->payload[CHECKSUM_OFFSET], 0, sizeof(pre_checksum));
	uint16_t computed_checksum = compute_checksum(pkt_buf, ihl_bytes);
	if (pre_checksum != computed_checksum) {
		fprintf(stderr, "Checksums do not match\n");
		return -1;
	}
	computed_checksum = htons(computed_checksum);
	memcpy(&pkt_buf->payload[CHECKSUM_OFFSET], &computed_checksum,
	       sizeof(computed_checksum));

	return 0;
}

int ip_input(pkt_buf_t *pkt_buf, phdr_t *phdr_out, uint32_t stack_ip)
{
	if (ip_validate(pkt_buf, stack_ip) < 0)
		return -1;

	uint8_t version_ihl = pkt_buf->payload[VERSION_IHL_OFFSET];
	uint8_t ihl_bytes = (version_ihl & IHL_MASK) * 4;

	phdr_out->proto = pkt_buf->payload[PROTOCOL_OFFSET];
	phdr_out->zero = 0;

	memcpy(&phdr_out->src_addr, &pkt_buf->payload[SRC_IP_OFFSET],
	       sizeof(phdr_out->src_addr));

	memcpy(&phdr_out->dest_addr, &pkt_buf->payload[DEST_IP_OFFSET],
	       sizeof(phdr_out->dest_addr));

	// TODO: Need to set a source of truth, either pkt_buf total len bytes
	// or ipv4 header total len
	phdr_out->length = htons(pkt_buf->total_len_bytes - ihl_bytes);

	pkt_buf_shrink(pkt_buf, ihl_bytes);

	return 0;
}

void ip_output(nic_t *nic, pkt_buf_t *pkt_buf, protocol_t protocol,
	       uint32_t src_ip, uint32_t dest_ip)
{
	// TODO:
	// - Maybe have this pass in a struct for header vals
	// - Maybe allow options, cant use a fixed offset of 20 as seen below
	pkt_buf_grow(pkt_buf, 20);
	src_ip = htonl(src_ip);
	dest_ip = htonl(dest_ip);

	memcpy(&pkt_buf->payload[SRC_IP_OFFSET], &src_ip, sizeof(src_ip));
	memcpy(&pkt_buf->payload[DEST_IP_OFFSET], &dest_ip, sizeof(dest_ip));

	pkt_buf->payload[VERSION_IHL_OFFSET] = 0x45;
	uint16_t total_length = htons(pkt_buf->total_len_bytes);
	memcpy(&pkt_buf->payload[TOTAL_LENGTH_OFFSET], &total_length,
	       sizeof(total_length));

	pkt_buf->payload[PROTOCOL_OFFSET] = protocol;
	pkt_buf->payload[TIME_TO_LIVE_OFFSET] = 0x40;

	memset(&pkt_buf->payload[CHECKSUM_OFFSET], 0, sizeof(uint16_t));
	uint16_t checksum = compute_checksum(pkt_buf, 20);
	checksum = htons(checksum);
	memcpy(&pkt_buf->payload[CHECKSUM_OFFSET], &checksum, sizeof(checksum));

	nic_send(nic, pkt_buf);
}
