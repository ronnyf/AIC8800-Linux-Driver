#include <gtest/gtest.h>
#include <cerrno>

extern "C" {
#include "aic_dc_patch.h"
}

namespace {

struct FakeDc {
	int block_calls = 0;
	int write_calls = 0;
	int release_calls = 0;
	int block_ret = 0;
	int write_ret = 0;
	int fail_write_at = 0;
	u32 block_addr = 0;
	u32 block_len = 0;
	u32 *released = nullptr;
};

static int fake_block_write(void *ctx, u32 addr, u32 len, u32 *dst)
{
	auto *fake = static_cast<FakeDc *>(ctx);
	(void)dst;
	fake->block_calls++;
	fake->block_addr = addr;
	fake->block_len = len;
	return fake->block_ret;
}

static int fake_write(void *ctx, u32 addr, u32 data)
{
	auto *fake = static_cast<FakeDc *>(ctx);
	(void)addr;
	(void)data;
	fake->write_calls++;
	if (fake->fail_write_at == fake->write_calls)
		return fake->write_ret;
	return 0;
}

static void fake_release(void *ctx, u32 **dst)
{
	auto *fake = static_cast<FakeDc *>(ctx);
	fake->release_calls++;
	fake->released = *dst;
	*dst = nullptr;
}

static aic_dc_patch_ops ops_for(FakeDc *fake)
{
	aic_dc_patch_ops ops = {};
	ops.ctx = fake;
	ops.block_write = fake_block_write;
	ops.write = fake_write;
	ops.release = fake_release;
	return ops;
}

TEST(DcPatch, SizeValidation) {
	EXPECT_FALSE(aic_dc_patch_size_valid(-1));
	EXPECT_FALSE(aic_dc_patch_size_valid(127));
	EXPECT_TRUE(aic_dc_patch_size_valid(128));
	EXPECT_FALSE(aic_dc_patch_size_valid(129));
	EXPECT_FALSE(aic_dc_patch_size_valid(130));
	EXPECT_TRUE(aic_dc_patch_size_valid(136));
}

TEST(DcPatch, NullAndInvalidRelease) {
	FakeDc fake;
	auto ops = ops_for(&fake);
	u32 data[64] = {};

	EXPECT_EQ(-1, aic_dc_patch_load(nullptr, 128, &ops));
	EXPECT_EQ(0, fake.release_calls);
	EXPECT_EQ(-EINVAL, aic_dc_patch_load(data, 127, &ops));
	EXPECT_EQ(1, fake.release_calls);
	EXPECT_EQ(data, fake.released);
	EXPECT_EQ(0, fake.block_calls);
}

TEST(DcPatch, ValidUploadAndRelease) {
	FakeDc fake;
	auto ops = ops_for(&fake);
	u32 data[64] = {};
	data[0] = 0x1234;

	EXPECT_EQ(0, aic_dc_patch_load(data, 128, &ops));
	EXPECT_EQ(1, fake.block_calls);
	EXPECT_EQ(0x1234, fake.block_addr);
	EXPECT_EQ(128, fake.block_len);
	EXPECT_EQ(0, fake.write_calls);
	EXPECT_EQ(1, fake.release_calls);
}

TEST(DcPatch, BlockErrorStopsBeforeEntries) {
	FakeDc fake;
	auto ops = ops_for(&fake);
	u32 data[64] = {};
	fake.block_ret = -EIO;

	EXPECT_EQ(-EIO, aic_dc_patch_load(data, 152, &ops));
	EXPECT_EQ(1, fake.block_calls);
	EXPECT_EQ(0, fake.write_calls);
	EXPECT_EQ(1, fake.release_calls);
}

TEST(DcPatch, WriteErrorStopsAndReleases) {
	FakeDc fake;
	auto ops = ops_for(&fake);
	u32 data[64] = {};
	fake.write_ret = -ETIMEDOUT;
	fake.fail_write_at = 2;

	EXPECT_EQ(-ETIMEDOUT, aic_dc_patch_load(data, 152, &ops));
	EXPECT_EQ(1, fake.block_calls);
	EXPECT_EQ(2, fake.write_calls);
	EXPECT_EQ(1, fake.release_calls);
}

}  // namespace
