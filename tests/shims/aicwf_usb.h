/* Minimal USB-device shim for the command manager's two member accesses. */
#ifndef _TEST_AICWF_USB_H_
#define _TEST_AICWF_USB_H_

#include "aicbluetooth_cmds.h"

struct aicwf_bus;

struct aic_usb_dev {
	struct rwnx_cmd_mgr cmd_mgr;
	struct aicwf_bus *bus_if;
};

#endif
