#include <gtest/gtest.h>

#include "fw_open_test_support.h"

extern "C" {
#include "aicwf_fw_open.h"
}

TEST(FwOpenFallback, PlainOpenWithoutScope) {
	test_reset();
	struct file *ret = aic_fw_filp_open("firmware.bin", O_RDONLY, 0);

	EXPECT_EQ(&test_file, ret);
	EXPECT_FALSE(test_scope_at_open);
	EXPECT_STREQ("firmware.bin", test_path);
	EXPECT_EQ(O_RDONLY, test_flags);
	EXPECT_EQ(0, test_mode);
}
