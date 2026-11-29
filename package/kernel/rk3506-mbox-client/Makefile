#
# Copyright (C) 2026 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#

include $(TOPDIR)/rules.mk
include $(INCLUDE_DIR)/kernel.mk

PKG_NAME:=rk3506-mbox-client
PKG_RELEASE:=1
PKG_LICENSE:=GPL-2.0

include $(INCLUDE_DIR)/package.mk

# Userspace bridge for the RK3506 M0 mailbox: a misc-device mailbox
# client exposing /dev/m0mbox.  write() = 8 bytes {u32 cmd, u32 data}
# sends one message to the M0 (rk3506-mbox controller); read() blocks
# for the next M0-published message; poll() reports readability.
# Depends on the rk3506-mbox controller and CONFIG_MAILBOX=y.

define KernelPackage/rk3506-mbox-client
  SUBMENU:=Other modules
  TITLE:=RK3506 M0 mailbox userspace bridge
  DEPENDS:=@TARGET_rockchip_rk3506 +kmod-rk3506-mbox
  FILES:=$(PKG_BUILD_DIR)/rk3506_mbox_client.ko
  KCONFIG:=
endef

define KernelPackage/rk3506-mbox-client/description
  Mailbox client creating /dev/m0mbox: write 8 bytes {cmd, data} to
  send a message to the Cortex-M0 (m0rt fw_version >= 4 services it
  and pulses the doorbell); read blocks for M0-published messages.
endef

define Build/Compile
	$(KERNEL_MAKE) M="$(PKG_BUILD_DIR)" modules
endef

$(eval $(call KernelPackage,rk3506-mbox-client))
