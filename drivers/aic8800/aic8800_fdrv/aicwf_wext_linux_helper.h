#ifndef _AICWF_WEXT_LINUX_HELPER_H_
#define _AICWF_WEXT_LINUX_HELPER_H_

#include <linux/types.h>

enum aicwf_scan_request_owner {
	AICWF_SCAN_REQUEST_NONE = 0,
	AICWF_SCAN_REQUEST_CFG80211,
	AICWF_SCAN_REQUEST_WEXT,
};

static inline enum aicwf_scan_request_owner
aicwf_scan_request_owner(const void *request, const void *wdev)
{
	if (!request)
		return AICWF_SCAN_REQUEST_NONE;

	return wdev ? AICWF_SCAN_REQUEST_CFG80211 : AICWF_SCAN_REQUEST_WEXT;
}

static inline bool aicwf_rate_table_index_valid(unsigned int index,
						 unsigned int table_size)
{
	return index < table_size;
}

static inline bool aicwf_rate_table_2d_index_valid(unsigned int row,
						    unsigned int column,
						    unsigned int rows,
						    unsigned int columns)
{
	return row < rows && column < columns;
}

#endif /* _AICWF_WEXT_LINUX_HELPER_H_ */
