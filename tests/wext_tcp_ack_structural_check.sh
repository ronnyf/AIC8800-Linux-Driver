#!/bin/sh
# #79/#80/#89: kernel-coupled guards and TCP-ACK allocation/teardown order.
set -eu
wext=$1
rx=$2
tcp=$3
tx=$4
main=$5

fn() {
	awk -v f="$1" '
		!p && index($0, f "(") && $0 !~ /;/ { p=1 }
		p { print }
		p && /^}/ { exit }
	' "$2"
}

rate=$(fn aicwf_get_rate "$wext")
test -n "$rate"
echo "$rate" | awk '
	/rwnx_send_get_sta_info_req/ { call=NR }
	/if \(ret\)/ && call { guard=NR }
	/return ret;/ && guard { restore=NR }
	END { exit !(call && guard && restore && call < guard && guard < restore) }
' || { echo "rate query does not return get_sta_info failure" >&2; exit 1; }
test "$(echo "$rate" | grep -c 'aicwf_rate_table_index_valid(')" -eq 1 \
	|| { echo "rate query lacks the legacy table bound" >&2; exit 1; }
test "$(echo "$rate" | grep -c 'aicwf_rate_table_2d_index_valid(')" -eq 2 \
	|| { echo "rate query lacks a two-dimensional table bound" >&2; exit 1; }
test "$(echo "$rate" | grep -c 'return -EINVAL;')" -eq 3 \
	|| { echo "rate query must reject each invalid table index" >&2; exit 1; }

stats=$(fn aicwf_get_wireless_stats "$wext")
test -n "$stats"
echo "$stats" | grep -q 'if (!rwnx_send_get_sta_info_req' \
	|| { echo "wireless stats does not check get_sta_info" >&2; exit 1; }
echo "$stats" | awk '
	/if \(!rwnx_send_get_sta_info_req/ { guard=NR }
	/tmp_level = cfm.rssi/ { rssi=NR }
	END { exit !(guard && rssi && guard < rssi) }
' || { echo "wireless stats uses cfm.rssi without the success guard" >&2; exit 1; }

set_scan=$(fn aicwf_set_scan "$wext")
test -n "$set_scan"
echo "$set_scan" | grep -q 'request = vzalloc(struct_size(request, channels,' \
	|| { echo "WEXT scan request is not sized for its channels" >&2; exit 1; }
echo "$set_scan" | grep -q 'rwnx_hw->support_freqs_number' \
	|| { echo "WEXT scan allocation uses the wrong channel count" >&2; exit 1; }
echo "$set_scan" | grep -q 'if (!request)' \
	|| { echo "WEXT scan request allocation has no NULL check" >&2; exit 1; }
echo "$set_scan" | grep -q 'request->ssids = NULL;' \
	|| { echo "WEXT scan request SSIDs are not initialized" >&2; exit 1; }
echo "$set_scan" | awk '
	/rwnx_send_scanu_req/ { send=NR }
	/goto err_free_request;/ && send && !cleanup { cleanup=NR }
	END { exit !(send && cleanup && send < cleanup) }
' || { echo "WEXT scan send error does not use cleanup" >&2; exit 1; }
echo "$set_scan" | awk '
	/err_free_request:/ { err=NR }
	/kfree\(request->ssids\)/ { ssids=NR }
	/vfree\(request\)/ { release=NR }
	/rwnx_hw->wext_scan = 0;/ && err { reset=NR }
	END { exit !(err && ssids && release && reset && err < ssids && ssids < release && release < reset) }
' || { echo "WEXT scan error cleanup is incomplete or unordered" >&2; exit 1; }
if echo "$set_scan" | grep -q 'scan_request = NULL;'; then
	echo "WEXT scan error path clears a foreign scan request" >&2
	exit 1
fi

echo "$set_scan" | awk '
	/msleep\(150\)/ { sleep=NR }
	/scan_request->wdev/ { owner=NR }
	/return -EBUSY/ { busy=NR }
	END { exit !(sleep && owner && busy && sleep < owner && owner < busy) }
' || { echo "WEXT scan does not reject a cfg80211 owner after cancel" >&2; exit 1; }

scan_done=$(fn rwnx_rx_scanu_start_cfm "$rx")
test -n "$scan_done"
echo "$scan_done" | grep -q 'aicwf_scan_request_owner' \
	|| { echo "scan-done does not select an owner" >&2; exit 1; }
echo "$scan_done" | grep -q 'scan_owner == AICWF_SCAN_REQUEST_CFG80211' \
	|| { echo "scan-done lacks the cfg80211 owner branch" >&2; exit 1; }
echo "$scan_done" | grep -q 'scan_owner == AICWF_SCAN_REQUEST_WEXT' \
	|| { echo "scan-done lacks the WEXT owner branch" >&2; exit 1; }
echo "$scan_done" | grep -q 'kfree(rwnx_hw->scan_request->ssids);' \
	|| { echo "scan-done does not free WEXT SSIDs" >&2; exit 1; }

alloc=$(fn intf_tcp_alloc_msg "$tcp")
test -n "$alloc"
echo "$alloc" | grep -q 'kzalloc(sizeof(\*msg), GFP_ATOMIC)' \
	|| { echo "TCP-ACK allocation size is not tied to msg" >&2; exit 1; }
if echo "$alloc" | grep -q 'memset(msg'; then
	echo "TCP-ACK allocation can memset a NULL pointer" >&2
	exit 1
fi
echo "$alloc" | grep -q 'if (!msg)' \
	|| { echo "TCP-ACK allocation has no failure guard" >&2; exit 1; }
echo "$alloc" | grep -q 'return NULL;' \
	|| { echo "TCP-ACK allocation does not return on failure" >&2; exit 1; }

deinit=$(fn tcp_ack_deinit "$tcp")
test -n "$deinit"
echo "$deinit" | awk '
	/atomic_set\(&ack_m->enable, 0\)/ { disabled=NR }
	/synchronize_net\(\)/ { sync=NR }
	/for \(i = 0; i < TCP_ACK_NUM;/ { loop=NR }
	/del_timer_sync/ { timer=NR }
	/write_seqlock_bh/ { lock=NR }
	/ack_m->ack_info\[i\].msgbuf = NULL/ { clear=NR }
	/intf_tcp_drop_msg/ { drop=NR }
	END {
		exit !(disabled && sync && loop && timer && lock && clear && drop &&
		       disabled < sync && sync < loop && loop < timer &&
		       timer < lock && lock < clear && clear < drop)
	}
' || { echo "TCP-ACK deinit ordering is unsafe" >&2; exit 1; }

xmit=$(fn rwnx_start_xmit "$tx")
test -n "$xmit"
echo "$xmit" | awk '
	/msgbuf=intf_tcp_alloc_msg/ { alloc=NR }
	/if \(msgbuf\)/ { guard=NR }
	/msgbuf->rwnx_vif/ { use=NR }
	END { exit !(alloc && guard && use && alloc < guard && guard < use) }
' || { echo "TCP-ACK xmit uses msgbuf without a NULL guard" >&2; exit 1; }

deinit_main=$(awk '/^void rwnx_cfg80211_deinit\(/ { p=1 } p { print } p && /rwnx_wdev_unregister\(rwnx_hw\)/ { exit }' "$main")
test -n "$deinit_main"
echo "$deinit_main" | awk '
	/tcp_ack_deinit\(rwnx_hw\)/ { deinit=NR }
	/rwnx_wdev_unregister\(rwnx_hw\)/ { unreg=NR }
	END { exit !(deinit && unreg && deinit < unreg) }
' || { echo "TCP-ACK deinit must precede netdev unregister" >&2; exit 1; }

echo "WEXT/TCP-ACK structural check ok"
