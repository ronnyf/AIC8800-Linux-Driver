/* Test shim for <linux/atomic.h>: plain counters. */
#ifndef _TEST_LINUX_ATOMIC_H_
#define _TEST_LINUX_ATOMIC_H_
typedef struct { int counter; } atomic_t;
#define ATOMIC_INIT(i) { (i) }
static inline int atomic_read(const atomic_t *v) { return v->counter; }
static inline void atomic_inc(atomic_t *v) { v->counter++; }
static inline void atomic_dec(atomic_t *v) { v->counter--; }
#endif
