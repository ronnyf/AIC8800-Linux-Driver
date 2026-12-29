#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <net/netlink.h>

#include "aicwf_debug.h"
#include "aic_vendor.h"
#include "aic_vendor_parse.h"

#define MKEEP_ALIVE_IP_PKT_MAX 256

int aic_parse_mkeep_alive(const struct nlattr *data, int len, gfp_t kflags,
			  struct aic_mkeep_alive_req *req)
{
	int ret = 0, rem, type;
	const struct nlattr *iter;

	memset(req, 0, sizeof(*req));
	nla_for_each_attr(iter, data, len, rem) {
		type = nla_type(iter);
		switch (type) {
		case MKEEP_ALIVE_ATTRIBUTE_ID:
			req->id = nla_get_u8(iter);
			break;
		case MKEEP_ALIVE_ATTRIBUTE_IP_PKT_LEN:
			if (req->ip_pkt) {
				ret = -EINVAL;
				goto err;
			}
			req->ip_pkt_len = nla_get_u16(iter);
			if (req->ip_pkt_len > MKEEP_ALIVE_IP_PKT_MAX) {
				ret = -EINVAL;
				goto err;
			}
			break;
		case MKEEP_ALIVE_ATTRIBUTE_IP_PKT:
			if (req->ip_pkt) {
				ret = -EINVAL;
				goto err;
			}
			if (!req->ip_pkt_len) {
				ret = -EINVAL;
				AICWFDBG(LOGINFO, "ip packet length is 0\n");
				goto err;
			}
			if (nla_len(iter) < req->ip_pkt_len) {
				ret = -EINVAL;
				goto err;
			}
			req->ip_pkt = (u8 *)kzalloc(req->ip_pkt_len, kflags);
			if (req->ip_pkt == NULL) {
				ret = -ENOMEM;
				AICWFDBG(LOGINFO, "Failed to allocate mem for ip packet\n");
				goto err;
			}
			memcpy(req->ip_pkt, (u8 *)nla_data(iter), req->ip_pkt_len);
			break;
		case MKEEP_ALIVE_ATTRIBUTE_SRC_MAC_ADDR:
			memcpy(req->src_mac, nla_data(iter), 6);
			break;
		case MKEEP_ALIVE_ATTRIBUTE_DST_MAC_ADDR:
			memcpy(req->dst_mac, nla_data(iter), 6);
			break;
		case MKEEP_ALIVE_ATTRIBUTE_PERIOD_MSEC:
			req->period_msec = nla_get_u32(iter);
			break;
		default:
			pr_err("%s(%d), Unknown type: %d\n", __func__, __LINE__, type);
			ret = -EINVAL;
			goto err;
		}
	}

	if (req->ip_pkt == NULL) {
		ret = -EINVAL;
		AICWFDBG(LOGINFO, "ip packet is NULL\n");
		goto err;
	}
	return 0;

err:
	kfree(req->ip_pkt);
	req->ip_pkt = NULL;
	return ret;
}

int aic_vendor_5ghz_channel_index(int i, int n_2ghz_channels)
{
	return i - n_2ghz_channels;
}
