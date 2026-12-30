#!/bin/sh
# #151: USB teardown / RCU ordering (#95 #97 #117) and single-dongle guard.
set -eu
d=$1; usb=$d/aicwf_usb.c; main=$d/rwnx_main.c; txrx=$d/aicwf_txrxif.c

fn() { # function file
	awk -v f="$1" '$0 ~ "^(static )?[a-z].* " f "\\(" && !/;/ {p=1} p {print} p && /^}/ {exit}' "$2" | sed -e 's://.*$::' -e 's:/\*.*\*/::g'
}
fail() { echo "$*" >&2; exit 1; }

if grep -rq aicwf_deinit_sem "$d"; then fail "aicwf_deinit_sem still present"; fi

fn aicwf_usb_tx_process "$usb" | grep -A1 "usb_anchor_urb(usb_buf->urb, &usb_dev->tx_submitted);" \
	| grep -q "usb_submit_urb(usb_buf->urb" || fail "tx urb not anchored before submit"

fn aicwf_usb_cancel_all_urbs_ "$usb" | grep -q "usb_kill_anchored_urbs(&usb_dev->tx_submitted);" \
	|| fail "tx_submitted not killed in cancel_all_urbs_"

b=$(fn rwnx_cfg80211_del_iface "$main")
test "$(echo "$b" | grep -c "synchronize_rcu();")" -eq 2 || fail "del_iface needs 2 synchronize_rcu"
echo "$b" | awk '/list_del_rcu/ {d=1; n++} d && /synchronize_rcu/ {s=1} /ndev = NULL/ {if (d && !s) bad=1; d=s=0} END {exit bad || n != 2}' \
	|| fail "del_iface clears ndev before synchronize_rcu"

fn rwnx_cfg80211_deinit "$main" | awk '/usbdev->rwnx_hw = NULL/ {n=1} /wiphy_free/ && !w {w=1; ok=n} END {exit !ok}' \
	|| fail "usbdev->rwnx_hw not cleared before wiphy_free"

fn aicwf_usb_probe "$usb" | awk '/if \(g_rwnx_plat\)/ {g=1} /return -EBUSY/ && g && !a {ok=1} /kzalloc/ {a=1} END {exit !(ok && a)}' \
	|| fail "probe lacks g_rwnx_plat -EBUSY guard before alloc"

for f in aicwf_usb_disconnect aicwf_usb_probe; do
	fn $f "$usb" | awk '/aicwf_bus_deinit\(/ {b=1} b && /aicwf_usb_free_plat\(usb_dev\);/ {ok=1} END {exit !ok}' \
		|| fail "$f: no aicwf_usb_free_plat after aicwf_bus_deinit"
done

fn aicwf_usb_exit "$usb" | awk '/mutex_lock\(&aicwf_usb_deinit_mutex\);/ {l=1} l && /rwnx_platform_deinit\(/ {p=1} p && /mutex_unlock\(&aicwf_usb_deinit_mutex\);/ {u=1} /usb_deregister\(/ {ok=u} END {exit !ok}' \
	|| fail "exit: platform_deinit not under mutex, or unlock after usb_deregister"
fn aicwf_usb_disconnect "$usb" | awk '/mutex_lock\(&aicwf_usb_deinit_mutex\);/ {l=1} l && /aicwf_bus_deinit\(/ {b=1} b && /mutex_unlock\(&aicwf_usb_deinit_mutex\);/ {ok=1} END {exit !ok}' \
	|| fail "disconnect: bus_deinit not under mutex"
fn aicwf_usb_tx_complete "$usb" | awk '/if \(!usb_dev->rwnx_hw\)/ {g=1} /return;/ && g {r=1} /usb_txc_sta_flowctrl\(/ {ok=r} END {exit !ok}' \
	|| fail "tx_complete: no rwnx_hw NULL guard before flowctrl"

fn aicwf_bus_deinit "$txrx" | awk '/aicwf_rx_deinit\(usb->rx_priv\)/ {r=1} r && /usb->rx_priv = NULL;/ {ok=1} END {exit !ok}' \
	|| fail "bus_deinit: rx_priv not cleared after aicwf_rx_deinit"
b=$(fn aicwf_bus_init "$txrx")
echo "$b" | grep -q "^fail:" || fail "bus_init: fail label missing"
if echo "$b" | grep -q "aicwf_bus_deinit("; then fail "bus_init: calls aicwf_bus_deinit (probe deinits again)"; fi

echo "usb teardown check ok"
