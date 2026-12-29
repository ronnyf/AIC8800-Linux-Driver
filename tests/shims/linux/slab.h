/* Test shim for <linux/slab.h>: kzalloc/kfree over calloc/free. */
#ifndef _TEST_LINUX_SLAB_H_
#define _TEST_LINUX_SLAB_H_
#include <stdlib.h>

typedef int gfp_t;
#define GFP_KERNEL 0
#define GFP_ATOMIC 1

static inline void *kzalloc(size_t size, gfp_t flags) {
	(void)flags;
	return calloc(1, size);
}
static inline void kfree(const void *p) { free((void *)p); }
#endif
