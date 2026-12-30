/* Minimal bus shim for aicbluetooth_cmds.c; no USB or netdev behaviour. */
#ifndef _TEST_AICWF_TXRXIF_H_
#define _TEST_AICWF_TXRXIF_H_

#include <linux/types.h>

#define CMD_BUF_MAX 1536

enum aicwf_bus_state {
	BUS_DOWN_ST,
	BUS_UP_ST,
};

struct aicwf_bus {
	enum aicwf_bus_state state;
	u8 *cmd_buf;
};

int test_aicwf_bus_txmsg(struct aicwf_bus *bus, u8 *msg, uint len);

static inline int aicwf_bus_txmsg(struct aicwf_bus *bus, u8 *msg, uint len) {
	return test_aicwf_bus_txmsg(bus, msg, len);
}

#endif
