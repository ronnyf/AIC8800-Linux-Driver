#ifndef _AICWF_PROBE_H_
#define _AICWF_PROBE_H_

#ifdef __KERNEL__
#include <linux/errno.h>
#else
#include <errno.h>
#endif
#include <linux/types.h>

#define AICWF_PAIRING_IDS_MAX 8

int aicwf_probe_errno(int ret, int ble_scan_testmode);
int aicwf_parse_pairing_ids(const char *ids, u32 *out, int capacity);

#endif /* _AICWF_PROBE_H_ */
