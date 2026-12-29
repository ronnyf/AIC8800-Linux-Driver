#!/bin/sh
# #137: in apm_staloss_work_process, the vif_table read and sta_4a
# clear must sit between spin_lock_bh(cb_lock) and its unlock.
set -eu
file=$1
start=$(grep -n "apm_staloss_work_process" "$file" | head -1 | cut -d: -f1)
find_after() { # needle, first line
	awk -v s="$2" -v n="$1" 'NR > s && index($0, n) { print NR; exit }' "$file"
}
lock=$(find_after 'spin_lock_bh(&rwnx_hw->cb_lock)' "$start")
unlock=$(find_after 'spin_unlock_bh(&rwnx_hw->cb_lock)' "$lock")
lookup=$(find_after 'vif_table[cur->vlan_idx]' "$lock")
clear=$(find_after 'sta_4a = NULL' "$lock")
test -n "$lock" && test -n "$unlock" && test -n "$lookup" && test -n "$clear"
test "$lock" -lt "$lookup" && test "$lookup" -lt "$unlock"
test "$lock" -lt "$clear" && test "$clear" -lt "$unlock"
echo "staloss lock check ok (lock=$lock lookup=$lookup clear=$clear unlock=$unlock)"
