/* Test shim for the kernel module header used by aicbluetooth_cmds.c. */
#ifndef _TEST_LINUX_MODULE_H_
#define _TEST_LINUX_MODULE_H_

#include <linux/types.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/slab.h>
#include <linux/string.h>

#define BIT(nr) (1UL << (nr))

struct work_struct { int unused; };
struct workqueue_struct;

#endif
