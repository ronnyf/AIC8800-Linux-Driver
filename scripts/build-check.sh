#!/bin/sh
# Compile-check the driver on a native Linux (x86_64) host.
# Requires kernel headers for some installed kernel (e.g. linux-headers
# on Arch, linux-headers-$(uname -r) on Debian/Ubuntu) and a C compiler.
# The driver Makefile matches the compiler to the kernel automatically;
# do not pass LLVM=1/LLVM=0. Produces .ko files for the header kernel,
# which are not loadable on this host unless it is that kernel.
set -eu

cd "$(dirname "$0")/.."

KDIR="${KDIR:-}"
if [ -z "$KDIR" ]; then
    if [ -d "/lib/modules/$(uname -r)/build" ]; then
        KDIR="/lib/modules/$(uname -r)/build"
    else
        for dir in /lib/modules/*/build /usr/lib/modules/*/build; do
            if [ -d "$dir" ]; then
                KDIR=$dir
                break
            fi
        done
    fi
fi
[ -n "$KDIR" ] && [ -d "$KDIR" ] || {
    echo "ERROR: no kernel headers found (install linux-headers*). Set KDIR explicitly." >&2
    exit 1
}
echo "Building against $KDIR"

make -j"$(nproc)" -C drivers/aic8800 KDIR="$KDIR"

ls -la drivers/aic8800/aic_load_fw/aic_load_fw.ko \
       drivers/aic8800/aic8800_fdrv/aic8800_fdrv.ko
echo "BUILD OK"
