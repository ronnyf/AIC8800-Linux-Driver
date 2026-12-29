#!/bin/sh
# #139: no sleeping *_sync calls under stas_reord_lock in
# reord_flush_tid / reord_deinit_sta, and AP alloc-fail returns purge
# the remaining A-MSDU list. Lock ordering has no pure-logic core.
set -eu
file=$1

# reord_flush_tid: whole function, no *_sync at all (del_timer only;
# the handler/worker bail on !enable instead of being cancelled).
# Pattern-range extraction, not line numbers: a forward declaration
# above the definition must not make this pass vacuously.
body=$(sed -n '/^static int reord_flush_tid(.*)$/,/^}/p' "$file")
test -n "$body"
if echo "$body" | grep -qE 'del_timer_sync|cancel_work_sync'; then
	echo "reord_flush_tid: *_sync call present" >&2
	exit 1
fi

# reord_deinit_sta: unlock directly after list_del_init, and the
# match must exist (no match = failure, not a pass).
deinit=$(grep -n "^void reord_deinit_sta" "$file" | cut -d: -f1)
test -n "$deinit"
awk -v s="$deinit" '
	NR > s && !found && index($0, "list_del_init(&reord_info->list)") {
		found = 1
		getline
		if (index($0, "spin_unlock_bh(&rx_priv->stas_reord_lock)")) ok = 1
	}
	END { exit !(found && ok) }' "$file"

# Both AP !pframe returns purge the list.
test "$(grep -c '__skb_queue_purge(&list)' "$file")" -ge 2
echo "reorder structural check ok"
