#ifndef _AIC_VENDOR_PARSE_H_
#define _AIC_VENDOR_PARSE_H_

#include <linux/slab.h>
#include <linux/types.h>
#include <net/netlink.h>

struct aic_mkeep_alive_req {
	u8 id;
	u8 *ip_pkt;
	u16 ip_pkt_len;
	u8 src_mac[6];
	u8 dst_mac[6];
	u32 period_msec;
};

/* Parse MKEEP_ALIVE attributes. On success req->ip_pkt is caller-owned;
 * on error it is freed and NULL. */
int aic_parse_mkeep_alive(const struct nlattr *data, int len, gfp_t kflags,
			  struct aic_mkeep_alive_req *req);
int aic_vendor_5ghz_channel_index(int i, int n_2ghz_channels);

#endif /* _AIC_VENDOR_PARSE_H_ */
