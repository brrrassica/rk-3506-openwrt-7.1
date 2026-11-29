// SPDX-License-Identifier: GPL-2.0
// m0shmem-ctl - inspect/poke the RK3506 A7<->M0 shared memory window
//
// Usage:
//   m0shmem-ctl dump [count]        hex-dump first <count> 32-bit words
//   m0shmem-ctl poke <offset> <val> write 32-bit <val> at byte <offset>
//   m0shmem-ctl wait <offset> <val> [mask]  poll until (*addr & mask)==val
//
// The window is a firmware<->Linux contract; with a flag-word protocol
// Linux pokes a request + flag, the M0 polls it (or is kicked) and
// replies the same way.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/mman.h>

#define DEV "/dev/m0shmem"

int main(int argc, char **argv)
{
	int fd = open(DEV, O_RDWR | O_SYNC);
	if (fd < 0) {
		fprintf(stderr, "open %s: %s\n", DEV, strerror(errno));
		return 1;
	}

	/* 1 MiB covers the DTS carve-out; mmap whole window */
	size_t len = 1u << 20;
	uint32_t *mem = mmap(NULL, len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (mem == MAP_FAILED) {
		perror("mmap");
		return 1;
	}

	if (argc < 2) {
		fprintf(stderr, "usage: %s dump [count] | poke <off> <val> | wait <off> <val> [mask]\n", argv[0]);
		return 1;
	}

	if (!strcmp(argv[1], "dump")) {
		int count = argc > 2 ? atoi(argv[2]) : 16;
		for (int i = 0; i < count; i++)
			printf("0x%03zx: 0x%08x\n", (size_t)i * 4, mem[i]);
	} else if (!strcmp(argv[1], "poke") && argc >= 4) {
		size_t off = strtoul(argv[2], NULL, 0);
		uint32_t val = (uint32_t)strtoul(argv[3], NULL, 0);
		mem[off / 4] = val;
	} else if (!strcmp(argv[1], "wait") && argc >= 4) {
		size_t off = strtoul(argv[2], NULL, 0);
		uint32_t val = (uint32_t)strtoul(argv[3], NULL, 0);
		uint32_t mask = argc > 4 ? (uint32_t)strtoul(argv[4], NULL, 0) : 0xffffffffu;
		volatile uint32_t *addr = (volatile uint32_t *)((char *)mem + off);
		while ((*addr & mask) != val)
			; /* write-combine mapping: no cache stale read */
		printf("0x%03zx: 0x%08x\n", off, *addr);
	} else {
		fprintf(stderr, "bad args\n");
		return 1;
	}

	return 0;
}
