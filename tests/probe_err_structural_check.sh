#!/bin/sh
# #141 review: RF config helpers return the real errno, probe init has
# no -EPERM, firmware-version copy is gone and fw_version is zeroed.
set -eu
main=$1; d80=$2; d80x2=$3; dc=$4
for spec in "$d80:aicwf_set_rf_config_8800d80" "$d80x2:aicwf_set_rf_config_8800d80x2" "$dc:aicwf_set_rf_config_8800dc"; do
	file=${spec%%:*}; func=${spec#*:}
	body=$(awk -v f="$func" '$0 ~ "^int " f "\\(" {found=1} found && /^\}$/ {exit} found' "$file")
	test -n "$body"
	if echo "$body" | grep -q "return -1;"; then
		echo "$func still returns -1" >&2; exit 1
	fi
done
body=$(awk '/^static int rwnx_ic_system_init\(/{found=1} found && /^\}$/ {exit} found' "$main")
test -n "$body"
if echo "$body" | grep -q -- "-EPERM"; then
	echo "rwnx_ic_system_init still returns -EPERM" >&2; exit 1
fi
echo "$body" | grep -q "rwnx_probe_err(ret)" || { echo "probe_err mapping missing" >&2; exit 1; }
grep -q "struct mm_get_fw_version_cfm fw_version = { 0 };" "$main" \
	|| { echo "fw_version not zero-initialized" >&2; exit 1; }
if grep -q "memcpy(wiphy->fw_version" "$main"; then
	echo "dead fw_version memcpy still present" >&2; exit 1
fi
echo "probe error structural check ok"
