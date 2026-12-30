#ifndef _TEST_LINUX_FS_H_
#define _TEST_LINUX_FS_H_

#include <stdint.h>

typedef uint16_t umode_t;
struct file { int dummy; };

#ifdef __cplusplus
extern "C" {
#endif
struct file *filp_open(const char *path, int flags, umode_t mode);
#ifdef __cplusplus
}
#endif

#endif
