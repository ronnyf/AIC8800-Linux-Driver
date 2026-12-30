/* Narrow test shim for the two Ethernet helpers used by rwnx_tx_guard.h. */
#ifndef _TEST_LINUX_ETHERDEVICE_H_
#define _TEST_LINUX_ETHERDEVICE_H_
#include <linux/types.h>
#include <string.h>
#define ETH_ALEN 6
static inline bool is_multicast_ether_addr(const u8 *addr)
{
	return (addr[0] & 0x01) != 0;
}
static inline bool ether_addr_equal(const u8 *a, const u8 *b)
{
	return memcmp(a, b, ETH_ALEN) == 0;
}
#endif
