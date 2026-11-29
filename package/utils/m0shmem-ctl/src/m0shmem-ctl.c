// SPDX-License-Identifier: GPL-2.0
// m0shmem-ctl - inspect/poke the RK3506 A7<->M0 shared memory window
//
// Usage:
//   m0shmem-ctl info                firmware magic/version/counters and
//                                   capability summary
//   m0shmem-ctl dump [count]        hex-dump first <count> 32-bit words
//   m0shmem-ctl poke <offset> <val> write 32-bit <val> at byte <offset>
//   m0shmem-ctl wait <offset> <val> [mask]  poll until (*addr & mask)==val
//   m0shmem-ctl ping [text]         full protocol round trip: write payload,
//                                   bump ping_seq, wait for pong, verify echo
//   m0shmem-ctl tickrate [secs]     measure uptime_ticks over an interval and
//                                   print the M0 core clock (ticks are SysTick
//                                   wraps of 2^24 core clocks)
//   m0shmem-ctl spi <cs> <bauddiv> <mode> <hexbytes> [clk mosi miso csn]
//                                   RMIO pads default to 0xFF (no routing);
//                                   full-duplex SPI1 transfer via the
//                                   spi_xfer firmware contract (offset 0x140..)
//   m0shmem-ctl mbox <block-base> [secs]
//                                   configure the M0 mailbox RX service
//                                   (physical mailbox block base, e.g.
//                                   0xff291000) and wait for messages,
//                                   printing cmd/data as they arrive
//   m0shmem-ctl mboxtx <cmd> <data> request an M0->A7 mailbox send via
//                                   the m0rt TX window (seq bump); the
//                                   message surfaces on /dev/m0mbox read
//   m0shmem-ctl uart4 <sclk-hz> <baud> [rmio-tx rmio-rx]
//                                   commit the UART4 echo service config
//                                   (magic bump at 0x100); pads 0xFF =
//                                   no crossbar routing (default)
//                                   arm the M0's GPIO doorbell (commit
//                                   DBL1 magic at 0x200); M0->A7
//                                   events pulse the pin afterwards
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

#include "shmem_layout.h"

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

	t0 = rd(mem, OFF_UPTIME_TICKS);
	sleep(secs > 0 ? secs : 2);
	t1 = rd(mem, OFF_UPTIME_TICKS);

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
		  const char *hex, int argc, char **argv)
{
	unsigned len = 0, i;
	uint32_t xfers0;
	volatile uint8_t *tx = (volatile uint8_t *)((char *)mem + OFF_SPI_TX);
	volatile uint8_t *rx = (volatile uint8_t *)((char *)mem + OFF_SPI_RX);
	/* RMIO pad numbers for SPI1 routing; 0xFF = leave the pad alone.
	 * NB: the firmware routes any value != 0xFF, so an uninitialised
	 * zero window would silently mux RMIO pad 0 — write 0xFF unless
	 * the caller asks for explicit routing. */
	uint32_t rmio[4] = { 0xFF, 0xFF, 0xFF, 0xFF };

	if (cs < 0 || cs > 1) {
		fprintf(stderr, "cs must be 0 or 1\n");
		return 1;
	}
	if (bauddiv < 2) {
		fprintf(stderr, "bauddiv must be >= 2 (M0 clamps, but be explicit)\n");
		return 1;
	}

	if (argc >= 10) {
		/* optional explicit RMIO routing: clk mosi miso csn */
		for (i = 0; i < 4; i++)
			rmio[i] = (uint32_t)strtoul(argv[6 + i], NULL, 0);
	} else if (argc > 6) {
		fprintf(stderr, "RMIO routing needs all four pads: clk mosi miso csn\n");
		return 1;
	}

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
	((volatile uint32_t *)((char *)mem + OFF_SPI_RMIO_CLK))[0] = rmio[0];
	((volatile uint32_t *)((char *)mem + OFF_SPI_RMIO_MOSI))[0] = rmio[1];
	((volatile uint32_t *)((char *)mem + OFF_SPI_RMIO_MISO))[0] = rmio[2];
	((volatile uint32_t *)((char *)mem + OFF_SPI_RMIO_CSN))[0] = rmio[3];

	xfers0 = rd(mem, OFF_SPI_XFER_COUNT);
	/* changing the magic is the commit signal */
	*(volatile uint32_t *)((char *)mem + OFF_SPI_MAGIC) =
		rd(mem, OFF_SPI_MAGIC) + 1;

	for (i = 0; i < 200000000u; i++) {
		if (rd(mem, OFF_SPI_XFER_COUNT) != xfers0)
			break;
		if (i == 199999999u) {
			fprintf(stderr, "timeout waiting for M0 transfer\n");
			return 1;
		}
	}

	printf("status=0x%08x xfer_count=%u rx=",
	       rd(mem, OFF_SPI_STATUS), rd(mem, OFF_SPI_XFER_COUNT));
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
		((volatile uint8_t *)((char *)mem + OFF_REQ_PAYLOAD))[i] =
			text[i] ? text[i] : (uint8_t)('A' + (i % 26));

	seq = rd(mem, OFF_PING_SEQ) + 1;
	*(volatile uint32_t *)((char *)mem + OFF_PING_SEQ) = seq;

	/* M0 bumps pong_count after copying the echo; sequence numbers
	 * make stale pongs from a previous run harmless.  Timeout via the
	 * M0's alive counter: if it stops ticking the firmware is gone. */
	uint32_t alive0 = rd(mem, OFF_ALIVE);
	while (rd(mem, OFF_LAST_SEQ) != seq) {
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
		echo[i] = ((volatile uint8_t *)((char *)mem + OFF_ECHO_PAYLOAD))[i];
	echo[PAYLOAD_LEN] = 0;

	if (memcmp(echo, (const void *)((char *)mem + OFF_REQ_PAYLOAD), PAYLOAD_LEN) != 0) {
		fprintf(stderr, "ECHO MISMATCH\n");
		return 1;
	}

	printf("pong: seq=%u alive=%u fw=%u echo[0..%d]=\"%.20s\"\n",
	       seq, rd(mem, OFF_ALIVE), rd(mem, OFF_FW_VERSION), PAYLOAD_LEN - 1, echo);
	return 0;
}

static int do_mbox(uint32_t *mem, uint32_t block_base, unsigned secs)
{
	volatile uint32_t *count = (volatile uint32_t *)
		((char *)mem + OFF_MBOX_RX_COUNT);
	uint32_t seen;

	if (rd(mem, OFF_MAGIC) != SHMEM_MAGIC) {
		fprintf(stderr, "bad magic 0x%08x — is the M0 running m0rt?\n",
			rd(mem, OFF_MAGIC));
		return 1;
	}

	/* config: block base first, magic last (fw commit pattern) */
	((volatile uint32_t *)((char *)mem + OFF_MBOX_BASE))[0] = block_base;
	((volatile uint32_t *)((char *)mem + OFF_MBOX_MAGIC))[0] = MBOX_MAGIC;
	seen = count[0];

	printf("mbox: block 0x%08x, waiting %us for M0-published messages...\n",
	       block_base, secs);
	for (unsigned waited = 0; secs == 0 || waited < secs; waited++) {
		uint32_t alive = rd(mem, OFF_ALIVE);

		if (count[0] != seen) {
			seen = count[0];
			printf("msg %u: cmd=0x%08x data=0x%08x\n", seen,
			       ((volatile uint32_t *)((char *)mem + OFF_MBOX_RX_CMD))[0],
			       ((volatile uint32_t *)((char *)mem + OFF_MBOX_RX_DATA))[0]);
			fflush(stdout);
		}
		sleep(1);
		if (rd(mem, OFF_ALIVE) == alive) {
			fprintf(stderr, "timeout: M0 not alive\n");
			return 1;
		}
	}
	return 0;
}

static int do_mboxtx(uint32_t *mem, uint32_t cmd, uint32_t data)
{
	uint32_t seq0, count0, i;

	if (rd(mem, OFF_MBOX_MAGIC) != MBOX_MAGIC) {
		fprintf(stderr, "mbox service not configured — run "
			"'m0shmem-ctl mbox <block-base>' first\n");
		return 1;
	}

	seq0 = rd(mem, OFF_MBOX_TX_SEQ);
	count0 = rd(mem, OFF_MBOX_TX_COUNT);
	((volatile uint32_t *)((char *)mem + OFF_MBOX_TX_CMD))[0] = cmd;
	((volatile uint32_t *)((char *)mem + OFF_MBOX_TX_DATA))[0] = data;
	/* seq bump last = commit signal; the M0 skips the send (busy) if
	 * B2A_STATUS RX_DONE is still set, i.e. the A7 has not yet acked
	 * the previous message — detect that via tx_count not moving */
	((volatile uint32_t *)((char *)mem + OFF_MBOX_TX_SEQ))[0] = seq0 + 1;

	for (i = 0; i < 50000000u; i++) {
		if (rd(mem, OFF_MBOX_TX_COUNT) != count0)
			break;
		if (i == 49999999u) {
			fprintf(stderr, "mboxtx: no send within timeout — "
				"busy (A7 has not acked the previous M0 "
				"message; re-run to retry) or the M0 mbox "
				"service is not running\n");
			return 1;
		}
	}

	printf("mboxtx: sent cmd=%u data=0x%08x seq=%u tx_count=%u\n",
	       cmd, data, seq0 + 1, rd(mem, OFF_MBOX_TX_COUNT));
	return 0;
}

static int do_uart4(uint32_t *mem, uint32_t sclk, uint32_t baud,
		    uint32_t rmio_tx, uint32_t rmio_rx)
{
	if (rd(mem, OFF_MAGIC) != SHMEM_MAGIC) {
		fprintf(stderr, "bad magic 0x%08x — is the M0 running m0rt?\n",
			rd(mem, OFF_MAGIC));
		return 1;
	}
	if (baud == 0 || baud > 4000000u) {
		fprintf(stderr, "implausible baud %u\n", baud);
		return 1;
	}

	/* config: sclk/baud/pads first, magic last (fw commit pattern —
	 * the M0 reinits the port, prints its banner, resets echo_count).
	 * RMIO pads: 0xFF = leave the crossbar alone; anything else is
	 * routed, and a fresh-window zero would mux pad 0 (same trap as
	 * the SPI fields). */
	((volatile uint32_t *)((char *)mem + OFF_UART_SCLK_HZ))[0] = sclk;
	((volatile uint32_t *)((char *)mem + OFF_UART_BAUD))[0] = baud;
	((volatile uint32_t *)((char *)mem + OFF_UART_RMIOTX))[0] = rmio_tx;
	((volatile uint32_t *)((char *)mem + OFF_UART_RMIORX))[0] = rmio_rx;
	((volatile uint32_t *)((char *)mem + OFF_UART_MAGIC))[0] =
		rd(mem, OFF_UART_MAGIC) + 1;

	printf("uart4: sclk=%u baud=%u rmio_tx=0x%02x rmio_rx=0x%02x "
	       "committed (echo_count %u)\n",
	       sclk, baud, rmio_tx & 0xFFu, rmio_rx & 0xFFu,
	       rd(mem, OFF_UART_ECHO_COUNT));
	return 0;
}

static int do_doorbell(uint32_t *mem, uint32_t gpio_base, uint32_t pin,
		       int active_high)
{
	if (rd(mem, OFF_MAGIC) != SHMEM_MAGIC) {
		fprintf(stderr, "bad magic 0x%08x — is the M0 running m0rt?\n",
			rd(mem, OFF_MAGIC));
		return 1;
	}

	/* config: gpio base/pin/level first, magic last (fw commit
	 * pattern — the M0 resets ring_count and programs the pad) */
	((volatile uint32_t *)((char *)mem + OFF_DB_GPIO_BASE))[0] = gpio_base;
	((volatile uint32_t *)((char *)mem + OFF_DB_PIN))[0] = pin;
	((volatile uint32_t *)((char *)mem + OFF_DB_ACTIVE_HIGH))[0] =
		active_high ? 1u : 0u;
	((volatile uint32_t *)((char *)mem + OFF_DB_MAGIC))[0] = DB_MAGIC;
	printf("doorbell: gpio 0x%08x pin %u active-%s configured "
	       "(ring_count %u)\n",
	       gpio_base, pin, active_high ? "high" : "low",
	       rd(mem, OFF_DB_RING_COUNT));
	return 0;
}

static void do_info(uint32_t *mem)
{
	uint32_t fw = rd(mem, OFF_FW_VERSION);

	printf("magic 0x%08x (%s), fw_version %u, alive %u, uptime_ticks %u\n",
	       rd(mem, OFF_MAGIC),
	       rd(mem, OFF_MAGIC) == SHMEM_MAGIC ? "ok" : "BAD",
	       fw, rd(mem, OFF_ALIVE), rd(mem, OFF_UPTIME_TICKS));
	printf("capabilities:");
	if (fw >= 1)
		printf(" ping");
	if (fw >= 2)
		printf(" uptime");
	if (fw >= 3)
		printf(" uart4 spi1 doorbell");
	if (fw >= 4)
		printf(" mbox-rx");
	if (fw >= 5)
		printf(" mbox-tx");
	if (fw >= 6)
		printf(" mbox-irq");
	if (fw == 0)
		printf(" none — is the M0 running m0rt/shmem_ping?");
	printf("\n");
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
		fprintf(stderr, "usage: %s info | dump [count] | poke <off> <val> | wait <off> <val> [mask] | ping [text] | tickrate [secs] | spi <cs> <bauddiv> <mode> <hex> [clk mosi miso csn] | mbox <block-base> [secs] | mboxtx <cmd> <data> | doorbell <gpio-base> <pin> [active-high] | uart4 <sclk> <baud> [rmio-tx rmio-rx]\n", argv[0]);
		return 1;
	}

	if (!strcmp(argv[1], "dump")) {
		int count = argc > 2 ? atoi(argv[2]) : 16;
		for (int i = 0; i < count; i++)
			printf("0x%03zx: 0x%08x\n", (size_t)i * 4, mem[i]);
	} else if (!strcmp(argv[1], "info")) {
		do_info(mem);
	} else if (!strcmp(argv[1], "ping")) {
		return do_ping(mem, argc > 2 ? argv[2] : "");
	} else if (!strcmp(argv[1], "tickrate")) {
		return do_tickrate(mem, argc > 2 ? (unsigned)atoi(argv[2]) : 0);
	} else if (!strcmp(argv[1], "spi") && argc >= 6) {
		return do_spi(mem, atoi(argv[2]), (uint32_t)strtoul(argv[3], NULL, 0),
			      (uint32_t)strtoul(argv[4], NULL, 0), argv[5],
			      argc, argv);
	} else if (!strcmp(argv[1], "mbox") && argc >= 3) {
		return do_mbox(mem, (uint32_t)strtoul(argv[2], NULL, 0),
			       argc > 3 ? (unsigned)atoi(argv[3]) : 0);
	} else if (!strcmp(argv[1], "mboxtx") && argc >= 4) {
		/* request an M0->A7 mailbox send via the m0rt TX window */
		return do_mboxtx(mem, (uint32_t)strtoul(argv[2], NULL, 0),
				 (uint32_t)strtoul(argv[3], NULL, 0));
	} else if (!strcmp(argv[1], "doorbell") && argc >= 4) {
		/* arm the M0's GPIO doorbell: <gpio-bank-base> <pin>
		 * [active-high, default 1]; M0->A7 events pulse it */
		return do_doorbell(mem, (uint32_t)strtoul(argv[2], NULL, 0),
				   (uint32_t)strtoul(argv[3], NULL, 0),
				   argc > 4 ? atoi(argv[4]) : 1);
	} else if (!strcmp(argv[1], "uart4") && argc >= 4) {
		/* commit the UART4 echo service config: <sclk-hz> <baud>
		 * [rmio-tx rmio-rx, default 0xFF = no crossbar routing] */
		uint32_t rtx = argc > 4 ? (uint32_t)strtoul(argv[4], NULL, 0) : 0xFFu;
		uint32_t rrx = argc > 5 ? (uint32_t)strtoul(argv[5], NULL, 0) : 0xFFu;
		return do_uart4(mem, (uint32_t)strtoul(argv[2], NULL, 0),
				(uint32_t)strtoul(argv[3], NULL, 0), rtx, rrx);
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
