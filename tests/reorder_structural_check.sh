#!/bin/sh
# #139: no sleeping *_sync calls under stas_reord_lock in
# reord_flush_tid / reord_deinit_sta, and AP alloc-fail returns purge
# the remaining A-MSDU list. Lock ordering has no pure-logic core.
set -eu
file=$1
# reord_flush_tid: del_timer() only, no *_sync before its unlock.
flush=$(grep -n "^static int reord_flush_tid" "$file" | cut -d: -f1)
deinit=$(grep -n "^void reord_deinit_sta" "$file" | cut -d: -f1)
unlock=$(awk -v s="$flush" 'NR > s && index($0, "spin_unlock_bh(&rx_priv->stas_reord_lock)") { print NR; exit }' "$file")
test -n "$flush" && test -n "$deinit" && test -n "$unlock"
if sed -n "${flush},${unlock}p" "$file" | grep -qE "del_timer_sync|cancel_work_sync"; then
	echo "reord_flush_tid: *_sync under stas_reord_lock" >&2
	exit 1
fi
# reord_deinit_sta: unlock directly after list_del_init.
awk -v s="$deinit" 'NR > s && index($0, "list_del_init(&reord_info->list)") { getline; if (index($0, "spin_unlock_bh(&rx_priv->stas_reord_lock)")) exit 0; exit 1 }' "$file"
# Both AP !pframe returns purge the list.
test "$(grep -c '__skb_queue_purge(&list)' "$file")" -ge 2
echo "reorder structural check ok"
