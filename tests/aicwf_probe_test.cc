#include <gtest/gtest.h>
#include <cerrno>
#include <cstdint>

extern "C" {
#include "aicwf_probe.h"
}

namespace {

TEST(AicwfProbeErrno, PreservesNegativeErrors) {
	EXPECT_EQ(-ENOMEM, aicwf_probe_errno(-ENOMEM, 0));
	EXPECT_EQ(-ENODEV, aicwf_probe_errno(-ENODEV, 0));
}

TEST(AicwfProbeErrno, MapsNonNegativeStatusToEIO) {
	EXPECT_EQ(-EIO, aicwf_probe_errno(-1, 0));
	EXPECT_EQ(-EIO, aicwf_probe_errno(0, 0));
	EXPECT_EQ(-EIO, aicwf_probe_errno(1, 0));
}

TEST(AicwfProbeErrno, MapsBleScanHandoffToENODEV) {
	EXPECT_EQ(-ENODEV, aicwf_probe_errno(-1, 1));
	EXPECT_EQ(-EIO, aicwf_probe_errno(0, 1));
	EXPECT_EQ(-ENOMEM, aicwf_probe_errno(-ENOMEM, 1));
}

TEST(AicwfPairingIds, CapsAtEightWithoutOverwritingOutput) {
	const char ids[] =
		"0001,0002,0003,0004,0005,0006,0007,0008,0009";
	u32 out[9];
	for (auto &id : out)
		id = 0xdeadbeef;

	EXPECT_EQ(8, aicwf_parse_pairing_ids(ids, out, 9));
	for (int i = 0; i < 8; i++)
		EXPECT_EQ(i + 1, out[i]);
	EXPECT_EQ(0xdeadbeef, out[8]);
}

TEST(AicwfPairingIds, AcceptsOneTrailingNewline) {
	u32 out[2] = { 0, 0 };

	EXPECT_EQ(1, aicwf_parse_pairing_ids("0001\n", out, 8));
	EXPECT_EQ(1, out[0]);
	EXPECT_EQ(2, aicwf_parse_pairing_ids("0001,0002\n", out, 8));
	EXPECT_EQ(2, out[1]);
	EXPECT_EQ(0, aicwf_parse_pairing_ids("0001\n\n", out, 8));
}

TEST(AicwfPairingIds, HonorsCapacityAndRejectsMalformedInput) {
	u32 out[2] = { 0, 0 };

	EXPECT_EQ(2, aicwf_parse_pairing_ids("0001,0002,0003", out, 2));
	EXPECT_EQ(1, out[0]);
	EXPECT_EQ(2, out[1]);
	EXPECT_EQ(0, aicwf_parse_pairing_ids("0001,xyz", out, 2));
	EXPECT_EQ(0, aicwf_parse_pairing_ids("", out, 2));
}

}  // namespace
