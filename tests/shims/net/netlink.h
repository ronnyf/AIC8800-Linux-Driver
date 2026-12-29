/* Test shim for <net/netlink.h>: the nlattr subset aic_vendor_parse.c uses. */
#ifndef _TEST_NET_NETLINK_H_
#define _TEST_NET_NETLINK_H_
#include <stdint.h>
#include <string.h>

struct nlattr {
	uint16_t nla_len;
	uint16_t nla_type;
};

static inline uint16_t nla_type(const struct nlattr *nla) { return nla->nla_type; }
static inline uint16_t nla_len(const struct nlattr *nla) { return nla->nla_len - sizeof(struct nlattr); }
static inline void *nla_data(const struct nlattr *nla) {
	return (void *)((char *)nla + sizeof(struct nlattr));
}
static inline uint8_t nla_get_u8(const struct nlattr *nla) {
	uint8_t v;
	memcpy(&v, nla_data(nla), sizeof(v));
	return v;
}
static inline uint16_t nla_get_u16(const struct nlattr *nla) {
	uint16_t v;
	memcpy(&v, nla_data(nla), sizeof(v));
	return v;
}
static inline uint32_t nla_get_u32(const struct nlattr *nla) {
	uint32_t v;
	memcpy(&v, nla_data(nla), sizeof(v));
	return v;
}

#define NLA_ALIGNTO 4
#define NLA_ALIGN(len) (((len) + NLA_ALIGNTO - 1) & ~(NLA_ALIGNTO - 1))

#define nla_for_each_attr(pos, head, len, rem) \
	for (rem = len, pos = (const struct nlattr *)(head); \
	     rem >= (int)sizeof(struct nlattr) && \
	     (pos->nla_len >= sizeof(struct nlattr)) && \
	     pos->nla_len <= rem; \
	     rem -= NLA_ALIGN(pos->nla_len), \
	     pos = (const struct nlattr *)((char *)pos + NLA_ALIGN(pos->nla_len)))

#endif
