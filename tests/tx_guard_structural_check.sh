#!/bin/sh
# Structural checks for TX guard call sites and their locking/version guards.
set -eu
tx=$1; usb=$2; msg=$3; main=$4

fail() { echo "$*" >&2; exit 1; }
fn() {
	awk -v f="$1" '$0 ~ "^(static )?[a-z].* " f "\\(" && !/;/ {p=1} p {print} p && /^}/ {exit}' "$2"
}

test "$(grep -c 'rwnx_tx_dest_valid' "$tx")" -eq 2 \
	|| fail "destination guard must be used at both TX call sites"
grep -q 'rwnx_tx_rate_len(link_sta_params->supported_rates_len,' "$msg" \
	|| fail "supported rates must use the bounded helper"

body=$(fn aicwf_usb_host_tx_cfm_handler "$usb")
test -n "$body" || fail "USB confirmation handler not found"
printf '%s\n' "$body" | awk '
	/spin_lock_bh\(&rwnx_hw->tx_lock\)/ { state=1; next }
	state == 1 && /ret = rwnx_txdatacfm\(/ { state=2; next }
	state == 2 && /spin_unlock_bh\(&rwnx_hw->tx_lock\)/ { ok=1 }
	END { exit !ok }' || fail "TX confirmation is not inside tx_lock"

for name in intf_tx rwnx_start_xmit rwnx_start_mgmt_xmit rwnx_start_monitor_if_xmit; do
	body=$(fn "$name" "$tx")
	test -n "$body" || fail "$name not found"
	printf '%s\n' "$body" | awk '
		/spin_lock_bh\(&rwnx_hw->tx_lock\)/ { state=1; next }
		state == 1 && /if \(txq->idx == TXQ_INACTIVE\)/ { state=2; next }
		state == 2 && /spin_unlock_bh\(&rwnx_hw->tx_lock\)/ { state=3; next }
		state == 3 && /rwnx_txq_queue_skb\(/ { ok=1 }
		END { exit !ok }' || fail "$name lacks locked TXQ re-check"
done

test "$(grep -c '#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 7, 0)' "$main")" -eq 2 \
	|| fail "6.7.0 beacon guards must include the boundary kernel"
if grep -q '#if LINUX_VERSION_CODE > KERNEL_VERSION(6, 7, 0)' "$main"; then
	fail "6.7.0 beacon guard excludes the boundary kernel"
fi

echo "TX guard structural check ok"
