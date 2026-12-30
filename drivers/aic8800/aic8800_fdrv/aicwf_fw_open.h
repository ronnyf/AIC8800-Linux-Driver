#ifndef _AICWF_FW_OPEN_H_
#define _AICWF_FW_OPEN_H_

#include <linux/fs.h>
#include <linux/fs_struct.h>

#ifndef scoped_with_init_fs
#define scoped_with_init_fs()
#endif

static inline struct file *aic_fw_filp_open(const char *path, int flags, umode_t mode)
{
	scoped_with_init_fs()
		return filp_open(path, flags, mode);
}

#endif /* _AICWF_FW_OPEN_H_ */
