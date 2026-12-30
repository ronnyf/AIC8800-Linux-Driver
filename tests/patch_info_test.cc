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

TEST(PatchInfo, RejectsNullArguments) {
	struct aicbt_patch_info_t info = {};
	struct aicbt_patch_table table = {};

	EXPECT_EQ(-EINVAL, aicbt_patch_info_unpack(nullptr, &table));
	EXPECT_EQ(-EINVAL, aicbt_patch_info_unpack(&info, nullptr));
}

TEST(PatchInfo, ShortInfEntry) {
	uint32_t data[8] = {};
	struct aicbt_patch_table table = {};
	struct aicbt_patch_info_t info = {};

	table.type = AICBT_PT_INF;
	table.data = data;
	table.len = 4;
	EXPECT_EQ(0, aicbt_patch_info_unpack(&info, &table));
	EXPECT_EQ(4, info.info_len);
	EXPECT_EQ(0, info.ext_patch_nb);
}

TEST(PatchInfo, RejectsEmpty) {
	struct aicbt_patch_table t = {};
	struct aicbt_patch_info_t info = {};

	t.type = AICBT_PT_INF;
	EXPECT_EQ(-EINVAL, aicbt_patch_info_unpack(&info, &t));
}

struct FakeLoad {
	int write_calls = 0;
	int free_calls = 0;
	int btmode_calls = 0;
	int version_calls = 0;
	int poweroff_calls = 0;
	int write_ret = 0;
	int fail_write_at = 0;
	struct aicbt_patch_table *freed = nullptr;
};

static int fake_load_write(void *ctx, uint32_t addr, uint32_t data)
{
	auto *fake = static_cast<FakeLoad *>(ctx);
	(void)addr;
	(void)data;
	fake->write_calls++;
	if (fake->fail_write_at == fake->write_calls)
		return fake->write_ret;
	return 0;
}

static void fake_load_free(void *ctx, struct aicbt_patch_table *head)
{
	auto *fake = static_cast<FakeLoad *>(ctx);
	fake->free_calls++;
	fake->freed = head;
}

static void fake_btmode(void *ctx, struct aicbt_patch_table *entry)
{
	auto *fake = static_cast<FakeLoad *>(ctx);
	(void)entry;
	fake->btmode_calls++;
}

static void fake_version(void *ctx, struct aicbt_patch_table *entry)
{
	auto *fake = static_cast<FakeLoad *>(ctx);
	(void)entry;
	fake->version_calls++;
}

static void fake_poweroff(void *ctx)
{
	auto *fake = static_cast<FakeLoad *>(ctx);
	fake->poweroff_calls++;
}

static aicbt_patch_load_ops load_ops_for(FakeLoad *fake)
{
	aicbt_patch_load_ops ops = {};
	ops.ctx = fake;
	ops.write = fake_load_write;
	ops.free = fake_load_free;
	ops.btmode = fake_btmode;
	ops.version = fake_version;
	ops.poweroff = fake_poweroff;
	return ops;
}

TEST(PatchInfo, BtmModeLengthRejectsAndFreesOnce) {
	for (uint32_t len : {0U, 1U, 8U}) {
		uint32_t data[18] = {};
		struct aicbt_patch_table entry = {};
		FakeLoad fake;
		auto ops = load_ops_for(&fake);
		entry.type = AICBT_PT_BTMODE;
		entry.data = data;
		entry.len = len;

		EXPECT_EQ(-EINVAL, aicbt_patch_table_load_entries(&entry, &ops));
		EXPECT_EQ(1, fake.free_calls);
		EXPECT_EQ(&entry, fake.freed);
		EXPECT_EQ(0, fake.btmode_calls);
		EXPECT_EQ(0, fake.write_calls);
	}
}

TEST(PatchInfo, BtmModeLengthNineLoads) {
	uint32_t data[18] = {};
	struct aicbt_patch_table entry = {};
	FakeLoad fake;
	auto ops = load_ops_for(&fake);
	entry.type = AICBT_PT_BTMODE;
	entry.data = data;
	entry.len = 9;

	EXPECT_EQ(0, aicbt_patch_table_load_entries(&entry, &ops));
	EXPECT_EQ(1, fake.btmode_calls);
	EXPECT_EQ(9, fake.write_calls);
	EXPECT_EQ(1, fake.free_calls);
}

TEST(PatchInfo, WriteErrorStopsAndFreesOnce) {
	uint32_t first_data[4] = {};
	uint32_t second_data[4] = {};
	struct aicbt_patch_table second = {};
	struct aicbt_patch_table first = {};
	FakeLoad fake;
	auto ops = load_ops_for(&fake);
	first.type = AICBT_PT_AF;
	first.data = first_data;
	first.len = 2;
	first.next = &second;
	second.type = AICBT_PT_AF;
	second.data = second_data;
	second.len = 2;
	fake.write_ret = -EIO;
	fake.fail_write_at = 2;

	EXPECT_EQ(-EIO, aicbt_patch_table_load_entries(&first, &ops));
	EXPECT_EQ(2, fake.write_calls);
	EXPECT_EQ(1, fake.free_calls);
}

TEST(PatchInfo, VersionAndPoweroffCallbacks) {
	uint32_t version_data[4] = {};
	uint32_t power_data[2] = {};
	struct aicbt_patch_table power = {};
	struct aicbt_patch_table version = {};
	FakeLoad fake;
	auto ops = load_ops_for(&fake);
	version.type = 0x06;
	version.data = version_data;
	version.len = 2;
	version.next = &power;
	power.type = AICBT_PT_PWRON;
	power.data = power_data;
	power.len = 1;

	EXPECT_EQ(0, aicbt_patch_table_load_entries(&version, &ops));
	EXPECT_EQ(1, fake.version_calls);
	EXPECT_EQ(1, fake.poweroff_calls);
	EXPECT_EQ(1, fake.write_calls);
	EXPECT_EQ(1, fake.free_calls);
}

static int cleanup_free_calls;

static void fake_cleanup_free(struct aicbt_patch_table *head)
{
	(void)head;
	cleanup_free_calls++;
}

TEST(PatchInfo, CleanupFreesOnce) {
	struct aicbt_patch_table entry = {};
	struct aicbt_patch_table *head = &entry;

	cleanup_free_calls = 0;
	EXPECT_EQ(-EIO, aicbt_patch_table_cleanup(&head, -EIO, fake_cleanup_free));
	EXPECT_EQ(1, cleanup_free_calls);
	EXPECT_EQ(nullptr, head);
	EXPECT_EQ(0, aicbt_patch_table_cleanup(&head, 0, fake_cleanup_free));
	EXPECT_EQ(1, cleanup_free_calls);
	EXPECT_EQ(0, aicbt_patch_table_cleanup(nullptr, 0, fake_cleanup_free));
	EXPECT_EQ(1, cleanup_free_calls);
}

TEST(PatchInfo, BleValidationHelpers) {
	int dummy;

	EXPECT_EQ(-ENOMEM, aicbt_ble_wakeup_alloc_result(nullptr));
	EXPECT_EQ(0, aicbt_ble_wakeup_alloc_result(&dummy));
	EXPECT_EQ(0, aicbt_ble_wakeup_word_count(0));
	EXPECT_EQ(0, aicbt_ble_wakeup_word_count(3));
	EXPECT_EQ(1, aicbt_ble_wakeup_word_count(4));
	EXPECT_EQ(4, aicbt_ble_wakeup_word_count(16));
	EXPECT_EQ(5, aicbt_ble_wakeup_word_count(20));
}

}  // namespace
