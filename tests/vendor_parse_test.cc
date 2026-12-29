#include <gtest/gtest.h>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

extern "C" {
#include "aic_vendor.h"
#include "aic_vendor_parse.h"
}

namespace {

struct Builder {
	std::vector<unsigned char> buf;

	void attr(uint16_t type, const void *payload, size_t n) {
		uint16_t len = static_cast<uint16_t>(sizeof(uint16_t) * 2 + n);
		buf.insert(buf.end(), {static_cast<unsigned char>(len & 0xff),
				       static_cast<unsigned char>(len >> 8),
				       static_cast<unsigned char>(type & 0xff),
				       static_cast<unsigned char>(type >> 8)});
		buf.insert(buf.end(), static_cast<const unsigned char *>(payload),
			   static_cast<const unsigned char *>(payload) + n);
		while (buf.size() % 4 != 0)
			buf.push_back(0);
	}
	void u8(uint16_t type, uint8_t v) { attr(type, &v, sizeof(v)); }
	void u16(uint16_t type, uint16_t v) { attr(type, &v, sizeof(v)); }
	void u32(uint16_t type, uint32_t v) { attr(type, &v, sizeof(v)); }
	void bytes(uint16_t type, const unsigned char *v, size_t n) { attr(type, v, n); }
};

struct aic_mkeep_alive_req req;

int parse(Builder &b) {
	memset(&req, 0, sizeof(req));
	return aic_parse_mkeep_alive(
		reinterpret_cast<const struct nlattr *>(b.buf.data()),
		static_cast<int>(b.buf.size()), 0, &req);
}

void free_req() {
	if (req.ip_pkt)
		free(req.ip_pkt);
	req.ip_pkt = nullptr;
}

TEST(VendorParse, ValidPacket) {
	Builder b;
	const unsigned char pkt[4] = {0x45, 0x00, 0x00, 0x28};
	b.u16(MKEEP_ALIVE_ATTRIBUTE_IP_PKT_LEN, 4);
	b.bytes(MKEEP_ALIVE_ATTRIBUTE_IP_PKT, pkt, 4);
	b.u8(MKEEP_ALIVE_ATTRIBUTE_ID, 7);
	ASSERT_EQ(0, parse(b));
	EXPECT_EQ(7, req.id);
	EXPECT_EQ(4, req.ip_pkt_len);
	EXPECT_EQ(0, memcmp(req.ip_pkt, pkt, 4));
	free_req();
}

// #135: IP_PKT_LEN after IP_PKT must not grow the length past the buffer.
TEST(VendorParse, LateLengthRejected) {
	Builder b;
	const unsigned char pkt[4] = {1, 2, 3, 4};
	b.u16(MKEEP_ALIVE_ATTRIBUTE_IP_PKT_LEN, 4);
	b.bytes(MKEEP_ALIVE_ATTRIBUTE_IP_PKT, pkt, 4);
	b.u16(MKEEP_ALIVE_ATTRIBUTE_IP_PKT_LEN, 256);
	EXPECT_EQ(-EINVAL, parse(b));
	EXPECT_EQ(nullptr, req.ip_pkt);
}

// #135: duplicate IP_PKT must be rejected, not leak the first buffer.
TEST(VendorParse, DuplicatePacketRejected) {
	Builder b;
	const unsigned char pkt[4] = {1, 2, 3, 4};
	b.u16(MKEEP_ALIVE_ATTRIBUTE_IP_PKT_LEN, 4);
	b.bytes(MKEEP_ALIVE_ATTRIBUTE_IP_PKT, pkt, 4);
	b.bytes(MKEEP_ALIVE_ATTRIBUTE_IP_PKT, pkt, 4);
	EXPECT_EQ(-EINVAL, parse(b));
	EXPECT_EQ(nullptr, req.ip_pkt);
}

TEST(VendorParse, ShortPacketRejected) {
	Builder b;
	const unsigned char pkt[4] = {1, 2, 3, 4};
	b.u16(MKEEP_ALIVE_ATTRIBUTE_IP_PKT_LEN, 8);
	b.bytes(MKEEP_ALIVE_ATTRIBUTE_IP_PKT, pkt, 4);
	EXPECT_EQ(-EINVAL, parse(b));
}

TEST(VendorParse, OversizeLengthRejected) {
	Builder b;
	b.u16(MKEEP_ALIVE_ATTRIBUTE_IP_PKT_LEN, 257);
	EXPECT_EQ(-EINVAL, parse(b));
}

TEST(VendorParse, MissingPacketRejected) {
	Builder b;
	b.u16(MKEEP_ALIVE_ATTRIBUTE_IP_PKT_LEN, 4);
	EXPECT_EQ(-EINVAL, parse(b));
}

TEST(VendorParse, PacketWithoutLengthRejected) {
	Builder b;
	const unsigned char pkt[4] = {1, 2, 3, 4};
	b.bytes(MKEEP_ALIVE_ATTRIBUTE_IP_PKT, pkt, 4);
	EXPECT_EQ(-EINVAL, parse(b));
}

TEST(VendorParse, UnknownAttributeRejected) {
	Builder b;
	uint8_t v = 1;
	b.attr(0x7f, &v, sizeof(v));
	EXPECT_EQ(-EINVAL, parse(b));
}

TEST(VendorChannelIndex, FiveGhzOffset) {
	EXPECT_EQ(0, aic_vendor_5ghz_channel_index(13, 13));
	EXPECT_EQ(7, aic_vendor_5ghz_channel_index(20, 13));
	EXPECT_EQ(13, aic_vendor_5ghz_channel_index(26, 13));
}

}  // namespace
