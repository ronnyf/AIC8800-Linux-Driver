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
echo "$body" | grep -q "rwnx_chanctx_valid(vif->rwnx_hw, vif->ch_index) || !vif->up" \
	|| { echo "chanctx/up guard missing" >&2; exit 1; }
echo "get_cs_info structural check ok"
