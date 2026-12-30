#!/bin/sh
# PR #160 / thread 88: tier-4 structural checks. The kernel-coupled
# rwnx_main.c/rwnx_cmds.c paths have no host helper or cfg80211/netdev mock;
# these checks cover the exact guards, detach/restore and early-error frees.
set -eu

driver_dir=$1
main=$driver_dir/rwnx_main.c
cmds=$driver_dir/rwnx_cmds.c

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
need "$connect" 'bool prev_is_roam = rwnx_vif->sta.is_roam;' connect
need "$connect" 'rwnx_vif->sta.is_roam = prev_is_roam;' connect
need "$connect" 'rwnx_vif->sta.ap ? prev_state :' connect
need "$connect" 'RWNX_DRV_STATUS_DISCONNECTED' connect

change=$(body rwnx_cfg80211_change_iface "$main")
test -n "$change"
need "$change" 'netif_running(dev) && vif->vif_index == RWNX_INVALID_VIF' change_iface
need "$change" 'return -ENETDOWN;' change_iface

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
