#include <gtest/gtest.h>

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <unordered_set>

extern "C" {
#include "aicwf_usb.h"
#include "aic_txrxif.h"
}

namespace {

std::unordered_set<void *> live_allocations;
size_t invalid_frees;
long wait_result;
std::function<void(struct completion *)> wait_hook;
size_t tx_count;
bool tx_saw_null_a2e_msg;
struct rwnx_cmd *tx_observed_cmd;
constexpr u16 kReqId = 0x1234;

}  // namespace

extern "C" void *test_kzalloc(size_t size, gfp_t flags) {
	(void)flags;
	void *ptr = std::calloc(1, size);
	if (ptr)
		live_allocations.insert(ptr);
	return ptr;
}

extern "C" void test_kfree(const void *ptr) {
	if (!ptr)
		return;
	void *mutable_ptr = const_cast<void *>(ptr);
	auto it = live_allocations.find(mutable_ptr);
	if (it == live_allocations.end()) {
		++invalid_frees;
		return;
	}
	live_allocations.erase(it);
	std::free(mutable_ptr);
}

extern "C" void test_alloc_reset() {
	live_allocations.clear();
	invalid_frees = 0;
}

extern "C" size_t test_alloc_live_count() {
	return live_allocations.size();
}

extern "C" size_t test_alloc_invalid_frees() {
	return invalid_frees;
}

extern "C" void test_wait_reset() {
	wait_result = 0;
	wait_hook = nullptr;
}

extern "C" long wait_for_completion_killable_timeout(
	struct completion *completion, unsigned long timeout) {
	(void)timeout;
	if (wait_hook)
		wait_hook(completion);
	return wait_result;
}

extern "C" void test_tx_reset() {
	tx_count = 0;
	tx_saw_null_a2e_msg = false;
	tx_observed_cmd = nullptr;
}

extern "C" size_t test_tx_count() {
	return tx_count;
}

extern "C" bool test_tx_saw_null_a2e_msg() {
	return tx_saw_null_a2e_msg;
}

extern "C" int test_aicwf_bus_txmsg(struct aicwf_bus *bus, u8 *msg, uint len) {
	(void)bus;
	(void)msg;
	(void)len;
	++tx_count;
	if (tx_observed_cmd)
		tx_saw_null_a2e_msg = tx_observed_cmd->a2e_msg == nullptr;
	return 0;
}

namespace {

struct rwnx_cmd *make_command(struct rwnx_cmd_mgr *mgr, u16 reqid,
			      void *cfm, size_t cfm_len) {
	(void)mgr;
	struct lmac_msg *msg =
		static_cast<struct lmac_msg *>(kzalloc(sizeof(*msg), GFP_KERNEL));
	if (!msg)
		return nullptr;
	msg->id = reqid;
	msg->dest_id = TASK_DBG;
	msg->src_id = DRV_TASK_ID;
	msg->param_len = 0;

	struct rwnx_cmd *cmd =
		static_cast<struct rwnx_cmd *>(kzalloc(sizeof(*cmd), GFP_KERNEL));
	if (!cmd) {
		kfree(msg);
		return nullptr;
	}
	cmd->id = msg->id;
	cmd->reqid = reqid;
	cmd->a2e_msg = msg;
	cmd->e2a_msg = static_cast<char *>(cfm);
	cmd->e2a_msg_len = cfm_len;
	cmd->flags = RWNX_CMD_FLAG_REQ_CFM;
	return cmd;
}

void deliver_reply(struct rwnx_cmd_mgr *mgr, u16 id, const void *param,
		   u16 param_len) {
	struct ipc_e2a_msg msg = {};
	msg.id = id;
	msg.param_len = param_len;
	if (param && param_len)
		std::memcpy(msg.param, param, param_len);
	mgr->msgind(mgr, &msg, nullptr);
}

class CmdMgrTest : public ::testing::Test {
protected:
	void SetUp() override {
		test_alloc_reset();
		test_wait_reset();
		test_tx_reset();
		std::memset(&usb, 0, sizeof(usb));
		std::memset(&bus, 0, sizeof(bus));
		bus.state = BUS_UP_ST;
		bus.cmd_buf = cmd_buf;
		usb.bus_if = &bus;
		rwnx_cmd_mgr_init(&usb.cmd_mgr);
		usb.cmd_mgr.usbdev = &usb;
		active_mgr = &usb.cmd_mgr;
	}

	void TearDown() override {
		EXPECT_EQ(test_alloc_invalid_frees(), 0u);
		EXPECT_EQ(test_alloc_live_count(), 0u);
		active_mgr = nullptr;
	}

	struct aic_usb_dev usb;
	struct aicwf_bus bus;
	u8 cmd_buf[CMD_BUF_MAX];
	struct rwnx_cmd_mgr *active_mgr;
};

}  // namespace

TEST_F(CmdMgrTest, QueueFullFreesCommand) {
	usb.cmd_mgr.max_queue_sz = 0;
	struct rwnx_cmd *cmd = make_command(&usb.cmd_mgr, kReqId, nullptr, 0);
	ASSERT_NE(cmd, nullptr);

	EXPECT_EQ(usb.cmd_mgr.queue(&usb.cmd_mgr, cmd), -ENOMEM);
	EXPECT_EQ(usb.cmd_mgr.queue_sz, 0u);
	EXPECT_EQ(test_tx_count(), 0u);
}

TEST_F(CmdMgrTest, CrashedQueueFreesCommand) {
	usb.cmd_mgr.state = RWNX_CMD_MGR_STATE_CRASHED;
	struct rwnx_cmd *cmd = make_command(&usb.cmd_mgr, kReqId, nullptr, 0);
	ASSERT_NE(cmd, nullptr);

	EXPECT_EQ(usb.cmd_mgr.queue(&usb.cmd_mgr, cmd), -EPIPE);
	EXPECT_EQ(test_tx_count(), 0u);
}

TEST_F(CmdMgrTest, SuccessTransfersMessageAndFreesCommand) {
	struct rwnx_cmd *cmd = make_command(&usb.cmd_mgr, kReqId, nullptr, 0);
	ASSERT_NE(cmd, nullptr);
	tx_observed_cmd = cmd;
	wait_result = 1;
	wait_hook = [this](struct completion *) {
		deliver_reply(active_mgr, kReqId, nullptr, 0);
	};

	EXPECT_EQ(usb.cmd_mgr.queue(&usb.cmd_mgr, cmd), 0);
	EXPECT_TRUE(test_tx_saw_null_a2e_msg());
	EXPECT_EQ(usb.cmd_mgr.state, RWNX_CMD_MGR_STATE_INITED);
	EXPECT_EQ(usb.cmd_mgr.queue_sz, 0u);
	EXPECT_EQ(test_tx_count(), 1u);
	tx_observed_cmd = nullptr;
}

TEST_F(CmdMgrTest, TimeoutMarksManagerCrashed) {
	struct rwnx_cmd *cmd = make_command(&usb.cmd_mgr, kReqId, nullptr, 0);
	ASSERT_NE(cmd, nullptr);
	wait_result = 0;

	EXPECT_EQ(usb.cmd_mgr.queue(&usb.cmd_mgr, cmd), -ETIMEDOUT);
	EXPECT_EQ(usb.cmd_mgr.state, RWNX_CMD_MGR_STATE_CRASHED);
	EXPECT_EQ(usb.cmd_mgr.queue_sz, 0u);
}

TEST_F(CmdMgrTest, InterruptedWaitReturnsErrorWithoutCrashing) {
	struct rwnx_cmd *cmd = make_command(&usb.cmd_mgr, kReqId, nullptr, 0);
	ASSERT_NE(cmd, nullptr);
	wait_result = -ERESTARTSYS;

	EXPECT_EQ(usb.cmd_mgr.queue(&usb.cmd_mgr, cmd), -ERESTARTSYS);
	EXPECT_EQ(usb.cmd_mgr.state, RWNX_CMD_MGR_STATE_INITED);
	EXPECT_EQ(usb.cmd_mgr.queue_sz, 0u);
}

TEST_F(CmdMgrTest, ReplyBetweenTimeoutAndLockIsSuccess) {
	struct rwnx_cmd *cmd = make_command(&usb.cmd_mgr, kReqId, nullptr, 0);
	ASSERT_NE(cmd, nullptr);
	wait_result = 0;
	wait_hook = [this](struct completion *) {
		deliver_reply(active_mgr, kReqId, nullptr, 0);
	};

	EXPECT_EQ(usb.cmd_mgr.queue(&usb.cmd_mgr, cmd), 0);
	EXPECT_EQ(usb.cmd_mgr.state, RWNX_CMD_MGR_STATE_INITED);
	EXPECT_EQ(usb.cmd_mgr.queue_sz, 0u);
}

TEST_F(CmdMgrTest, ConfirmationLongerThanBufferIsTruncated) {
	struct {
		u8 data[4];
		u8 guard[4];
	} cfm = {};
	std::memset(cfm.guard, 0xa5, sizeof(cfm.guard));
	struct rwnx_cmd *cmd = make_command(&usb.cmd_mgr, kReqId, &cfm,
					    sizeof(cfm.data));
	ASSERT_NE(cmd, nullptr);
	const u8 reply[8] = {1, 2, 3, 4, 5, 6, 7, 8};
	wait_result = 1;
	wait_hook = [this, &reply](struct completion *) {
		deliver_reply(active_mgr, kReqId, reply, sizeof(reply));
	};

	EXPECT_EQ(usb.cmd_mgr.queue(&usb.cmd_mgr, cmd), 0);
	for (size_t i = 0; i < sizeof(cfm.data); ++i)
		EXPECT_EQ(cfm.data[i], reply[i]);
	for (size_t i = 0; i < sizeof(cfm.guard); ++i)
		EXPECT_EQ(cfm.guard[i], 0xa5);
}

TEST_F(CmdMgrTest, ConfirmationShorterThanBufferIsZeroed) {
	struct dbg_mem_read_cfm cfm;
	std::memset(&cfm, 0xa5, sizeof(cfm));
	const u32 address = 0x12345678;
	wait_result = 1;
	wait_hook = [this, &address](struct completion *) {
		deliver_reply(active_mgr, DBG_MEM_READ_CFM, &address,
			      sizeof(address));
	};

	EXPECT_EQ(rwnx_send_dbg_mem_read_req(&usb, 0x1000, &cfm), 0);
	EXPECT_EQ(cfm.memaddr, address);
	EXPECT_EQ(cfm.memdata, 0u);
}

TEST_F(CmdMgrTest, DeinitAllowsMissingCallbacks) {
	usb.cmd_mgr.print = nullptr;
	usb.cmd_mgr.drain = nullptr;

	rwnx_cmd_mgr_deinit(&usb.cmd_mgr);

	EXPECT_EQ(usb.cmd_mgr.print, nullptr);
	EXPECT_EQ(usb.cmd_mgr.drain, nullptr);
}

TEST_F(CmdMgrTest, DrainCancelsQueuedCommand) {
	struct rwnx_cmd *cmd = make_command(&usb.cmd_mgr, kReqId, nullptr, 0);
	ASSERT_NE(cmd, nullptr);
	wait_result = 1;
	wait_hook = [this](struct completion *) {
		active_mgr->drain(active_mgr);
	};

	EXPECT_EQ(usb.cmd_mgr.queue(&usb.cmd_mgr, cmd), -ECANCELED);
	EXPECT_EQ(usb.cmd_mgr.state, RWNX_CMD_MGR_STATE_INITED);
	EXPECT_EQ(usb.cmd_mgr.queue_sz, 0u);
}
