// SPDX-License-Identifier: GPL-2.0
// rk3506_mbox_client.c - userspace bridge for the RK3506 M0 mailbox
//
// Copyright (c) 2026 OpenWrt
//
// A minimal mailbox client exposing /dev/m0mbox:
//
//   write(fd, buf, 8): buf = { u32 cmd, u32 data } (little endian) ->
//     sends one mailbox message (data<<32|cmd) to the M0 via the
//     rk3506-mbox controller.  Blocking: waits for TX_DONE.
//   read(fd, buf, 8):  blocks until the M0 publishes a message
//     (rx_callback), then copies { u32 cmd, u32 data } out.
//
// The M0 side (m0rt fw_version >= 4) publishes RX messages to the
// shmem window too, but this device is the clean path: no window
// offsets, no doorbell needed for the notification.
//
// DT node (single instance):
//
//	m0mbox: m0-mbox-client {
//		compatible = "rockchip,rk3506-m0-mbox-client";
//		mboxes = <&mailbox1 0>;
//	};

#include <linux/completion.h>
#include <linux/errno.h>
#include <linux/fs.h>
#include <linux/mailbox_client.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/poll.h>
#include <linux/uaccess.h>
#include <linux/wait.h>

/* keep in sync with package/kernel/rk3506-mbox/src/rk3506_mbox.h */
#include "rk3506_mbox.h"

struct m0mbox {
	struct mbox_client cl;
	struct mbox_chan *chan;
	struct miscdevice misc;

	struct mutex lock;		/* one TX at a time */
	struct completion tx_done;
	spinlock_t rx_lock;		/* rx_* vs the RX callback */
	u32 rx_cmd, rx_data;		/* last RX message */
	bool rx_pending;
	wait_queue_head_t rx_wait;
};

/* userspace message: cmd + data, 2 x u32 LE */
struct m0mbox_msg32 {
	u32 cmd;
	u32 data;
};

static void m0mbox_tx_done(struct mbox_client *cl, void *msg, int r)
{
	struct m0mbox *mb = container_of(cl, struct m0mbox, cl);

	complete(&mb->tx_done);
}

static void m0mbox_rx_callback(struct mbox_client *cl, void *msg)
{
	struct m0mbox *mb = container_of(cl, struct m0mbox, cl);
	struct rk3506_mbox_msg *m = msg;
	unsigned long flags;

	spin_lock_irqsave(&mb->rx_lock, flags);
	mb->rx_cmd = m->cmd;
	mb->rx_data = m->data;
	mb->rx_pending = true;
	spin_unlock_irqrestore(&mb->rx_lock, flags);
	wake_up_interruptible(&mb->rx_wait);
}

static ssize_t m0mbox_write(struct file *file, const char __user *ubuf,
			    size_t len, loff_t *ppos)
{
	struct m0mbox *mb = file->private_data;
	struct m0mbox_msg32 u;
	struct rk3506_mbox_msg msg;
	int ret;

	if (len != sizeof(u))
		return -EINVAL;
	if (copy_from_user(&u, ubuf, sizeof(u)))
		return -EFAULT;

	msg.cmd = u.cmd;
	msg.data = u.data;

	mutex_lock(&mb->lock);
	reinit_completion(&mb->tx_done);
	ret = mbox_send_message(mb->chan, &msg);
	if (ret < 0) {
		/* -EBUSY = controller reported TX_DONE pending, etc. */
		mutex_unlock(&mb->lock);
		return ret;
	}
	ret = wait_for_completion_interruptible(&mb->tx_done);
	mutex_unlock(&mb->lock);

	return ret ? ret : len;
}

static ssize_t m0mbox_read(struct file *file, char __user *ubuf,
			   size_t len, loff_t *ppos)
{
	struct m0mbox *mb = file->private_data;
	struct m0mbox_msg32 u;
	unsigned long flags;
	int ret;

	if (len != sizeof(u))
		return -EINVAL;

	ret = wait_event_interruptible(mb->rx_wait, mb->rx_pending);
	if (ret)
		return ret;

	/* snapshot + consume atomically: a message arriving here must
	 * stay pending for the next reader, not be dropped
	 */
	spin_lock_irqsave(&mb->rx_lock, flags);
	u.cmd = mb->rx_cmd;
	u.data = mb->rx_data;
	mb->rx_pending = false;
	spin_unlock_irqrestore(&mb->rx_lock, flags);

	if (copy_to_user(ubuf, &u, sizeof(u)))
		return -EFAULT;

	*ppos = 0;
	return len;
}

static __poll_t m0mbox_poll(struct file *file, poll_table *wait)
{
	struct m0mbox *mb = file->private_data;

	poll_wait(file, &mb->rx_wait, wait);
	return mb->rx_pending ? (EPOLLIN | EPOLLRDNORM) : 0;
}

static int m0mbox_open(struct inode *inode, struct file *file)
{
	struct m0mbox *mb = container_of(file->private_data, struct m0mbox, misc);

	file->private_data = mb;
	return 0;
}

static const struct file_operations m0mbox_fops = {
	.owner		= THIS_MODULE,
	.open		= m0mbox_open,
	.read		= m0mbox_read,
	.write		= m0mbox_write,
	.poll		= m0mbox_poll,
	/* .llseek removed — no_llseek is implicit for fops without lseek */
};

static int m0mbox_probe(struct platform_device *pdev)
{
	struct m0mbox *mb;
	int ret;

	mb = devm_kzalloc(&pdev->dev, sizeof(*mb), GFP_KERNEL);
	if (!mb)
		return -ENOMEM;

	mb->cl.dev = &pdev->dev;
	mb->cl.tx_done = m0mbox_tx_done;
	mb->cl.rx_callback = m0mbox_rx_callback;
	mb->cl.tx_block = false;
	mb->cl.knows_txdone = false;

	mb->chan = mbox_request_channel(&mb->cl, 0);
	if (IS_ERR(mb->chan))
		return dev_err_probe(&pdev->dev, PTR_ERR(mb->chan),
				     "mbox_request_channel failed\n");

	mutex_init(&mb->lock);
	spin_lock_init(&mb->rx_lock);
	init_completion(&mb->tx_done);
	init_waitqueue_head(&mb->rx_wait);
	mb->misc.minor = MISC_DYNAMIC_MINOR;
	mb->misc.name = "m0mbox";
	mb->misc.fops = &m0mbox_fops;

	ret = misc_register(&mb->misc);
	if (ret) {
		mbox_free_channel(mb->chan);
		return ret;
	}

	platform_set_drvdata(pdev, mb);
	dev_info(&pdev->dev, "M0 mailbox userspace bridge -> /dev/m0mbox\n");
	return 0;
}

static void m0mbox_remove(struct platform_device *pdev)
{
	struct m0mbox *mb = platform_get_drvdata(pdev);

	misc_deregister(&mb->misc);
	mbox_free_channel(mb->chan);
}

static const struct of_device_id m0mbox_match[] = {
	{ .compatible = "rockchip,rk3506-m0-mbox-client" },
	{ },
};
MODULE_DEVICE_TABLE(of, m0mbox_match);

static struct platform_driver m0mbox_driver = {
	.probe		= m0mbox_probe,
	.remove		= m0mbox_remove,
	.driver		= {
		.name	= "rk3506-m0-mbox-client",
		.of_match_table = m0mbox_match,
	},
};
module_platform_driver(m0mbox_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("RK3506 Cortex-M0 mailbox userspace bridge (/dev/m0mbox)");
