#!/bin/sh
# usage: build-deb.sh <source-dir> <version> <base-version>
set -eu
SRC=$1 VERSION=$2 BASE=$3
GITHUB_REPOSITORY=${GITHUB_REPOSITORY:-ronnyf/AIC8800-Linux-Driver}
PKG=aic8800-fdrv-dkms
DEB="${PKG}_${VERSION}_all.deb"

rm -rf _deb
R=_deb
DEST="$R/usr/src/${PKG}-${BASE}"
mkdir -p "$DEST" "$R/DEBIAN" "$R/lib/firmware/aic8800D80" "$R/etc/udev/rules.d"

cp -r "$SRC/drivers/aic8800/aic_load_fw" "$SRC/drivers/aic8800/aic8800_fdrv" "$DEST/"
cp "$SRC/drivers/aic8800/Makefile" "$SRC/drivers/aic8800/Kconfig" "$DEST/"
sed "s/^PACKAGE_VERSION=.*/PACKAGE_VERSION=\"${BASE}\"/" "$SRC/dkms.conf" > "$DEST/dkms.conf"
cp "$SRC"/fw/aic8800D80/* "$R/lib/firmware/aic8800D80/"
cp "$SRC/tools/aic.rules" "$R/etc/udev/rules.d/aic.rules"

printf '%s\n' \
  "Package: ${PKG}" \
  "Version: ${VERSION}" \
  "Architecture: all" \
  "Maintainer: Ronny F. <ronnyf@icloud.com>" \
  "Section: kernel" \
  "Priority: optional" \
  "Depends: dkms" \
  "Recommends: eject, linux-headers-generic" \
  "Homepage: https://github.com/${GITHUB_REPOSITORY}" \
  "Installed-Size: $(du -sk "$R" | cut -f1)" \
  "Description: AIC8800 (D80/DC/DW) USB WiFi driver - DKMS source package" \
  " Builds the aic_load_fw and aic8800_fdrv kernel modules via DKMS," \
  " rebuilding automatically on each kernel update." \
  > "$R/DEBIAN/control"

printf '%s\n' \
  '#!/bin/sh' 'set -e' \
  "N=${PKG}" "V=${BASE}" \
  'case "$1" in' \
  '  configure|abort-upgrade|abort-remove|abort-deconfigure)' \
  '    dkms add -m "$N" -v "$V" 2>/dev/null || true' \
  '    # Every kernel with headers. None: still configured. Build error: fail.' \
  '    fail=0' \
  '    for kdir in /lib/modules/*/build; do' \
  '        [ -e "$kdir" ] || continue' \
  '        dkms install -m "$N" -v "$V" -k "$(basename "$(dirname "$kdir")")" --force || fail=1' \
  '    done' \
  '    [ "$fail" = 0 ]' \
  '    ;;' \
  'esac' \
  > "$R/DEBIAN/postinst"

printf '%s\n' \
  '#!/bin/sh' 'set -e' \
  "N=${PKG}" "V=${BASE}" \
  'case "$1" in' \
  '  remove|upgrade|deconfigure)' \
  '    dkms remove -m "$N" -v "$V" --all 2>/dev/null || true' \
  '    ;;' \
  'esac' \
  > "$R/DEBIAN/prerm"

chmod 755 "$R/DEBIAN/postinst" "$R/DEBIAN/prerm"
dpkg-deb --build --root-owner-group "$R" "$DEB"

dpkg-deb -I "$DEB"
dpkg-deb -c "$DEB" | sed -n 1,20p
