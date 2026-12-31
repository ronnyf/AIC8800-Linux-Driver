# Building the driver with Docker

**Preferred: build natively on x86_64 Linux.** Docker on Apple Silicon
runs amd64 images under QEMU and is several times slower, with slow
package mirrors on top. On a Linux host just run:

```bash
./scripts/build-check.sh        # auto-detects headers, -j$(nproc)
```

Docker is only a fallback for hosts with no Linux at all (e.g. macOS).
The `.ko` files are **not loadable** on the host — this verifies
compilation and warnings, nothing else. Runtime testing needs
a real Linux machine with a dongle.

## Why it is slow

1. **Architecture emulation.** `archlinux:base-devel` is amd64; Docker
   Desktop on Apple Silicon runs it under QEMU. Every compile is several
   times slower than native. (A native arm64 Ubuntu image avoids this —
   see "Native arm64 alternative" below.)
2. **Fresh containers reinstall everything.** `docker run --rm` throws away
   the installed headers on every run. Use a persistent named container
   (below) so headers are installed once.
3. **Package mirrors.** Arch's `geo`/`fastly` mirrors throttled to
   <1 byte/s in testing. `mirror.rackspace.com` worked.
4. **Kernel builds are big.** ~200 files plus modpost, and the default
   `make` is serial. Pass `-j$(nproc)`.

## Verified setup: Arch amd64 (persistent container)

```bash
# One-time: create the container and install headers once.
docker run -d --name aic8800-build \
  -v "$PWD:/repo" archlinux:base-devel sleep infinity

docker exec aic8800-build bash -c '
  printf "Server = https://mirror.rackspace.com/archlinux/\$repo/os/\$arch\n" \
    > /etc/pacman.d/mirrorlist
  pacman --disable-sandbox -Sy --noconfirm --needed linux-headers
  ls -d /usr/lib/modules/*/build'
# -> /usr/lib/modules/7.3.11-arch1-2/build  (version varies by image date)

# Build (incremental after the first run). KDIR must be explicit:
# `uname -r` inside the container is the Docker Desktop host kernel
# (linuxkit), which has no headers.
docker exec aic8800-build bash -c '
  cd /repo && make -j$(nproc) -C drivers/aic8800 \
    KDIR=$(ls -d /usr/lib/modules/*/build | head -1)'

ls drivers/aic8800/aic_load_fw/aic_load_fw.ko \
   drivers/aic8800/aic8800_fdrv/aic8800_fdrv.ko
```

Notes:

- Do **not** pass `LLVM=1` or `LLVM=0`. `drivers/aic8800/Makefile`
  auto-detects the compiler from `$KDIR/.config`
  (`CONFIG_CC_IS_CLANG`); Arch's `linux-headers` are gcc-built, so it
  builds with gcc. Forcing `LLVM=1` fails (clang receives gcc-only flags);
  `LLVM=0` is rejected by kbuild 7.3.
- `pacman --disable-sandbox` is required: the `alpm` sandbox user switch
  fails under Docker Desktop's seccomp profile.
- Clean only when needed: `make -C drivers/aic8800 clean` forces a full
  rebuild. Incremental builds reuse `.o` files in the bind-mounted tree.
- Delete the container when done: `docker rm -f aic8800-build`.

## Native arm64 alternative (faster)

Ubuntu 26.04 ships an arm64 image, so no QEMU. Verified 2026-12-30: both
modules build against `7.0.0-56-generic`; only compiler/pahole version-mismatch
warnings.

```bash
docker run -d --name aic8800-arm64 -v "$PWD:/repo" ubuntu:26.04 sleep infinity
docker exec aic8800-arm64 bash -c '
  apt-get update -qq
  DEBIAN_FRONTEND=noninteractive apt-get install -y linux-headers-generic gcc make
  cd /repo && make -j$(nproc) -C drivers/aic8800 \
    KDIR=$(ls -d /lib/modules/*/build | head -1)'
```

This produces arm64 `.ko` files — still a valid compile/warning check for
arch-independent code, but it does not exercise x86-specific paths. Run
this in the background (`docker exec -d ... > /tmp/build.log 2>&1`) when
iterating; poll with `docker exec <name> tail /tmp/build.log`.

## Background builds

Never block on a container install/build. Launch detached and poll:

```bash
docker exec -d <container> bash -c '<install/build commands> > /tmp/build.log 2>&1; echo rc=$? >> /tmp/build.log'
docker exec <container> tail -5 /tmp/build.log
```
