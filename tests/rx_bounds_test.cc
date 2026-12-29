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

// #139: with no monitor vif, free only pure-monitor frames; mixed
// MONITOR|FORWARD status must fall through to forwarding.
TEST(RxBounds, MonitorOnly) {
	const unsigned int monitor = 1u << 7;
	const unsigned int forward = 1u << 8;
	EXPECT_TRUE(rwnx_monitor_only(monitor, monitor));
	EXPECT_FALSE(rwnx_monitor_only(monitor | forward, monitor));
	EXPECT_FALSE(rwnx_monitor_only(forward, monitor));
}

// #138: short mesh beacons must not reach the IE consumers.
TEST(RxBounds, BeaconHasIe) {
	EXPECT_FALSE(rwnx_beacon_has_ie(35, 36));
	EXPECT_TRUE(rwnx_beacon_has_ie(36, 36));
	EXPECT_TRUE(rwnx_beacon_has_ie(100, 36));
}

}  // namespace
