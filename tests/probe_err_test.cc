#include <gtest/gtest.h>
#include <cerrno>

extern "C" {
#include "rwnx_fw_idx.h"
}

namespace {

// #141: probe error mapping preserves real errnos and never lets a
// positive status (patch-load calib-mode exit returns +1) pass as
// success.
TEST(ProbeErr, NegativePreserved) {
	EXPECT_EQ(rwnx_probe_err(-ETIMEDOUT), -ETIMEDOUT);
	EXPECT_EQ(rwnx_probe_err(-ENOMEM), -ENOMEM);
	EXPECT_EQ(rwnx_probe_err(-1), -1);
}

TEST(ProbeErr, NonNegativeBecomesEIO) {
	EXPECT_EQ(rwnx_probe_err(1), -EIO);
	EXPECT_EQ(rwnx_probe_err(42), -EIO);
	EXPECT_EQ(rwnx_probe_err(0), -EIO);
}

}  // namespace
