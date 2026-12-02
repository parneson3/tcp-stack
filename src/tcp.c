#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <stdio.h>

#include "ip.h"
#include "tcp.h"
#include "nic.h"
#include "pkt_buf.h"

// TCP Header offsets
#define MAX_TCP_TABLE_LEN 65535
#define SRC_PORT_OFFSET 0
#define DEST_PORT_OFFSET 2
#define SEQ_NUM_OFFSET 4
#define ACK_NUM_OFFSET 8
#define CONTROL_OFFSET 13
#define WINDOW_OFFSET 14
#define CHECKSUM_OFFSET 16

// Control bit masks
#define CWR 128
#define ECE 64
#define URG 32
#define ACK 16
#define PSH 8
#define RST 4
#define SYN 2
#define FIN 1

tcb_t *tcb_table[MAX_TCP_TABLE_LEN];

// TODO: 
// [ ] - Move checksum from ipv4 out to a general checksum method
// [ ] - Create a psuedo header struct 
// [ ] - ISN generation
// [X] - connections state vars
// 	[ ] - Change types from int to respective types

uint32_t generate_isn() {
	// TODO: Change this
	return ((uint32_t)rand() << 16) ^ (uint32_t)rand();
}

void handle_state(nic_t *nic, tcb_t *tcb, tcp_header_t *seg, pkt_buf_t *pkt_buf) {
	uint8_t ctrl_bits = seg->ctrl_flags;
	switch (tcb->state) {
		case (CLOSED):
			if (ctrl_bits & ACK) {
				// <SEQ=SEG.ACK><CTL=RST>
				seg->seq_num = tcb->seg_ack;
				seg->ctrl_flags |= RST;
				tcp_output(nic, pkt_buf, 0x0a000001);
			}
			else {
				// <SEQ=0><ACK=SEG>SEQ + SEG.LEN><CTL=RST,ACK>
				seg->seq_num = 0;
				seg->ack_num = tcb->seg_seq + tcb->seg_len;
				seg->ctrl_flags |= (RST | ACK);
				tcp_output(nic, pkt_buf, 0x0a000001);
			}
			return;
		case (LISTEN):
			if (ctrl_bits & RST) {
				// Incoming RST can't be valid since it couldn't have been sent in response to anything. 
				// Ignore the RST
				return;
			}
			if (ctrl_bits & ACK) {
				// Any ACK is bad if it arrives on a connection still in the LISTEN state.
				// Form an acceptable reset segment as formatted: <SEQ=SEG.ACK><CTL=RST>
				seg->seq_num = tcb->seg_ack;
				seg->ctrl_flags |= RST;
				tcp_output(nic, pkt_buf, 0x0a000001);
				return;
			}
				
			if (ctrl_bits & SYN) {
				// If the security on the incoming segment doesn't exactly match the TCB's, send a reset and return.
				if (false)
					return;

				// Set RCV.NXT to SEG.SEQ+1, IRS to SEG.SEQ, and queue any other control or test for processing later. 
				tcb->rcv_nxt = htonl(ntohl(seg->seq_num) + 1);
				tcb->irs = seg->seq_num;

				// Generate an ISS and send a SYN segment as <SEQ=ISS><ACK=RCV.NXT><CTL=SYN,ACK>
				uint32_t init_seq_num = generate_isn();
				tcb->iss = init_seq_num;
				seg->ack_num = tcb->rcv_nxt;
				seg->ctrl_flags |= (SYN | ACK);

				tcp_output(nic, pkt_buf, 0x0a000001);

				// Set SND.NXT to ISS+1 and SND.UNA to ISS. Update connection state to SYN-RECEIVED
				tcb->snd_nxt = init_seq_num + 1;
				tcb->snd_una = init_seq_num;
				tcb->state = SYN_RECEIVED;
			}
			break;
		case (SYN_SENT):
			bool ack_acceptable = false;
			if (ctrl_bits & ACK) {
				// If SEG.ACK <= ISS or SEG.ACK > SND.NXT, send a reset (unless RST bit is set, if so drop and return)
				if (seg->ack_num <= tcb->iss || seg->ack_num > tcb->snd_nxt) {
					if (ctrl_bits & RST)
						return;
					// <SEQ=SEG.ACK><CTL=RST>
					seg->seq_num = seg->ack_num;
					seg->ctrl_flags |= RST;
					tcp_output(nic, pkt_buf, 0x0a000001);
					
					// discard segment and return
					return;
				}
				// This should be snd.una < seg.ack =< snd.nxt
				if (tcb->snd_una < seg->ack_num && seg->ack_num <= tcb->snd_nxt) {
					// Not sure what it wants. 
					// Ack is acceptable
					ack_acceptable = true;
				}
			}
			if (ctrl_bits & RST) {
				if (ack_acceptable) {
					// error: connection reset
					// drop segment
					tcb->state = CLOSED;
					return;
				} else {
					// drop segment
					return;
				}
			}
			// Check security but not implemented currently
			if (ctrl_bits & SYN) {

			}

			break;
		default:
			break;

	}
}

void tcp_open(uint16_t remote_port, uint32_t remote_ip, bool is_active) {
	/*
	* Creates tcb entry
	*
	* If is_active, send a req to initiate the 3-way handshake
	*/
	tcb_t tcb = {0};
	tcb.remote_port = remote_port;
	tcb.remote_ip = remote_ip;
	tcb_table[remote_port] = &tcb;
	tcb.state = LISTEN;

	if (is_active) {
		// Start a 3 way handshake
	}
	else {
		return;
	}
}

int tcp_input(pkt_buf_t *pkt_buf, nic_t *nic, phdr_t* phdr) {
	//pkt_buf_shrink(pkt_buf, 20);
	tcp_header_t *seg = (tcp_header_t *) (pkt_buf->payload);
	uint16_t dest_port = ntohs(seg->dest_port);
	printf("%d, %d\n", dest_port, pkt_buf->payload[DEST_PORT_OFFSET]);

	if (dest_port >= MAX_TCP_TABLE_LEN)
		return -1;
	
	tcb_t *tcb = tcb_table[dest_port];
	tcb->phdr = phdr;
	handle_state(nic, tcb, seg, pkt_buf);
}

int tcp_output(nic_t *nic, pkt_buf_t *pkt_buf, uint32_t dest_ip) {
	tcp_header_t *seg = (tcp_header_t *) (pkt_buf->payload);
	phdr_t *phdr = tcb_table[ntohs(seg->dest_port)]->phdr;
	uint16_t tmp = seg->dest_port;
	seg->dest_port = seg->src_port;
	seg->src_port = tmp;
	seg->checksum = 0;
	uint16_t checksum_new = checksum((uint16_t *) pkt_buf->payload, (uint16_t *) phdr, ntohs(phdr->length), 12);
	seg->checksum = checksum_new;
	ip_output(nic, pkt_buf, TCP, nic->ip_addr, dest_ip);
	return 0;
}
