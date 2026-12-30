/* Test shim for <linux/spinlock.h>: single-threaded userspace tests. */
#ifndef _TEST_LINUX_SPINLOCK_H_
#define _TEST_LINUX_SPINLOCK_H_

typedef struct { int unused; } spinlock_t;

static inline void spin_lock_init(spinlock_t *lock) { (void)lock; }
static inline void spin_lock(spinlock_t *lock) { (void)lock; }
static inline void spin_unlock(spinlock_t *lock) { (void)lock; }
static inline void spin_lock_bh(spinlock_t *lock) { (void)lock; }
static inline void spin_unlock_bh(spinlock_t *lock) { (void)lock; }

#define lockdep_assert_held(lock) do { (void)(lock); } while (0)

#endif
