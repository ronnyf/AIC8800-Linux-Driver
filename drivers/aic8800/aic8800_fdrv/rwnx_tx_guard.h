#ifndef _RWNX_TX_GUARD_H_
#define _RWNX_TX_GUARD_H_

#include <linux/etherdevice.h>
#include <linux/nl80211.h>
#include <linux/types.h>

/* AP-side unicast frames must retain the destination selected by mac80211. */
static inline bool rwnx_tx_dest_valid(u8 iftype, bool use_4addr,
				      const u8 *sta_mac, const u8 *dest)
{
	if (iftype != NL80211_IFTYPE_AP &&
	    iftype != NL80211_IFTYPE_P2P_GO &&
	    iftype != NL80211_IFTYPE_AP_VLAN)
		return true;

	return use_4addr || is_multicast_ether_addr(dest) ||
	       ether_addr_equal(sta_mac, dest);
}

static inline u8 rwnx_tx_rate_len(u8 len, u8 max_len)
{
	return len > max_len ? max_len : len;
}

#endif /* _RWNX_TX_GUARD_H_ */
