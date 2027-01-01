#!/bin/sh
# usage: build-rpm.sh <release-tarball> <version> <release>
# Builds aic8800-fdrv-dkms-<version>-<release>.noarch.rpm and its .src.rpm
# from the release tarball. Prints "rpm=<path>" and "srpm=<path>".
# Requires rpmbuild (fedora: rpm-build). No kernel headers needed:
# the package is DKMS source, built on the installer's machine.
set -eu
TARBALL=$1 VERSION=$2 RELEASE=$3
[ -f "$TARBALL" ] || { echo "ERROR: no such tarball: $TARBALL" >&2; exit 1; }

TOP=$(mktemp -d)
trap 'rm -rf "$TOP"' EXIT
mkdir -p "$TOP"/{BUILD,BUILDROOT,RPMS,SOURCES,SPECS,SRPMS}
cp "$TARBALL" "$TOP/SOURCES/AIC8800-Linux-Driver-${VERSION}-${RELEASE}.tar.gz"
SPEC=$(dirname "$0")/../aic8800-fdrv-dkms.spec
cp "$SPEC" "$TOP/SPECS/"

rpmbuild --define "_topdir $TOP" \
    --define "version $VERSION" --define "release $RELEASE" \
    -ba "$TOP/SPECS/aic8800-fdrv-dkms.spec"

RPM=$(find "$TOP/RPMS" -name "aic8800-fdrv-dkms-${VERSION}-${RELEASE}*.noarch.rpm" | head -1)
SRPM=$(find "$TOP/SRPMS" -name "aic8800-fdrv-dkms-${VERSION}-${RELEASE}*.src.rpm" | head -1)
[ -n "$RPM" ] || { echo "ERROR: rpmbuild produced no binary RPM" >&2; exit 1; }
[ -n "$SRPM" ] || { echo "ERROR: rpmbuild produced no SRPM" >&2; exit 1; }

rpm -qpi "$RPM"
rpm -qlp "$RPM"
rpm2cpio "$RPM" | (cd "$TOP" && cpio -id --quiet "usr/src/aic8800-fdrv-dkms-${VERSION}/dkms.conf")
grep -q "^PACKAGE_VERSION=\"${VERSION}\"$" \
    "$TOP/usr/src/aic8800-fdrv-dkms-${VERSION}/dkms.conf" \
    || { echo "ERROR: dkms.conf PACKAGE_VERSION is not ${VERSION}" >&2; exit 1; }

# Keep the artifacts outside the temp dir so the caller can upload them.
DEST=${RPM_DEST:-.}
cp "$RPM" "$SRPM" "$DEST/"
echo "rpm=$DEST/$(basename "$RPM")"
echo "srpm=$DEST/$(basename "$SRPM")"
