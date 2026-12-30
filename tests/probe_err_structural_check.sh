#!/bin/sh
# #141 review: RF config helpers return the real errno, probe init has
# no -EPERM, firmware-version copy is gone and fw_version is zeroed.
# Return allow-lists catch regressions the presence greps miss
# (e.g. `return ret` on platform_on letting +1 count as success).
set -eu
main=$1; d80=$2; d80x2=$3; dc=$4

only() { # function file allowed-returns
	b=$(awk -v f="$1" '$0 ~ "^(static )?int " f "\\(" && !/;/ {p=1} p {print} p && /^}/ {exit}' "$2")
	test -n "$b"
	if echo "$b" | grep -E 'return[ (]' | grep -vE "return ($3) ?;"; then echo "$1: bad return" >&2; exit 1; fi
	test "$(echo "$b" | grep -cE 'return 0 ?;')" -le 1 || { echo "$1: extra return 0" >&2; exit 1; }
}
only rwnx_ic_system_init "$main" 'rwnx_probe_err\(ret\)|0'
only rwnx_ic_rf_init "$main" 'ret|0'
only aicwf_set_rf_config_8800d80 "$d80" 'ret|0'
only aicwf_set_rf_config_8800d80x2 "$d80x2" 'ret|0'
only aicwf_set_rf_config_8800dc "$dc" 'ret|0'
only start_from_bootrom "$main" 'ret|0'

grep -A1 'ret = -ENOMEM;' "$main" | grep -q 'goto err_workqueue;'
grep -A2 'rwnx_send_get_fw_version_req(rwnx_hw, &fw_version);' "$main" | grep -q 'goto err_lmac_reqs;'

grep -q "struct mm_get_fw_version_cfm fw_version = { 0 };" "$main" \
	|| { echo "fw_version not zero-initialized" >&2; exit 1; }
if grep -q "memcpy(wiphy->fw_version" "$main"; then
	echo "dead fw_version memcpy still present" >&2; exit 1
fi
echo "probe error structural check ok"
