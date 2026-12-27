#!/usr/bin/env bash
# Trust repo key, download driver package with strict SigLevel. Run in fresh archlinux:base.
# Usage: pacman-smoke.sh <keyfile> <server> <reponame> <key-fpr>
set -euo pipefail

KEYFILE=$1
SERVER=$2
REPO_NAME=$3
KEY_FPR=$4

# --lsign-key needs a local secret key
pacman-key --init
pacman-key --add - < "$KEYFILE"   # stdin form, as documented
pacman-key --lsign-key "$KEY_FPR"

printf '[%s]\nSigLevel = Required DatabaseRequired\nServer = %s\n' "$REPO_NAME" "$SERVER" >> /etc/pacman.conf
pacman -Sy --noconfirm
pacman -Si "${REPO_NAME}/aic8800-fdrv-dkms" | head -n 8

# -Sw verifies the package signature
mkdir -p /tmp/cache
pacman -Sw --noconfirm --cachedir /tmp/cache "${REPO_NAME}/aic8800-fdrv-dkms"
ls -l /tmp/cache/*.pkg.tar.*
