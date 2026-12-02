#ifndef TCP_H
#define TCP_H

#include <stdint.h>
#include <stdbool.h>

#include "pkt_buf.h"
#include "nic.h"
#include "ip.h"

typedef enum {
	CLOSED,
	LISTEN,
	SYN_SENT,
	SYN_RECEIVED,
	ESTABLISHED,
	FIN_WAIT_1,
	FIN_WAIT_2,
	CLOSE_WAIT,
	CLOSING,
	LAST_ACK,
	TIME_WAIT
} conn_state_t;

typedef struct __attribute__((packed)) {
	uint16_t src_port;
	uint16_t dest_port;
	uint32_t seq_num;
	uint32_t ack_num;
	uint8_t data_offset; // Data offset + reserved (reserved for future use in RFC9293)
	uint8_t ctrl_flags;
	uint16_t window;
	uint16_t checksum;
	uint16_t urgent_ptr;
} tcp_header_t; // segment struct

typedef struct {
	uint16_t local_port;
	uint16_t remote_port;
	uint32_t local_ip;
	uint32_t remote_ip;

	// send seq vars
	int snd_una;
	int snd_nxt;
	int snd_wnd;
	int snd_up;
	int snd_wl1;
	int snd_wl2;
	int iss;

	// receive seq vars
	int rcv_nxt;
	int rcv_wnd;
	int rcv_up;
	int irs;

	// current segment vars
	int seg_seq;
	int seg_ack;
	int seg_len;
	int seg_wnd;
	int seg_up;

	phdr_t *phdr;

	conn_state_t state;
	// ptr to retransmit queue
	// ptr to current segment
} tcb_t;

// Helpers
uint32_t generate_isn();

// State machine methods
void tcp_open(uint16_t remote_port, uint32_t remote_ip, bool is_active);
void tcp_send();
void tcp_recv();
void tcp_close();
void tcp_abort();
void tcp_status();

void handle_state(nic_t *nic, tcb_t *tcb, tcp_header_t *seg, pkt_buf_t *pkt_buf);

int tcp_input(pkt_buf_t *pkt_buf, nic_t *nic, phdr_t *phdr);
int tcp_output(nic_t *nic, pkt_buf_t *pkt_buf, uint32_t dest_ip);

#endif
