include $(TOPDIR)/rules.mk

PKG_NAME:=opiz3-luks-init
PKG_RELEASE:=1

PKG_MAINTAINER:=OPiZ3-uSD-LUKS
PKG_LICENSE:=GPL-2.0

include $(INCLUDE_DIR)/package.mk

define Package/opiz3-luks-init
  SECTION:=base
  CATEGORY:=Boot Loaders
  TITLE:=LUKS root unlock hook for the initramfs
  DEPENDS:=@TARGET_sunxi_cortexa53 +cryptsetup +kmod-dm \
	+kmod-crypto-xts +kmod-crypto-sha256 +kmod-crypto-hmac
  # the FIT initramfs is the boot rootfs; this hook opens the LUKS2
  # partition and hands over to OpenWrt's mount_root/switch_root
  HIDDEN:=1
endef

define Package/opiz3-luks-init/description
Preinit hook for the OPiZ3-uSD-LUKS layout: when the kernel cmdline
says root=/dev/mapper/root (the raw-FIT boot chain from u-boot), the
hook prompts for the LUKS2 passphrase on the console and opens
/dev/mmcblk0p2 as /dev/mapper/root before OpenWrt's mount_root runs.
endef

define Build/Prepare
endef

define Build/Compile
endef

define Package/opiz3-luks-init/install
	$(INSTALL_DIR) $(1)/lib/preinit
	$(INSTALL_BIN) ./files/lib/preinit/05_opiz3_luks $(1)/lib/preinit/
endef

$(eval $(call BuildPackage,opiz3-luks-init))
