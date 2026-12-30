#include <gtest/gtest.h>

#include "fw_open_test_support.h"

#define scoped_with_init_fs() test_scope_enter();
extern "C" {
#include "aicwf_fw_open.h"
}

TEST(FwOpen, ScopedOpenPassesArguments) {
	test_reset();
	struct file *ret = aic_fw_filp_open("firmware.bin", O_RDWR | O_CREAT, 0644);

	EXPECT_EQ(&test_file, ret);
	EXPECT_TRUE(test_scope_at_open);
	EXPECT_STREQ("firmware.bin", test_path);
	EXPECT_EQ(O_RDWR | O_CREAT, test_flags);
	EXPECT_EQ(0644, test_mode);
}

TEST(FwOpen, ErrorPassesThrough) {
	test_reset();
	test_next_return = reinterpret_cast<struct file *>(-1);
	struct file *ret = aic_fw_filp_open("firmware.bin", O_RDONLY, 0);

	EXPECT_EQ(test_next_return, ret);
	EXPECT_TRUE(test_scope_at_open);
	EXPECT_EQ(O_RDONLY, test_flags);
	EXPECT_EQ(0, test_mode);
}
