#include "lvly/fmt.h"

#include <array>
#include <cstdint>
#include <gtest/gtest.h>
#include <limits>
#include <string>
#include <string_view>

namespace {

TEST(LvlyFmtTest, ToStringHandlesAllBuiltInTypes) {
  // Booleans & chars (must not be confused with integers)
  EXPECT_EQ(lvly::fmt::to_string(true), "true");
  EXPECT_EQ(lvly::fmt::to_string(false), "false");
  EXPECT_EQ(lvly::fmt::to_string('Z'), "Z");

  // String types & nullptr safety
  EXPECT_EQ(lvly::fmt::to_string("hello"), "hello");
  EXPECT_EQ(lvly::fmt::to_string(std::string("world")), "world");
  EXPECT_EQ(lvly::fmt::to_string(std::string_view("slice", 3)), "sli");
  const char* null_str = nullptr;
  EXPECT_EQ(lvly::fmt::to_string(null_str), "");

  // Integers (including 8-bit numeric types and 64-bit extremes)
  EXPECT_EQ(lvly::fmt::to_string(0), "0");
  EXPECT_EQ(lvly::fmt::to_string(-42), "-42");
  EXPECT_EQ(lvly::fmt::to_string(uint8_t{65}), "65");
  EXPECT_EQ(lvly::fmt::to_string(int8_t{-128}), "-128");
  EXPECT_EQ(lvly::fmt::to_string(std::numeric_limits<int64_t>::min()), "-9223372036854775808");
  EXPECT_EQ(lvly::fmt::to_string(std::numeric_limits<uint64_t>::max()), "18446744073709551615");

  // Floating-point
  EXPECT_EQ(lvly::fmt::to_string(3.5f), "3.5");
  EXPECT_EQ(lvly::fmt::to_string(0.25), "0.25");
}

TEST(LvlyFmtTest, FormatShortLongAndNullSafety) {
  EXPECT_EQ(lvly::fmt::format("#%d", 42), "#42");
  EXPECT_EQ(lvly::fmt::format("%s: $%.2f", "Pot", 12.5), "Pot: $12.50");
  EXPECT_EQ(lvly::fmt::format(""), "");

  // Exceeds 64-byte stack fast-path buffer -> triggers dynamic resize path
  const std::string long_word(120, 'x');
  const std::string formatted = lvly::fmt::format("[%s]", long_word.c_str());
  EXPECT_EQ(formatted.size(), 122u);
  EXPECT_EQ(formatted.front(), '[');
  EXPECT_EQ(formatted.back(), ']');
  EXPECT_EQ(formatted.substr(1, 120), long_word);

  // Null format string returns empty safely
  const char* null_fmt = nullptr;
  EXPECT_EQ(lvly::fmt::detail::format_unwrapped(null_fmt), "");
}

TEST(LvlyFmtTest, FormatToTruncationAndEdgeCases) {
  // Normal fit
  std::array<char, 16> buf{};
  const size_t n1 = lvly::fmt::format_to(buf, "%02d:%02d", 7, 5);
  EXPECT_EQ(n1, 5u);
  EXPECT_STREQ(buf.data(), "07:05");

  // Truncation always null-terminates and clamps return length to size - 1
  std::array<char, 6> small_buf{};
  const size_t n2 = lvly::fmt::format_to(small_buf, "abcdefghij");
  EXPECT_EQ(n2, 5u);
  EXPECT_STREQ(small_buf.data(), "abcde");

  // Single-byte buffer only holds null terminator
  std::array<char, 1> tiny_buf{'?'};
  EXPECT_EQ(lvly::fmt::format_to(tiny_buf, "abc"), 0u);
  EXPECT_EQ(tiny_buf[0], '\0');

  // Empty span is a safe no-op
  EXPECT_EQ(lvly::fmt::format_to(std::span<char>{}, "abc"), 0u);
}

TEST(LvlyFmtTest, FormatValueUnwrapsCppTypes) {
  EXPECT_EQ(lvly::fmt::format_value("#%d", 7), "#7");
  EXPECT_EQ(lvly::fmt::format_value("$%.1f", 2.5f), "$2.5");
  EXPECT_EQ(lvly::fmt::format_value("[%s]", std::string("hi")), "[hi]");

  // Non-null-terminated string_view slice
  const char raw[] = {'a', 'b', 'c', 'd'};
  EXPECT_EQ(lvly::fmt::format_value("<%s>", std::string_view(raw + 1, 2)), "<bc>");

  const char* null_str = nullptr;
  EXPECT_EQ(lvly::fmt::format_value("(%s)", null_str), "()");
  EXPECT_EQ(lvly::fmt::format_value("flag=%d", true), "flag=1");
  EXPECT_EQ(lvly::fmt::format_value(nullptr, 42), "");
}

}  // namespace
