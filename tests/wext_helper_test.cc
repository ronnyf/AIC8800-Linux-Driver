#include <gtest/gtest.h>

extern "C" {
#include "aicwf_wext_linux_helper.h"
}

namespace {

TEST(WextRateTable, LegacyIndexAtAndOverBound) {
	EXPECT_TRUE(aicwf_rate_table_index_valid(11, 12));
	EXPECT_FALSE(aicwf_rate_table_index_valid(12, 12));
	EXPECT_FALSE(aicwf_rate_table_index_valid(13, 12));
}

TEST(WextRateTable, TwoDimensionalIndexAtAndOverBound) {
	EXPECT_TRUE(aicwf_rate_table_2d_index_valid(2, 29, 3, 30));
	EXPECT_FALSE(aicwf_rate_table_2d_index_valid(3, 29, 3, 30));
	EXPECT_FALSE(aicwf_rate_table_2d_index_valid(2, 30, 3, 30));
}

TEST(WextScanOwner, SelectsCfg80211OrWextByWdev) {
	char request;
	char wdev;

	EXPECT_EQ(AICWF_SCAN_REQUEST_NONE,
		  aicwf_scan_request_owner(nullptr, nullptr));
	EXPECT_EQ(AICWF_SCAN_REQUEST_WEXT,
		  aicwf_scan_request_owner(&request, nullptr));
	EXPECT_EQ(AICWF_SCAN_REQUEST_CFG80211,
		  aicwf_scan_request_owner(&request, &wdev));
}

}  // namespace
