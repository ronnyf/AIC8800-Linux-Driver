#!/bin/sh
# usage: publish-aur.sh <aur-repo-url> <version> <PKGBUILD> <SRCINFO>
# Pushes the release PKGBUILD/.SRCINFO to the AUR package git repo.
# <version> is the full release version (pkgver[-pkgrel]); the PKGBUILD's
# pkgver must match its pkgver part and its sha256sums must be a real
# digest, not SKIP. Idempotent: a no-change run pushes nothing.
set -eu
URL=$1 VERSION=$2 PKGBUILD=$3 SRCINFO=$4

PKGVER=${VERSION%%-*}
grep -qx "pkgver=${PKGVER}" "$PKGBUILD" \
    || { echo "ERROR: PKGBUILD pkgver does not match ${PKGVER}" >&2; exit 1; }
grep -qE "^sha256sums=\('[0-9a-f]{64}'\)$" "$PKGBUILD" \
    || { echo "ERROR: PKGBUILD sha256sums is not a real digest" >&2; exit 1; }
grep -q "^pkgver = ${PKGVER}$" "$SRCINFO" \
    || { echo "ERROR: .SRCINFO pkgver does not match ${PKGVER}" >&2; exit 1; }

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
# Cloning a new (empty) AUR repo warns but succeeds; there is no HEAD yet.
git clone --quiet "$URL" "$WORK/aur" 2>/dev/null || git init --quiet "$WORK/aur"
cd "$WORK/aur"
# Branch from the pushed master when it exists; a fresh AUR repo has none.
git checkout -q -B master origin/master 2>/dev/null \
    || git checkout -q --orphan master
git config user.name "Ronny F."
git config user.email "ronnyf@icloud.com"
cp "$PKGBUILD" PKGBUILD
cp "$SRCINFO" .SRCINFO
git add PKGBUILD .SRCINFO
if git diff --cached --quiet; then
    echo "AUR already at ${VERSION}, nothing to push"
    exit 0
fi
git commit --quiet -m "Update to ${VERSION}"
git push --quiet origin HEAD:master
echo "Pushed ${VERSION} to $URL"
