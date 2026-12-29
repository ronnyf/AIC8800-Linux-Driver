#!/bin/sh
# #140: every BUS_DOWN_ST branch in the bus threads must sleep before
# continue, or complete_all() makes the completion wait return
# instantly and the thread busy-spins until kthread_stop().
set -eu
file=$1
count=0
for n in $(grep -n "== BUS_DOWN_ST" "$file" | cut -d: -f1); do
	count=$((count + 1))
	# sleep must appear in the next 3 lines after the branch.
	if ! sed -n "$((n + 1)),$((n + 3))p" "$file" | grep -q "schedule_timeout_interruptible(1)"; then
		echo "BUS_DOWN_ST branch at $file:$n does not sleep before continue" >&2
		exit 1
	fi
done
test "$count" -eq 3
echo "bus thread sleep check ok ($count DOWN branches sleep)"
