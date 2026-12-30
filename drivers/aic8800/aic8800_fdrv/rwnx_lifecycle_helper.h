#ifndef _RWNX_LIFECYCLE_HELPER_H_
#define _RWNX_LIFECYCLE_HELPER_H_

#ifdef __KERNEL__
#include <linux/types.h>
#else
#include <stdbool.h>
#endif

struct rwnx_connect_state {
	int drv_conn_state;
	bool is_roam;
	int p2p_connected;
};

static inline struct rwnx_connect_state
rwnx_connect_error_restore(const struct rwnx_connect_state *previous,
			   bool has_ap, int disconnected_state)
{
	struct rwnx_connect_state restored = *previous;

	if (!has_ap)
		restored.drv_conn_state = disconnected_state;
	return restored;
}

struct rwnx_iface_state {
	int iftype;
	bool up;
	int vif_index;
	int monitor_vif;
	int vif_started;
};

static inline struct rwnx_iface_state
rwnx_iface_add_if_result(const struct rwnx_iface_state *before,
			 int new_iftype, int new_vif_index, bool success,
			 int invalid_vif)
{
	struct rwnx_iface_state next = *before;

	if (success) {
		next.iftype = new_iftype;
		next.vif_index = new_vif_index;
	} else {
		next.up = false;
		if (next.monitor_vif == next.vif_index)
			next.monitor_vif = invalid_vif;
		next.vif_index = invalid_vif;
	}
	return next;
}

#endif /* _RWNX_LIFECYCLE_HELPER_H_ */
