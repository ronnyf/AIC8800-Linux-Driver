# AIC8800 Linux Driver - Agent Guidelines

## Build System

**Compile**: `make -C drivers/aic8800` (auto-detects clang, uses LLVM if available)  
**Force GCC**: `make LLVM=0 -C drivers/aic8800` (only works if kernel was built with GCC)  
**Force clang**: `make LLVM=1 -C drivers/aic8800`  
**Clean**: `make -C drivers/aic8800 clean`  
**Install/Uninstall**: `sudo make -C drivers/aic8800 {install,install_firmware,install_rules,install_modules,uninstall,uninstall_firmware,uninstall_rules,uninstall_modules}`

**IMPORTANT**: Out-of-tree modules must use the same compiler as the kernel. If the kernel was built with clang (e.g. CachyOS, Arch), GCC builds will fail with unrecognized flag errors (`-mstack-alignment`, `-mllvm`, `-fsplit-lto-unit`). The auto-detection handles this correctly.

**LLVM auto-detection** (in `drivers/aic8800/Makefile`):
- `LLVM` undefined + clang available → uses clang
- `LLVM=1` → forces clang
- `LLVM=0` → forces GCC (stripped from MAKEOVERRIDES to prevent leaking to kbuild via MAKEFLAGS, since kbuild's `ifdef LLVM` treats any non-empty value as true)

## Code Style

- Linux kernel style (8-space tabs, 80-char lines)
- `.h` files: declarations; `.c` files: implementations
- License: GPL-2.0 (`MODULE_LICENSE("GPL")` in both modules, `LICENSE` file at repo root)
- Original copyright: `Copyright (C) RivieraWaves 2012-2019` and `Copyright (C) AICSemi 2018-2020`
- Kernel-doc: `/** ... */`
- Names: `rwnx_*` (core), `aicwf_*` (wifi)
- Include order: `<linux/.>`, `<net/.>`, `"rwnx_*.h"`, `"aicwf_*.h"`, `"reg_*.h"`

## Naming

- Types: `rwnx_*_t` (e.g., `rwnx_hw`, `rwnx_sta`)  
- Functions: `rwnx_*`, `aicwf_*`  
- Constants: `RWNX_*`, `AICWF_*`  
- Globals: `aic_fw_path`, `country_code`

## Error Handling

- Return negative errno (`-ENOMEM`, `-EINVAL`, `-1`)
- `RWNX_DBG(LOGDEBUG/LOGINFO/LOGERROR, ...)`  
- `printk(KERN_CRIT ...)` for critical errors  
- Validate firmware file size > 0

## Preprocessor

- `#ifdef CONFIG_*` for Kconfig  
- `#if LINUX_VERSION_CODE >= KERNEL_VERSION(...)` for version checks  
- Headers: `#ifndef _NAME_H_` / `#define _NAME_H_` / `#endif`

## Types

```c
u8, u16, u32, u64, s8, s16, s32, s64  // <linux/types.h>
bool                                  // Linux kernel
```

## Memory/Thread Safety

- `kzalloc()` / `kfree()`  
- `skb_queue_len()`, `skb_queue_walk()`  
- `spin_lock_bh()` / `spin_unlock_bh()`  
- `tasklet_schedule()`, `tx_lock` spinlock

## Module Config

Key options: `CONFIG_AIC8800_WLAN_SUPPORT=m`, `CONFIG_USB_SUPPORT=y`, `CONFIG_RWNX_FULLMAC=y`, `CONFIG_RWNX_SDM=n`, `CONFIG_RWNX_TL4=n`, `CONFIG_RWNX_DBG=n` (production-safe default)

## File Organization

```
drivers/aic8800/
├── aic8800_fdrv/   # WiFi driver (rwnx_*.c, aicwf_*.c)
├── aic_load_fw/    # Firmware (aicbluetooth_*.c, aicwf_*.c)
└── Makefile
```

Key files: `rwnx_main.c`, `rwnx_tx.c/rwnx_rx.c`, `rwnx_msg_tx.c/rwnx_msg_rx.c`, `rwnx_cmds.c`, `aicwf_compat_*.c`

## Kernel Compatibility

- **Minimum: 6.1** (oldest CI build, Debian 12). No new compat code for older kernels; existing pre-6.1 guards are unverified legacy
- Tested: CachyOS kernel 6.19.12-1-cachyos (clang 22.1.x), Arch Linux kernel 6.17.1-arch1-1  
- Build-verified: CachyOS kernel 7.4.0-6-cachyos, CachyOS kernel 7.3.3-1-cachyos, Arch kernel 7.2.14-arch1-1 (cfg80211 7.3/7.4 API changes; 7.4 build only, earlier runtime-verified by contributors on Nobara/Fedora 44)  
- Compatibility macros in `rwnx_compat.h`/`rwnx_defs.h`  
  `HIGH_KERNEL_VERSION=KERNEL_VERSION(6,0,0)`  
  `HIGH_KERNEL_VERSION2=KERNEL_VERSION(6,1,0)`  
  `HIGH_KERNEL_VERSION3=KERNEL_VERSION(6,3,0)`  
  `HIGH_KERNEL_VERSION4=KERNEL_VERSION(6,3,0)`  
  On Android: `HIGH_KERNEL_VERSION=KERNEL_VERSION(5,15,41)`

## Debugging

### Debug Macros

- `AICWFDBG(level, fmt, ...)` - Conditional debug based on `aicwf_dbg_level & level`
- `RWNX_DBG(fmt, ...)` - Equivalent to `AICWFDBG(LOGTRACE, fmt, ...)`
- `printk(KERN_CRIT ...)` - **Only for critical errors** (always visible)

### Log Levels

```c
#define LOGERROR    0x0001  // Always visible in production
#define LOGINFO     0x0002  // Hidden by default
#define LOGTRACE    0x0004  // Hidden by default
#define LOGDEBUG    0x0008  // Hidden by default
#define LOGDATA     0x0010  // Hidden by default
```

### Control Debug Level

```bash
# View current level
cat /sys/module/aic_load_fw/parameters/aicwf_dbg_level
cat /sys/module/aic8800_fdrv/parameters/aicwf_dbg_level

# Enable verbose (ERROR + INFO + TRACE + DEBUG = 15)
echo 15 > /sys/module/aic_load_fw/parameters/aicwf_dbg_level
echo 15 > /sys/module/aic8800_fdrv/parameters/aicwf_dbg_level

# Enable only errors (1) - production default
echo 1 > /sys/module/aic_load_fw/parameters/aicwf_dbg_level
echo 1 > /sys/module/aic8800_fdrv/parameters/aicwf_dbg_level
```

### Default Debug Levels (Production-Safe)

- `aic_load_fw`: `LOGERROR` (0x1) - only errors
- `aic8800_fdrv`: `LOGERROR` (0x1) - only errors

### Deprecated

- `printk()` - **deprecated**, use `AICWFDBG()` or `RWNX_DBG()`  
- Enable debug build: `CONFIG_RWNX_DBG=y` (default: only errors visible)

## Common Commands

```bash
modprobe cfg80211 aic_load_fw aic8800_fdrv
lsmod | grep aic
dmesg | tail -20
```

## Platform Notes

**USB**: `CONFIG_USB_SUPPORT=y`, interfaces: `usb_host.c`, `aicwf_usb.c`  
**Firmware**: `/lib/firmware/aic8800D80/` (Linux) or `/vendor/etc/firmware` (Android), source files in `fw/aic8800D80/`

## Release deployments

Tagging `v*` runs `release.yml`, which builds the pacman package and
`.deb`, then fans out: `publish-repo` (pacman repo on Pages, signed),
`fedora` (RPM attached to the release), `aur` and `copr` (see below).
All fan-out jobs build from the release tarball, so they ship
byte-identical source.

- **pacman**: done — `pacman-repo.yml`, signed with the single
  signing key (see "Signing Key" below).
- **PPA**: done and deployed — `ppa-source.yml`, signed with the
  same single signing key.
- **AUR**: prepared, gated. `aur.yml` + `scripts/publish-aur.sh`
  push the release `PKGBUILD`/`.SRCINFO` to
  `ssh://aur@aur.archlinux.org/aic8800-fdrv-dkms.git`. Until AUR
  signups reopen and an account + SSH key exist, the job notices and
  skips. To enable: register an SSH key on the AUR account, then add
  repo secret `AUR_SSH_PRIVATE_KEY` (private key). Re-run via
  `workflow_dispatch` on `aur.yml` with the release tag.
  `scripts/test-aur.sh` (CI: `test-aur.yml`) tests the push script
  against a local bare repo.
- **Fedora**: `aic8800-fdrv-dkms.spec` + `scripts/build-rpm.sh`
  build a noarch DKMS-source RPM (no kernel headers needed) and
  attach it to the release — no keys required. `copr.yml` uploads
  the SRPM to COPR project `aic8800` (fedora-44/45-x86_64) but skips
  until repo secret `COPR_CONFIG` (the whole `~/.config/copr` file
  from COPR's API access page) is set; optional repo variables
  `COPR_USERNAME` / `COPR_PROJECT` default to `ronnyf` / `aic8800`.

## DKMS & Packaging

**DKMS**: Automatically rebuilds modules on kernel updates.  
**Config**: `dkms.conf` at repo root — defines `MAKE`, `CLEAN`, `BUILT_MODULE_LOCATION`, `DEST_MODULE_LOCATION` for both `aic_load_fw` and `aic8800_fdrv`.  
**PKGBUILD**: Arch Linux package (`aic8800-fdrv-dkms`) — installs source to `/usr/src/`, firmware to `/lib/firmware/aic8800D80/`, udev rules to `/etc/udev/rules.d/`.

```bash
# Build package (maintainer only)
makepkg -f

# Install (users)
sudo pacman -U aic8800-fdrv-dkms-<pkgver>-<pkgrel>-any.pkg.tar.zst

# Manual DKMS
sudo dkms add ./
sudo dkms build aic8800-fdrv-dkms/<version>    # PACKAGE_VERSION in dkms.conf
sudo dkms install aic8800-fdrv-dkms/<version>
```

**User dependencies**: `dkms`, `linux-headers`, `clang` (for clang-built kernels)

## Versioning

Scheme `<baseline>[-<N>]`: baseline `6.4.K.M` (`6.4.3.0` = vendor/FW base),
`N` fork release within it (omitted = 1).

- New-kernel support: K+1, M=0 (`6.4.3.2` → `6.4.4.0`)
- Other releases: M+1 (`6.4.3.2` → `6.4.3.3`)

Never tag below the latest release: pacman/dpkg won't upgrade. **The git tag is
the only source of truth.** To cut a release, push `v<baseline>[-<N>]` — nothing
in the tree needs bumping first.

`.github/workflows/release.yml` derives everything from the tag:
- `pkgver`/`pkgrel` → `sed`-patched into `PKGBUILD` before `makepkg`
- Debian version (upstream `+<pkgrel>` for rolls, `-1` suffix) → stamped into `debian/changelog`; `debian/rules` sets `PACKAGE_VERSION` from it (upstream version, e.g. `6.5.0+2`)
- `rwnx_version_gen.h` (both modules) → regenerated; `RWNX_VERS_MOD` is the
  baseline, `RWNX_VERS_BANNER`/`RELEASE_DATE` carry the full version

The committed `PKGBUILD` `pkgver`/`pkgrel` and `rwnx_version_gen.h` values are
cosmetic defaults — overwritten every release, so drift in them is harmless.

**Repo setting, not in the tree**: the `github-pages` environment must allow the
`v*` tag, else `publish-repo` is rejected ("not allowed to deploy to github-pages
due to environment protection rules") while `release`/`deb` still succeed —
release published, pacman repo stale. Settings → Environments → github-pages →
deployment branches and tags needs `branch: main` **and** `tag: v*`.

## Signing Key

One GPG keypair signs everything: the pacman repository database and
packages, and the PPA source uploads. No per-destination keys.

- Fingerprint `8C8C4BA084CF93285D839396CAB94EF85B5B83E7`,
  `Ronny Falk <ronnyf@icloud.com>`, **no expiry**.
- Public key: `aic8800-key.asc` (committed). Private key: repo secrets
  `GPG_PRIVATE_KEY` / `GPG_PASSPHRASE` only; never commit a private key.

Rotate (new key):
1. `gpg --armor --export <fpr> > aic8800-key.asc`
2. `gpg --armor --export-secret-keys <fpr> | gh secret set GPG_PRIVATE_KEY`
   and `gh secret set GPG_PASSPHRASE` (enter the passphrase).
3. Register the new public key with Launchpad.
4. Update the fingerprint in `README.md`; merge, run `pacman-repo.yml`.
   Pacman users must `pacman-key --delete` the old key and re-import;
   announce in release notes.

Test publish workflow (Docker, gpg): `scripts/test-pacman-repo.sh`; CI runs it on
PRs touching the publish files. Fedora RPM install/upgrade test:
`.github/workflows/test-rpm.yml` (fedora container, builds two rolls + one
bump, installs and upgrades).

`.deb` install/upgrade test: `scripts/test-deb.sh` (disposable Debian container);
CI runs it on PRs touching the `.deb` files.

## Warning-Free Build

The codebase builds with **0 warnings** under clang `-Wmissing-prototypes`. Rules:
- Functions only used within their `.c` file → must be `static`
- Functions called from other `.c` files → must have a prototype in the appropriate `.h` header
- The `.c` file defining a function must `#include` the header declaring it
- No `printk()` — use `AICWFDBG(level, ...)` or `RWNX_DBG(...)` (see Debugging section)
- `printk(KERN_CRIT ...)` is reserved for critical errors only

## Testing

Owner decision 2026-12-30. Supersedes "no kernel-API shim layer" in `docs/brief/brief-pr-validation-tests.md`.

**Rule:** every behaviour change has a test that fails without it. Deletions, declarations exempt.

Use the first tier that fits:

1. **Helper + GoogleTest** (default). Move parsing, limits, predicates, state transitions into small `.c`/`.h` the driver calls. Test the real code.
2. **Mocks** (GoogleMock + `tests/shims/`): `aicbluetooth_cmds.c`, `rwnx_cmds.c`, `aic_txrxif.c`, or another file that compiles unmodified with small mocks. For forced failures (alloc, timeout, thread start), call order, free-exactly-once.
   - Mock only what that file needs
   - Never mock cfg80211/netdev behaviour
   - No behaviour change just to satisfy a mock
3. **Structural check** (`tests/*_check.sh`): guard/lock/order lines no test can execute. Must fail when the line is removed.
4. **None:** PR body lists the lines, why, how checked. Reviewer decides.

**Seams (dependency injection):** make code testable by refactoring, not by growing fakes.

- Extract logic into its own `.c` with a narrow header (no `rwnx_defs.h` include graph), so it compiles on the host
- Calls out of it: link-time substitute first (test defines the function). Ops struct (like `aicwf_bus_ops`) only when that can't work
- Natural seam: cfg80211 handlers -> firmware commands (`rwnx_send_*`)
- No new indirect calls in TX/RX hot path
- Refactor only what the PR touches, in its own commit, no behaviour change

Not yet available: VM test against fake USB adapter (#174).

**Hardware:** change to probe, disconnect, teardown or interface add/remove needs plug, unplug, `rmmod` run on a real adapter before merge. Needs root: ask owner in the PR with exact commands; paste `uname -r` + dmesg.

**No repeat unplug runs:** one passing plug/unplug/`rmmod` run carries over. Rerun only if later commits change plug, unplug, bring-up or teardown code. Test-only commits, unrelated changes, clean rebases: never. Overrides a "Done when" or new head asking for a repeat.

Run: `cmake -S tests -B tests/build && cmake --build tests/build && ctest --test-dir tests/build --output-on-failure`

## Merge Requirements

- **Ready signal:** implementing agent comments `Ready to merge: <full commit sha>` once nothing is uncommitted or unpushed. Only that sha gets merged; a later push voids it; no pushes after signalling (branch is deleted on merge). Green CI alone != finished
- All review threads resolved; resolve only with the finding's "Done when" output in the thread (reviewer re-checks)
- Nice / pre-existing finding: fix, or follow-up issue linked in thread
- CI green on current `main`; docs/comment-only PRs need no CI
- Tests per above
- Stacked PRs: squash parent first, then `git rebase --onto main <old parent head>`
- Deletion-only work: base on `main`, don't stack

## Special Considerations

- Alignment: `CONFIG_ALIGN_8BYTES`, `CONFIG_USB_ALIGN_DATA`  
- Power: `CONFIG_WOWLAN=n`, `CONFIG_GPIO_WAKEUP=n`  
- Features: `CONFIG_RWNX_RADAR=y`  
- Compatibility: `CONFIG_USE_WIRELESS_EXT=y`
