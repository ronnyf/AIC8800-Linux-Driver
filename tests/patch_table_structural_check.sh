#!/bin/sh
set -eu

fdrv=$1
aic_load_fw=$2
dc=$fdrv/aicwf_compat_8800dc.c
bt=$aic_load_fw/aicbluetooth.c

fail() { echo "$*" >&2; exit 1; }

grep -q 'return aic_dc_patch_load(dst, size, &ops);' "$dc" \
	|| fail 'DC loader does not use the tested helper'
grep -q '.release = aic_dc_release_cb' "$dc" \
	|| fail 'DC release callback is not wired'
grep -q 'return aicbt_patch_table_load_entries(_head, &ops);' "$bt" \
	|| fail 'BT loader does not use the tested helper'
for callback in write free btmode version poweroff; do
	grep -q ".$callback = aicbt_${callback}_cb" "$bt" \
		|| fail "BT $callback callback is not wired"
done
grep -B2 -A1 'fw_patch_table download complete' "$bt" | grep -q 'if (!ret)' \
	|| fail 'patch-table success log is not guarded by ret'

echo 'patch-table structural checks ok'
