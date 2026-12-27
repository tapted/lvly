#include "lvly/fmt.h"

#include <cstdio>

namespace lvly::fmt {

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#endif

size_t vformat_to(std::span<char> out, const char* fmt, std::va_list args) {
  if (out.empty()) return 0;
  if (!fmt) {
    out[0] = '\0';
    return 0;
  }
  const int written = std::vsnprintf(out.data(), out.size(), fmt, args);
  if (written < 0) {
    out[0] = '\0';
    return 0;
  }
  const size_t max_chars = out.size() - 1;
  return static_cast<size_t>(written) < max_chars ? static_cast<size_t>(written) : max_chars;
}

std::string vformat(const char* fmt, std::va_list args) {
  if (!fmt) return {};

  char stack_buf[64];
  std::va_list args_copy;
  va_copy(args_copy, args);
  const int needed = std::vsnprintf(stack_buf, sizeof(stack_buf), fmt, args_copy);
  va_end(args_copy);

  if (needed <= 0) return {};
  if (static_cast<size_t>(needed) < sizeof(stack_buf)) {
    return std::string(stack_buf, static_cast<size_t>(needed));
  }

  std::string result(static_cast<size_t>(needed), '\0');
  std::vsnprintf(result.data(), result.size() + 1, fmt, args);
  return result;
}

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

size_t format_to(std::span<char> out, const char* fmt, ...) {
  std::va_list args;
  va_start(args, fmt);
  const size_t n = vformat_to(out, fmt, args);
  va_end(args);
  return n;
}

std::string format(const char* fmt, ...) {
  std::va_list args;
  va_start(args, fmt);
  std::string result = vformat(fmt, args);
  va_end(args);
  return result;
}

namespace detail {

std::string format_unwrapped(const char* fmt, ...) {
  std::va_list args;
  va_start(args, fmt);
  std::string result = vformat(fmt, args);
  va_end(args);
  return result;
}

}  // namespace detail

}  // namespace lvly::fmt
