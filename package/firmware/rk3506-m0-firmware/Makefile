#
# Copyright (C) 2026 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#

include $(TOPDIR)/rules.mk

PKG_NAME:=rk3506-m0-firmware
PKG_RELEASE:=1
PKG_LICENSE:=BSD-2-Clause

include $(INCLUDE_DIR)/package.mk

# Prebuilt Cortex-M0 smoke-test firmware from https://github.com/nvitya/rk3506-mcu
# (mcu_firmware/luckfox_lyra_plus): uart.elf echoes on the MCU UART,
# blinkled.elf blinks a GPIO.  Loaded by the rk3506-rproc remoteproc driver.

define Package/rk3506-m0-firmware
  SECTION:=firmware
  CATEGORY:=Firmware
  TITLE:=RK3506 Cortex-M0 smoke-test firmware
  DEPENDS:=@TARGET_rockchip_rk3506
endef

define Package/rk3506-m0-firmware/description
  Prebuilt bare-metal Cortex-M0 ELF images for the RK3506 MCU SRAM
  (TCM @ 0xfff84000).  Installed to /lib/firmware.  uart.elf is copied
  as rk3506-m0.elf, the default firmware name in the mcu@fff84000 DT node.
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./firmware/* $(PKG_BUILD_DIR)/
endef

define Build/Compile
endef

define Package/rk3506-m0-firmware/install
	$(INSTALL_DIR) $(1)/lib/firmware
	$(INSTALL_DATA) $(PKG_BUILD_DIR)/uart.elf $(1)/lib/firmware/rk3506-m0.elf
	$(INSTALL_DATA) $(PKG_BUILD_DIR)/blinkled.elf $(1)/lib/firmware/
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) ./files/etc/init.d/rk3506-m0 $(1)/etc/init.d/
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_CONF) ./files/etc/config/rk3506-m0 $(1)/etc/config/
endef

$(eval $(call Package,rk3506-m0-firmware))
