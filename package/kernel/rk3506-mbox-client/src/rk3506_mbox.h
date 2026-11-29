/* SPDX-License-Identifier: GPL-2.0 */
/* Shared message contract between the rk3506-mbox controller driver
 * and its clients (e.g. rk3506-mbox-client).  Passed as the void*
 * data of mbox_send_message() / rx_callback. */
#ifndef _RK3506_MBOX_H
#define _RK3506_MBOX_H

struct rk3506_mbox_msg {
	u32 cmd;
	u32 data;
};

#endif /* _RK3506_MBOX_H */
