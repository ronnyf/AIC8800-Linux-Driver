/*
 * Test shim replacing the real rwnx_defs.h (which pulls in skbuff,
 * cfg80211, ...). Only what rwnx_cfgfile.c needs. The phy tag structs
 * are copied field-for-field from lmac_msg.h; u8_l/u32_l are plain
 * uint8_t/uint32_t, which is layout-identical on little-endian hosts.
 */
#ifndef _TEST_RWNX_DEFS_H_
#define _TEST_RWNX_DEFS_H_
#include <stdint.h>
#include <string.h>  /* strlen, strncmp, memcpy: real header gets these via linux/string.h */
#include <stdio.h>   /* sscanf */

typedef uint8_t u8;
typedef uint32_t u32;
typedef uint8_t u8_l;
typedef uint32_t u32_l;

struct rwnx_hw {
	void *dev;
};

struct phy_trd_cfg_tag {
	u8_l path_mapping;
	u32_l tx_dc_off_comp;
};

struct phy_karst_cfg_tag {
	u32_l tx_iq_comp_2_4G[2];
	u32_l rx_iq_comp_2_4G[2];
	u32_l tx_iq_comp_5G[2];
	u32_l rx_iq_comp_5G[2];
	u8_l path_used;
};

#define LOGERROR 0x0001
#define RWNX_FN_ENTRY_STR ""
#define RWNX_DBG(...) do { } while (0)
#define AICWFDBG(level, ...) do { } while (0)

#endif /* _TEST_RWNX_DEFS_H_ */
