#!/bin/sh
# #79/#80/#89: kernel-coupled guards and TCP-ACK allocation/teardown order.
set -eu
wext=$1
rx=$2
tcp=$3

fn() {
	awk -v f="$1" '
		!p && index($0, f "(") && $0 !~ /;/ { p=1 }
		p { print }
		p && /^}/ { exit }
	' "$2"
}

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

alloc=$(fn intf_tcp_alloc_msg "$tcp")
test -n "$alloc"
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
	/ack_m->ack_info\[i\].msgbuf = NULL/ { clear=NR }
	/intf_tcp_drop_msg/ { drop=NR }
	END {
		exit !(disabled && sync && loop && timer && clear && drop &&
		       disabled < sync && sync < loop && loop < timer &&
		       timer < clear && clear < drop)
	}
' || { echo "TCP-ACK deinit ordering is unsafe" >&2; exit 1; }

echo "WEXT/TCP-ACK structural check ok"
