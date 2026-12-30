/* Test shim for <linux/completion.h>: completion state and a controllable wait. */
#ifndef _TEST_LINUX_COMPLETION_H_
#define _TEST_LINUX_COMPLETION_H_

struct completion {
	unsigned int done;
};

static inline void init_completion(struct completion *completion) {
	completion->done = 0;
}

static inline void complete(struct completion *completion) {
	completion->done = 1;
}

#define msecs_to_jiffies(milliseconds) (milliseconds)

long wait_for_completion_killable_timeout(struct completion *completion,
					  unsigned long timeout);

#endif
