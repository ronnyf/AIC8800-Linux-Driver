# Fork
- Add support fork kernel 7.x
- Add support for https://www.tunisianet.com.tn/cle-wifi-bluetooth/94539-adaptateur-hikvision-ds-3wru9x-h-usb-wi-fi-6-noir.html

# AIC8800 Linux Driver

AIC8800 WiFi driver for AIC8800D80/AIC8800DC/AIC8800DW chips, tested on CachyOS Linux (Arch-based).

## Overview

This driver provides fullmac WiFi support for AIC8800 series chips on Linux kernels 6.1 through 7.4.
Minimum kernel: 6.1 (Debian 12, oldest CI build). Older kernels unsupported.
Tested and verified on kernel 6.19.10 with LLVM/Clang compilation.

Kernel 7.3 turned the cfg80211 `cookie` from an output parameter into a
pre-assigned input, which changes the behaviour of `.remain_on_channel` and
`.mgmt_tx` rather than just their signatures, renamed `.probe_client` to
`.probe_peer`, and added a `link_id` argument to `cfg80211_probe_status()`.
The driver stores the pre-assigned cookie and reports it back on RoC
ready/expiry and on management-frame confirmation, so cfg80211's
pending-request matching works on 7.3 as well.

Kernel 7.4: cfg80211 key ops take `enum nl80211_key_type` instead of
`bool pairwise`; driver maps it to firmware pairwise/group.

## Test Environment

- **Platform**: CachyOS Linux (Arch-based)
- **Kernel Version**: Linux 6.19.10-1-cachyos
- **Compiler**: LLVM/Clang 22.1.2
- **Architecture**: x86_64
- **USB Interface**: AIC8800D80 USB WiFi adapter
- **Kernel 7.4 build-verified**: CachyOS 7.4.0-6-cachyos, LLVM/Clang 23.1.7 (also regression-built against 7.3.11-arch1-2 and 6.18.68-1-cachyos-lts with gcc 16)

Every pull request is additionally compiled in CI against the current Arch
`linux-headers` and `linux-lts-headers`, the Arch testing headers, Ubuntu
24.04/26.04, Debian 12/13, and
upstream v7.2, v7.3 and v7.4 trees built twice — once with gcc, once with clang.
The upstream jobs are the ones that actually exercise the newest
version-guarded code paths (>= 7.2, >= 7.3 and >= 7.4), since the packaged kernels in
the other jobs lag upstream, and they are also the only ones that compile the
wireless-extensions path against those kernels.

## Acknowledgments

This project references the following resources:

- [Official Ugreen AX300 Driver](https://www.ugreen.com/)
- Code modifications assisted by OpenCode AI assistant with mlx-community/Qwen3-Coder-Next-8bit and Qwen3.8 27B Splash (via LM Studio)
- Kernel 7.4 support (key ops, v7.4 CI jobs, 6.4.3.2 roll): Muse-Glimmer-1.5-30B-Q8_0, local LLM (oMLX, pi coding agent), at maintainer's request

## Recent Updates

- **2026.12.26**: 6.4.3.2-2: firmware load fix for kernel 7.3+, minimum kernel 6.1 (Debian 12 CI), `Makefile` honors `KERNELRELEASE`, signed pacman repository
- **2026.12.26**: Kernel 7.4 build support, v7.4 CI jobs, key removal fixes (AP-initiated disconnect, never-installed keys), `get_key` stub dropped; version rolled to 6.4.3.2
- **2026.11.07**: Kernel 7.3 build support (pre-assigned cfg80211 cookies for `.remain_on_channel`/`.mgmt_tx`, `.probe_peer`, `cfg80211_probe_status` `link_id`), CI now compiles upstream v7.3 as well; version rolled to 6.4.3.1
- **2026.08.26**: Kernel 7.2 build support (`strncpy` removal, `.remain_on_channel` gained `rx_addr`), CI now compiles every PR
- **2026.04.03**: Updated for kernel 6.19.10, verified LLVM compilation, added production configuration
- **2025.11.11**: Linux Kernel 6.17.7-arch1-1 compilation verified

## Installation on Arch Linux / CachyOS (pacman repository)

The recommended route. Add the repository once and updates arrive with a normal
`pacman -Syu`. Append to `/etc/pacman.conf`:

```ini
[aic8800]
SigLevel = Required DatabaseRequired
Server = https://ronnyf.github.io/AIC8800-Linux-Driver/x86_64
```

Trust the repository signing key once:

```bash
curl -fsSL https://ronnyf.github.io/AIC8800-Linux-Driver/x86_64/aic8800-key.asc | sudo pacman-key --add -
sudo pacman-key --lsign-key 959B98E20B0CDAC58A2148E300D629B5FB194F39
```

Then install, along with the headers matching your kernel:

```bash
sudo pacman -Sy aic8800/aic8800-fdrv-dkms
sudo pacman -S linux-headers          # or linux-cachyos-headers, linux-lts-headers, linux-zen-headers
```

DKMS rebuilds the modules automatically on each kernel update.

> **Build chroots:** building the package inside an `archbuild` chroot works,
> but installing it there does not — DKMS looks for the headers of the
> *host's* running kernel (`uname -r` still reports the host kernel inside
> the chroot), which the chroot does not contain. Copy the built
> `.pkg.tar.zst` to the target host and install it there, with the matching
> headers installed first.

### Upgrading from the unsigned repository

Added the repository before it was signed? `pacman -Syu` fails until you run the
two key commands above. Also replace `SigLevel = Optional TrustAll` with
`SigLevel = Required DatabaseRequired`.

The key expires 2028-12-26. Run the key commands again after a renewal or
rotation, else `pacman -Syu` fails. If the old key already expired, first run
`sudo pacman-key --delete 959B98E20B0CDAC58A2148E300D629B5FB194F39`.

> Packages and the repository database are PGP signed with the key above. Note
> that a signature does not prove who runs the pipeline: it only means the
> contents match the private key held by this repository's CI. If that is not
> acceptable, build from the `PKGBUILD` attached to a
> [release](https://github.com/ronnyf/AIC8800-Linux-Driver/releases) instead.

## Installation on Debian / Ubuntu

Download the `.deb` from a
[release](https://github.com/ronnyf/AIC8800-Linux-Driver/releases) and install it:

```bash
curl -LO https://github.com/ronnyf/AIC8800-Linux-Driver/releases/latest/download/aic8800-fdrv-dkms_<version>_all.deb
sudo apt install dkms "linux-headers-$(uname -r)"
sudo dpkg -i aic8800-fdrv-dkms_<version>_all.deb
```

DKMS rebuilds the modules automatically on each kernel update. If the headers
are installed after the package, run `sudo dkms autoinstall`.

> There is no apt repository — the `.deb` is a release asset, so updates are
> manual. `eject` is recommended; the udev rule uses it to switch the dongle out
> of its USB storage mode.

## Firmware for other chips

The packages ship only `fw/aic8800D80` (AIC8800D80). Adapters on the base
AIC8800, AIC8800DC/DW and AIC8800D80X2 chips need their firmware under
`/lib/firmware/aic8800/`, `/lib/firmware/aic8800DC/` or
`/lib/firmware/aic8800D80X2/` respectively, which is not included here
(redistribution terms for those blobs are unclear). Fetch them from a
source that carries them, e.g. the
[armbian/firmware](https://github.com/armbian/firmware/tree/master/aic8800/USB/aic8800)
tree for the base chip, then reload the modules. Without the files the
load fails with `fmacfw.bin file failed to open` / `wrong size of
firmware file` in `dmesg`.

## Compilation and Installation

```bash
# Clone the repository
git clone https://github.com/ronnyf/AIC8800-Linux-Driver.git
cd AIC8800-Linux-Driver

# Compile with LLVM/Clang
make LLVM=1 -C drivers/aic8800

# Install modules and firmware
make -C drivers/aic8800 install

# Load the driver
sudo modprobe aic_load_fw
sudo modprobe aic8800_fdrv

# Check driver loading status
lsmod | grep aic

# Verify WiFi interface
iwconfig
```

## Configuration

The driver is configured for production use with the following key settings:

- **FullMAC mode**: Enabled (`CONFIG_RWNX_FULLMAC=y`)
- **USB support**: Enabled (`CONFIG_USB_SUPPORT=y`)
- **5GHz band**: Enabled (`CONFIG_USE_5G=y`)
- **DPD calibration**: Enabled (`CONFIG_DPD=y`)
- **MCC support**: Enabled (`CONFIG_MCC=y`)
- **Debugging**: Disabled for production (`CONFIG_RWNX_DBG=n`, `CONFIG_DEBUG_FS=n`)

## Supported Features

- 2.4GHz / 5GHz dual-band WiFi
- 802.11ax (WiFi 6) support
- USB 2.0/3.0 interface
- WPA3 security
- MU-MIMO (firmware dependent)
- Beamforming (firmware dependent)

## Platform Support

| Platform | CONFIG_PLATFORM_* | Status |
|----------|-------------------|--------|
| CachyOS/Arch | `CONFIG_PLATFORM_UBUNTU=y` | ✓ Tested |
| Ubuntu/Debian | `CONFIG_PLATFORM_UBUNTU=y` | ✓ Supported |
| Rockchip | `CONFIG_PLATFORM_ROCKCHIP=y` | ✓ Supported |
| Allwinner | `CONFIG_PLATFORM_ALLWINNER=y` | ✓ Supported |
| Amlogic | `CONFIG_PLATFORM_AMLOGIC=y` | ✓ Supported |
