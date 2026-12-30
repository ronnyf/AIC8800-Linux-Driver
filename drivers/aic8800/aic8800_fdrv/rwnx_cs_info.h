#ifndef _RWNX_CS_INFO_H_
#define _RWNX_CS_INFO_H_

#include <linux/types.h>
#include <linux/nl80211.h>

/* AP_VLAN shares the vif union with AP; ap.sta_list aliases
 * ap_vlan.sta_4a (NULL), so GET_CS_INFO must not walk it. */
static inline bool rwnx_cs_info_iftype_ok(int type)
{
	return type != NL80211_IFTYPE_MONITOR &&
	       type != NL80211_IFTYPE_AP_VLAN;
}

#endif /* _RWNX_CS_INFO_H_ */
