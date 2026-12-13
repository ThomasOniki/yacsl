#pragma once

#include <math.h>

namespace yacsl::math {

template <typename T> constexpr T sin(T value) noexcept;
template <typename T> constexpr T cos(T value) noexcept;
template <typename T> constexpr T tan(T value) noexcept;

template <> constexpr float sin(float value) noexcept { return ::sinf(value); }
template <> constexpr float cos(float value) noexcept { return ::cosf(value); }
template <> constexpr float tan(float value) noexcept { return ::tanf(value); }

template <> constexpr double sin(double value) noexcept { return ::sin(value); }
template <> constexpr double cos(double value) noexcept { return ::cos(value); }
template <> constexpr double tan(double value) noexcept { return ::tan(value); }

template <typename T> constexpr T sqrt(T value) noexcept;

template <> constexpr float sqrt(float value) noexcept {
  return ::sqrtf(value);
}
template <> constexpr double sqrt(double value) noexcept {
  return ::sqrt(value);
}

} // namespace yacsl::math
