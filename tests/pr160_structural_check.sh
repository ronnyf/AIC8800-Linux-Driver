#!/bin/sh
# PR #160 / thread 88: tier-4 structural checks. The kernel-coupled
# rwnx_main.c/rwnx_cmds.c paths have no host helper or cfg80211/netdev mock;
# these checks cover the exact guards, detach/restore and early-error frees.
set -eu

driver_dir=$1
main=$driver_dir/rwnx_main.c
cmds=$driver_dir/rwnx_cmds.c
msg_tx=$driver_dir/rwnx_msg_tx.c
helper=$driver_dir/rwnx_lifecycle_helper.h

body() {
	awk -v name="$1" '
		!p && index($0, name "(") && $0 !~ /;/ { p=1 }
		p { print }
		p && /^}/ { exit }
	' "$2"
}

need() {
	printf '%s\n' "$1" | grep -F "$2" >/dev/null || {
		echo "$3: missing $2" >&2
		exit 1
	}
}

# Each early-error NULL assignment must immediately follow its one free.
check_early_errors() {
	printf '%s\n' "$1" | awk -v expected="$2" '
		/cmd->a2e_msg = NULL;/ {
			if (previous !~ /kfree\(cmd->a2e_msg\);/) exit 1
			n++
		}
		{ previous=$0 }
		END { if (n != expected) exit 1 }
	' || {
		echo "$3: early-error free/NULL mismatch" >&2
		exit 1
	}
}

stop=$(body rwnx_cfgp2p_stop_p2p_device "$main")
test -n "$stop"
need "$stop" 'roc_elem && roc_elem->wdev == &rwnx_vif->wdev' stop_p2p_device
need "$stop" 'rwnx_hw->roc_elem = NULL;' stop_p2p_device
need "$stop" 'rwnx_roc_end(rwnx_hw, roc_elem);' stop_p2p_device

connect=$(body rwnx_cfg80211_connect "$main")
test -n "$connect"
need "$connect" 'struct rwnx_connect_state prev = {' connect
need "$connect" 'rwnx_connect_error_restore(&prev,' connect
need "$connect" 'restored.is_roam' connect
need "$connect" 'restored.drv_conn_state' connect
need "$connect" 'restored.p2p_connected' connect
echo "$connect" | awk '
	/rwnx_set_conn_state/ { state=NR }
	/return -EBUSY;/ && !state && !entry { entry=NR }
	END { exit !(entry && entry < state) }
' || { echo 'connect: entry busy must return -EBUSY' >&2; exit 1; }
echo "$connect" | awk '
	/rwnx_set_conn_state/ { state=1 }
	/goto error;/ { gaps++ }
	/rwnx_connect_error_restore/ { restore=1 }
	state && /return/ && $0 !~ /return 0;/ && $0 !~ /return error;/ { bad=1 }
	END { exit bad || !state || gaps != 3 || !restore }
' || { echo 'connect: an error exit bypasses state restoration' >&2; exit 1; }

disconnect=$(body rwnx_cfg80211_disconnect "$main")
test -n "$disconnect"
need "$disconnect" 'int prev_state = atomic_read(&rwnx_vif->drv_conn_state);' disconnect
need "$disconnect" 'if (error)' disconnect
need "$disconnect" 'rwnx_set_conn_state(&rwnx_vif->drv_conn_state, prev_state);' disconnect

change=$(body rwnx_cfg80211_change_iface "$main")
test -n "$change"
need "$change" 'netif_running(dev) && vif->vif_index == RWNX_INVALID_VIF' change_iface
need "$change" 'return -ENETDOWN;' change_iface
need "$change" 'rwnx_iface_add_if_result(&before,' change_iface
need "$change" 'false, RWNX_INVALID_VIF' change_iface
need "$change" 'true, RWNX_INVALID_VIF' change_iface
need "$change" 'vif->up = next.up;' change_iface
test "$(echo "$change" | grep -c 'vif->vif_index = next.vif_index;')" -eq 2 \
	|| { echo 'change_iface: both add-if outcomes must assign vif_index' >&2; exit 1; }
need "$change" 'vif->rwnx_hw->monitor_vif = next.monitor_vif;' change_iface
echo "$change" | awk '
	/rwnx_send_add_if\(/ { add=NR }
	/dev->netdev_ops = &rwnx_netdev_ops;/ && !ops { ops=NR }
	END { exit !(add && ops && add < ops) }
' || { echo 'change_iface: netdev_ops committed before add_if' >&2; exit 1; }
echo "$change" | awk '
	/rwnx_send_add_if\(/ { add=NR }
	/vif->wdev.iftype = type;/ && !add { early=1 }
	END { exit early || !add }
' || { echo 'change_iface: type committed before add_if' >&2; exit 1; }

scan=$(body rwnx_cfg80211_scan "$main")
test -n "$scan"
need "$scan" 'rwnx_hw->scan_request = NULL;' scan
need "$scan" 'rwnx_hw->scanning = 0;' scan

scan_req=$(body rwnx_send_scanu_req "$msg_tx")
test -n "$scan_req"
echo "$scan_req" | awk '
	/rwnx_send_msg\(rwnx_hw, ie_req/ { send=NR }
	/ie_req = NULL;/ && send && !clear { clear=NR }
	END { exit !(send && clear && send < clear) }
' || { echo 'scan_req: ie_req ownership is not cleared after send' >&2; exit 1; }
need "$scan_req" 'rwnx_hw->scanning = 0;' scan_req

start_ap=$(body rwnx_cfg80211_start_ap "$main")
test -n "$start_ap"
need "$start_ap" 'if (!rwnx_vif_idx_valid(rwnx_hw, rwnx_vif->vif_index))' start_ap
need "$start_ap" 'return -ENETDOWN;' start_ap

mgmt=$(body rwnx_cfg80211_mgmt_tx "$main")
test -n "$mgmt"
need "$mgmt" 'if (!rwnx_vif_idx_valid(rwnx_hw, rwnx_vif->vif_index))' mgmt_tx
need "$mgmt" 'return -ENETDOWN;' mgmt_tx

close=$(body rwnx_close "$main")
test -n "$close"
need "$close" 'bool bus_down = false;' close
need "$close" 'bus_down = bus_if->state == BUS_DOWN_ST ||' close
need "$close" 'while (!bus_down &&' close
need "$close" 'if (bus_down) {' close
need "$close" 'rwnx_set_conn_state(&rwnx_vif->drv_conn_state, RWNX_DRV_STATUS_DISCONNECTED);' close
test "$(echo "$close" | grep -c 'if (fw_vif)')" -eq 2 \
	|| { echo 'close: invalid vif must guard remove_if and vif_table' >&2; exit 1; }
echo "$close" | awk '
	/rwnx_send_scanu_cancel_req/ { cancel=1 }
	cancel && /return ret;/ { bad=1 }
	END { exit bad || !cancel }
' || { echo 'close: scan-cancel failure returns early' >&2; exit 1; }

del=$(body rwnx_cfg80211_del_iface "$main")
test -n "$del"
echo "$del" | awk '
	/rwnx_cfgp2p_stop_p2p_device\(wiphy, wdev\)/ && !stop { stop=NR; branch=1 }
	/cfg80211_unregister_wdev\(wdev\)/ && branch && !unreg { unreg=NR }
	/rwnx_p2p_dev_vif_clear\(rwnx_hw, rwnx_vif\)/ && branch && !clear { clear=NR }
	/return 0;/ && branch { branch=0 }
	END { exit !(stop && unreg && clear && stop < unreg && unreg < clear) }
' || { echo 'del_iface: P2P cleanup/unregister/clear order is wrong' >&2; exit 1; }
clear_fn=$(body rwnx_p2p_dev_vif_clear "$main")
test -n "$clear_fn"
need "$clear_fn" 'rwnx_hw->p2p_dev_vif = NULL;' clear_fn
if grep -q 'vif_started' "$helper"; then
	echo 'lifecycle helper must not read or write vif_started' >&2
	exit 1
fi

timeout=$(body aicwf_p2p_alive_timeout "$main")
test -n "$timeout"
need "$timeout" 'if (!rwnx_vif || !rwnx_vif->up)' timeout
need "$timeout" 'return;' timeout

init=$(awk '/^int rwnx_cfg80211_init\(/ { p=1 } p { print } p && /timer_setup\(&rwnx_hw->p2p_alive_timer/ { exit }' "$main")
test -n "$init"
need "$init" 'timer_setup(&rwnx_hw->p2p_alive_timer' init

deinit=$(body rwnx_cfg80211_deinit "$main")
test -n "$deinit"
echo "$deinit" | awk '
	/wiphy_unregister\(/ { unreg=NR }
	/del_timer_sync\(&rwnx_hw->p2p_alive_timer\)/ { sync=NR }
	END { exit !(unreg && sync && unreg < sync) }
' || { echo 'deinit: P2P timer sync must follow wiphy_unregister' >&2; exit 1; }

cqm=$(body rwnx_cfg80211_set_cqm_rssi_config "$main")
test -n "$cqm"
need "$cqm" '!rwnx_vif_idx_valid(rwnx_hw, rwnx_vif->vif_index)' cqm_rssi
need "$cqm" 'return -ENETDOWN;' cqm_rssi

force_defer=$(body cmd_mgr_queue_force_defer "$cmds")
queue=$(body cmd_mgr_queue "$cmds")
test -n "$force_defer"
test -n "$queue"
check_early_errors "$force_defer" 2 force_defer
check_early_errors "$queue" 3 cmd_mgr_queue

echo "PR #160 structural checks ok"
