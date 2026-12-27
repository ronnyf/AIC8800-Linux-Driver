#!/usr/bin/env bash
# Run pacman-repo.yml steps locally with throwaway keys. Needs Docker, gpg.
set -uo pipefail
SRC=$(cd "$(dirname "$0")/.." && pwd)

docker info >/dev/null 2>&1 || { echo "ABORT: no docker access"; exit 2; }
# short path for gpg-agent socket; pwd -P for Docker mounts on macOS
D=$(cd "$(mktemp -d /tmp/pacrepo.XXXXXX)" && pwd -P) || exit 2
export DOCKER_DEFAULT_PLATFORM=linux/amd64 GNUPGHOME="$D/g" REPO_NAME=aic8800
trap 'gpgconf --kill all; rm -rf "$D"' EXIT
mkdir -m 700 "$GNUPGHOME"
mkdir -p "$D/scripts" "$D/repo/x86_64"
cp "$SRC/scripts/pacman-smoke.sh" "$D/scripts/"
cd "$D" || exit 2

FAIL=0 RESULTS=
# annotations: CI logs are not always readable
note() { [ -z "${GITHUB_ACTIONS:-}" ] || echo "::$1 title=pacman test::$2"; }
ok()  { echo "PASS $1"; RESULTS+="PASS $1; "; }
bad() {
  echo "FAIL $1"; FAIL=1; RESULTS+="FAIL $1; "; tail -n 15 log
  note error "$1: $(tail -n 6 log | tr '\n' ' ')"
}
expect() { local n=$1; shift; if "$@" >log 2>&1; then ok "$n"; else bad "$n"; fi; }
refuse() { # <name> <expected-error-regex> <cmd...>
  local n=$1 pat=$2; shift 2
  if "$@" >log 2>&1; then bad "$n (succeeded)"
  elif grep -qE "$pat" log; then ok "$n"
  else bad "$n (wrong error)"; fi
}
step() { # <step name> <outfile>: extract its run: block
  awk -v n="      - name: $1" '
    $0 == n {f=1; next}
    f && /^      - name:/ {exit}
    f && /^        run: \|/ {r=1; next}
    r {sub(/^          /, ""); print}
  ' "$SRC/.github/workflows/pacman-repo.yml" > "$2"
  [ -s "$2" ] || { echo "ABORT: no run block for step '$1'"; exit 2; }
}

# primary [SC] plus signing subkey
PW='test pass'
G=(gpg --batch --pinentry-mode loopback --passphrase "$PW")
"${G[@]}" --quick-gen-key 'T <t@example.invalid>' ed25519 sign,cert 1y 2>/dev/null
FPR=$(gpg --with-colons --list-keys | awk -F: '/^fpr/{print $10; exit}')
[ -n "$FPR" ] || { echo "ABORT: gpg keygen failed"; exit 2; }
"${G[@]}" --quick-add-key "$FPR" ed25519 sign 1y 2>/dev/null
gpg --armor --export "$FPR" > aic8800-key.asc
SECRET=$("${G[@]}" --armor --export-secret-keys "$FPR")
export KEY_FPR=$FPR

step 'Prepare signing key' prep.sh
refuse 'public key as secret rejected' 'does not decode to a GPG private key' \
  env KEY="$(cat aic8800-key.asc)" PASSPHRASE="$PW" bash -e prep.sh
expect 'private key accepted' env KEY="$SECRET" PASSPHRASE="$PW" bash -e prep.sh
cp -p .signing/key.gpg key.bak; cp -p .signing/pass.txt pass.bak

docker run --rm -v "$D/repo/x86_64:/out" archlinux:base bash -ec '
  cd "$(mktemp -d)"
  for v in 1.0 2.0; do
    printf "pkgname = aic8800-fdrv-dkms\npkgver = %s-1\npkgdesc = t\narch = any\nsize = 0\n" $v > .PKGINFO
    bsdtar --zstd -cf /out/aic8800-fdrv-dkms-$v-1-any.pkg.tar.zst .PKGINFO
  done' >log 2>&1 || bad 'dummy packages'

step 'Build repository database' build.sh
expect 'build and sign offline' bash -e build.sh
if [ -e repo/x86_64/aic8800.db.sig ] && [ ! -e .signing/key.gpg ] && [ ! -e .signing/pass.txt ]; then
  ok 'key files removed'
else
  bad 'key files removed'
fi
SIGNER=$(gpg --status-fd 1 --verify repo/x86_64/aic8800.db.sig repo/x86_64/aic8800.db 2>/dev/null \
  | awk '/VALIDSIG/{print $3}')
[ "$SIGNER" = "$FPR" ] && ok 'signed by primary key' || bad "signer is '$SIGNER'"

cp -p key.bak .signing/key.gpg; cp -p pass.bak .signing/pass.txt
cp -R repo repo.good
sed 's/allow-preset-passphrase\\n//' build.sh > noallow.sh
refuse 'rejected passphrase preset fails' 'passphrase preset failed' bash -e noallow.sh
rm -rf repo; cp -R repo.good repo

# pacman sandbox breaks under amd64 emulation
NOSB="sed -i 's/^\[options\]/[options]\nDisableSandbox/' /etc/pacman.conf"
smoke() { # <repo-dir>
  docker run --rm -v "$1:/repo:ro" -v "$D/aic8800-key.asc:/key.asc:ro" \
    -v "$D/scripts/pacman-smoke.sh:/opt/s.sh:ro" archlinux:base bash -c \
    "$NOSB; bash /opt/s.sh /key.asc file:///repo aic8800 $FPR"
}
REAL=1
for f in db.sig files.sig; do
  [ -f "repo/x86_64/aic8800.$f" ] && [ ! -L "repo/x86_64/aic8800.$f" ] || REAL=0
done
[ "$REAL" = 1 ] && ok 'db.sig and files.sig are real files' || bad 'db.sig/files.sig missing or symlink'
expect 'strict smoke test passes' smoke "$D/repo/x86_64"
cp -R repo/x86_64 nodbsig; rm nodbsig/aic8800.db.sig
refuse 'missing db.sig rejected' "failed retrieving file 'aic8800.db.sig'" smoke "$D/nodbsig"
cp -R repo/x86_64 badpkg
cp badpkg/aic8800-fdrv-dkms-1.0-1-any.pkg.tar.zst.sig badpkg/aic8800-fdrv-dkms-2.0-1-any.pkg.tar.zst.sig
refuse 'wrong package sig rejected' 'invalid or corrupted package' smoke "$D/badpkg"

# user with a saved unsigned db follows the upgrade steps
mkdir unsigned; cp repo/x86_64/*.pkg.tar.zst unsigned/
docker run --rm -v "$D/unsigned:/repo" -w /repo archlinux:base bash -ec '
  repo-add aic8800.db.tar.zst *.pkg.tar.zst
  for l in aic8800.db aic8800.files; do rm $l; cp $l.tar.zst $l; done' >log 2>&1 || bad 'unsigned repo'
cat > upgrade.sh <<EOF
set -e
$NOSB
pacman-key --init
cp -r /unsigned /srv/repo
printf '[aic8800]\nSigLevel = Optional TrustAll\nServer = file:///srv/repo\n' >> /etc/pacman.conf
pacman -Sy --noconfirm
test -f /var/lib/pacman/sync/aic8800.db
sleep 2; cp /signed/* /srv/repo/; touch /srv/repo/*
pacman-key --add - < /key.asc
pacman-key --lsign-key $FPR
sed -i 's/Optional TrustAll/Required DatabaseRequired/' /etc/pacman.conf
pacman -Sy --noconfirm
pacman -Sw --noconfirm aic8800/aic8800-fdrv-dkms
EOF
expect 'saved unsigned db upgrades cleanly' docker run --rm -v "$D/unsigned:/unsigned:ro" \
  -v "$D/repo/x86_64:/signed:ro" -v "$D/aic8800-key.asc:/key.asc:ro" \
  -v "$D/upgrade.sh:/u.sh:ro" archlinux:base bash /u.sh

step 'Collect packages from releases' collect.sh
cat > gh <<'EOF'
#!/bin/bash
case "$2" in
  list) echo v2; echo v1 ;;
  view) [ "$MODE" = viewfail ] && { echo 'gh: rate limit' >&2; exit 1; }
        if [ "$3" = v2 ]; then echo x-2-any.pkg.tar.zst; else echo notes.txt; fi ;;
  download) [ "$MODE" = dlfail ] && { echo 'gh: network' >&2; exit 1; }
            touch repo/x86_64/x-2-any.pkg.tar.zst ;;
esac
EOF
chmod +x gh
collect() {
  docker run --rm -e MODE="$1" -e GITHUB_REPOSITORY=o/r -v "$D/collect.sh:/c.sh:ro" \
    -v "$D/gh:/usr/bin/gh:ro" archlinux:base bash -c 'cd /tmp && bash -e /c.sh'
}
expect 'release without package skipped' collect ok
grep -q 'v1 has no pacman package asset' log || bad 'skip note'
refuse 'release view error fails' 'rate limit' collect viewfail
refuse 'release download error fails' 'network' collect dlfail

# wait loop only, file:// as the served site
step 'Smoke-test the published repository over HTTPS' published.sh
awk '/^set -o pipefail/{exit} {print}' published.sh \
  | sed -e "s|^BASE=.*|BASE=file://$D/site|" -e '/^BASE="\${BASE%/d' \
        -e 's/seq 1 20/seq 1 2/' -e 's/sleep 15/sleep 0/' > wait.sh
mkdir -p site; cp -R repo/x86_64 site/x86_64
expect 'new deployment detected' bash -e wait.sh
echo stale > site/x86_64/aic8800.db.sig
refuse 'stale deployment rejected' 'Repo stale' bash -e wait.sh

# last: expires the test key. Signed while valid, checked after expiry
"${G[@]}" --quick-set-expire "$FPR" seconds=150 2>/dev/null
gpg --armor --export "$FPR" > expiring.asc
EXP=$(gpg --with-colons --list-keys "$FPR" | awk -F: '/^pub:/{print $7; exit}')
sleep 1
"${G[@]}" --quick-set-expire "$FPR" 1y 2>/dev/null
gpg --armor --export "$FPR" > renewed.asc
cat > common.sh <<EOF
$NOSB
pacman-key --init
pacman-key --add - < /key.asc
pacman-key --lsign-key $FPR
printf '[aic8800]\nSigLevel = Required DatabaseRequired\nServer = file:///repo\n' >> /etc/pacman.conf
pacman -Sy --noconfirm && echo SYNCED-WHILE-VALID
sync_ok() { pacman -Syy --noconfirm && echo "\$1"; }
trust() { pacman-key --add - < /renewed.asc; pacman-key --lsign-key $FPR; }
expire() { while [ \$(date +%s) -le $EXP ]; do sleep 5; done; }
EOF
# renewal picked up after expiry
cat > late.sh <<EOF
. /common.sh
expire
sync_ok SYNCED-AFTER-EXPIRY
trust; sync_ok RERUN-OK
pacman-key --delete $FPR; trust; sync_ok DELETE-OK
EOF
# renewal picked up before expiry
cat > early.sh <<EOF
. /common.sh
trust; [ \$(date +%s) -lt $EXP ] && echo RENEWED-IN-TIME
expire
sync_ok RERUN-OK
pacman-key --delete $FPR; trust; sync_ok DELETE-OK
EOF
expiry() { # <script> <log>
  docker run --rm -v "$D/repo/x86_64:/repo:ro" -v "$D/expiring.asc:/key.asc:ro" \
    -v "$D/renewed.asc:/renewed.asc:ro" -v "$D/common.sh:/common.sh:ro" \
    -v "$D/$1:/e.sh:ro" archlinux:base bash /e.sh >"$2" 2>&1
}
expiry late.sh late.log & expiry early.sh early.log & wait
has() { grep -qx "$1" "$2"; }
for w in late early; do
  cp $w.log log
  has SYNCED-WHILE-VALID log || bad "$w: no sync while key valid"
  has DELETE-OK log && ok "$w renewal: delete, add, lsign restores sync" || bad "$w renewal: delete, add, lsign"
  has RERUN-OK log && ok "$w renewal: add, lsign alone works" || echo "NOTE $w renewal: add, lsign alone fails" | tee -a notes
done
has SYNCED-AFTER-EXPIRY late.log && bad 'expiry: sync still works after expiry' || ok 'expired key breaks sync'
has RENEWED-IN-TIME early.log || bad 'early: renewal ran after expiry'
[ -s notes ] && RESULTS+=$(tr '\n' ';' < notes)

note notice "$RESULTS"
echo "FAIL=$FAIL"
exit $FAIL
