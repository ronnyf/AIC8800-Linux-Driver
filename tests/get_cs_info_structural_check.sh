#!/bin/sh
# #142 review: GET_CS_INFO must reject MONITOR and AP_VLAN before the
# ap.sta_list walk (union alias), keep sinfo zeroed, and keep the
# chanctx/up guard on the no-station AP path.
set -eu
file=$1
body=$(awk '/^int get_cs_info\(/{found=1} found && /^\}$/ {exit} found' "$file")
test -n "$body"
echo "$body" | grep -q "struct station_info sinfo = { 0 };" \
	|| { echo "sinfo not zero-initialized" >&2; exit 1; }
guard=$(echo "$body" | grep -n "NL80211_IFTYPE_AP_VLAN" | head -1 | cut -d: -f1)
walk=$(echo "$body" | grep -n "vif->ap.sta_list" | head -1 | cut -d: -f1)
test -n "$guard" && test -n "$walk" && test "$guard" -lt "$walk" \
	|| { echo "AP_VLAN guard missing or after sta_list walk" >&2; exit 1; }
# both rejected types must be in the same guard (MONITOR in the two
# lines above the AP_VLAN line)
echo "$body" | sed -n "$((guard - 2)),${guard}p" | grep -q "NL80211_IFTYPE_MONITOR" \
	|| { echo "MONITOR not in the same guard" >&2; exit 1; }
g=$(echo "$body" | grep -n 'if (!rwnx_chanctx_valid' | cut -d: -f1)
use=$(echo "$body" | grep -n 'chanctx_table\[vif->ch_index\]' | head -1 | cut -d: -f1)
test -n "$g" && test -n "$use" && test "$g" -lt "$use" \
	|| { echo "chanctx guard missing or after chanctx_table read" >&2; exit 1; }
echo "$body" | sed -n "$((g + 1))p" | grep -q 'return 0;' \
	|| { echo "chanctx guard does not return 0" >&2; exit 1; }
echo "get_cs_info structural check ok"
