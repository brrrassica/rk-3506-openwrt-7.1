#
# Copyright (C) 2026 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#

include $(TOPDIR)/rules.mk

PKG_NAME:=m0shmem-ctl
PKG_RELEASE:=1
PKG_LICENSE:=GPL-2.0

include $(INCLUDE_DIR)/package.mk

define Package/m0shmem-ctl
  SECTION:=utils
  CATEGORY:=Utilities
  TITLE:=RK3506 M0 shared memory inspection tool
  DEPENDS:=@TARGET_rockchip_rk3506 +kmod-rk3506-m0-shmem
endef

define Package/m0shmem-ctl/description
  dump / poke / wait on the /dev/m0shmem window shared with the
  Cortex-M0 firmware.
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/m0shmem-ctl.c $(PKG_BUILD_DIR)/
endef

define Build/Compile
	$(TARGET_CC) $(TARGET_CFLAGS) -o $(PKG_BUILD_DIR)/m0shmem-ctl \
		$(PKG_BUILD_DIR)/m0shmem-ctl.c
endef

define Package/m0shmem-ctl/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/m0shmem-ctl $(1)/usr/bin/
endef

$(eval $(call BuildPackage,m0shmem-ctl))
