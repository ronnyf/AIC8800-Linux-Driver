/* Test shim for aicwf_debug.h: logging is a no-op in userspace tests. */
#ifndef _TEST_AICWF_DEBUG_H_
#define _TEST_AICWF_DEBUG_H_
#define LOGERROR 0x0001
#define LOGINFO 0x0002
#define LOGTRACE 0x0004
#define LOGDEBUG 0x0008
#define LOGDATA 0x0010
#define AICWFDBG(level, ...) do { } while (0)
#endif
