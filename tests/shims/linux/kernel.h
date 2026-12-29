/* Test shim for <linux/kernel.h>: errnos and pr_err only. */
#ifndef _TEST_LINUX_KERNEL_H_
#define _TEST_LINUX_KERNEL_H_
#include <errno.h>
#define pr_err(...) do { } while (0)
#endif
