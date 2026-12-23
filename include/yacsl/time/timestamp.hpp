#pragma once

#include "yacsl/os/posix/errno.hpp"
#include "yacsl/time/duration.hpp"
#include "yacsl/type_aliases.hpp"
#include <time.h>

namespace yacsl::time {

struct Timestamp {
  i64 seconds;
  u32 nanoseconds;

  [[nodiscard]] constexpr u32 second(this Timestamp self) noexcept {
    return static_cast<u32>(self.seconds % 60);
  }
  [[nodiscard]] constexpr u32 minute(this Timestamp self) noexcept {
    return static_cast<u32>(self.seconds / 60 % 60);
  }
  [[nodiscard]] constexpr u32 hour(this Timestamp self) noexcept {
    return static_cast<u32>(self.seconds / (60_i64 * 60) % 24);
  }
};

constexpr Duration operator-(Timestamp lhs, Timestamp rhs) noexcept {
  if (lhs.nanoseconds > rhs.nanoseconds) {
    return Duration{
        .seconds     = lhs.seconds - rhs.seconds,
        .nanoseconds = lhs.nanoseconds - rhs.nanoseconds,
    };
  }
  return Duration{
      .seconds     = lhs.seconds - rhs.seconds - 1,
      .nanoseconds = lhs.nanoseconds + 1'000'000'000 - rhs.nanoseconds,
  };
}

inline Timestamp system_time() noexcept {
  struct timespec spec{};
  os::posix::try_unix(clock_gettime(CLOCK_REALTIME, &spec));
  return {
      .seconds     = spec.tv_sec,
      .nanoseconds = static_cast<u32>(spec.tv_nsec),
  };
}

inline Timestamp monotonic_time() noexcept {
  struct timespec spec{};
  os::posix::try_unix(clock_gettime(CLOCK_MONOTONIC, &spec));
  return {
      .seconds     = spec.tv_sec,
      .nanoseconds = static_cast<u32>(spec.tv_nsec),
  };
}

} // namespace yacsl::time
