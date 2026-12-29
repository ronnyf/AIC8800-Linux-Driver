#include <gtest/gtest.h>

extern "C" {
#include "rwnx_rx_bounds.h"
}

namespace {

// #138: sublen 6/7 (LLC/SNAP only, no ethertype) must be rejected,
// and sublen must fit in the remaining parent bytes.
TEST(RxBounds, AmsduSubframe) {
	EXPECT_FALSE(rwnx_amsdu_subframe_valid(6, 100));
	EXPECT_FALSE(rwnx_amsdu_subframe_valid(7, 100));
	EXPECT_TRUE(rwnx_amsdu_subframe_valid(8, 100));
	EXPECT_TRUE(rwnx_amsdu_subframe_valid(86, 100));  // 86 == 100 - 14
	EXPECT_FALSE(rwnx_amsdu_subframe_valid(87, 100));
	EXPECT_FALSE(rwnx_amsdu_subframe_valid(8, 10));
}

// #138: scan length must fit in the bytes the message carries.
TEST(RxBounds, ScanInd) {
	const unsigned int payload_off = 16;
	const unsigned int min_len = 36;
	EXPECT_TRUE(rwnx_scan_ind_in_bounds(payload_off, 36, min_len, 52));
	EXPECT_FALSE(rwnx_scan_ind_in_bounds(payload_off, 35, min_len, 52));
	EXPECT_FALSE(rwnx_scan_ind_in_bounds(payload_off, 1500, min_len, 64));
	EXPECT_FALSE(rwnx_scan_ind_in_bounds(payload_off, 36, min_len, 15));
}

}  // namespace
