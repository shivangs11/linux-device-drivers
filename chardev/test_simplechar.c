// SPDX-License-Identifier: GPL-2.0
/* User-space test for /dev/simplechar. Run as root after loading the module. */
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "simplechar_ioctl.h"

#define BUF_SIZE 4096

static int failures;

#define CHECK(cond) do {                                   \
	int ok = (cond);                                   \
	printf("%s  %s\n", ok ? "PASS" : "FAIL", #cond);   \
	failures += !ok;                                   \
} while (0)

int main(void)
{
	char out[64] = {0};
	uint32_t len = 0;
	int fd = open("/dev/simplechar", O_RDWR | O_TRUNC);

	if (fd < 0) {
		perror("open /dev/simplechar");
		return 1;
	}

	CHECK(write(fd, "hello", 5) == 5);
	CHECK(lseek(fd, 0, SEEK_SET) == 0);
	CHECK(read(fd, out, sizeof(out)) == 5 && memcmp(out, "hello", 5) == 0);
	CHECK(read(fd, out, sizeof(out)) == 0);                /* EOF */

	CHECK(ioctl(fd, SIMPLECHAR_IOC_GET_LEN, &len) == 0 && len == 5);
	CHECK(lseek(fd, -3, SEEK_END) == 2);
	CHECK(read(fd, out, 3) == 3 && memcmp(out, "llo", 3) == 0);

	/* buffer boundary: short write, then ENOSPC */
	CHECK(lseek(fd, BUF_SIZE - 2, SEEK_SET) == BUF_SIZE - 2);
	CHECK(write(fd, "abcd", 4) == 2);
	CHECK(write(fd, "x", 1) == -1 && errno == ENOSPC);

	CHECK(ioctl(fd, SIMPLECHAR_IOC_CLEAR) == 0);
	CHECK(ioctl(fd, SIMPLECHAR_IOC_GET_LEN, &len) == 0 && len == 0);

	close(fd);
	printf("%s\n", failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
	return failures != 0;
}
