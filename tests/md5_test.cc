#include <gtest/gtest.h>
#include <cstdio>
#include <string>

extern "C" {
#include "md5.h"
}

namespace {

std::string md5_hex(const char *input) {
	MD5_CTX ctx;
	unsigned char digest[16];
	char buf[33];
	MD5Init(&ctx);
	MD5Update(&ctx, reinterpret_cast<unsigned char *>(const_cast<char *>(input)),
		  std::string(input).size());
	MD5Final(&ctx, digest);
	for (int i = 0; i < 16; ++i)
		std::snprintf(buf + i * 2, 3, "%02x", digest[i]);
	return std::string(buf, 32);
}

// RFC 1321 test suite vectors.
TEST(Md5, Rfc1321Vectors) {
	EXPECT_EQ("d41d8cd98f00b204e9800998ecf8427e", md5_hex(""));
	EXPECT_EQ("0cc175b9c0f1b6a831c399e269772661", md5_hex("a"));
	EXPECT_EQ("900150983cd24fb0d6963f7d28e17f72", md5_hex("abc"));
	EXPECT_EQ("f96b697d7cb7938d525a2f31aaf161d0", md5_hex("message digest"));
	EXPECT_EQ("c3fcd3d76192e4007dfb496cca67e13b",
		  md5_hex("abcdefghijklmnopqrstuvwxyz"));
	EXPECT_EQ("d174ab98d277d9f5a5611c2c9f419d9f",
		  md5_hex("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
			  "0123456789"));
	EXPECT_EQ("57edf4a22be3c955ac49da2e2107b67a",
		  md5_hex("1234567890123456789012345678901234567890"
			  "1234567890123456789012345678901234567890"));
}

TEST(Md5, QuickBrownFox) {
	EXPECT_EQ("9e107d9d372bb6826bd81d3542a419d6",
		  md5_hex("The quick brown fox jumps over the lazy dog"));
}

TEST(Md5, IncrementalUpdateMatchesOneShot) {
	MD5_CTX ctx;
	unsigned char digest[16];
	char buf[33];
	MD5Init(&ctx);
	char part1[] = "ab", part2[] = "c";
	MD5Update(&ctx, reinterpret_cast<unsigned char *>(part1), 2);
	MD5Update(&ctx, reinterpret_cast<unsigned char *>(part2), 1);
	MD5Final(&ctx, digest);
	for (int i = 0; i < 16; ++i)
		std::snprintf(buf + i * 2, 3, "%02x", digest[i]);
	EXPECT_EQ("900150983cd24fb0d6963f7d28e17f72", std::string(buf, 32));
}

}  // namespace
