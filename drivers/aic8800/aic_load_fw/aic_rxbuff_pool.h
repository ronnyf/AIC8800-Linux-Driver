#ifndef _AIC_RXBUFF_POOL_H_
#define _AIC_RXBUFF_POOL_H_

#include <linux/atomic.h>
#include <linux/list.h>
#include <linux/types.h>

struct rx_buff {
	struct list_head queue;
	unsigned char *data;
	u32 len;
	uint8_t *start;
	uint8_t *end;
	uint8_t *read;
};

/* Caller holds the pool lock. Returns NULL when the pool is empty. */
struct rx_buff *aic_rxbuff_take(struct list_head *head, atomic_t *len);
void aic_rxbuff_return(struct rx_buff *rxbuff, struct list_head *head,
		       atomic_t *len);

#endif /* _AIC_RXBUFF_POOL_H_ */
