#pragma once

#include "yacsl/debug/source_location.hpp"
#include "yacsl/debug/stack_trace.hpp"
#include "yacsl/fmt/format_string.hpp"
#include "yacsl/testing/run.hpp"

namespace yacsl::testing {

inline void
expect(bool                  cond,
       debug::SourceLocation location = debug::SourceLocation::current()) {
  if (!cond) [[unlikely]] {
    fail("expect failed!\n", location);
  }
}
template <typename... Args>
void expect(bool cond, fmt::FormatString<Args...> const& fmt, Args&&... args) {
  if (!cond) [[unlikely]] {
    fail(containers::String("expect failed!\n", fmt.source_location()) +
         fmt::format(fmt, memory::forward<Args>(args)...));
  }
}

template <typename T, typename U>
constexpr void expect_eq(T&& lhs, U&& rhs,
                         debug::SourceLocation location =
                             debug::SourceLocation::current()) noexcept {
  if (lhs != rhs) [[unlikely]] {
    fail(fmt::format("expect_eq failed!\n"
                     "lhs: {}\n"
                     "rhs: {}\n",
                     memory::forward<T>(lhs), memory::forward<U>(rhs)),
         location);
  }
}
template <typename T, typename U, typename... Args>
constexpr void expect_eq(T&& lhs, U&& rhs, fmt::FormatString<Args...> fmt,
                         Args&&... args) noexcept {
  if (lhs != rhs) [[unlikely]] {
    fail(fmt::format("expect_eq failed!\n"
                     "lhs: {}\n"
                     "rhs: {}\n",
                     memory::forward<T>(lhs), memory::forward<U>(rhs)) +
         fmt::format(fmt, memory::forward<Args>(args)...));
  }
}

} // namespace yacsl::testing
