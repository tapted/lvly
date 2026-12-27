#pragma once

#include <charconv>
#include <concepts>
#include <cstdarg>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>

#if defined(__GNUC__) || defined(__clang__)
#define LVLY_PRINTF_FORMAT(fmt_idx, args_idx) __attribute__((format(printf, fmt_idx, args_idx)))
#else
#define LVLY_PRINTF_FORMAT(fmt_idx, args_idx)
#endif

namespace lvly::fmt {

namespace detail {
// Internal entry point for runtime format strings (avoids -Wformat-nonliteral at template call sites).
std::string format_unwrapped(const char* fmt, ...);
}  // namespace detail

// Lightweight, zero-locale formatting helpers built on std::to_chars and std::vsnprintf.
// Avoids pulling in <format> / <locale> / <sstream> on embedded targets.

// Formats into a caller-provided buffer (always null-terminated when !out.empty()).
// Returns the number of characters written (excluding the null terminator), clamped to out.size() - 1.
size_t vformat_to(std::span<char> out, const char* fmt, std::va_list args);
size_t format_to(std::span<char> out, const char* fmt, ...) LVLY_PRINTF_FORMAT(2, 3);

// Formats into a std::string using a 64-byte stack fast path with automatic resize for longer output.
std::string vformat(const char* fmt, std::va_list args);
std::string format(const char* fmt, ...) LVLY_PRINTF_FORMAT(1, 2);

// Zero-locale default conversion to std::string.
// Uses std::to_chars for integers (no printf overhead) and %g for floating-point values.
template <typename T>
std::string to_string(const T& value) {
  using DecayT = std::remove_cvref_t<T>;
  if constexpr (std::same_as<DecayT, bool>) {
    return value ? "true" : "false";
  } else if constexpr (std::same_as<DecayT, char>) {
    return std::string(1, value);
  } else if constexpr (std::same_as<DecayT, std::string>) {
    return value;
  } else if constexpr (std::same_as<DecayT, std::string_view>) {
    return std::string(value);
  } else if constexpr (std::convertible_to<const T&, const char*>) {
    const char* str = value;
    return str ? std::string(str) : std::string();
  } else if constexpr (std::integral<DecayT>) {
    char buf[32];
    auto [ptr, ec] = std::to_chars(buf, buf + sizeof(buf), value);
    return ec == std::errc{} ? std::string(buf, ptr) : std::string();
  } else if constexpr (std::floating_point<DecayT>) {
    return format("%g", static_cast<double>(value));
  } else {
    static_assert(!sizeof(T*), "lvly::fmt::to_string does not support this type; pass a mapper");
  }
}

// Formats a single value with a runtime printf-style format string (e.g. "#%d", "$%.2f", "[%s]").
// Automatically unwraps std::string / std::string_view / nullptr const char* / float / bool.
template <typename T>
std::string format_value(const char* fmt, const T& value) {
  if (!fmt) return {};
  using DecayT = std::remove_cvref_t<T>;
  if constexpr (std::same_as<DecayT, std::string>) {
    return detail::format_unwrapped(fmt, value.c_str());
  } else if constexpr (std::same_as<DecayT, std::string_view>) {
    std::string tmp(value);
    return detail::format_unwrapped(fmt, tmp.c_str());
  } else if constexpr (std::convertible_to<const T&, const char*>) {
    const char* str = value;
    return detail::format_unwrapped(fmt, str ? str : "");
  } else if constexpr (std::same_as<DecayT, bool>) {
    return detail::format_unwrapped(fmt, static_cast<int>(value));
  } else if constexpr (std::floating_point<DecayT>) {
    return detail::format_unwrapped(fmt, static_cast<double>(value));
  } else {
    return detail::format_unwrapped(fmt, value);
  }
}

}  // namespace lvly::fmt

#undef LVLY_PRINTF_FORMAT
