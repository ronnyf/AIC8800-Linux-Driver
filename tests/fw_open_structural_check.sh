#!/bin/sh
# #146 review: no aicwf_fw_open helper remains, scoped_with_init_fs
# fallback exists in both modules, and the includes the deleted
# helpers needed are gone (sched/task.h everywhere; fs_struct.h
# only via rwnx_platform.h, not duplicated in rwnx_platform.c).
set -eu
fdrv=$1; loadfw=$2; header=$3
if grep -n "aicwf_fw_open" "$fdrv" "$loadfw" "$header"; then
	echo "aicwf_fw_open still present" >&2; exit 1
fi
grep -q "scoped_with_init_fs" "$fdrv" && grep -q "scoped_with_init_fs" "$loadfw" \
	|| { echo "scoped_with_init_fs missing" >&2; exit 1; }
grep -q "#ifndef scoped_with_init_fs" "$header" \
	|| { echo "pre-7.3 fallback missing from rwnx_platform.h" >&2; exit 1; }
if grep -q "sched/task.h" "$fdrv" "$loadfw"; then
	echo "sched/task.h leftover" >&2; exit 1
fi
if grep -q "fs_struct.h" "$fdrv"; then
	echo "fs_struct.h duplicated in rwnx_platform.c" >&2; exit 1
fi
grep -q "fs_struct.h" "$header" || { echo "fs_struct.h missing from header" >&2; exit 1; }
echo "fw_open structural check ok"
