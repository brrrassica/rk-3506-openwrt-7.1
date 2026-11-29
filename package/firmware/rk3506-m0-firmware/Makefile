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

# Default firmware rk3506-m0.elf is m0rt (from the brrrassica/rk3506-mcu
# fork), built here with the target toolchain: pure Thumb-1, -nostdlib,
# no libgcc (the ARMv7 libgcc is not safe on the Cortex-M0).
# m0rt/shmem_layout.h must stay byte-identical with
# package/utils/m0shmem-ctl/src/shmem_layout.h and the firmware repo.
# The nvitya prebuilts are kept as fallback debug images.

define Package/rk3506-m0-firmware
  SECTION:=firmware
  CATEGORY:=Firmware
  TITLE:=RK3506 Cortex-M0 firmware (m0rt runtime)
  DEPENDS:=@TARGET_rockchip_rk3506
endef

define Package/rk3506-m0-firmware/description
  Bare-metal Cortex-M0 firmware for the RK3506 MCU (TCM @ 0xfff84000).
  rk3506-m0.elf is m0rt: ping/pong + SysTick clock measurement + UART4
  echo + SPI1 master, driven from /dev/m0shmem (m0shmem-ctl).  Also
  ships nvitya smoke-test prebuilts (uart-nvitya.elf, blinkled.elf),
  the procd init script and the uci toggle.
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)/m0rt
	$(CP) ./firmware/* $(PKG_BUILD_DIR)/
	$(CP) ./m0rt/m0rt.c ./m0rt/linker.ld $(PKG_BUILD_DIR)/m0rt/
	# one level up, so the firmware's "#include ../shmem_layout.h"
	# resolves exactly like it does in the rk3506-mcu repo
	$(CP) ./m0rt/shmem_layout.h $(PKG_BUILD_DIR)/
endef

define Build/Compile
	$(TARGET_CC) -mcpu=cortex-m0 -mthumb -Os -Wall -Werror \
		-ffreestanding -fdata-sections -ffunction-sections -fno-builtin \
		$(PKG_BUILD_DIR)/m0rt/m0rt.c -o $(PKG_BUILD_DIR)/m0rt.elf \
		-T $(PKG_BUILD_DIR)/m0rt/linker.ld -nostdlib -Wl,--gc-sections
endef

define Package/rk3506-m0-firmware/install
	$(INSTALL_DIR) $(1)/lib/firmware
	$(INSTALL_DATA) $(PKG_BUILD_DIR)/m0rt.elf $(1)/lib/firmware/rk3506-m0.elf
	$(INSTALL_DATA) $(PKG_BUILD_DIR)/uart.elf $(1)/lib/firmware/uart-nvitya.elf
	$(INSTALL_DATA) $(PKG_BUILD_DIR)/blinkled.elf $(1)/lib/firmware/
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) ./files/etc/init.d/rk3506-m0 $(1)/etc/init.d/
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_CONF) ./files/etc/config/rk3506-m0 $(1)/etc/config/
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_BIN) ./files/usr/bin/m0-e2e-test $(1)/usr/bin/
endef

$(eval $(call Package,rk3506-m0-firmware))
