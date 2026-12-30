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

// CMD_RSP: 12-byte header plus param_len must fit in the message.
TEST(RxBounds, CmdRsp) {
	unsigned char body[64] = {};
	EXPECT_FALSE(rwnx_cmd_rsp_valid(body, 11));
	EXPECT_TRUE(rwnx_cmd_rsp_valid(body, 12));
	body[6] = 40 - 12;
	EXPECT_TRUE(rwnx_cmd_rsp_valid(body, 40));
	body[6] = 40 - 11;
	EXPECT_FALSE(rwnx_cmd_rsp_valid(body, 40));
	body[6] = 0;
	body[7] = 1;	// le16 256
	EXPECT_FALSE(rwnx_cmd_rsp_valid(body, 64));
}

// Assoc req+rsp IEs must fit in the 800-byte buffer and in param_len.
TEST(RxBounds, AssocIes) {
	const unsigned int max = 800, hdr = 40;
	EXPECT_TRUE(rwnx_assoc_ies_in_bounds(800, 0, max, hdr, hdr + 800));
	EXPECT_TRUE(rwnx_assoc_ies_in_bounds(700, 100, max, hdr, hdr + 800));
	EXPECT_FALSE(rwnx_assoc_ies_in_bounds(700, 101, max, hdr, hdr + 801));
	EXPECT_FALSE(rwnx_assoc_ies_in_bounds(801, 0, max, hdr, hdr + 801));
	EXPECT_FALSE(rwnx_assoc_ies_in_bounds(700, 700, max, hdr, 0xffff));
	EXPECT_TRUE(rwnx_assoc_ies_in_bounds(10, 20, max, hdr, hdr + 30));
	EXPECT_FALSE(rwnx_assoc_ies_in_bounds(10, 20, max, hdr, hdr + 29));
}

}  // namespace
