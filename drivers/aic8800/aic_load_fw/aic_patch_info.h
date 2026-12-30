#ifndef _AIC_PATCH_INFO_H_
#define _AIC_PATCH_INFO_H_

#include <linux/types.h>
#ifdef __KERNEL__
#include <linux/errno.h>
#else
#include <errno.h>
#endif

#define AICBT_PT_TAG          "AICBT_PT_TAG"
#define AICBT_PT_INF          0x0
#define AICBT_PT_TRAP         0x01
#define AICBT_PT_B4           0x02
#define AICBT_PT_BTMODE       0x03
#define AICBT_PT_PWRON        0x04
#define AICBT_PT_AF           0x05

struct aicbt_patch_table {
	char     *name;
	uint32_t type;
	uint32_t *data;
	uint32_t len;
	struct aicbt_patch_table *next;
};

struct aicbt_patch_load_ops {
	void *ctx;
	int (*write)(void *ctx, uint32_t addr, uint32_t data);
	void (*free)(void *ctx, struct aicbt_patch_table *head);
	void (*btmode)(void *ctx, struct aicbt_patch_table *entry);
	void (*version)(void *ctx, struct aicbt_patch_table *entry);
	void (*poweroff)(void *ctx);
};

struct aicbt_patch_info_t {
    uint32_t info_len;
//base len start
    uint32_t adid_addrinf;
    uint32_t addr_adid;
    uint32_t patch_addrinf;
    uint32_t addr_patch;
    uint32_t reset_addr;
    uint32_t reset_val;
    uint32_t adid_flag_addr;
    uint32_t adid_flag;
//base len end
//ext patch nb
    uint32_t ext_patch_nb_addr;
    uint32_t ext_patch_nb;
    uint32_t *ext_patch_param;

};

int aicbt_patch_btm_mode_len_valid(uint32_t len);
int aicbt_patch_table_load_entries(struct aicbt_patch_table *head,
				   const struct aicbt_patch_load_ops *ops);
int aicbt_patch_table_cleanup(struct aicbt_patch_table **head, int ret,
			      void (*free_fn)(struct aicbt_patch_table *head));

static inline int aicbt_ble_wakeup_alloc_result(const void *ptr)
{
	return ptr ? 0 : -ENOMEM;
}

static inline unsigned int aicbt_ble_wakeup_word_count(unsigned int size)
{
	return size / 4;
}
int aicbt_patch_info_unpack(struct aicbt_patch_info_t *patch_info, struct aicbt_patch_table *head_t);

#endif /* _AIC_PATCH_INFO_H_ */
