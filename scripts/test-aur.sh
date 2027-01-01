#!/bin/sh
# publish-aur.sh against a local bare repo. No network, no AUR account.
set -eu
cd "$(dirname "$0")/.."
D=$(mktemp -d)
trap 'rm -rf "$D"' EXIT

git init --quiet --bare "$D/aur.git"
SHA=$(printf 'x' | sha256sum | awk '{print $1}')
make_pkgbuild() { # <pkgver> <sha>
    printf 'pkgname=aic8800-fdrv-dkms\npkgver=%s\npkgrel=1\nsha256sums=(%s)\n' "$1" "'$2'"
}
make_pkgbuild 6.5.0 "$SHA" > "$D/PKGBUILD"
printf 'pkgname = aic8800-fdrv-dkms\npkgver = 6.5.0\npkgrel = 1\n' > "$D/.SRCINFO"

sh scripts/publish-aur.sh "$D/aur.git" 6.5.0 "$D/PKGBUILD" "$D/.SRCINFO"
git --git-dir="$D/aur.git" log --format=%s -1 master | grep -qx 'Update to 6.5.0'
git --git-dir="$D/aur.git" show master:PKGBUILD | grep -qx 'pkgver=6.5.0'
echo 'PASS first push'

# Idempotent: same files again push nothing and do not add a commit.
sh scripts/publish-aur.sh "$D/aur.git" 6.5.0 "$D/PKGBUILD" "$D/.SRCINFO" | grep -q 'nothing to push'
[ "$(git --git-dir="$D/aur.git" rev-list --count master)" = 1 ]
echo 'PASS no-change run is a no-op'

# Guards: wrong pkgver and SKIP checksum must fail before any push.
make_pkgbuild 6.4.0 "$SHA" > "$D/badver"
if sh scripts/publish-aur.sh "$D/aur.git" 6.5.0 "$D/badver" "$D/.SRCINFO" 2>/dev/null; then
    echo 'FAIL wrong pkgver accepted' >&2; exit 1
fi
make_pkgbuild 6.5.0 SKIP > "$D/skip"
if sh scripts/publish-aur.sh "$D/aur.git" 6.5.0 "$D/skip" "$D/.SRCINFO" 2>/dev/null; then
    echo 'FAIL SKIP checksum accepted' >&2; exit 1
fi
[ "$(git --git-dir="$D/aur.git" rev-list --count master)" = 1 ]
echo 'PASS guards reject bad PKGBUILDs without pushing'
