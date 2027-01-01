# AIC8800 Linux Driver

USB WiFi 6 (fullmac) driver for AIC8800 chips, Linux 6.1 through 7.4. Older kernels unsupported.

Fork: adds kernel 7.x and the [Hikvision DS-3WRU9X-H](https://www.tunisianet.com.tn/cle-wifi-bluetooth/94539-adaptateur-hikvision-ds-3wru9x-h-usb-wi-fi-6-noir.html).
CI builds every PR on Arch, Ubuntu 24.04/26.04, Debian 12/13 and upstream 7.2-7.4 (gcc, clang).
Changes: [releases](https://github.com/ronnyf/AIC8800-Linux-Driver/releases).

## Arch Linux / CachyOS (pacman repository)

Add to `/etc/pacman.conf`:

```ini
[aic8800]
SigLevel = Required DatabaseRequired
Server = https://ronnyf.github.io/AIC8800-Linux-Driver/x86_64
```

Trust the signing key once, then install with the headers matching your kernel:

```bash
curl -fsSL https://ronnyf.github.io/AIC8800-Linux-Driver/x86_64/aic8800-key.asc | sudo pacman-key --add -
sudo pacman-key --lsign-key 8C8C4BA084CF93285D839396CAB94EF85B5B83E7
sudo pacman -Syu aic8800-fdrv-dkms linux-headers   # or linux-cachyos-headers, linux-lts-headers, linux-zen-headers
```

DKMS rebuilds on every kernel update. Installing inside an `archbuild` chroot builds no module; install on the target host.

A signature only proves the contents match the key held by this repository's CI. If that is not enough, build from the `PKGBUILD` attached to a release.

### Upgrading from the unsigned repository

Run the two key commands above and replace `SigLevel = Optional TrustAll` with `SigLevel = Required DatabaseRequired`.

The repository was re-signed with a new key (fingerprint `8C8C4BA084CF93285D839396CAB94EF85B5B83E7`). If you trusted the previous key, first run `sudo pacman-key --delete 959B98E20B0CDAC58A2148E300D629B5FB194F39`, then run the two key commands above.

## Fedora

Download the `.rpm` from the [latest release](https://github.com/ronnyf/AIC8800-Linux-Driver/releases/latest) (no repository, updates are manual), with `kernel-devel` for your kernel installed:

```bash
sudo dnf install kernel-devel
sudo dnf install aic8800-fdrv-dkms-<version>-<release>.noarch.rpm
```

When the COPR build is available: `sudo dnf copr enable ronnyf/aic8800`, then `sudo dnf install aic8800-fdrv-dkms`.

## AUR

Publishing to the AUR is prepared but pending AUR account signups reopening. Until then, install from the `PKGBUILD` attached to a [release](https://github.com/ronnyf/AIC8800-Linux-Driver/releases/latest) with `makepkg -si` (see Arch above).

## Debian / Ubuntu

Download the `.deb` from the [latest release](https://github.com/ronnyf/AIC8800-Linux-Driver/releases/latest) (no apt repository, updates are manual):

```bash
sudo apt install dkms eject "linux-headers-$(uname -r)"
sudo dpkg -i aic8800-fdrv-dkms_<version>_all.deb
```

`eject` lets the udev rule switch the dongle out of USB storage mode. Headers installed later: `sudo dkms autoinstall`.

## Build from source

Needs headers for the running kernel. Compiler (gcc or clang) is matched to the kernel automatically.

```bash
git clone https://github.com/ronnyf/AIC8800-Linux-Driver.git
cd AIC8800-Linux-Driver
make -C drivers/aic8800
sudo make -C drivers/aic8800 install   # modules, firmware, udev rules; `uninstall` reverts
sudo modprobe aic_load_fw
sudo modprobe aic8800_fdrv
ip link
```

No Linux host handy? Compile-check in Docker instead: [docs/docker-build.md](docs/docker-build.md).

## Firmware for other chips

Only AIC8800D80 firmware is shipped; the pacman and `.deb` packages contain only `fw/aic8800D80`. The other chips require files installed manually (redistribution terms are unclear, so no binaries are included):

| Chip | Required directory under `/lib/firmware` | Source or manual-install step |
| --- | --- | --- |
| Base AIC8800 | `aic8800/` | Obtain the files from [armbian/firmware](https://github.com/armbian/firmware/tree/master/aic8800/USB/aic8800), then copy them into `/lib/firmware/aic8800/`. |
| DC / DW | `aic8800DC/` | Obtain the files from [armbian/firmware](https://github.com/armbian/firmware/tree/master/aic8800/USB/aic8800DC), then copy them into `/lib/firmware/aic8800DC/`. |
| D80X2 | `aic8800D80X2/` | No public source known; take the files from your adapter vendor's Linux driver package, then copy them into `/lib/firmware/aic8800D80X2/`. |

Create the destination directory before copying, for example `sudo install -d /lib/firmware/aic8800DC`. Missing files show as `fmacfw.bin file failed to open` or `wrong size of firmware file` in `dmesg`.

## Recent Updates

- **2026.12.31**: 6.5.0: broad driver hardening across firmware loading,
  USB/RX/TX lifetime, connection/interface lifecycle, WEXT scan/rates, and
  TCP-ACK handling; added host tests and CI coverage.

## Credits

- [Official Ugreen AX300 Driver](https://www.ugreen.com/)
- Code changes assisted by OpenCode (Qwen3-Coder-Next-8bit, Qwen3.8 27B Splash) and, for kernel 7.4, Muse-Glimmer-1.5-30B with pi coding agent
