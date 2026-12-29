/* Test shim for <linux/version.h>: modern kernel. */
#ifndef _TEST_LINUX_VERSION_H_
#define _TEST_LINUX_VERSION_H_
#define LINUX_VERSION_CODE 0x060400
#define KERNEL_VERSION(a, b, c) (((a) << 16) + ((b) << 8) + (c))
#endif
