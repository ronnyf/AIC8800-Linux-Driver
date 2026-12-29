#include <gtest/gtest.h>
#include <cstdio>
#include <string>

extern "C" {
#include "md5.h"
}

namespace {

// Hash `a` then `b` as two updates, so tests can cross the 64-byte
// block boundary across calls. Single-part callers pass only `a`.
std::string md5_hex(const char *a, const char *b = "") {
	MD5_CTX ctx;
	unsigned char digest[16];
	char buf[33];
	MD5Init(&ctx);
	MD5Update(&ctx, reinterpret_cast<unsigned char *>(const_cast<char *>(a)),
		  std::string(a).size());
	if (b[0] != '\0')
		MD5Update(&ctx, reinterpret_cast<unsigned char *>(const_cast<char *>(b)),
			  std::string(b).size());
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
	// 80 chars, split 40/40 so the second update crosses a 64-byte block.
	EXPECT_EQ("57edf4a22be3c955ac49da2e2107b67a",
		  md5_hex("1234567890123456789012345678901234567890",
			  "1234567890123456789012345678901234567890"));
}

}  // namespace
