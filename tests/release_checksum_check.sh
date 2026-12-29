#!/bin/sh
# #144 review: committed PKGBUILD must keep a SKIP placeholder,
# release.yml must patch in a 64-hex hash and fail if the sed misses,
# makepkg must not skip checksums, every uses: must be a 40-hex SHA
# with a version comment, and the signing-job image must be
# digest-pinned.
set -eu
root=$1
grep -q "^sha256sums=('SKIP')" "$root/PKGBUILD" \
	|| { echo "PKGBUILD placeholder is not SKIP" >&2; exit 1; }
awk '/grep -qE/ && /sha256sums/ && /\[0-9a-f\]\{64\}/ {found=1} END {exit !found}' \
	"$root/.github/workflows/release.yml" \
	|| { echo "release.yml lacks the sha256 guard grep" >&2; exit 1; }
if grep -q -- "--skipchecksums" "$root/.github/workflows/release.yml"; then
	echo "release.yml still skips checksums" >&2; exit 1
fi
if grep -q "upload-pages-artifact@56afc609e74202658d3ffba0e8f6dda462b719fa" "$root/.github/workflows/pacman-repo.yml"; then
	echo "upload-pages-artifact still v3 (mutable inner upload-artifact)" >&2; exit 1
fi
grep -q "upload-pages-artifact@7b1f4a764d45c48632c6b24a0339c27f5614fb0b" "$root/.github/workflows/pacman-repo.yml" \
	|| { echo "upload-pages-artifact v4 pin missing" >&2; exit 1; }
grep -q "archlinux:base@sha256:" "$root/.github/workflows/pacman-repo.yml" \
	|| { echo "archlinux:base not digest-pinned in pacman-repo.yml" >&2; exit 1; }
if grep -q " archlinux:base " "$root/.github/workflows/pacman-repo.yml" || \
   grep -q " archlinux:base$" "$root/.github/workflows/pacman-repo.yml" || \
   grep -q -- "-w /repo archlinux:base " "$root/.github/workflows/pacman-repo.yml"; then
	echo "unpinned archlinux:base remains in pacman-repo.yml" >&2; exit 1
fi
for wf in "$root"/.github/workflows/*.yml; do
	grep "uses:" "$wf" > "$wf.uses.tmp" || true
	while IFS= read -r line; do
		case "$line" in
		*uses:\ ./*) continue ;; # local reusable workflow
		esac
		if ! echo "$line" | grep -qE 'uses: [^@]+@[0-9a-f]{40} # v[0-9]'; then
			rm -f "$wf.uses.tmp"
			echo "$wf: unpinned or unlabelled uses: $line" >&2; exit 1
		fi
	done < "$wf.uses.tmp"
	rm -f "$wf.uses.tmp"
done
echo "release checksum/pin check ok"
