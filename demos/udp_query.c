/* DNS Request Demo (UDP demo)
 *
 * Short and simple demo for sending a DNS request.
 * For simplicity, this only sends one question.
 *
 * Usage: dns_request <domaine_name>
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <time.h>

#include "stack.h"

#define NUM_ANSWERS_OFFSET 6
#define QUERIES_OFFSET 12
#define ADDRESS_OFFSET 12

// RANDOM NUMBER
// ID (16 bit)
// 00000001 00000000 (only set the RD bit)
// QD Count 01
// AN Count 00
// NS Count 00
// AR Count 00
//
typedef struct {
	uint16_t id;
} dns_ctx_t;

uint8_t *skip_question(uint8_t *data)
{
	/* Skip the question segment of the DNS response. */
	data += QUERIES_OFFSET;
	while (*data++)
		;
	return data + 4;
}

void callback(uint8_t *data, int data_len, void *context)
{
	uint16_t num_answers;
	memcpy(&num_answers, &data[NUM_ANSWERS_OFFSET], sizeof(num_answers));
	num_answers = ntohs(num_answers);
	data = skip_question(data);

	dns_ctx_t c = *((dns_ctx_t *)context);
	printf("%d\n", c.id);
	for (size_t i = 0; i < num_answers; i++) {
		int offset = ADDRESS_OFFSET + 16 * i;
		printf("\t%d.%d.%d.%d\n", data[offset], data[offset + 1],
		       data[offset + 2], data[offset + 3]);
	}

	exit(0);
}

int parse_string(char *str, uint8_t *qname)
{
	int start = 0;
	char *token = strtok(str, ".");
	while (token) {
		int token_len = strlen(token);
		qname[start++] = token_len;
		memcpy(&qname[start], token, token_len);
		start += token_len;
		token = strtok(NULL, ".");
	}
	qname[start] = 0;
	return start + 1;
}

int main(int argc, char *argv[])
{
	if (argc < 2) {
		printf("Usage: dns-query <domain_name>\n");
		return -1;
	}

	uint8_t qname[256] = {0};
	uint8_t query[512] = {0};
	int i = 0;
	int len = parse_string(argv[1], &qname[i]);

	nic_t nic;
	stack_init(&nic, "tun0", 0x0a000002);

	srand(time(NULL));
	uint16_t id = rand();

	dns_ctx_t ctx = {id};

	// Very ugly way of building payload
	query[0] = id >> 8;
	query[1] = id & 0xFF;
	query[2] = 0x01;
	query[5] = 0x01;
	memcpy(&query[12], qname, len);
	query[12 + len + 1] = 0x01;
	query[12 + len + 3] = 0x01;

	udp_bind(50000, callback, &ctx);

	udp_send(&nic, 53, 0x01010101, query, 16 + len);

	for (;;) {
		stack_poll(&nic);
	}
}
