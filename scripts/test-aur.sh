#!/bin/sh
# publish-aur.sh against a local bare repo. No network, no AUR account.
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
D=$(mktemp -d)
trap 'rm -rf "$D"' EXIT

git init --quiet --bare "$D/aur.git"
SHA=$(printf 'x' | sha256sum | awk '{print $1}')
make_pkgbuild() { # <pkgver> <sha>
    printf 'pkgname=aic8800-fdrv-dkms\npkgver=%s\npkgrel=1\nsha256sums=(%s)\n' "$1" "'$2'"
}
make_pkgbuild 6.5.0 "$SHA" > "$D/PKGBUILD"
printf 'pkgbase = aic8800-fdrv-dkms\n\tpkgver = 6.5.0\n\tpkgrel = 1\n' > "$D/.SRCINFO"

cd "$D"
sh "$ROOT/scripts/publish-aur.sh" "$D/aur.git" 6.5.0 PKGBUILD .SRCINFO
git --git-dir="$D/aur.git" log --format=%s -1 master | grep -qx 'Update to 6.5.0'
git --git-dir="$D/aur.git" show master:PKGBUILD | grep -qx 'pkgver=6.5.0'
echo 'PASS first push (relative paths, tab-indented .SRCINFO)'

sh "$ROOT/scripts/publish-aur.sh" "$D/aur.git" 6.5.0 PKGBUILD .SRCINFO | grep -q 'nothing to push'
[ "$(git --git-dir="$D/aur.git" rev-list --count master)" = 1 ]
echo 'PASS no-change run is a no-op'

make_pkgbuild 6.4.0 "$SHA" > "$D/badver"
if sh "$ROOT/scripts/publish-aur.sh" "$D/aur.git" 6.5.0 badver .SRCINFO 2>/dev/null; then
    echo 'FAIL wrong pkgver accepted' >&2; exit 1
fi
make_pkgbuild 6.5.0 SKIP > "$D/skip"
if sh "$ROOT/scripts/publish-aur.sh" "$D/aur.git" 6.5.0 skip .SRCINFO 2>/dev/null; then
    echo 'FAIL SKIP checksum accepted' >&2; exit 1
fi
[ "$(git --git-dir="$D/aur.git" rev-list --count master)" = 1 ]
echo 'PASS guards reject bad PKGBUILDs without pushing'
