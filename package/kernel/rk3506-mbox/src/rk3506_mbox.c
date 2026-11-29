// SPDX-License-Identifier: GPL-2.0
// rk3506_mbox.c - minimal Mailbox V2 driver for the RK3506
//
// Copyright (c) 2026 OpenWrt
// Based on the register semantics of the Rockchip vendor mailbox driver
// (rockchip-linux, GPL-2.0); rewritten minimal for the RK3506.
//
// The RK3506 has four 0x20-byte mailbox blocks (ff290000..ff293000),
// each a single channel with two halves:
//
//   A2B (A7 -> M0): INTEN 0x00, STATUS 0x04, CMD 0x08, DAT 0x0C
//   B2A (M0 -> A7): INTEN 0x10, STATUS 0x14, CMD 0x18, DAT 0x1C
//
// V2 send protocol: a single 64-bit write of (data << 32 | cmd) to
// A2B_CMD triggers the transfer (trigger-method = cmd-trigger disabled,
// the vendor default).  The one block IRQ reports both TX_DONE (the M0
// took our message, read off B2A_STATUS) and RX_DONE (the M0 left a
// message in B2A_CMD/DAT).  TX_DONE/RX_DONE are cleared by writing the
// status bits back to B2A_STATUS.
//
// The M0-side interrupt unmasking is done by the rk3506-rproc driver
// (PMU_INT_MASK_CON) and the M0 firmware itself (NVIC).
//
// Device tree (single channel, #mbox-cells = <1>, cell = unused):
//
//	mailbox1: mailbox@ff291000 {
//		compatible = "rockchip,rk3506-mailbox";
//		reg = <0xff291000 0x20>;
//		interrupts = <GIC_SPI 139 IRQ_TYPE_LEVEL_HIGH>;
//		clocks = <&cru PCLK_MAILBOX>;
//		clock-names = "pclk_mailbox";
//		#mbox-cells = <1>;
//	};
//
// Clients: struct rockchip_mbox_msg { u32 cmd; u32 data; } passed to
// mbox_send_message(); received via .rx_callback with the same struct.

#include <linux/bitops.h>
#include <linux/clk.h>
#include <linux/interrupt.h>
#include <linux/io-64-nonatomic-lo-hi.h>
#include <linux/mailbox_controller.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/slab.h>

#include "rk3506_mbox.h"

#define A2B_INTEN	0x00
#define A2B_STATUS	0x04
#define A2B_CMD		0x08
#define A2B_DAT		0x0C
#define B2A_INTEN	0x10
#define B2A_STATUS	0x14
#define B2A_CMD		0x18
#define B2A_DAT		0x1C

#define WR_SHIFT	16			/* GRF-style write-enable half */
#define ST_TX_DONE	BIT(0)
#define ST_RX_DONE	BIT(1)
#define ST_MASK		GENMASK(1, 0)
#define TRIGGER_SHIFT	8

#include "rk3506_mbox.h"

struct rk3506_mbox {
	struct mbox_controller mbox;
	void __iomem *base;
	struct clk *pclk;
	struct rk3506_mbox_msg msg;	/* last RX message */
};

static int rk3506_mbox_send_data(struct mbox_chan *chan, void *data)
{
	struct rk3506_mbox *mb = dev_get_drvdata(chan->mbox->dev);
	struct rk3506_mbox_msg *msg = data;
	u32 status;

	if (!msg)
		return -EINVAL;

	status = readl_relaxed(mb->base + A2B_STATUS);
	if (status & ST_TX_DONE) {
		dev_err(&chan->mbox->dev, "mailbox busy (TX_DONE pending)\n");
		return -EBUSY;
	}

	/* 64-bit write to CMD is the send trigger (data in the high half) */
	lo_hi_writeq_relaxed((u64)msg->data << 32 | msg->cmd,
			     mb->base + A2B_CMD);
	return 0;
}

static int rk3506_mbox_startup(struct mbox_chan *chan)
{
	struct rk3506_mbox *mb = dev_get_drvdata(chan->mbox->dev);

	/* TX trigger method: cmd+data combined write (bit TRIGGER_SHIFT) */
	writel_relaxed(BIT(WR_SHIFT + TRIGGER_SHIFT) | BIT(TRIGGER_SHIFT),
		       mb->base + A2B_INTEN);

	/* enable TX_DONE (our sends complete) and RX_DONE (M0 messages) */
	writel_relaxed(BIT(WR_SHIFT) | ST_TX_DONE, mb->base + B2A_INTEN);
	writel_relaxed(BIT(WR_SHIFT + 1) | ST_RX_DONE, mb->base + B2A_INTEN);

	/* clear any stale status */
	writel_relaxed(ST_MASK, mb->base + B2A_STATUS);
	return 0;
}

static void rk3506_mbox_shutdown(struct mbox_chan *chan)
{
	struct rk3506_mbox *mb = dev_get_drvdata(chan->mbox->dev);

	writel_relaxed(BIT(WR_SHIFT), mb->base + B2A_INTEN);
	writel_relaxed(0, mb->base + A2B_INTEN);
}

static irqreturn_t rk3506_mbox_irq(int irq, void *dev_id)
{
	struct rk3506_mbox *mb = dev_id;
	u32 status = readl_relaxed(mb->base + B2A_STATUS);

	if (!(status & ST_MASK))
		return IRQ_NONE;

	if (status & ST_TX_DONE) {
		/* the M0 consumed our message: TX complete */
		writel_relaxed(ST_TX_DONE, mb->base + B2A_STATUS);
		mbox_chan_txdone(&mb->mbox.chans[0], 0);
	}

	if (status & ST_RX_DONE) {
		u64 v = lo_hi_readq_relaxed(mb->base + B2A_CMD);

		mb->msg.cmd = (u32)v;
		mb->msg.data = (u32)(v >> 32);
		writel_relaxed(ST_RX_DONE, mb->base + B2A_STATUS);

		mbox_chan_received_data(&mb->mbox.chans[0], &mb->msg);
	}

	return IRQ_HANDLED;
}

static const struct mbox_chan_ops rk3506_mbox_chan_ops = {
	.send_data	= rk3506_mbox_send_data,
	.startup	= rk3506_mbox_startup,
	.shutdown	= rk3506_mbox_shutdown,
};

static int rk3506_mbox_probe(struct platform_device *pdev)
{
	struct rk3506_mbox *mb;
	int ret, irq;

	mb = devm_kzalloc(&pdev->dev, sizeof(*mb), GFP_KERNEL);
	if (!mb)
		return -ENOMEM;

	/* the DT node lists pclk_mailbox; keep it ungated while bound */
	mb->pclk = devm_clk_get_enabled(&pdev->dev, "pclk_mailbox");
	if (IS_ERR(mb->pclk))
		return dev_err_probe(&pdev->dev, PTR_ERR(mb->pclk),
				     "failed to enable pclk_mailbox\n");

	mb->base = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(mb->base))
		return PTR_ERR(mb->base);

	irq = platform_get_irq(pdev, 0);
	if (irq < 0)
		return irq;

	mb->mbox.dev = &pdev->dev;
	mb->mbox.ops = &rk3506_mbox_chan_ops;
	mb->mbox.num_chans = 1;
	mb->mbox.txdone_irq = true;
	mb->mbox.chans = devm_kcalloc(&pdev->dev, 1, sizeof(*mb->mbox.chans),
				      GFP_KERNEL);
	if (!mb->mbox.chans)
		return -ENOMEM;

	ret = devm_request_irq(&pdev->dev, irq, rk3506_mbox_irq, 0,
			       dev_name(&pdev->dev), mb);
	if (ret)
		return ret;

	platform_set_drvdata(pdev, mb);

	ret = devm_mbox_controller_register(&pdev->dev, &mb->mbox);
	if (ret)
		return dev_err_probe(&pdev->dev, ret,
				     "failed to register mailbox\n");

	dev_info(&pdev->dev, "RK3506 mailbox V2 ready (irq %d)\n", irq);
	return 0;
}

static const struct of_device_id rk3506_mbox_of_match[] = {
	{ .compatible = "rockchip,rk3506-mailbox" },
	{ },
};
MODULE_DEVICE_TABLE(of, rk3506_mbox_of_match);

static struct platform_driver rk3506_mbox_driver = {
	.probe		= rk3506_mbox_probe,
	.driver		= {
		.name	= "rk3506-mbox",
		.of_match_table = rk3506_mbox_of_match,
	},
};
module_platform_driver(rk3506_mbox_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Rockchip RK3506 Mailbox V2 (single channel)");
