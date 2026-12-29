#ifndef _RWNX_FW_IDX_H_
#define _RWNX_FW_IDX_H_

#ifdef __KERNEL__
#include <linux/errno.h>
#else
#include <errno.h>
#endif
#include <linux/types.h>

/* sta_table has NX_REMOTE_STA_MAX + NX_VIRT_DEV_MAX entries; firmware
 * BC/MC indexes outside that range must not index it. */
static inline bool rwnx_bcmc_idx_valid(u16 idx)
{
	return idx < NX_REMOTE_STA_MAX + NX_VIRT_DEV_MAX;
}

/* Probe helpers may return a positive status (e.g. patch load exiting
 * calib mode); callers test ret < 0, so map non-negative results to
 * -EIO instead of reporting success. */
static inline int rwnx_probe_err(int ret)
{
	return ret < 0 ? ret : -EIO;
}


#endif /* _RWNX_FW_IDX_H_ */
