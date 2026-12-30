#!/bin/sh
# #146 review: every filp_open under drivers/ must run inside
# scoped_with_init_fs() (previous line), no aicwf_fw_open helper
# remains, and the includes the deleted helpers needed are gone
# (sched/task.h everywhere; fs_struct.h only via rwnx_platform.h).
set -eu
drivers=$1; header=$2
if grep -rnE 'aicwf_fw_open[[:space:]]*\(' "$drivers" --include='*.c' --include='*.h'; then
	echo "aicwf_fw_open still present" >&2; exit 1
fi
count=$(grep -R -E 'aic_fw_filp_open[[:space:]]*\(' "$drivers" --include='*.c' | wc -l)
test "$count" -eq 8 || { echo "expected 8 shared firmware-open calls, got $count" >&2; exit 1; }
for f in $(grep -rlw filp_open "$drivers" --include='*.c'); do
	awk -v f="$f" '/filp_open\(/ && prev !~ /scoped_with_init_fs\(\)/ {print f":"NR": unguarded filp_open"; bad=1} {prev=$0} END{exit bad}' "$f"
done
grep -q "#ifndef scoped_with_init_fs" "$header" \
	|| { echo "pre-7.3 fallback missing from rwnx_platform.h" >&2; exit 1; }
if grep -q "sched/task.h" "$drivers/aic8800/aic8800_fdrv/rwnx_platform.c" "$drivers/aic8800/aic_load_fw/aicbluetooth.c"; then
	echo "sched/task.h leftover" >&2; exit 1
fi
if grep -q "fs_struct.h" "$drivers/aic8800/aic8800_fdrv/rwnx_platform.c"; then
	echo "fs_struct.h duplicated in rwnx_platform.c" >&2; exit 1
fi
grep -q "fs_struct.h" "$header" || { echo "fs_struct.h missing from header" >&2; exit 1; }
echo "fw_open structural check ok"
