#include <gtest/gtest.h>
#include <cstring>
#include <string>
#include <vector>

extern "C" {
#include "rwnx_userconfig.h"
}

namespace {

struct Call {
	std::string command;
	std::string value;
};

std::vector<Call> g_calls;

void record(char *command, char *value) { g_calls.push_back({command, value}); }

void parse(const char *text, bool d80x2 = false) {
	g_calls.clear();
	if (d80x2)
		rwnx_userconfig_parse_8800d80x2(const_cast<char *>(text),
						static_cast<int>(std::strlen(text)), record);
	else
		rwnx_userconfig_parse(const_cast<char *>(text),
				      static_cast<int>(std::strlen(text)), record);
}

TEST(Userconfig, NormalLine) {
	parse("enable=1\n");
	ASSERT_EQ(1u, g_calls.size());
	EXPECT_EQ("enable", g_calls[0].command);
	EXPECT_EQ("1", g_calls[0].value);
}

TEST(Userconfig, CrlfLine) {
	parse("enable=1\r\n");
	ASSERT_EQ(1u, g_calls.size());
	EXPECT_EQ("1", g_calls[0].value);
}

TEST(Userconfig, CommentLineNotApplied) {
	parse("#enable=1\n");
	EXPECT_TRUE(g_calls.empty());
}

TEST(Userconfig, NonDigitValueCharsSkipped) {
	parse("enable=1a2\n");
	ASSERT_EQ(1u, g_calls.size());
	EXPECT_EQ("12", g_calls[0].value);
}

// #136: command longer than the 64-byte buffer must be truncated, not
// overflow the stack buffer.
TEST(Userconfig, OverLongCommandTruncated) {
	std::string line(70, 'k');
	line += "=1\n";
	parse(line.c_str());
	ASSERT_EQ(1u, g_calls.size());
	EXPECT_EQ(63u, g_calls[0].command.size());
	EXPECT_EQ("1", g_calls[0].value);
}

TEST(Userconfig, CommandAtBoundaryKept) {
	std::string line(63, 'k');
	line += "=1\n";
	parse(line.c_str());
	ASSERT_EQ(1u, g_calls.size());
	EXPECT_EQ(63u, g_calls[0].command.size());
}

// #136: value longer than the 100-byte buffer must be truncated.
TEST(Userconfig, OverLongValueTruncated) {
	std::string line = "enable=" + std::string(120, '9') + "\n";
	parse(line.c_str());
	ASSERT_EQ(1u, g_calls.size());
	EXPECT_EQ(99u, g_calls[0].value.size());
}

TEST(Userconfig8800d80x2, OverLongCommandTruncated) {
	std::string line(70, 'k');
	line += "=1\n";
	parse(line.c_str(), true);
	ASSERT_EQ(1u, g_calls.size());
	EXPECT_EQ(63u, g_calls[0].command.size());
	EXPECT_EQ("1", g_calls[0].value);
}

TEST(Userconfig8800d80x2, OverLongValueTruncated) {
	std::string line = "enable=" + std::string(120, '9') + "\n";
	parse(line.c_str(), true);
	ASSERT_EQ(1u, g_calls.size());
	EXPECT_EQ(99u, g_calls[0].value.size());
}

TEST(Atoi, Values) {
	EXPECT_EQ(42, rwnx_atoi(const_cast<char *>("42")));
	EXPECT_EQ(-5, rwnx_atoi(const_cast<char *>("-5")));
	EXPECT_EQ(7, rwnx_atoi(const_cast<char *>("007")));
	EXPECT_EQ(0, rwnx_atoi(const_cast<char *>("12x")));
	EXPECT_EQ(0, rwnx_atoi(const_cast<char *>("")));
}

TEST(Atoi2, Values) {
	EXPECT_EQ(42, rwnx_atoi2(const_cast<char *>("42"), 2));
	EXPECT_EQ(-42, rwnx_atoi2(const_cast<char *>("-42"), 2));
	EXPECT_EQ(0, rwnx_atoi2(const_cast<char *>("12x"), 3));
}

}  // namespace
