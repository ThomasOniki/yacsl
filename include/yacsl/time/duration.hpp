#pragma once

#include "yacsl/math/arithmetic.hpp"
#include "yacsl/type_aliases.hpp"

namespace yacsl::time {

struct Duration {
  i64 seconds;
  u32 nanoseconds;

  template <typename T>
  [[nodiscard]] static constexpr Duration from_ns(T ns) noexcept {
    return {
        .seconds     = static_cast<i64>(ns / 1'000'000'000),
        .nanoseconds = static_cast<u32>(math::mod(ns, 1'000'000'000)),
    };
  }
  template <typename T>
  [[nodiscard]] static constexpr Duration from_us(T us) noexcept {
    auto ns = us * 1'000;
    return {
        .seconds     = static_cast<i64>(us / 1'000'000),
        .nanoseconds = static_cast<u32>(math::mod(ns, 1'000'000'000)),
    };
  }
  template <typename T>
  [[nodiscard]] static constexpr Duration from_ms(T ms) noexcept {
    auto ns = ms * 1'000'000;
    return {
        .seconds     = static_cast<i64>(ms / 1'000),
        .nanoseconds = static_cast<u32>(math::mod(ns, 1'000'000'000)),
    };
  }
  template <typename T>
  [[nodiscard]] static constexpr Duration from_secs(T secs) noexcept {
    auto ns = secs * 1'000'000'000;
    return {
        .seconds     = static_cast<i64>(secs),
        .nanoseconds = static_cast<u32>(math::mod(ns, 1'000'000'000)),
    };
  }
  template <typename T>
  [[nodiscard]] static constexpr Duration from_mins(T mins) noexcept {
    auto ns = mins * 60 * 1'000'000'000;
    return {
        .seconds     = static_cast<i64>(mins * 60),
        .nanoseconds = static_cast<u32>(math::mod(ns, 1'000'000'000)),
    };
  }
  template <typename T>
  [[nodiscard]] static constexpr Duration from_hours(T hours) noexcept {
    auto ns = hours * 60 * 60 * 1'000'000'000;
    return {
        .seconds     = static_cast<i64>(hours * 60 * 60),
        .nanoseconds = static_cast<u32>(math::mod(ns, 1'000'000'000)),
    };
  }
  template <typename T>
  [[nodiscard]] static constexpr Duration from_days(T days) noexcept {
    auto ns = days * 24 * 60 * 60 * 1'000'000'000;
    return {
        .seconds     = static_cast<i64>(days * 24 * 60 * 60),
        .nanoseconds = static_cast<u32>(math::mod(ns, 1'000'000'000)),
    };
  }
  template <typename T>
  [[nodiscard]] static constexpr Duration from_weeks(T weeks) noexcept {
    auto ns = weeks * 7 * 24 * 60 * 60 * 1'000'000'000;
    return {
        .seconds     = static_cast<i64>(weeks * 7 * 24 * 60 * 60),
        .nanoseconds = static_cast<u32>(math::mod(ns, 1'000'000'000)),
    };
  }

  [[nodiscard]] constexpr i64 to_ns(this Duration self) noexcept {
    return self.seconds * 1'000'000'000 + self.nanoseconds;
  }

  [[nodiscard]] constexpr i64 to_us(this Duration self) noexcept {
    return self.seconds * 1'000'000 + self.nanoseconds / 1'000;
  }

  [[nodiscard]] constexpr i64 to_ms(this Duration self) noexcept {
    return self.seconds * 1'000 + self.nanoseconds / 1'000'000;
  }

  [[nodiscard]] constexpr i64 to_secs(this Duration self) noexcept {
    return self.seconds;
  }
  [[nodiscard]] constexpr f32 to_secs_f32(this Duration self) noexcept {
    return static_cast<f32>(self.seconds) +
           static_cast<f32>(self.nanoseconds) / 1'000'000'000.0F;
  }
  [[nodiscard]] constexpr f64 to_secs_f64(this Duration self) noexcept {
    return static_cast<f64>(self.seconds) +
           static_cast<f64>(self.nanoseconds) / 1'000'000'000.0;
  }

  [[nodiscard]] constexpr i64 to_mins(this Duration self) noexcept {
    return self.seconds / 60;
  }

  [[nodiscard]] constexpr i64 to_hours(this Duration self) noexcept {
    return self.seconds / (60_i64 * 60);
  }

  [[nodiscard]] constexpr i64 to_days(this Duration self) noexcept {
    return self.seconds / (60_i64 * 60 * 24);
  }

  [[nodiscard]] constexpr i64 to_weeks(this Duration self) noexcept {
    return self.seconds / (60_i64 * 60 * 24);
  }
};

} // namespace yacsl::time
