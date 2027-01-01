#!/bin/sh
# .deb install/upgrade test. Root, disposable Debian container only.
set -eu
cd "$(dirname "$0")/.."
[ -e /.dockerenv ] || { echo "disposable container only" >&2; exit 1; }

export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq --no-install-recommends \
    build-essential bc kmod dkms dpkg-dev debhelper >/dev/null

build_deb() { # <deb-version> <upstream-version>
    rm -rf _stage
    mkdir -p _stage/drivers/aic8800 _stage/fw _stage/tools
    cp -r drivers/aic8800/aic_load_fw drivers/aic8800/aic8800_fdrv \
        _stage/drivers/aic8800/
    cp drivers/aic8800/Makefile _stage/drivers/aic8800/
    cp -r fw/aic8800D80 _stage/fw/
    cp tools/aic.rules _stage/tools/
    cp dkms.conf LICENSE README.md _stage/
    cp -a debian _stage/
    sed -i "1s/^aic8800-fdrv-dkms ([^)]*)/aic8800-fdrv-dkms ($1)/" \
        _stage/debian/changelog
    (cd _stage && dpkg-buildpackage -b -us -uc >/dev/null)
}

build_deb 0.0.0-1 0.0.0
build_deb 0.0.1-1 0.0.1

N=aic8800-fdrv-dkms

check() {
    for k in "$k1" "$k2"; do
        for m in aic_load_fw aic8800_fdrv; do
            ls /lib/modules/"$k"/updates/dkms/$m.ko* >/dev/null ||
                { echo "FAIL: $1: no $m for $k" >&2; exit 1; }
        done
    done
    echo "OK: $1"
}

# No headers: install must still succeed
dpkg -i ${N}_0.0.0-1_all.deb
[ "$(dpkg-query -W -f='${db:Status-Status}' $N)" = installed ]
echo "OK: install without headers"

apt-get install -y -qq --no-install-recommends linux-headers-amd64 >/dev/null
k1=$(ls /lib/modules)
# Second kernel: same headers, other name
k2=9.9.9-second
mkdir -p /lib/modules/$k2
ln -s "$(readlink -f /lib/modules/"$k1"/build)" /lib/modules/$k2/build

dpkg -i ${N}_0.0.0-1_all.deb
check "install, two kernels"
dpkg -i ${N}_0.0.1-1_all.deb
check "upgrade keeps both"
[ ! -e /var/lib/dkms/$N/0.0.0 ] || { echo "FAIL: old version still registered" >&2; exit 1; }

# Broken build: install must fail, other kernels still get modules
mkdir -p /lib/modules/0.0.0-broken/build/include
printf '%%:\n\t@false\n' > /lib/modules/0.0.0-broken/build/Makefile
if dpkg -i ${N}_0.0.1-1_all.deb; then
    echo "FAIL: broken build reported success" >&2
    exit 1
fi
check "broken kernel reported, others built"
