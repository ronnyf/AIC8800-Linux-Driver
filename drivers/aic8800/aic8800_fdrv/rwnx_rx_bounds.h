#ifndef _RWNX_RX_BOUNDS_H_
#define _RWNX_RX_BOUNDS_H_

#include <linux/types.h>

/* A-MSDU subframe: needs the full LLC/SNAP + ethertype (8 bytes) and
 * must fit in the remaining bytes of the parent skb (14-byte header). */
static inline bool rwnx_amsdu_subframe_valid(u16 sublen, unsigned int remaining)
{
	return remaining >= 14 && sublen >= 8 && sublen <= remaining - 14;
}

/* Scan result: the fixed header must fit in param_len, and the frame
 * (len bytes at payload_offset) must fit in param_len as well. */
static inline bool rwnx_scan_ind_in_bounds(unsigned int payload_offset,
					   u16 len, unsigned int min_len,
					   u16 param_len)
{
	return param_len >= payload_offset && len >= min_len &&
	       payload_offset + len <= param_len;
}

/* CMD_RSP body is struct ipc_e2a_msg: 12-byte header, le16 param_len at 6. */
static inline bool rwnx_cmd_rsp_valid(const u8 *body, unsigned int len)
{
	return len >= 12 && (u16)(body[6] | body[7] << 8) <= len - 12;
}

/* Assoc IEs: req + rsp fit in the max-byte buffer and in param_len after hdr. */
static inline bool rwnx_assoc_ies_in_bounds(u16 req, u16 rsp, unsigned int max,
					    unsigned int hdr, u16 param_len)
{
	return req <= max && rsp <= max - req && param_len >= hdr + req + rsp;
}

#endif /* _RWNX_RX_BOUNDS_H_ */
