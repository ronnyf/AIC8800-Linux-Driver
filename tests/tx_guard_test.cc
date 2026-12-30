#include <gtest/gtest.h>

extern "C" {
#include "rwnx_tx_guard.h"
}

namespace {

const u8 sta_mac[ETH_ALEN] = { 0x02, 0, 0, 0, 0, 1 };
const u8 other_mac[ETH_ALEN] = { 0x02, 0, 0, 0, 0, 2 };
const u8 multicast_mac[ETH_ALEN] = { 0x01, 0, 0, 0, 0, 0 };

TEST(TxGuard, Destination) {
	const u8 ap_types[] = {
		NL80211_IFTYPE_AP,
		NL80211_IFTYPE_P2P_GO,
		NL80211_IFTYPE_AP_VLAN,
	};
	for (u8 iftype : ap_types) {
		EXPECT_TRUE(rwnx_tx_dest_valid(iftype, false, sta_mac, sta_mac));
		EXPECT_FALSE(rwnx_tx_dest_valid(iftype, false, sta_mac, other_mac));
	}
	EXPECT_TRUE(rwnx_tx_dest_valid(NL80211_IFTYPE_AP_VLAN, true,
				       sta_mac, other_mac));
	EXPECT_TRUE(rwnx_tx_dest_valid(NL80211_IFTYPE_AP_VLAN, false,
				       sta_mac, multicast_mac));
	EXPECT_TRUE(rwnx_tx_dest_valid(NL80211_IFTYPE_STATION, false,
				       sta_mac, other_mac));
}

TEST(TxGuard, RateClamp) {
	EXPECT_EQ(rwnx_tx_rate_len(12, 12), 12);
	EXPECT_EQ(rwnx_tx_rate_len(13, 12), 12);
}

}  // namespace
