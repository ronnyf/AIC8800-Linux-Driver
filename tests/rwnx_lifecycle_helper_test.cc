#include <gtest/gtest.h>

extern "C" {
#include "rwnx_lifecycle_helper.h"
}

namespace {

TEST(RwnxConnectState, ErrorRestoresAllSavedStateWithAp) {
	const rwnx_connect_state previous = { 3, true, 1 };
	const rwnx_connect_state restored =
		rwnx_connect_error_restore(&previous, true, 0);

	EXPECT_EQ(3, restored.drv_conn_state);
	EXPECT_TRUE(restored.is_roam);
	EXPECT_EQ(1, restored.p2p_connected);
}

TEST(RwnxConnectState, ErrorWithoutApDisconnectsAndRestoresFlags) {
	const rwnx_connect_state previous = { 3, false, 0 };
	const rwnx_connect_state restored =
		rwnx_connect_error_restore(&previous, false, 0);

	EXPECT_EQ(0, restored.drv_conn_state);
	EXPECT_FALSE(restored.is_roam);
	EXPECT_EQ(0, restored.p2p_connected);
}

TEST(RwnxIfaceState, SuccessCommitsTypeAndIndexWithoutChangingCount) {
	const rwnx_iface_state current = { 1, true, 4, 4, 2 };
	const rwnx_iface_state next =
		rwnx_iface_add_if_result(&current, 7, 9, true, 255);

	EXPECT_EQ(7, next.iftype);
	EXPECT_TRUE(next.up);
	EXPECT_EQ(9, next.vif_index);
	EXPECT_EQ(4, next.monitor_vif);
	EXPECT_EQ(2, next.vif_started);
}

TEST(RwnxIfaceState, FailureRestoresTypeAndInvalidatesVif) {
	const rwnx_iface_state current = { 1, true, 4, 4, 2 };
	const rwnx_iface_state next =
		rwnx_iface_add_if_result(&current, 7, 9, false, 255);

	EXPECT_EQ(1, next.iftype);
	EXPECT_FALSE(next.up);
	EXPECT_EQ(255, next.vif_index);
	EXPECT_EQ(255, next.monitor_vif);
	EXPECT_EQ(2, next.vif_started);
}

TEST(RwnxIfaceState, FailurePreservesAnUnrelatedMonitor) {
	const rwnx_iface_state current = { 1, true, 4, 5, 2 };
	const rwnx_iface_state next =
		rwnx_iface_add_if_result(&current, 7, 9, false, 255);

	EXPECT_EQ(5, next.monitor_vif);
	EXPECT_EQ(255, next.vif_index);
}

}  // namespace
