#pragma once

#include "yacsl/type_aliases.hpp"
#include <math.h>

namespace yacsl::math {

template <typename T> constexpr T pow10(u32 exp) noexcept {
  T ret = 1;
  for (u32 i = 0; i < exp; ++i) {
    ret = static_cast<T>(ret * 10);
  }
  return ret;
}

template <typename T> constexpr T pow2(u32 exp) noexcept { return 1 << exp; }
template <typename T> constexpr T pow4(u32 exp) noexcept {
  return 1 << 2 * exp;
}
template <typename T> constexpr T pow8(u32 exp) noexcept {
  return 1 << 3 * exp;
}
template <typename T> constexpr T pow16(u32 exp) noexcept {
  return 1 << 4 * exp;
}

template <typename T> constexpr T pow10(T exp) noexcept;

template <> constexpr float  pow10(float exp) noexcept { return ::pow10f(exp); }
template <> constexpr double pow10(double exp) noexcept { return ::pow10(exp); }

template <typename T> constexpr T pow(T num, T exp) noexcept;

template <> constexpr float pow(float num, float exp) noexcept {
  return ::powf(num, exp);
}
template <> constexpr double pow(double num, double exp) noexcept {
  return ::pow(num, exp);
}

template <typename T> constexpr T mod(T num, T mod) noexcept {
  return num % mod;
}

template <> constexpr float mod(float num, float mod) noexcept {
  float integral = 0.0F;
  return ::modff(num / mod, &integral) * mod;
}
template <> constexpr double mod(double num, double mod) noexcept {
  double integral = 0.0;
  return ::modf(num / mod, &integral) * mod;
}

template <typename T> constexpr T abs(T const& value) noexcept {
  return value >= 0 ? value : -value;
}

template <typename T> constexpr T max(T const& only_one) noexcept {
  return only_one;
}
template <typename T, typename U>
constexpr T max(T const& lhs, U const& rhs) noexcept {
  return lhs > rhs ? lhs : static_cast<T>(rhs);
}
template <typename T, typename... Others>
constexpr T max(T const& first, Others const&... others) {
  return max(first, max(others...));
}

template <typename T> constexpr T min(T const& only_one) noexcept {
  return only_one;
}
template <typename T, typename U>
constexpr T min(T const& lhs, U const& rhs) noexcept {
  return lhs < rhs ? lhs : static_cast<T>(rhs);
}
template <typename T, typename... Others>
constexpr T min(T const& first, Others const&... others) {
  return min(first, min(others...));
}

template <typename T, typename U>
constexpr auto round_up_to_multiple(T const& num, U const& multiple) noexcept {
  return (num + multiple - 1) / multiple * multiple;
}

} // namespace yacsl::math
