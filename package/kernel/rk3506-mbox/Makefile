#
# Copyright (C) 2026 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#

include $(TOPDIR)/rules.mk
include $(INCLUDE_DIR)/kernel.mk

PKG_NAME:=rk3506-mbox
PKG_RELEASE:=1
PKG_LICENSE:=GPL-2.0

include $(INCLUDE_DIR)/package.mk

# Minimal Mailbox-V2 driver for the RK3506's 0x20-byte mailbox blocks
# (register semantics from the Rockchip vendor mailbox driver, GPL-2.0).
# Single channel per block; 64-bit CMD write triggers the send, the block
# IRQ carries TX_DONE / RX_DONE.  Requires CONFIG_MAILBOX=y.

define KernelPackage/rk3506-mbox
  SUBMENU:=Other modules
  TITLE:=Rockchip RK3506 Mailbox V2 driver
  DEPENDS:=@TARGET_rockchip_rk3506
  FILES:=$(PKG_BUILD_DIR)/rk3506_mbox.ko
  KCONFIG:=
endef

define KernelPackage/rk3506-mbox/description
  Single-channel mailbox driver for the RK3506 mailbox blocks
  (ff290000..ff293000).  Clients pass struct rk3506_mbox_msg
  { cmd, data } to mbox_send_message(); RX messages arrive via
  rx_callback with the same struct.  For A7<->M0 notification.
endef

define Build/Compile
	$(KERNEL_MAKE) M="$(PKG_BUILD_DIR)" modules
endef

$(eval $(call KernelPackage,rk3506-mbox))
