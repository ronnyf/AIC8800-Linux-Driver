#include <gtest/gtest.h>

extern "C" {
#include "rwnx_cs_info.h"
}

namespace {

// #142: MONITOR and AP_VLAN must be rejected before the ap.sta_list
// walk; every other type the driver can expose a netdev for passes.
TEST(CsInfo, IftypeGuard) {
	EXPECT_FALSE(rwnx_cs_info_iftype_ok(NL80211_IFTYPE_MONITOR));
	EXPECT_FALSE(rwnx_cs_info_iftype_ok(NL80211_IFTYPE_AP_VLAN));
	EXPECT_TRUE(rwnx_cs_info_iftype_ok(NL80211_IFTYPE_STATION));
	EXPECT_TRUE(rwnx_cs_info_iftype_ok(NL80211_IFTYPE_P2P_CLIENT));
	EXPECT_TRUE(rwnx_cs_info_iftype_ok(NL80211_IFTYPE_AP));
	EXPECT_TRUE(rwnx_cs_info_iftype_ok(NL80211_IFTYPE_P2P_GO));
	EXPECT_TRUE(rwnx_cs_info_iftype_ok(NL80211_IFTYPE_MESH_POINT));
}

}  // namespace
