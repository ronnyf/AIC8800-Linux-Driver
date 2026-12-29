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

/* Mesh peer notify reads the beacon IE area at variable_offset. */
static inline bool rwnx_beacon_has_ie(unsigned int skb_len,
				      unsigned int variable_offset)
{
	return skb_len >= variable_offset;
}

/* No monitor vif: free the skb only when monitor is the sole consumer;
 * a mixed MONITOR|FORWARD status must fall through to forwarding. */
static inline bool rwnx_monitor_only(unsigned int status, unsigned int monitor_bit)
{
	return status == monitor_bit;
}

#endif /* _RWNX_RX_BOUNDS_H_ */
