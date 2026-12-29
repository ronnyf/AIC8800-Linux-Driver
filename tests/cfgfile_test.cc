#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <cstring>

using ::testing::ElementsAre;

extern "C" {
#include <linux/if_ether.h>
#include "rwnx_defs.h"  // test shim: u8, struct rwnx_hw, phy tag structs
#include "fake_firmware.h"
#include "rwnx_cfgfile.h"
}

namespace {

struct rwnx_hw hw;  // only ->dev is used, by the fake request_firmware

TEST(CfgFile, MacAddrParsed) {
	test_set_firmware("MAC_ADDR=aa:bb:cc:dd:ee:ff\n");
	struct rwnx_conf_file cfg{};
	ASSERT_EQ(0, rwnx_parse_configfile(&hw, "cfg", &cfg));
	EXPECT_THAT(cfg.mac_addr, ElementsAre(0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff));
}

TEST(CfgFile, CrlfMacAddrParsed) {
	test_set_firmware("MAC_ADDR=aa:bb:cc:dd:ee:ff\r\n");
	struct rwnx_conf_file cfg{};
	ASSERT_EQ(0, rwnx_parse_configfile(&hw, "cfg", &cfg));
	EXPECT_THAT(cfg.mac_addr, ElementsAre(0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff));
}

TEST(CfgFile, MissingMacTagUsesDefault) {
	test_set_firmware("OTHER=1\n");
	struct rwnx_conf_file cfg{};
	ASSERT_EQ(0, rwnx_parse_configfile(&hw, "cfg", &cfg));
	EXPECT_THAT(cfg.mac_addr, ElementsAre(0, 111, 111, 111, 111, 0));
}

// 17 chars after '=', so the line matches the tag and reaches sscanf;
// 'zz' is not hex, so the parse must fall back to the default.
TEST(CfgFile, MalformedMacUsesDefault) {
	test_set_firmware("MAC_ADDR=aa:bb:cc:dd:ee:zz\n");
	struct rwnx_conf_file cfg{};
	ASSERT_EQ(0, rwnx_parse_configfile(&hw, "cfg", &cfg));
	EXPECT_THAT(cfg.mac_addr, ElementsAre(0, 111, 111, 111, 111, 0));
}

// No trailing newline: the '1' sits past `size` in the backing buffer.
// sscanf() on the raw firmware pointer would read it and turn 0xff into
// 0xf1; the value must be copied out bounded by size.
TEST(CfgFile, LastLineWithoutNewlineDoesNotOverRead) {
	static const char backing[] = "MAC_ADDR=aa:bb:cc:dd:ee:ff1";
	test_set_firmware_bytes(backing, sizeof("MAC_ADDR=aa:bb:cc:dd:ee:ff") - 1);
	struct rwnx_conf_file cfg{};
	ASSERT_EQ(0, rwnx_parse_configfile(&hw, "cfg", &cfg));
	EXPECT_THAT(cfg.mac_addr, ElementsAre(0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff));
}

TEST(CfgFile, MissingFirmwareReturnsError) {
	test_fail_firmware();
	struct rwnx_conf_file cfg{};
	EXPECT_LT(rwnx_parse_configfile(&hw, "cfg", &cfg), 0);
}

TEST(PhyCfgFile, EmptyFileUsesDefaults) {
	test_set_firmware("");
	struct rwnx_phy_conf_file cfg;
	std::memset(&cfg, 0xff, sizeof(cfg));  // poison: unassigned fields must fail
	ASSERT_EQ(0, rwnx_parse_phy_configfile(&hw, "phy", &cfg, 1));
	EXPECT_EQ(1, cfg.trd.path_mapping);
	EXPECT_EQ(0u, cfg.trd.tx_dc_off_comp);
	EXPECT_THAT(cfg.karst.tx_iq_comp_2_4G, ElementsAre(0x01000000u, 0x01000000u));
	EXPECT_THAT(cfg.karst.rx_iq_comp_2_4G, ElementsAre(0x01000000u, 0x01000000u));
	EXPECT_THAT(cfg.karst.tx_iq_comp_5G, ElementsAre(0x01000000u, 0x01000000u));
	EXPECT_THAT(cfg.karst.rx_iq_comp_5G, ElementsAre(0x01000000u, 0x01000000u));
	EXPECT_EQ(1, cfg.karst.path_used);
}

TEST(PhyCfgFile, AllTagsOverrideDefaults) {
	test_set_firmware("TRD_PATH_MAPPING=00\n"
			  "TX_DC_OFF_COMP=deadbeef\n"
			  "KARST_TX_IQ_COMP_2_4G_PATH_0=11111111\n"
			  "KARST_TX_IQ_COMP_2_4G_PATH_1=22222222\n"
			  "KARST_RX_IQ_COMP_2_4G_PATH_0=33333333\n"
			  "KARST_RX_IQ_COMP_2_4G_PATH_1=44444444\n"
			  "KARST_TX_IQ_COMP_5G_PATH_0=55555555\n"
			  "KARST_TX_IQ_COMP_5G_PATH_1=66666666\n"
			  "KARST_RX_IQ_COMP_5G_PATH_0=77777777\n"
			  "KARST_RX_IQ_COMP_5G_PATH_1=88888888\n"
			  "KARST_DEFAULT_PATH=00\n");
	struct rwnx_phy_conf_file cfg;
	std::memset(&cfg, 0xff, sizeof(cfg));
	ASSERT_EQ(0, rwnx_parse_phy_configfile(&hw, "phy", &cfg, 1));
	EXPECT_EQ(0, cfg.trd.path_mapping);
	EXPECT_EQ(0xdeadbeefu, cfg.trd.tx_dc_off_comp);
	EXPECT_THAT(cfg.karst.tx_iq_comp_2_4G, ElementsAre(0x11111111u, 0x22222222u));
	EXPECT_THAT(cfg.karst.rx_iq_comp_2_4G, ElementsAre(0x33333333u, 0x44444444u));
	EXPECT_THAT(cfg.karst.tx_iq_comp_5G, ElementsAre(0x55555555u, 0x66666666u));
	EXPECT_THAT(cfg.karst.rx_iq_comp_5G, ElementsAre(0x77777777u, 0x88888888u));
	EXPECT_EQ(0, cfg.karst.path_used);
}

}  // namespace
