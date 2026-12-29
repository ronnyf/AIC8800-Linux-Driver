#include <gtest/gtest.h>

extern "C" {
#include "aic_rxbuff_pool.h"
}

namespace {

struct Pool {
	struct list_head head;
	atomic_t len;
	Pool() : len{0} { INIT_LIST_HEAD(&head); }
	void push(struct rx_buff *b) {
		list_add_tail(&b->queue, &head);
		atomic_inc(&len);
	}
};

TEST(RxbuffPool, EmptyTakeReturnsNull) {
	Pool p;
	EXPECT_EQ(nullptr, aic_rxbuff_take(&p.head, &p.len));
	EXPECT_EQ(0, atomic_read(&p.len));
}

TEST(RxbuffPool, TakeIsFifoAndDecrements) {
	Pool p;
	struct rx_buff a{}, b{}, c{};
	p.push(&a);
	p.push(&b);
	p.push(&c);
	EXPECT_EQ(3, atomic_read(&p.len));
	EXPECT_EQ(&a, aic_rxbuff_take(&p.head, &p.len));
	EXPECT_EQ(&b, aic_rxbuff_take(&p.head, &p.len));
	EXPECT_EQ(1, atomic_read(&p.len));
	EXPECT_EQ(&c, aic_rxbuff_take(&p.head, &p.len));
	EXPECT_EQ(0, atomic_read(&p.len));
	EXPECT_EQ(nullptr, aic_rxbuff_take(&p.head, &p.len));
}

TEST(RxbuffPool, ReturnGoesToTail) {
	Pool p;
	struct rx_buff a{}, b{};
	p.push(&a);
	p.push(&b);
	EXPECT_EQ(&a, aic_rxbuff_take(&p.head, &p.len));
	aic_rxbuff_return(&a, &p.head, &p.len);
	EXPECT_EQ(2, atomic_read(&p.len));
	EXPECT_EQ(&b, aic_rxbuff_take(&p.head, &p.len));
	EXPECT_EQ(&a, aic_rxbuff_take(&p.head, &p.len));
}

}  // namespace
