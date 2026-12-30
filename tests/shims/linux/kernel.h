/* Test shim for <linux/kernel.h>: errnos and pr_err only. */
#ifndef _TEST_LINUX_KERNEL_H_
#define _TEST_LINUX_KERNEL_H_
#include <errno.h>
#define pr_err(...) do { } while (0)
#define WARN(condition, ...) (condition)
#ifndef ERESTARTSYS
#define ERESTARTSYS 512
#endif

static inline int in_softirq(void) { return 0; }
#endif
