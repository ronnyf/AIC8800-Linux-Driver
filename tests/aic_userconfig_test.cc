#include <gtest/gtest.h>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

extern "C" {
#include "aic_userconfig.h"
}

namespace {

struct Call {
	std::string command;
	std::string value;
};

std::vector<Call> g_calls;

void record(char *command, char *value) { g_calls.push_back({command, value}); }

void parse(const char *text) {
	g_calls.clear();
	aic_userconfig_parse(const_cast<char *>(text),
			     static_cast<int>(std::strlen(text)), record);
}

TEST(AicUserconfig, NormalLine) {
	parse("enable=1\n");
	ASSERT_EQ(1u, g_calls.size());
	EXPECT_EQ("enable", g_calls[0].command);
	EXPECT_EQ("1", g_calls[0].value);
}

// #136: command longer than the 30-byte buffer must be truncated, not
// overflow the stack buffer.
TEST(AicUserconfig, OverLongCommandTruncated) {
	std::string line(40, 'k');
	line += "=1\n";
	parse(line.c_str());
	ASSERT_EQ(1u, g_calls.size());
	EXPECT_EQ(29u, g_calls[0].command.size());
	EXPECT_EQ("1", g_calls[0].value);
}

TEST(AicUserconfig, OverLongValueTruncated) {
	std::string line = "enable=" + std::string(120, '9') + "\n";
	parse(line.c_str());
	ASSERT_EQ(1u, g_calls.size());
	EXPECT_EQ(99u, g_calls[0].value.size());
}

TEST(AicAtoi, Values) {
	EXPECT_EQ(42, rwnx_atoi(const_cast<char *>("42")));
	EXPECT_EQ(-5, rwnx_atoi(const_cast<char *>("-5")));
	EXPECT_EQ(0, rwnx_atoi(const_cast<char *>("12x")));
}

}  // namespace
