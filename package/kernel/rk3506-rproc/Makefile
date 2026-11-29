#
# Copyright (C) 2026 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#

include $(TOPDIR)/rules.mk
include $(INCLUDE_DIR)/kernel.mk

PKG_NAME:=rk3506-rproc
PKG_RELEASE:=1
PKG_LICENSE:=GPL-2.0
PKG_MAINTAINER:=OpenWrt

include $(INCLUDE_DIR)/package.mk

# Out-of-tree remoteproc driver for the RK3506 Cortex-M0 MCU core.
# Based on https://github.com/nvitya/rk3506-mcu (rk3506_rproc), GPL-2.0.
# Requires CONFIG_REMOTEPROC=y in the kernel config.  Not autoloaded:
# start/stop the MCU from userspace via /sys/class/remoteproc/remoteproc0.

define KernelPackage/rk3506-rproc
  SUBMENU:=Other modules
  TITLE:=Rockchip RK3506 Cortex-M0 remoteproc driver
  DEPENDS:=@TARGET_rockchip_rk3506
  FILES:=$(PKG_BUILD_DIR)/rk3506_rproc.ko
  KCONFIG:=
endef

define KernelPackage/rk3506-rproc/description
  Loads Cortex-M0 firmware into the RK3506 MCU SRAM (TCM at 0xfff84000)
  via Rockchip SIP calls and starts/stops the M0 core.  The MCU firmware
  (ELF) is taken from /lib/firmware/ (default: rk3506-m0.elf, see the
  firmware-name DT property).  Companion firmware package:
  rk3506-m0-firmware.
endef

define Build/Compile
	$(KERNEL_MAKE) M="$(PKG_BUILD_DIR)" modules
endef

$(eval $(call KernelPackage,rk3506-rproc))
