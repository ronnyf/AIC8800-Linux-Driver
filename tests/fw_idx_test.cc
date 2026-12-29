#include <gtest/gtest.h>
#include <cerrno>

extern "C" {
#include "rwnx_fw_idx.h"
}

namespace {

// #137: firmware BC/MC indexes must stay inside sta_table
// (NX_REMOTE_STA_MAX + NX_VIRT_DEV_MAX = 32 + 4).
TEST(FwIdx, BcmcBound) {
	EXPECT_TRUE(rwnx_bcmc_idx_valid(0));
	EXPECT_TRUE(rwnx_bcmc_idx_valid(35));
	EXPECT_FALSE(rwnx_bcmc_idx_valid(36));
	EXPECT_FALSE(rwnx_bcmc_idx_valid(255));
}

TEST(FwIdx, TxpowerDownVif) {
	EXPECT_EQ(-ENETDOWN, rwnx_vif_txpower_err(false));
	EXPECT_EQ(0, rwnx_vif_txpower_err(true));
}

}  // namespace
