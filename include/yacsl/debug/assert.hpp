#pragma once

#include "yacsl/debug/panic.hpp"
#include "yacsl/debug/source_location.hpp"
#include "yacsl/debug/stack_trace.hpp"
#include "yacsl/fmt/format_string.hpp"
#include "yacsl/memory/lifetimes.hpp"

namespace yacsl::debug {

constexpr void assert_(bool           cond,
                       SourceLocation location = SourceLocation::current()) {
  if (!cond) [[unlikely]] {
    panic("assertion failed!", location);
  }
}
template <typename... Args>
constexpr void assert_(bool cond, fmt::FormatString<Args...> const& fmt,
                       Args&&... args) {
  if (!cond) [[unlikely]] {
    panic(containers::String("assertion failed!") +
          fmt::format(fmt, memory::forward<Args>(args)...));
  }
}

template <typename T, typename U>
constexpr void
assert_eq(T&& lhs, U&& rhs,
          SourceLocation location = SourceLocation::current()) noexcept {
  if (lhs != rhs) [[unlikely]] {
    panic(fmt::format("assert_eq failed!\n"
                      "lhs: {}\n"
                      "rhs: {}\n",
                      memory::forward<T>(lhs), memory::forward<U>(rhs)),
          location);
  }
}
template <typename T, typename U, typename... Args>
constexpr void assert_eq(T&& lhs, U&& rhs, fmt::FormatString<Args...> fmt,
                         Args&&... args) noexcept {
  if (lhs != rhs) [[unlikely]] {
    panic(fmt::format("assert_eq failed!\n"
                      "lhs: {}\n"
                      "rhs: {}\n",
                      memory::forward<T>(lhs), memory::forward<U>(rhs)) +
          fmt::format(fmt, memory::forward<Args>(args)...));
  }
}

#ifdef NDEBUG
constexpr void assume_ifdef_ndebug(bool cond) noexcept {
  if (!cond) {
    __builtin_unreachable();
  }
}
#else
constexpr void assume_ifdef_ndebug(bool /*cond*/) noexcept {}
#endif

constexpr void
assert_unchecked(bool           cond,
                 SourceLocation location = SourceLocation::current()) {
  assume_ifdef_ndebug(cond);
  assert_(cond, location);
}
template <typename... Args>
constexpr void assert_unchecked(bool                              cond,
                                fmt::FormatString<Args...> const& fmt,
                                Args&&... args) {
  assume_ifdef_ndebug(cond);
  assert_(cond, fmt, memory::forward<Args>(args)...);
}

template <typename T, typename U>
constexpr void assert_eq_unchecked(T&& lhs, U&& rhs) noexcept {
  assume_ifdef_ndebug(lhs == rhs);
  assert_eq(memory::forward<T>(lhs), memory::forward<T>(rhs));
}
template <typename T, typename U, typename... Args>
constexpr void assert_eq_unchecked(T&& lhs, U&& rhs,
                                   fmt::FormatString<Args...> fmt,
                                   Args&&... args) noexcept {
  assume_ifdef_ndebug(lhs == rhs);
  assert_eq(memory::forward<T>(lhs), memory::forward<T>(rhs), fmt,
            memory::forward<Args>(args)...);
}

} // namespace yacsl::debug
