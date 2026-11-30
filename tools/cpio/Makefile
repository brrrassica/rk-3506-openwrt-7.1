# SPDX-License-Identifier: GPL-2.0-only
include $(TOPDIR)/rules.mk

PKG_NAME:=cpio
PKG_CPE_ID:=cpe:/a:gnu:cpio
PKG_VERSION:=2.15

PKG_SOURCE:=$(PKG_NAME)-$(PKG_VERSION).tar.bz2
PKG_SOURCE_URL:=@GNU/cpio
PKG_HASH:=937610b97c329a1ec9268553fb780037bcfff0dcffe9725ebc4fd9c1aa9075db

include $(INCLUDE_DIR)/host-build.mk

# Host GCC >= 15 defaults to C23, where "()" is a no-argument prototype;
# cpio 2.15's "extern int (*xstat) ()" (unspecified args) then breaks.
# Force the older C standard for the host build.
HOST_CONFIGURE_VARS += CFLAGS="$(HOST_CFLAGS) -std=gnu99"

define Host/Uninstall
	-$(call Host/Compile/Default,uninstall)
endef

$(eval $(call HostBuild))
