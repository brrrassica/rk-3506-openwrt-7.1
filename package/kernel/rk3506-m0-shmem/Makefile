#
# Copyright (C) 2026 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#

include $(TOPDIR)/rules.mk
include $(INCLUDE_DIR)/kernel.mk

PKG_NAME:=rk3506-m0-shmem
PKG_RELEASE:=1
PKG_LICENSE:=GPL-2.0

include $(INCLUDE_DIR)/package.mk

# Userspace window onto the A7<->M0 DDR shared-memory region
# (reserved-memory carve-out referenced by the memory-region DT property).

define KernelPackage/rk3506-m0-shmem
  SUBMENU:=Other modules
  TITLE:=RK3506 Cortex-M0 shared memory userspace window
  DEPENDS:=@TARGET_rockchip_rk3506
  FILES:=$(PKG_BUILD_DIR)/rk3506_m0_shmem.ko
  KCONFIG:=
endef

define KernelPackage/rk3506-m0-shmem/description
  Exposes the no-map reserved-memory region shared with the Cortex-M0
  firmware as /dev/m0shmem (mmap).  Read the mapped window and its
  physical base from the driver's "size" sysfs attribute.  The M0
  firmware accesses the same region by physical address.
endef

define Build/Compile
	$(KERNEL_MAKE) M="$(PKG_BUILD_DIR)" modules
endef

$(eval $(call KernelPackage,rk3506-m0-shmem))
