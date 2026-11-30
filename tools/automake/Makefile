#
# Copyright (C) 2006-2015 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#
include $(TOPDIR)/rules.mk

PKG_NAME:=automake
PKG_CPE_ID:=cpe:/a:gnu:automake
PKG_VERSION:=1.17
PKG_API_VERSION:=$(word 2,$(subst ., ,$(PKG_VERSION)))

PKG_SOURCE:=$(PKG_NAME)-$(PKG_VERSION).tar.xz
PKG_SOURCE_URL:=@GNU/automake
# 1.16.5 -> 1.17: fixes the "bootstrap regenerates itself" race that
# intermittently breaks the host build on fast hosts ('exec:
# automake-1.16: not found' from pre-inst-env), and builds under
# host GCC >= 15 defaults
PKG_HASH:=8920c1fc411e13b90bf704ef9db6f29d540e76d232cb3b2c9f4dc4cc599bd990

include $(INCLUDE_DIR)/host-build.mk

HOST_CONFIGURE_ARGS += \
	--disable-silent-rules

HOST_CONFIGURE_VARS += \
	PERL="perl" \
	am_cv_prog_PERL_ithreads=no

define Host/Configure
	(cd $(HOST_BUILD_DIR); $(AM_TOOL_PATHS) STAGING_DIR_HOST="" ./bootstrap)
	# automake 1.16.5's bootstrap can leave generated files (aclocal.m4, Makefile.in,
	# ...) whose regeneration calls the not-yet-built aclocal-1.16 / automake-1.16
	# binaries. On fast hosts a sub-second mtime race makes `make` try to
	# regenerate them and abort. Touch the generated autotools files after
	# bootstrap so they are newer than their prerequisites (touch stamps files in
	# argument order, so aclocal.m4 goes LAST to be strictly newest). Note: on
	# hosts with aggressive clock skew (e.g. WSL2) the race can still surface via
	# a different generated file — a `make -j1` retry or touching the whole build
	# dir (NOT future-dated, that breaks configure's sanity check) resolves it.
	(cd $(HOST_BUILD_DIR); touch m4/amversion.m4 configure Makefile.in && touch aclocal.m4)
	# The sub-second race above can still surface via a different
	# generated file (observed with 1.17: Makefile.in regen firing
	# before bin/automake-1.17 exists).  Level the whole build dir --
	# not future-dated, that breaks configure's sanity check.
	-find $(HOST_BUILD_DIR) -exec touch {} +
	$(call Host/Configure/Default)
	# configure rewrites several files with fresh timestamps; level
	# them all, then make Makefile.in strictly the newest so the
	# sub-make never fires the maintainer-mode regen rule (which
	# would call the not-yet-built bin/automake-1.17).
	(cd $(HOST_BUILD_DIR); find . -exec touch {} + && sleep 1 && \
		touch Makefile.in)
endef

define Host/Install
	# remove old automake resources to avoid version conflicts
	$(call Host/Uninstall)
	$(call Host/Compile/Default,install)
	mv $(STAGING_DIR_HOST)/bin/aclocal $(STAGING_DIR_HOST)/bin/aclocal.real
	$(INSTALL_BIN) ./files/aclocal $(STAGING_DIR_HOST)/bin
	( \
		api=$(PKG_API_VERSION); \
		while [ "$$$$api" -ge 11 ]; do \
			ln -sf aclocal "$(STAGING_DIR_HOST)/bin/aclocal-1.$$$$api"; \
			api=$$$$(($$$$api - 1)); \
		done; \
	)
endef

define Host/Uninstall
	-$(call Host/Compile/Default,uninstall)
	rm -rf $(STAGING_DIR_HOST)/share/aclocal-[0-9]*
	rm -rf $(STAGING_DIR_HOST)/share/automake-[0-9]*
endef

$(eval $(call HostBuild))
