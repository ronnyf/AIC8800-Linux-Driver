/* Test shim for <linux/slab.h>: kzalloc/kfree over calloc/free. */
#ifndef _TEST_LINUX_SLAB_H_
#define _TEST_LINUX_SLAB_H_
#include <stdlib.h>

typedef int gfp_t;
#define GFP_KERNEL 0
#define GFP_ATOMIC 1

#ifdef AIC8800_TEST_ALLOC
void *test_kzalloc(size_t size, gfp_t flags);
void test_kfree(const void *p);
static inline void *kzalloc(size_t size, gfp_t flags) {
	return test_kzalloc(size, flags);
}
static inline void kfree(const void *p) { test_kfree(p); }
#else
static inline void *kzalloc(size_t size, gfp_t flags) {
	(void)flags;
	return calloc(1, size);
}
static inline void kfree(const void *p) { free((void *)p); }
#endif
#endif
