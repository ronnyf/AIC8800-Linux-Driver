#include <gtest/gtest.h>
#include <cstring>

extern "C" {
#include <linux/if_ether.h>
#include "rwnx_defs.h"  // test shim: u8, struct rwnx_hw, phy tag structs
#include "fake_firmware.h"
#include "rwnx_cfgfile.h"
}

namespace {

struct rwnx_hw hw;  // only ->dev is used, by the fake request_firmware

const u8 kDefaultMac[ETH_ALEN] = {0, 111, 111, 111, 111, 0};

TEST(CfgFile, MacAddrParsed) {
	test_set_firmware("MAC_ADDR=aa:bb:cc:dd:ee:ff\n");
	struct rwnx_conf_file cfg{};
	ASSERT_EQ(0, rwnx_parse_configfile(&hw, "cfg", &cfg));
	EXPECT_EQ(0xaa, cfg.mac_addr[0]);
	EXPECT_EQ(0xff, cfg.mac_addr[5]);
}

TEST(CfgFile, MissingMacTagUsesDefault) {
	test_set_firmware("OTHER=1\n");
	struct rwnx_conf_file cfg{};
	ASSERT_EQ(0, rwnx_parse_configfile(&hw, "cfg", &cfg));
	EXPECT_EQ(0, memcmp(cfg.mac_addr, kDefaultMac, ETH_ALEN));
}

TEST(CfgFile, MalformedMacUsesDefault) {
	test_set_firmware("MAC_ADDR=aa:bb:cc:dd:ee:zz\n");
	struct rwnx_conf_file cfg{};
	ASSERT_EQ(0, rwnx_parse_configfile(&hw, "cfg", &cfg));
	EXPECT_EQ(0, memcmp(cfg.mac_addr, kDefaultMac, ETH_ALEN));
}

TEST(CfgFile, MissingFirmwareReturnsError) {
	test_fail_firmware();
	struct rwnx_conf_file cfg{};
	EXPECT_LT(rwnx_parse_configfile(&hw, "cfg", &cfg), 0);
}

TEST(PhyCfgFile, EmptyFileUsesDefaults) {
	test_set_firmware("");
	struct rwnx_phy_conf_file cfg{};
	ASSERT_EQ(0, rwnx_parse_phy_configfile(&hw, "phy", &cfg, 1));
	EXPECT_EQ(1, cfg.trd.path_mapping);
	EXPECT_EQ(0u, cfg.trd.tx_dc_off_comp);
	EXPECT_EQ(0x01000000u, cfg.karst.tx_iq_comp_2_4G[0]);
	EXPECT_EQ(0x01000000u, cfg.karst.rx_iq_comp_5G[1]);
	EXPECT_EQ(1, cfg.karst.path_used);
}

TEST(PhyCfgFile, TagsOverrideDefaults) {
	test_set_firmware("TRD_PATH_MAPPING=00\n"
			  "TX_DC_OFF_COMP=deadbeef\n"
			  "KARST_TX_IQ_COMP_2_4G_PATH_0=01020304\n"
			  "KARST_DEFAULT_PATH=00\n");
	struct rwnx_phy_conf_file cfg{};
	ASSERT_EQ(0, rwnx_parse_phy_configfile(&hw, "phy", &cfg, 1));
	EXPECT_EQ(0, cfg.trd.path_mapping);
	EXPECT_EQ(0xdeadbeefu, cfg.trd.tx_dc_off_comp);
	EXPECT_EQ(0x01020304u, cfg.karst.tx_iq_comp_2_4G[0]);
	EXPECT_EQ(0x01000000u, cfg.karst.tx_iq_comp_2_4G[1]);  // untouched
	EXPECT_EQ(0, cfg.karst.path_used);
}

}  // namespace
