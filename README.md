![OpenWrt logo](include/logo.png)

OpenWrt Project is a Linux operating system targeting embedded devices. Instead
of trying to create a single, static firmware, OpenWrt provides a fully
writable filesystem with package management. This frees you from the
application selection and configuration provided by the vendor and allows you
to customize the device through the use of packages to suit any application.
For developers, OpenWrt is the framework to build an application without having
to build a complete firmware around it; for users this means the ability for
full customization, to use the device in ways never envisioned.

Sunshine!

---

## Rockchip RK3506 support (experimental)

> Warning: This repository includes **experimental** RK3506 support and is **not production-ready**.

### Supported devices

| SoC | Device | Status |
|-----|--------|--------|
| RK3506 (32-bit ARM Cortex-A7) | HZ-RK3506SP MiniEVM (eMMC) | Testing |
| RK3506 (32-bit ARM Cortex-A7) | HZ-RK3506SP MiniEVM (NAND) | Testing |
| RK3506 (32-bit ARM Cortex-A7) | Luckfox Lyra Pi W | Planned |
| RK3506 (32-bit ARM Cortex-A7) | ArmSoM Forge1 | Planned |

For details, see [target/linux/rockchip/rk3506/README.md](target/linux/rockchip/rk3506/README.md).

---

## Download

There are no prebuilt releases yet. Build the image from source (see below),
then flash `bin/targets/rockchip/rk3506/openwrt-rockchip-rk3506-core3506_sd-*-sdcard.img.gz`
to a microSD card — full instructions in the
[flashing guide](https://brrrassica.github.io/rk-3506-openwrt-7.1/getting-started/flashing/).

## Documentation

**User guide & developer documentation: [brrrassica.github.io/rk-3506-openwrt-7.1](https://brrrassica.github.io/rk-3506-openwrt-7.1/)**

- [Getting started](https://brrrassica.github.io/rk-3506-openwrt-7.1/getting-started/hardware/) —
  supported hardware, flashing, first boot
- [Web UI guide](https://brrrassica.github.io/rk-3506-openwrt-7.1/guide/web-ui/) —
  the OUI-based Wattkraft interface
- [Building from source](https://brrrassica.github.io/rk-3506-openwrt-7.1/advanced/building/) —
  including the OUI feed setup
- [Architecture](https://brrrassica.github.io/rk-3506-openwrt-7.1/advanced/architecture/) —
  boot chain, kernel snapshot policy, patch stacks
- [Status & roadmap](https://brrrassica.github.io/rk-3506-openwrt-7.1/advanced/status/)

## Development

To build your own firmware you need a GNU/Linux, BSD or macOS system (case
sensitive filesystem required). Cygwin is unsupported because of the lack of a
case sensitive file system.

> [!NOTE]
> The full build guide (feeds, the OUI web UI repo, build flags) lives at
> [Building from source](https://brrrassica.github.io/rk-3506-openwrt-7.1/advanced/building/);
> the upstream quickstart below still applies with two amendments: build
> with **`make -j4`** (this fork is verified with four jobs), and clone
> [acabtech/wattkraft-oui](https://github.com/acabtech/wattkraft-oui) as a
> sibling directory so the `oui` feed resolves.

### Requirements

You need the following tools to compile OpenWrt, the package names vary between
distributions. A complete list with distribution specific packages is found in
the [Build System Setup](https://openwrt.org/docs/guide-developer/build-system/install-buildsystem)
documentation.

```
binutils bzip2 diff find flex gawk gcc-6+ getopt grep install libc-dev libz-dev
make4.1+ perl python3.7+ rsync subversion unzip which
```

### Quickstart

1. Run `./scripts/feeds update -a` to obtain all the latest package definitions
   defined in feeds.conf / feeds.conf.default

2. Run `./scripts/feeds install -a` to install symlinks for all obtained
   packages into package/feeds/

3. Run `make menuconfig` to select your preferred configuration for the
   toolchain, target system & firmware packages.

4. Run `make` to build your firmware. This will download all sources, build the
   cross-compile toolchain and then cross-compile the GNU/Linux kernel & all chosen
   applications for your target system.

### Related Repositories

The main repository uses multiple sub-repositories to manage packages of
different categories. All packages are installed via the OpenWrt package
manager called `opkg`. If you're looking to develop the web interface or port
packages to OpenWrt, please find the fitting repository below.

* [LuCI Web Interface](https://github.com/openwrt/luci): Modern and modular
  interface to control the device via a web browser.

* [OpenWrt Packages](https://github.com/openwrt/packages): Community repository
  of ported packages.

* [OpenWrt Routing](https://github.com/openwrt/routing): Packages specifically
  focused on (mesh) routing.

* [OpenWrt Video](https://github.com/openwrt/video): Packages specifically
  focused on display servers and clients (Xorg and Wayland).

## Support Information

For a list of supported devices see the [OpenWrt Hardware Database](https://openwrt.org/supported_devices)

### Documentation

* [Quick Start Guide](https://openwrt.org/docs/guide-quick-start/start)
* [User Guide](https://openwrt.org/docs/guide-user/start)
* [Developer Documentation](https://openwrt.org/docs/guide-developer/start)
* [Technical Reference](https://openwrt.org/docs/techref/start)

### Support Community

* [Forum](https://forum.openwrt.org): For usage, projects, discussions and hardware advise.
* [Support Chat](https://webchat.oftc.net/#openwrt): Channel `#openwrt` on **oftc.net**.

### Developer Community

* [Bug Reports](https://bugs.openwrt.org): Report bugs in OpenWrt
* [Dev Mailing List](https://lists.openwrt.org/mailman/listinfo/openwrt-devel): Send patches
* [Dev Chat](https://webchat.oftc.net/#openwrt-devel): Channel `#openwrt-devel` on **oftc.net**.

## License

OpenWrt is licensed under GPL-2.0
