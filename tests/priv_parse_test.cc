#include <gtest/gtest.h>
#include <cerrno>

extern "C" {
#include "aic_priv_parse.h"
}

namespace {

TEST(EfuseUsrdata, ReadAll) {
	char *argv[] = {const_cast<char *>("efuse_usrdata")};
	cmd_ef_usrdata_t out;
	ASSERT_EQ(0, aic_priv_parse_efuse_usrdata(1, argv, &out));
	EXPECT_EQ(0, out.func);
	EXPECT_EQ(3, out.cnt);
}

TEST(EfuseUsrdata, ReadOneArgRejected) {
	char *argv[] = {const_cast<char *>("efuse_usrdata"), const_cast<char *>("1")};
	cmd_ef_usrdata_t out;
	EXPECT_EQ(-EINVAL, aic_priv_parse_efuse_usrdata(2, argv, &out));
}

TEST(EfuseUsrdata, ReadWithCnt) {
	char *argv[] = {const_cast<char *>("efuse_usrdata"), const_cast<char *>("0"), const_cast<char *>("2")};
	cmd_ef_usrdata_t out;
	ASSERT_EQ(0, aic_priv_parse_efuse_usrdata(3, argv, &out));
	EXPECT_EQ(0, out.func);
	EXPECT_EQ(2, out.cnt);
}

// #134: cnt above the 3-word usrdata array must be rejected.
TEST(EfuseUsrdata, CntTooLargeRejected) {
	char *argv[] = {const_cast<char *>("efuse_usrdata"), const_cast<char *>("0"), const_cast<char *>("4")};
	cmd_ef_usrdata_t out;
	EXPECT_EQ(-EINVAL, aic_priv_parse_efuse_usrdata(3, argv, &out));
}

// #134: write (func=1) with fewer than 3+cnt args must be rejected.
TEST(EfuseUsrdata, WriteMissingValuesRejected) {
	char *argv[] = {const_cast<char *>("efuse_usrdata"), const_cast<char *>("1"), const_cast<char *>("2"), const_cast<char *>("aa")};
	cmd_ef_usrdata_t out;
	EXPECT_EQ(-EINVAL, aic_priv_parse_efuse_usrdata(4, argv, &out));
}

TEST(EfuseUsrdata, WriteValues) {
	char *argv[] = {const_cast<char *>("efuse_usrdata"), const_cast<char *>("1"), const_cast<char *>("2"), const_cast<char *>("aa"), const_cast<char *>("bb")};
	cmd_ef_usrdata_t out;
	ASSERT_EQ(0, aic_priv_parse_efuse_usrdata(5, argv, &out));
	EXPECT_EQ(1, out.func);
	EXPECT_EQ(2, out.cnt);
	EXPECT_EQ(0xaa, out.usrdata[0]);
	EXPECT_EQ(0xbb, out.usrdata[1]);
}

TEST(CommandStrtoul, Bases) {
	EXPECT_EQ(42u, command_strtoul("42", nullptr, 10));
	EXPECT_EQ(0xab, command_strtoul("0xab", nullptr, 0));
	EXPECT_EQ(511u, command_strtoul("0777", nullptr, 0));
	EXPECT_EQ(10u, command_strtoul("10", nullptr, 0));
	EXPECT_EQ(-1u, command_strtoul("-1", nullptr, 10));
}

}  // namespace
