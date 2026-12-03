#include <stdio.h>
#include <arpa/inet.h>

#include "ip.h"

void test_odd_length_checksum()
{
	/* Computing the checksum with length 21 should padd the last byte, not
	 * include it */
	pkt_buf_t pb;
	uint16_t expected = 0xffec;
	uint8_t buf[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
			 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
			 0xFF, 0xFF, 0xFF, 0xFF, 0x13, 0x44};
	pb.payload = buf;
	uint16_t checksum = compute_checksum(&pb, 21);
	checksum = ntohs(checksum);
	if (checksum == expected) {
		printf("Odd length checksum passed\n\t%x = %x\n", checksum,
		       expected);
	} else {
		printf("Odd length checksum failed\n\tGot %x, expected %x\n",
		       checksum, expected);
	}
}

void test_folds_checksum()
{
	pkt_buf_t pb;
	uint16_t expected = 0xFFFE;
	uint8_t buf[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
			 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x01};
	pb.payload = buf;
	uint16_t checksum = compute_checksum(&pb, 20);
	checksum = ntohs(checksum);
	if (checksum == expected) {
		printf("Fold checksum passed\n\t%x = %x\n", checksum, expected);
	} else {
		printf("Fold checksum failed\n\tGot %x, expected %x\n",
		       checksum, expected);
	}
}

int main()
{
	test_odd_length_checksum();
	test_folds_checksum();
}
