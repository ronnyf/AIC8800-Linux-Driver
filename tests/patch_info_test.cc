#include <gtest/gtest.h>

extern "C" {
#include "aic_patch_info.h"
}

namespace {

// INF entry of 10 pairs: 5 copied (4 base + ext nb), 5 left for ext pairs.
static int unpack(uint32_t ext_nb)
{
	uint32_t data[20] = {};
	struct aicbt_patch_table t = {};
	struct aicbt_patch_info_t info = {};

	data[9] = ext_nb;
	t.type = AICBT_PT_INF;
	t.data = data;
	t.len = 10;
	return aicbt_patch_info_unpack(&info, &t);
}

TEST(PatchInfo, ExtPatchNbBound) {
	EXPECT_EQ(0, unpack(5));
	EXPECT_EQ(-EINVAL, unpack(6));
}

TEST(PatchInfo, BtmModeLengthBound) {
	EXPECT_EQ(-EINVAL, aicbt_patch_btm_mode_len_valid(0));
	EXPECT_EQ(-EINVAL, aicbt_patch_btm_mode_len_valid(1));
	EXPECT_EQ(-EINVAL, aicbt_patch_btm_mode_len_valid(8));
	EXPECT_EQ(0, aicbt_patch_btm_mode_len_valid(9));
}

TEST(PatchInfo, RejectsEmpty) {
	struct aicbt_patch_table t = {};
	struct aicbt_patch_info_t info = {};

	t.type = AICBT_PT_INF;
	EXPECT_EQ(-EINVAL, aicbt_patch_info_unpack(&info, &t));
}

}  // namespace
