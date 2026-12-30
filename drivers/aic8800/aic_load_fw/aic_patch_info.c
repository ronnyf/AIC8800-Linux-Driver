#include <linux/kernel.h>
#include <linux/stddef.h>
#include <linux/string.h>

#include "aicwf_debug.h"
#include "aic_patch_info.h"

int aicbt_patch_btm_mode_len_valid(uint32_t len)
{
    if (len < 9)
        return -EINVAL;
    return 0;
}

int aicbt_patch_table_load_entries(struct aicbt_patch_table *head,
				   const struct aicbt_patch_load_ops *ops)
{
	struct aicbt_patch_table *p;
	int ret = 0, i;

	for (p = head; p != NULL; p = p->next) {
		uint32_t *data = p->data;

		if (AICBT_PT_BTMODE == p->type) {
			ret = aicbt_patch_btm_mode_len_valid(p->len);
			if (ret)
				goto free;
			ops->btmode(ops->ctx, p);
		}
		if (p->type == 0x06) {
			ops->version(ops->ctx, p);
			continue;
		}
		for (i = 0; i < p->len; i++) {
			ret = ops->write(ops->ctx, data[0], data[1]);
			if (ret)
				goto free;
			data += 2;
		}
		if (p->type == AICBT_PT_PWRON)
			ops->poweroff(ops->ctx);
	}

free:
	ops->free(ops->ctx, head);
	return ret;
}

int aicbt_patch_table_cleanup(struct aicbt_patch_table **head, int ret,
			      void (*free_fn)(struct aicbt_patch_table *head))
{
	if (head && *head) {
		free_fn(*head);
		*head = NULL;
	}
	return ret;
}

int aicbt_patch_info_unpack(struct aicbt_patch_info_t *patch_info, struct aicbt_patch_table *head_t)
{
    uint8_t *patch_info_array = (uint8_t*)patch_info;
    int base_len = 0;
    int memcpy_len = 0;
    int orig_len;

    if (!patch_info || !head_t)
        return -EINVAL;
    
    if (AICBT_PT_INF == head_t->type) {
        orig_len = head_t->len;
        if (!head_t->data || orig_len <= 0)
            return -EINVAL;
        base_len = ((offsetof(struct aicbt_patch_info_t,  ext_patch_nb_addr) - offsetof(struct aicbt_patch_info_t,  adid_addrinf) )/sizeof(uint32_t))/2;
        AICWFDBG(LOGDEBUG, "%s head_t->len:%d base_len:%d \r\n", __func__, head_t->len, base_len);

        if (head_t->len > base_len){
            patch_info->info_len = base_len;
            memcpy_len = patch_info->info_len + 1;//include ext patch nb     
        } else{
            patch_info->info_len = head_t->len;
            memcpy_len = patch_info->info_len;
        }
	head_t->len = patch_info->info_len;
        AICWFDBG(LOGDEBUG, "%s memcpy_len:%d \r\n", __func__, memcpy_len);   

        memcpy(((patch_info_array) + sizeof(patch_info->info_len)), 
            head_t->data, 
            memcpy_len * sizeof(uint32_t) * 2);
        AICWFDBG(LOGDEBUG, "%s adid_addrinf:%x addr_adid:%x \r\n", __func__, 
            ((struct aicbt_patch_info_t *)patch_info_array)->adid_addrinf,
            ((struct aicbt_patch_info_t *)patch_info_array)->addr_adid);

        if (patch_info->ext_patch_nb > 0){
            int index = 0;
            if (patch_info->ext_patch_nb > orig_len - memcpy_len)
                return -EINVAL;
            patch_info->ext_patch_param = (uint32_t *)(head_t->data + ((memcpy_len) * 2));
            
            for(index = 0; index < patch_info->ext_patch_nb; index++){
                AICWFDBG(LOGDEBUG, "%s id:%x addr:%x \r\n", __func__, 
                    *(patch_info->ext_patch_param + (index * 2)),
                    *(patch_info->ext_patch_param + (index * 2) + 1));
            }
        }

    }
    return 0;

}
