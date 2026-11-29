// SPDX-License-Identifier: GPL-2.0
// m0shmem-ctl - inspect/poke the RK3506 A7<->M0 shared memory window
//
// Usage:
//   m0shmem-ctl dump [count]        hex-dump first <count> 32-bit words
//   m0shmem-ctl poke <offset> <val> write 32-bit <val> at byte <offset>
//   m0shmem-ctl wait <offset> <val> [mask]  poll until (*addr & mask)==val
//   m0shmem-ctl ping [text]         full protocol round trip: write payload,
//                                   bump ping_seq, wait for pong, verify echo
//   m0shmem-ctl tickrate [secs]     measure uptime_ticks over an interval and
//                                   print the M0 core clock (ticks are SysTick
//                                   wraps of 2^24 core clocks)
//   m0shmem-ctl spi <cs> <bauddiv> <mode> <hexbytes>
//                                   full-duplex SPI1 transfer via the
//                                   spi_xfer firmware contract (offset 0x140..)
//
// The window is a firmware<->Linux contract (see mcu_firmware/shmem_ping.c
// in the rk3506-mcu repo for the M0 side).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/mman.h>

#define DEV "/dev/m0shmem"

/* shmem_ping firmware layout contract (mcu_firmware/shmem_ping.c) */
#define OFF_MAGIC	0x00
#define OFF_FWVER	0x04
#define OFF_PINGSEQ	0x08
#define OFF_PONG	0x0C
#define OFF_ALIVE	0x10
#define OFF_LASTSEQ	0x14
#define OFF_UPTIME	0x18
/* spi_xfer firmware contract */
#define OFF_SPI_MAGIC	0x140
#define OFF_SPI_CS	0x144
#define OFF_SPI_BAUDDIV	0x148
#define OFF_SPI_MODE	0x14C
#define OFF_SPI_LEN	0x150
#define OFF_SPI_STATUS	0x154
#define OFF_SPI_XFERS	0x158
#define OFF_SPI_TX	0x180
#define OFF_SPI_RX	0x1C0
#define SPI_MAGIC	0x53505831u	/* "SPX1" */
#define OFF_REQ		0x40
#define OFF_ECHO	0x80
#define PAYLOAD_LEN	64
#define SHMEM_MAGIC	0x484D3053u	/* "HSM0" */

static uint32_t rd(uint32_t *mem, unsigned off)
{
	return *(volatile uint32_t *)((char *)mem + off);
}

static int do_tickrate(uint32_t *mem, unsigned secs)
{
	uint32_t t0, t1;
	double rate, mhz;

	if (rd(mem, OFF_MAGIC) != SHMEM_MAGIC) {
		fprintf(stderr, "bad magic 0x%08x — is the M0 running shmem_ping?\n",
			rd(mem, OFF_MAGIC));
		return 1;
	}

	t0 = rd(mem, OFF_UPTIME);
	sleep(secs > 0 ? secs : 2);
	t1 = rd(mem, OFF_UPTIME);

	if (t1 <= t0) {
		fprintf(stderr, "no SysTick progress — check FW version (needs >= 2)\n");
		return 1;
	}

	/* each tick = one wrap of a 2^24 down-counter at the core clock */
	rate = (double)(t1 - t0) / (secs > 0 ? secs : 2);
	mhz = rate * 16777216.0 / 1e6;

	printf("uptime_ticks: %u -> %u over %us: %.2f wraps/s, core clock ~= %.1f MHz\n",
	       t0, t1, secs > 0 ? secs : 2, rate, mhz);
	return 0;
}

static int hexnib(char c)
{
	if (c >= '0' && c <= '9') return c - '0';
	if (c >= 'a' && c <= 'f') return c - 'a' + 10;
	if (c >= 'A' && c <= 'F') return c - 'A' + 10;
	return -1;
}

static int do_spi(uint32_t *mem, int cs, uint32_t bauddiv, uint32_t mode,
		  const char *hex)
{
	unsigned len = 0, i;
	uint32_t xfers0;
	volatile uint8_t *tx = (volatile uint8_t *)((char *)mem + OFF_SPI_TX);
	volatile uint8_t *rx = (volatile uint8_t *)((char *)mem + OFF_SPI_RX);

	if (rd(mem, OFF_SPI_MAGIC) == 0 || rd(mem, OFF_SPI_MAGIC) == 0xFFFFFFFF) {
		fprintf(stderr, "no spi_xfer contract — is the M0 running spi_xfer?\n");
		return 1;
	}

	/* payload: pairs of hex digits, padded to even */
	while (hex[len * 2] && hex[len * 2 + 1]) {
		int hi = hexnib(hex[len * 2]), lo = hexnib(hex[len * 2 + 1]);
		if (hi < 0 || lo < 0) {
			fprintf(stderr, "bad hex byte %u\n", len);
			return 1;
		}
		if (len >= 64) {
			fprintf(stderr, "payload > 64 bytes\n");
			return 1;
		}
		tx[len] = (uint8_t)(hi << 4 | lo);
		len++;
	}
	if (hex[len * 2]) {
		fprintf(stderr, "odd hex length\n");
		return 1;
	}
	if (len == 0) {
		fprintf(stderr, "empty payload\n");
		return 1;
	}

	*(volatile uint32_t *)((char *)mem + OFF_SPI_CS) = (uint32_t)cs;
	*(volatile uint32_t *)((char *)mem + OFF_SPI_BAUDDIV) = bauddiv;
	*(volatile uint32_t *)((char *)mem + OFF_SPI_MODE) = mode;
	*(volatile uint32_t *)((char *)mem + OFF_SPI_LEN) = len;

	xfers0 = rd(mem, OFF_SPI_XFERS);
	/* changing the magic is the commit signal */
	*(volatile uint32_t *)((char *)mem + OFF_SPI_MAGIC) =
		rd(mem, OFF_SPI_MAGIC) + 1;

	for (i = 0; i < 200000000u; i++) {
		if (rd(mem, OFF_SPI_XFERS) != xfers0)
			break;
		if (i == 199999999u) {
			fprintf(stderr, "timeout waiting for M0 transfer\n");
			return 1;
		}
	}

	printf("status=0x%08x xfer_count=%u rx=",
	       rd(mem, OFF_SPI_STATUS), rd(mem, OFF_SPI_XFERS));
	for (i = 0; i < len; i++)
		printf("%02x", rx[i]);
	printf("\n");

	return rd(mem, OFF_SPI_STATUS) != 0;
}

static int do_ping(uint32_t *mem, const char *text)
{
	uint32_t seq;
	unsigned i;
	char echo[PAYLOAD_LEN + 1];

	if (rd(mem, OFF_MAGIC) != SHMEM_MAGIC) {
		fprintf(stderr, "bad magic 0x%08x — is the M0 running shmem_ping?\n",
			rd(mem, OFF_MAGIC));
		return 1;
	}

	/* fill payload: given text padded with a byte pattern */
	for (i = 0; i < PAYLOAD_LEN; i++)
		((volatile uint8_t *)((char *)mem + OFF_REQ))[i] =
			text[i] ? text[i] : (uint8_t)('A' + (i % 26));

	seq = rd(mem, OFF_PINGSEQ) + 1;
	*(volatile uint32_t *)((char *)mem + OFF_PINGSEQ) = seq;

	/* M0 bumps pong_count after copying the echo; sequence numbers
	 * make stale pongs from a previous run harmless.  Timeout via the
	 * M0's alive counter: if it stops ticking the firmware is gone. */
	uint32_t alive0 = rd(mem, OFF_ALIVE);
	while (rd(mem, OFF_LASTSEQ) != seq) {
		if (rd(mem, OFF_ALIVE) == alive0) {
			/* avoid a tight re-read of the same latched value in
			 * registers: give the loop something volatile to chew */
			for (volatile unsigned d = 0; d < 2000000u; d++)
				;
			if (rd(mem, OFF_ALIVE) == alive0) {
				fprintf(stderr, "timeout: M0 not alive or did not answer seq %u\n", seq);
				return 1;
			}
		}
	}

	for (i = 0; i < PAYLOAD_LEN; i++)
		echo[i] = ((volatile uint8_t *)((char *)mem + OFF_ECHO))[i];
	echo[PAYLOAD_LEN] = 0;

	if (memcmp(echo, (const void *)((char *)mem + OFF_REQ), PAYLOAD_LEN) != 0) {
		fprintf(stderr, "ECHO MISMATCH\n");
		return 1;
	}

	printf("pong: seq=%u alive=%u fw=%u echo[0..%d]=\"%.20s\"\n",
	       seq, rd(mem, OFF_ALIVE), rd(mem, OFF_FWVER), PAYLOAD_LEN - 1, echo);
	return 0;
}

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
		fprintf(stderr, "usage: %s dump [count] | poke <off> <val> | wait <off> <val> [mask] | ping [text] | tickrate [secs] | spi <cs> <bauddiv> <mode> <hex>\n", argv[0]);
		return 1;
	}

	if (!strcmp(argv[1], "dump")) {
		int count = argc > 2 ? atoi(argv[2]) : 16;
		for (int i = 0; i < count; i++)
			printf("0x%03zx: 0x%08x\n", (size_t)i * 4, mem[i]);
	} else if (!strcmp(argv[1], "ping")) {
		return do_ping(mem, argc > 2 ? argv[2] : "");
	} else if (!strcmp(argv[1], "tickrate")) {
		return do_tickrate(mem, argc > 2 ? (unsigned)atoi(argv[2]) : 0);
	} else if (!strcmp(argv[1], "spi") && argc >= 6) {
		return do_spi(mem, atoi(argv[2]), (uint32_t)strtoul(argv[3], NULL, 0),
			      (uint32_t)strtoul(argv[4], NULL, 0), argv[5]);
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
