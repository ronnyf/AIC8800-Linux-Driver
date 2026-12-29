#include "aic_rxbuff_pool.h"

struct rx_buff *aic_rxbuff_take(struct list_head *head, atomic_t *len)
{
	struct rx_buff *rxbuff;

	if (list_empty(head))
		return NULL;
	rxbuff = list_first_entry(head, struct rx_buff, queue);
	list_del_init(&rxbuff->queue);
	atomic_dec(len);
	return rxbuff;
}

void aic_rxbuff_return(struct rx_buff *rxbuff, struct list_head *head,
		       atomic_t *len)
{
	list_add_tail(&rxbuff->queue, head);
	atomic_inc(len);
}
