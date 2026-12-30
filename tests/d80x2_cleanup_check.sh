#!/bin/sh
set -eu

loadfw=$1
d80x2=$loadfw/aic_compat_8800d80x2.c
d80=$loadfw/aic_compat_8800d80.c
usb=$loadfw/aicwf_usb.c

fn() {
	awk -v f="$1" '$0 ~ "^(static )?[a-z].* " f "\\(" && !/;/ {p=1} p {print} p && /^}/ {exit}' "$2" |
		sed -e 's://.*$::' -e 's:/\*.*\*/::g'
}

fail() { echo "$*" >&2; exit 1; }

body=$(fn aicfw_download_fw_8800d80x2 "$d80x2")
echo "$body" | grep -q 'return aicbt_patch_table_cleanup(&head, ret, aicbt_d80x2_free_cb);' \
	|| fail 'D80X2 does not use the cleanup helper'
echo "$body" | awk '
	/aicbt_patch_table_load\(usb_dev, head\)/ {
		loads++
		getline
		if ($0 !~ /head = NULL;/) bad=1
	}
	END { exit bad || loads != 4 }
' || fail 'patch-table load must clear head after consumption'

echo "$body" | awk '
	/testmode ?==|else|aicbt_patch_table_alloc\(/ { live = 1 }
	/aicbt_patch_table_load\(usb_dev, head\)/ { live = 0 }
	/^out:/ { exit }
	live && /^[ \t]*return[ \t(;]/ { bad = 1 }
	END { exit bad }
' || fail 'early exit leaks patch table'

pairing=$(fn aicfw_download_fw_8800 "$usb")
test -n "$pairing" || fail 'aicfw_download_fw_8800 not found'
echo "$pairing" | grep -Fq 'kmalloc(sizeof(uint32_t) * AICWF_PAIRING_IDS_MAX, GFP_KERNEL)' \
	|| fail 'pairing-ID allocation size is not capped'
echo "$pairing" | grep -Fq 'if (!paring_ids)' \
	|| fail 'pairing-ID allocation NULL check is missing'
echo "$pairing" | grep -Fq 'AICWF_PAIRING_IDS_MAX);' \
	|| fail 'pairing-ID parser capacity is not capped'
echo "$pairing" | grep -Fq 'if (!paring_id_num && paringid[0])' \
	|| fail 'nonempty invalid pairing input is not detected'
printf '%s\n' "$pairing" | grep -Fq 'AICWFDBG(LOGERROR, "invalid pairing IDs\n");' \
	|| fail 'invalid pairing input is not logged'
echo "$pairing" | awk '
	/aicbt_ble_wakeup_alloc_result\(wakeup_param\)/ { alloc=NR }
	/if \(alloc_ret\)/ && alloc && !guard { guard=NR }
	/return alloc_ret;/ && guard && !ret { ret=NR }
	END { exit !(alloc && guard && ret && alloc < guard && guard < ret) }
' || fail 'BLE allocation result is not checked'

for f in "$d80x2" "$d80" "$usb"; do
	grep -q 'aicbt_ble_wakeup_alloc_result(wakeup_param)' "$f" \
		|| fail "$f: BLE allocation check is not using the helper"
	grep -q 'aicbt_ble_wakeup_word_count(sizeof(struct ble_wakeup_param_t))' "$f" \
		|| fail "$f: BLE write bound is not using the helper"
	if grep -q 'ble_wakeup_param_t)/4 *+ *1' "$f"; then
		fail "$f: BLE write bound still reads one word past the buffer"
	fi
done

echo 'D80/D80X2 cleanup and BLE checks ok'
