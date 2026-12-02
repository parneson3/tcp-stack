#include <stdint.h>
#include <stdio.h>
#include <arpa/inet.h>

#include "ip.h"

/*
* Short test file for checksum. 
* There aren't that many tests becasue I have mostly been debugging in wireshark and tcp dump.
* The testcase that did catch a bug was the checksum with an odd length. My old approach was reading past the length
* adding that extra byte 0x15, that shouldn't have been included. 
*/

typedef struct {
	uint8_t buf[2048];
	int buf_len;
	unsigned int expected;
	const char name[64];
} testcase_t;

int main() {
	testcase_t testcases[] = {
		{{
			0x00, 0x01, 0x02, 0x03, 
			0x04, 0x05, 0x06, 0x07, 
			0x08, 0x09, 0x0a, 0x0b, 
			0x0c, 0x0d, 0x0e, 0x0f, 
			0x10, 0x11, 0x12, 0x13, 
			0x14, 0x15
		},
			21,
			0x919b,
			"Checksum odd length"},
		{{
			0x00, 0x00, 0x00, 0x00,
			0x00, 0x00, 0x00, 0x00,
			0x00, 0x00, 0x00, 0x00, 
			0x00, 0x00, 0x00, 0x00,
			0x00, 0x00, 0x00, 0x00
		},
			20,
			0xffff,
			"All zero"},
		{{
			0xFF, 0xFF, 0xFF, 0xFF,
			0xFF, 0xFF, 0xFF, 0xFF,
			0xFF, 0xFF, 0xFF, 0xFF,
			0xFF, 0xFF, 0xFF, 0xFF,
			0xFF, 0xFF, 0xFF, 0xFF
		},
			20,
			0x0000,
			"All 0xFF"}
	};
	for (int i = 0; i < sizeof(testcases) / sizeof(testcases[0]); i++) {
		pkt_buf_t pkt;
		pkt.payload = testcases[i].buf;
		uint16_t actual = checksum((uint16_t *) (pkt.payload), testcases[i].buf_len);
		actual = htons(actual);
		if (actual != testcases[i].expected) {
			printf("[Fail] %s\n\tGot: %x\n\tExpected: %x\n",
	  			testcases[i].name, actual, testcases[i].expected);
		} else {
			printf("[Pass] %s\n", testcases[i].name);
		}
	}
	return 0;
}
