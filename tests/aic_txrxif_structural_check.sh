#!/bin/sh
# PR #158: bus teardown and thread-start failure regression checks.
set -eu
txrx=$1
case_name=$2

fn() { # function file
	awk -v f="$1" '$0 ~ "^(static )?[a-z].* " f "\\(" && !/;/ {p=1} p {print} p && /^}/ {exit}' "$2"
}
fail() { echo "$*" >&2; exit 1; }

init=$(fn aicwf_bus_init "$txrx")
deinit=$(fn aicwf_bus_deinit "$txrx")
test -n "$init" && test -n "$deinit" || fail "bus functions not found"

case "$case_name" in
order)
	echo "$deinit" | awk '
	/aicwf_bus_stop\(bus_if\)/ { b=NR }
	/kthread_stop\(bus_if->busrx_thread\)/ { r=NR }
	/aic_bt_platform_deinit\(usbdev\)/ { p=NR }
	END { exit !(b && r && p && b < r && r < p) }
' || fail "bus_stop/busrx stop/platform deinit order is wrong"
	;;
failures)
	# Allocation and the final thread-failure path are the only gotos.
	test "$(echo "$init" | grep -c 'goto fail;')" -eq 2 \
		|| fail "bus init has an early thread-failure goto"
	test "$(echo "$init" | grep -c 'bus_if->bustx_thread  = NULL;')" -eq 1 \
		|| fail "bustx ERR_PTR is not cleared"
	test "$(echo "$init" | grep -c 'bus_if->busrx_thread  = NULL;')" -eq 1 \
		|| fail "busrx ERR_PTR is not cleared"
	echo "$init" | grep -q 'if (ret)' || fail "thread failures do not enter cleanup"
	;;
second-deinit)
	echo "$deinit" | awk '
	/dev_get_drvdata\(dev\)/ { get=NR }
	/if \(!bus_if\)/ { missing=NR }
	/dev_set_drvdata\(dev, NULL\)/ { clear=NR }
	END { exit !(get && missing && clear && get < missing && missing < clear) }
' || fail "second deinit is not a no-op"
	;;
*)
	fail "unknown check: $case_name"
	;;
esac

echo "aic_txrxif $case_name structural check ok"
