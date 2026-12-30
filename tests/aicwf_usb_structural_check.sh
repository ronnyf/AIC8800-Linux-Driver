#!/bin/sh
# PR #158: probe handoff errnos and command-manager/RX initialization order.
set -eu
usb=$1

fn() { # function file
	awk -v f="$1" '$0 ~ "^(static )?[a-z].* " f "\\(" && !/;/ {p=1} p {print} p && /^}/ {exit}' "$2"
}
fail() { echo "$*" >&2; exit 1; }

probe=$(fn aicwf_usb_probe "$usb")
usb_init=$(fn aicwf_usb_init "$usb")
test -n "$probe" || fail "aicwf_usb_probe not found"
test -n "$usb_init" || fail "aicwf_usb_init not found"

echo "$usb_init" | awk '
	/INIT_WORK\(&usb_dev->rx_urb_work/ { init=NR }
	/aicwf_usb_alloc_rx_urb\(/ { alloc=NR }
	/usb_alloc_urb\(/ { urb=NR }
	END { exit !(init && alloc && urb && init < alloc && init < urb) }
' || fail "rx_urb_work must be initialized before URB allocation"
echo "$usb_init" | grep -A4 'usb_alloc_urb (msg out) failed' | grep -q 'ret = -ENOMEM;' \
	|| fail "URB allocation failure must return -ENOMEM"

echo "$probe" | grep -A8 'if(fw_loaded == 1' | grep -q 'return -ENODEV;' \
	|| fail "runtime-PID probe rejection is not -ENODEV"
echo "$probe" | awk '
	/aic_bt_platform_init\(usb_dev\)/ { p=NR }
	/aicwf_bus_init\(0, dev\)/ { b=NR }
	/aicwf_bus_start\(bus_if\)/ { s=NR }
	END { exit !(p && b && s && p < b && b < s) }
' || fail "platform init must precede bus init and RX start"
echo "$probe" | grep -q 'ret = aicfw_download_fw(usb_dev);' \
	|| fail "firmware download status is not preserved"
echo "$probe" | awk '
	/out_free_bus:/ { out=1 }
	out && /aicwf_probe_errno\(ret,/ { ok=1 }
	END { exit !ok }
' || fail "probe cleanup does not use errno mapping"
echo "$probe" | grep -A4 'aicwf_probe_errno(ret,' | grep -q 'FW_BLE_SCAN_WAKEUP_MODE' \
	|| fail "BLE wakeup mode is not included in handoff mapping"
echo "$probe" | grep -A4 'aicwf_probe_errno(ret,' | grep -q 'FW_BLE_SCAN_AD_FILTER_MODE' \
	|| fail "BLE AD-filter mode is not included in handoff mapping"
echo "$probe" | grep -A5 'rx_priv = aicwf_rx_init' | grep -q 'ret = -ENOMEM;' \
	|| fail "RX init failure must return -ENOMEM"
echo "$probe" | grep -A2 'system_reboot(usb_dev);' | grep -q 'ret = -ENODEV;' \
	|| fail "low-speed reboot must return -ENODEV"
echo "$probe" | grep -A2 'rwnx_send_reboot(usb_dev);' | grep -q 'ret = -ENODEV;' \
	|| fail "firmware reboot must return -ENODEV"

echo "aicwf_usb probe structural check ok"
