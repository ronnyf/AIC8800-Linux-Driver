#ifndef _AIC_DC_PATCH_H_
#define _AIC_DC_PATCH_H_

#include <linux/kernel.h>
#include <linux/types.h>

#define AIC_DC_PATCH_DESCRIBE_SIZE 124

struct aic_dc_patch_ops {
	void *ctx;
	int (*block_write)(void *ctx, u32 addr, u32 len, u32 *dst);
	int (*write)(void *ctx, u32 addr, u32 data);
	void (*release)(void *ctx, u32 **dst);
};

static inline bool aic_dc_patch_size_valid(int size)
{
	return size >= 128 && (size - 128) % 8 == 0;
}

static inline int aic_dc_patch_load(u32 *dst, int size,
				    const struct aic_dc_patch_ops *ops)
{
	int err = 0;
	unsigned int i;

	if (!dst)
		return -1;
	if (!aic_dc_patch_size_valid(size)) {
		err = -EINVAL;
		goto out;
	}

	err = ops->block_write(ops->ctx, dst[0],
			       AIC_DC_PATCH_DESCRIBE_SIZE + 4, dst);
	if (err)
		goto out;

	for (i = 128 / 4; i + 1 < (unsigned int)size / 4; i += 2) {
		err = ops->write(ops->ctx, dst[i], dst[i + 1]);
		if (err)
			break;
	}

out:
	ops->release(ops->ctx, &dst);
	return err;
}

#endif /* _AIC_DC_PATCH_H_ */
