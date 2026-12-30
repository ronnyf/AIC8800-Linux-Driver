#!/bin/sh
# #170: every install_* target must build the modules first. Dry run
# (make -n) against a fake KDIR, so no kernel headers or root needed.
set -eu
drv=$1
kdir=$(mktemp -d)
trap 'rm -rf "$kdir"' EXIT
printf 'modules:\n\t@echo FAKE_KBUILD_MODULES\n' > "$kdir/Makefile"

check() { # target, first line of its own recipe
	out=$(make -s -n -C "$drv" KDIR="$kdir" "$1" 2>&1)
	b=$(echo "$out" | grep -n FAKE_KBUILD_MODULES | head -1 | cut -d: -f1)
	i=$(echo "$out" | grep -nF -- "$2" | head -1 | cut -d: -f1)
	test -n "$b" && test -n "$i" && test "$b" -lt "$i" \
		|| { echo "$1: modules not built before install" >&2; echo "$out" >&2; exit 1; }
}
check install_modules "install -p -m 644 aic_load_fw/aic_load_fw.ko"
check install_firmware "Installing firmware"
check install_rules "Installing udev rules"
check install "Installing firmware"
echo "install order check ok"
